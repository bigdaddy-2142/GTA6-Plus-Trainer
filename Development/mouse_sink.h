/* Vodka / Larp dedicate a message-only HWND to physical mouse Raw Input.
   Travers receives its own menu messages through the title HWND. Filter
   only the verified mouse sink, without changing the game's PAD state,
   input registration, globals, cursor, keyboard, controller or hotkeys.
   The primary Plus module is pinned. Keep the proc installed pass-through
   when capture is Off, allowing instant release and avoiding re-subclass
   races on every menu toggle. No game-address or remote-process writes. */
typedef struct {uint16_t page,usage;DWORD flags;HANDLE hwnd;} MouseRawDevice;
_Static_assert(sizeof(MouseRawDevice)==16,"RAWINPUTDEVICE x64 ABI");
typedef intptr_t (W *MouseProc)(HANDLE,DWORD,uintptr_t,intptr_t);
typedef struct {HANDLE hwnd;MouseProc previous;} MouseSink;
typedef struct {HANDLE hwnd;DWORD message,pad;uintptr_t wp;intptr_t lp;DWORD time;int32_t x,y;DWORD private_data;} MouseMsg;
_Static_assert(sizeof(MouseMsg)==48,"MSG x64 ABI");
typedef intptr_t (W *MouseHookProc)(int,uintptr_t,intptr_t);
static HANDLE mouse_thread_hook,mouse_hook_window;
static DWORD mouse_hook_thread;
static HANDLE (W *mouse_set_hook)(int,MouseHookProc,HANDLE,DWORD);
static BOOL (W *mouse_unhook)(HANDLE);
static intptr_t (W *mouse_next_hook)(HANDLE,int,uintptr_t,intptr_t);
static MouseSink mouse_sinks[4];
static volatile unsigned char *mouse_menu_state,*mouse_setting_state;
static volatile uint32_t *mouse_teardown_state;
static DWORD mouse_poll_count,mouse_blocked_packets,mouse_last_active,mouse_reported,mouse_diagnosed;
static DWORD (W *mouse_registered)(MouseRawDevice*,DWORD*,DWORD);
static DWORD (W *mouse_window_pid)(HANDLE,DWORD*);
static int (W *mouse_class)(HANDLE,WCHAR*,int);
static HANDLE (W *mouse_find_child)(HANDLE,HANDLE,const WCHAR*,const WCHAR*);
static intptr_t (W *mouse_get_proc)(HANDLE,int);
static intptr_t (W *mouse_set_proc)(HANDLE,int,intptr_t);
static intptr_t (W *mouse_call_proc)(MouseProc,HANDLE,DWORD,uintptr_t,intptr_t);
static intptr_t (W *mouse_default_proc)(HANDLE,DWORD,uintptr_t,intptr_t);
static DWORD (W *mouse_get_data)(HANDLE,DWORD,void*,DWORD*,DWORD);

static int mouse_sink_active(void){
 volatile unsigned char *menu=__atomic_load_n(&mouse_menu_state,__ATOMIC_ACQUIRE);
 volatile unsigned char *setting=__atomic_load_n(&mouse_setting_state,__ATOMIC_ACQUIRE);
 volatile uint32_t *teardown=__atomic_load_n(&mouse_teardown_state,__ATOMIC_ACQUIRE);
 return menu&&setting&&teardown&&__atomic_load_n(menu,__ATOMIC_RELAXED)&&
   __atomic_load_n(setting,__ATOMIC_RELAXED)&&!__atomic_load_n(teardown,__ATOMIC_RELAXED);
}
static int mouse_sink_resolve(void){
 if(mouse_registered)return 1;
 HANDLE u=GetModuleHandleW(user32name);if(!u)return 0;
 #define MOUSE_API(dst,name) dst=(void*)GetProcAddress(u,name);if(!dst)return 0
 MOUSE_API(mouse_window_pid,"GetWindowThreadProcessId");
 MOUSE_API(mouse_class,"GetClassNameW");
 MOUSE_API(mouse_find_child,"FindWindowExW");
 MOUSE_API(mouse_get_proc,"GetWindowLongPtrW");
 MOUSE_API(mouse_set_proc,"SetWindowLongPtrW");
 MOUSE_API(mouse_call_proc,"CallWindowProcW");
 MOUSE_API(mouse_default_proc,"DefWindowProcW");
 MOUSE_API(mouse_get_data,"GetRawInputData");
 // Optional, thread-local message hook covers launchers that consume WM_INPUT
 // in GetMessage/PeekMessage before DispatchMessage. No global hook.
 mouse_set_hook=(void*)GetProcAddress(u,"SetWindowsHookExW");
 mouse_unhook=(void*)GetProcAddress(u,"UnhookWindowsHookEx");
 mouse_next_hook=(void*)GetProcAddress(u,"CallNextHookEx");
 MOUSE_API(mouse_registered,"GetRegisteredRawInputDevices");
 #undef MOUSE_API
 return 1;
}
static int mouse_name_has(const WCHAR*name,const char*part){
 for(unsigned i=0;name[i];i++){
  unsigned j=0;
  while(part[j]&&name[i+j]){
   unsigned c=name[i+j];if(c>='A'&&c<='Z')c+=32;
   if(c!=(unsigned)(unsigned char)part[j])break;
   j++;
  }
  if(!part[j])return 1;
 }
 return 0;
}
static int mouse_recognized(const WCHAR*name){
 /* Known product families and Raw Input class purpose; mouse usage is verified separately. Travers recognizes
    VodkaRawMouseInput; the supplied older Larp binary has LarpRawMouseSink.
    Include renamed Hustler and Continued class families but still require
    an actual same-process Raw Input registration AND message-only HWND. */
 return mouse_name_has(name,"raw")&&
  (mouse_name_has(name,"vodka")||mouse_name_has(name,"hustler")||
   mouse_name_has(name,"larp")||mouse_name_has(name,"minixs")||
   mouse_name_has(name,"kelvaroq")||mouse_name_has(name,"nonbigr"));
}
static void mouse_log_class(const char*prefix,const WCHAR*name){
 char line[192];unsigned i=0,j=0;
 while(prefix[i]&&i<128){line[i]=prefix[i];i++;}
 while(name[j]&&i<sizeof(line)-1){
  unsigned c=name[j++];line[i++]=(char)(c>=32&&c<127?c:'?');
 }
 line[i]=0;logline(line);
}
static int mouse_is_raw_mouse(intptr_t raw){
 uint64_t header[3]={0};DWORD bytes=24;
 return mouse_get_data((HANDLE)raw,0x10000005u,header,&bytes,24)==24&&(DWORD)header[0]==0;
}
static intptr_t W mouse_getmsg_proc(int code,uintptr_t remove,intptr_t data){
 // WH_GETMESSAGE is installed only on the verified launcher raw thread.
 // Modify only removed WM_INPUT for that exact HWND, never keyboard/HID or
 // PM_NOREMOVE (which could otherwise clean a packet more than once).
 MouseMsg *msg=(MouseMsg*)data;
 if(code>=0&&remove==1&&msg&&msg->hwnd==__atomic_load_n(&mouse_hook_window,__ATOMIC_ACQUIRE)&&
    msg->hwnd&&msg->message==0xffu&&mouse_sink_active()&&mouse_is_raw_mouse(msg->lp)){
  mouse_default_proc(msg->hwnd,msg->message,msg->wp,msg->lp);
  msg->message=0;msg->wp=0;msg->lp=0; // WM_NULL to the actual launcher pump
  __atomic_fetch_add(&mouse_blocked_packets,1,__ATOMIC_RELAXED);
 }
 return mouse_next_hook(0,code,remove,data);
}
static int mouse_install_thread(HANDLE hwnd,DWORD tid,const WCHAR*cls){
 if(!mouse_set_hook||!mouse_unhook||!mouse_next_hook||!tid)return 0;
 if(mouse_thread_hook&&mouse_hook_thread==tid){
  __atomic_store_n(&mouse_hook_window,hwnd,__ATOMIC_RELEASE);return 1;
 }
 // Thread replacement: first disable old target, then unhook before replacing.
 __atomic_store_n(&mouse_hook_window,0,__ATOMIC_RELEASE);
 if(mouse_thread_hook){
  if(!mouse_unhook(mouse_thread_hook))return 0;
  mouse_thread_hook=0;mouse_hook_thread=0;
 }
 __atomic_store_n(&mouse_hook_window,hwnd,__ATOMIC_RELEASE);
 HANDLE hook=mouse_set_hook(3,mouse_getmsg_proc,0,tid); // WH_GETMESSAGE, one same-process thread
 if(!hook){__atomic_store_n(&mouse_hook_window,0,__ATOMIC_RELEASE);return 0;}
 mouse_thread_hook=hook;mouse_hook_thread=tid;
 mouse_log_class("[PlusInput] Dedicated Raw Input mouse sink attached (thread filter): ",cls);
 return 1;
}
static intptr_t W mouse_sink_proc(HANDLE hwnd,DWORD msg,uintptr_t wp,intptr_t lp){
 for(unsigned i=0;i<COUNT(mouse_sinks);i++){
  MouseSink *s=mouse_sinks+i;
  if(__atomic_load_n(&s->hwnd,__ATOMIC_ACQUIRE)!=hwnd)continue;
  MouseProc previous=__atomic_load_n(&s->previous,__ATOMIC_ACQUIRE);
  if(msg==0xffu&&mouse_sink_active()){ // WM_INPUT; never drop keyboard/HID.
   if(mouse_is_raw_mouse(lp)){
    __atomic_fetch_add(&mouse_blocked_packets,1,__ATOMIC_RELAXED);
    // DefWindowProc performs required WM_INPUT cleanup. GUI/title
    // window keeps its own normal mouse messages and is never subclassed.
    return mouse_default_proc(hwnd,msg,wp,lp);
   }
  }
  intptr_t result=mouse_call_proc(previous,hwnd,msg,wp,lp);
  if(msg==0x82u) __atomic_store_n(&s->hwnd,0,__ATOMIC_RELEASE); // WM_NCDESTROY
  return result;
 }
 return mouse_default_proc(hwnd,msg,wp,lp);
}
static int mouse_install(HANDLE h,const WCHAR*cls){
 MouseSink *slot=0;
 for(unsigned i=0;i<COUNT(mouse_sinks);i++){
  HANDLE cur=__atomic_load_n(&mouse_sinks[i].hwnd,__ATOMIC_ACQUIRE);
  if(cur==h)return 1; // Already chained, even if another addon subclasses later.
  if(!cur&&!slot)slot=mouse_sinks+i;
 }
 if(!slot)return 0;
 MouseProc old=(MouseProc)mouse_get_proc(h,-4);
 if(!old||old==mouse_sink_proc)return 0;
 // Publish previous first; new HWND proc may run immediately on its thread.
 __atomic_store_n(&slot->previous,old,__ATOMIC_RELEASE);
 __atomic_store_n(&slot->hwnd,h,__ATOMIC_RELEASE);
 MouseProc prev=(MouseProc)mouse_set_proc(h,-4,(intptr_t)mouse_sink_proc);
 if(!prev){__atomic_store_n(&slot->hwnd,0,__ATOMIC_RELEASE);return 0;}
 __atomic_store_n(&slot->previous,prev,__ATOMIC_RELEASE);
 mouse_log_class("[PlusInput] Dedicated Raw Input mouse sink attached: ",cls);
 return 1;
}
static int mouse_discover(void){
 MouseRawDevice regs[64];DWORD cnt=64;
 DWORD got=mouse_registered(regs,&cnt,sizeof(MouseRawDevice));
 if(got==0xffffffffu||got>64)return 0;
 for(DWORD i=0;i<got;i++){
  MouseRawDevice *r=regs+i;
  if(r->page!=1||r->usage!=2||!r->hwnd||!(r->flags&0x1100u))continue; // mouse INPUTSINK only
  DWORD pid=0,tid=mouse_window_pid(r->hwnd,&pid);if(!tid||pid!=GetCurrentProcessId())continue;
  WCHAR cls[96]={0};if(mouse_class(r->hwnd,cls,96)<=0)continue;
  cls[95]=0;
  if(!mouse_recognized(cls)){
    if(!mouse_diagnosed)mouse_log_class("[PlusInput] Unrecognized registered mouse class (not hooked): ",cls);
    continue;
  }
  // FindWindowEx(HWND_MESSAGE,...) proves this is a message-only window,
  // never a normal visible game or trainer window.
  HANDLE next=0;
  for(unsigned j=0;j<16;j++){
    next=mouse_find_child((HANDLE)(intptr_t)-3,next,cls,0);
    if(!next)break;
    if(next==r->hwnd){if(mouse_install_thread(next,tid,cls)||mouse_install(next,cls))return 1;break;}
  }
 }
 __atomic_store_n(&mouse_hook_window,0,__ATOMIC_RELEASE);
 return 0;
}
/* Called by render hook with the actual persistent flag and menu open byte.
   Shared pointers are stable for the pinned lifetime; WM_INPUT observes
   closing and toggle changes directly, without waiting for a second tick. */
static void W mouse_sink_poll(volatile unsigned char*menu,volatile unsigned char*setting,volatile uint32_t*teardown){
 __atomic_store_n(&mouse_menu_state,menu,__ATOMIC_RELEASE);
 __atomic_store_n(&mouse_setting_state,setting,__ATOMIC_RELEASE);
 __atomic_store_n(&mouse_teardown_state,teardown,__ATOMIC_RELEASE);
 int active=mouse_sink_active();
 if(!active){
  if(mouse_last_active){
   logline(__atomic_load_n(&mouse_blocked_packets,__ATOMIC_RELAXED)?
     "[PlusInput] Capture released. Raw mouse packets intercepted.":
     "[PlusInput] Capture released. No dedicated raw mouse packets observed.");
  }
  mouse_last_active=0;mouse_poll_count=0;return;
 }
 if(!mouse_last_active){
  __atomic_store_n(&mouse_blocked_packets,0,__ATOMIC_RELAXED);
  mouse_reported=0;mouse_diagnosed=0;mouse_poll_count=0;
  logline("[PlusInput] Mouse-only capture enabled; controller untouched.");
 }
 mouse_last_active=1;
 if(!mouse_reported&&__atomic_load_n(&mouse_blocked_packets,__ATOMIC_RELAXED)){
  mouse_reported=1;logline("[PlusInput] Live dedicated raw mouse input intercepted.");
 }
 // Poll on first open, then periodically to detect an HWND recreation.
 if((mouse_poll_count++%120u)==0u){
  int found=mouse_sink_resolve()&&mouse_discover();
  if(!found&&!mouse_diagnosed)
    logline("[PlusInput] No recognized dedicated mouse sink yet. Retrying while menu open.");
  mouse_diagnosed=1;
 }
}
