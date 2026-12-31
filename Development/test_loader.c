#define _GNU_SOURCE
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <stdbool.h>
#include <sys/mman.h>
#include <pthread.h>
#include <sched.h>
#include "engine.h"
#include "plus2_symbols.h"
#define W __attribute__((ms_abi))
typedef void* H;
static unsigned char *m,*side,*extra,*backend;
static unsigned char rawbackend[4717568],cachebytes[4717568];
static unsigned cache_size,cache_pos,cache_writes,cache_loaded,cache_deleted;
static int mode,workers,protects,unwinds,pins,freed,allocs,logged,active,refused,suspends,resumes,backend_attached,backend_thread_events;
static unsigned snapshots,enum_index,open_calls,sleep_calls;
static pthread_t preparation_thread;
static unsigned (W *prep_fn)(void*);
static void *prep_arg;
static unsigned original_loads,original_started,registered,unregistered,notify_calls,joined;
typedef struct {uint16_t length,maximum;uint32_t pad;const uint16_t*buffer;} test_unicode;
typedef struct {uint32_t flags,pad;const test_unicode*full,*name;void*base;uint32_t size;} test_notice;
static void (W *notify_fn)(unsigned,const test_notice*,void*);
static void *notify_ctx;
static void *prep_start(void*unused){(void)unused;prep_fn(prep_arg);return 0;}
static int native,rows,bound,bounce,opacity,shadow,position;
static int available[100];static float settings[100];
static size_t maplen=0x5000000;
static H W proc(void){return (H)1;}
static uint32_t W pid(void){return 1;}
static uint32_t W tid(void){return 50;}
static int W getmodule(unsigned f,const uint16_t*n,H*out){
    if(f==5){assert((void*)n==side||(void*)n==backend);if((void*)n==backend)assert(active&&cache_loaded);*out=(void*)n;pins++;return 1;}
    assert(f==0);
    if(n[5]=='a'){*out=m;return 1;}return 0;
}
static int W freelib(H h){assert(h==m);freed++;return 1;}
static unsigned W filename(H h,uint16_t*p,unsigned cap){assert(h==side&&cap>=20);const char*t="C:\\mods\\Plus.asi";for(int i=0;i<=strlen(t);i++)p[i]=t[i];return strlen(t);}
static H W thread(void*a,size_t b,unsigned(W*fn)(void*),void*arg,unsigned flags,unsigned*id){
 assert(!a&&!b&&!flags&&!id);workers++;
 if(workers==1){fn(arg);return (H)2;}
 assert(workers==2);if(mode==17)return 0;
 prep_fn=fn;prep_arg=arg;assert(!pthread_create(&preparation_thread,0,prep_start,0));return (H)11;
}
static int W closeh(H h){return 1;}
static void W sleepfn(unsigned ms){usleep(ms*1000u);}
static unsigned W wait_thread(H h,unsigned ms){assert(h==(H)11&&(ms==0xffffffffu||ms==5000)&&!joined++);assert(!pthread_join(preparation_thread,0));return 0;}
static unsigned char fav_file[16400],combined_file[16792],combined_tmp[16792];
static unsigned combined_size,combined_temp_size,fav_writes,last_error;
static int ends(const uint16_t *p,const char*s){size_t n=0,k=strlen(s);while(p[n])n++;if(n<k)return 0;for(size_t i=0;i<k;i++)if(p[n-k+i]!=(unsigned char)s[i])return 0;return 1;}
static H W createfile(const uint16_t*path,unsigned a,unsigned b,void*c,unsigned d,unsigned e,H f){
 if(a==4&&d==4)return (H)3;
 if(ends(path,"a39c58b38f7ee7ff.dll")){
   assert(active==1);
   if(a==0x80000000u&&d==3){assert(b==1);if(cache_size){cache_pos=0;return (H)8;}last_error=2;return (H)-1;}
   assert(a==0x40000000u&&d==1&&!b);
   if(mode==7){last_error=5;return (H)-1;}
   assert(!cache_size);return (H)9;
 }
 if(a==0x80000000u&&d==3){if(ends(path,"gta6plus.bin")&&combined_size)return (H)6;last_error=2;return (H)-1;}
 assert(a==0x40000000u&&d==2&&ends(path,"gta6plus.tmp"));return (H)7;}
static int W writefile(H h,const char*s,unsigned n,unsigned*w,void*ov){assert(w);if(h==(H)9){assert(n==sizeof cachebytes&&!memcmp(s,rawbackend,n));memcpy(cachebytes,s,n);cache_size=n;cache_writes++;*w=n;return 1;}if(h==(H)7){assert(n==sizeof combined_tmp);memcpy(combined_tmp,s,n);combined_temp_size=n;*w=n;return 1;}assert(h==(H)3);if(n>2){printf("%.*s\n",n,s);logged++;if(n>=7&&!strncmp(s,"ACTIVE:",7))active++;if(n>=8&&!strncmp(s,"REFUSED:",8))refused++;}*w=n;return 1;}
static int W readfile(H h,void*p,unsigned n,unsigned*out,void*ov){if(h==(H)8){assert(cache_pos+n<=cache_size);memcpy(p,cachebytes+cache_pos,n);cache_pos+=n;*out=n;return 1;}assert(h==(H)6&&n>=combined_size);memcpy(p,combined_file,combined_size);*out=combined_size;return 1;}
static int W filesize(H h,int64_t *n){if(h==(H)8){*n=cache_size;return 1;}assert(h==(H)6);*n=combined_size;return 1;}
static int W flushfile(H h){assert(h==(H)7||h==(H)9);return 1;}
static int W movefile(const uint16_t*a,const uint16_t*b,unsigned flags){assert(flags==9&&combined_temp_size==sizeof combined_file&&ends(a,"gta6plus.tmp")&&ends(b,"gta6plus.bin"));memcpy(combined_file,combined_tmp,combined_temp_size);combined_size=combined_temp_size;fav_writes++;return 1;}
static int locked;static void W lock_store(void*p){assert(!locked);locked=1;}static void W unlock_store(void*p){assert(locked);locked=0;}
static H W getmodulew(const uint16_t*n){
 if(ends(n,"MapBlips.asi"))return mode==6?(H)10:0;
 if(ends(n,"ntdll.dll"))return (H)12;
 if(ends(n,"user32.dll"))return (H)14;
 assert(ends(n,"GTA6.asi")||ends(n,"GTA6.dll"));
 return mode==9?m:0;
}
static int W create_directory(const uint16_t*path,void*security){(void)path;(void)security;return 1;}
static unsigned W attributes(const uint16_t*n){
 int dll=ends(n,"GTA6PlusOriginal\\GTA6.dll"),asi=ends(n,"GTA6PlusOriginal\\GTA6.asi");
 assert(dll||asi);
 if(mode==20&&asi){last_error=5;return 0xffffffffu;}
 if(mode==21&&asi)return 0x10u;
 if(mode==3||(mode==18&&dll)||(mode!=18&&mode!=19&&asi)){last_error=2;return 0xffffffffu;}
 return 0x80u;
}
static int W register_notice(unsigned flags,void(W*f)(unsigned,const test_notice*,void*),void*ctx,void**cookie){
 assert(!flags&&f&&!ctx&&!registered);if(mode==11)return -1;registered++;notify_fn=f;notify_ctx=ctx;*cookie=(void*)13;return 0;
}
static int W unregister_notice(void*cookie){assert(cookie==(void*)13&&registered&&!unregistered);unregistered++;notify_fn=0;return 0;}
static unsigned W temppath(unsigned cap,uint16_t*p){assert(active==1&&cap>=32);const char*t="C:\\User\\Temp\\";for(size_t i=0;i<=strlen(t);i++)p[i]=t[i];return strlen(t);}
static H W loadlib(const uint16_t*p){
 if(ends(p,"GTA6PlusOriginal\\GTA6.dll")||ends(p,"GTA6PlusOriginal\\GTA6.asi")){
   assert(ends(p,mode==18?"GTA6PlusOriginal\\GTA6.asi":"GTA6PlusOriginal\\GTA6.dll"));
   assert(!original_loads++&&!active);
   if(notify_fn)assert(unwinds==(mode==16?0:1));
   if(notify_fn){
     uint16_t path[1024]={0};
     const char*prefix=mode==15?"\\\\?\\":"";
     unsigned i=0;for(;prefix[i];i++)path[i]=prefix[i];
     for(unsigned j=0;p[j];j++)path[i++]=p[j];
     if(mode==10)path[4]='X';
     test_unicode full={i*2,(i+1)*2,0,path};
     test_notice notice={0,0,&full,0,m,IMAGE_SIZE};
     notify_calls++;
     notify_fn(1,&notice,notify_ctx);
   }
   if(mode==14)return 0;
   original_started++;
   // Verify the notification completed its transaction before original entry.
   if(mode==0||(mode>=4&&mode<=8)||mode==15||mode==16||mode==18){
     assert(extra&&unwinds==1&&!expected_patches(m)&&rd32(m+0x2a39e0)==0x24);
     for(int i=0;i<5;i++)assert(*(uintptr_t*)(extra+0x20000+i*8));
   }else assert(expected_patches(m)||mode==2);
   // Simulate the original publishing registry/render readiness.
   m[0x1997ad5]=1;
   return m;
 }
 assert(active==1&&original_started&&cache_pos==cache_size&&cache_size==sizeof rawbackend&&ends(p,"a39c58b38f7ee7ff.dll"));assert(!memcmp(cachebytes,rawbackend,sizeof rawbackend));cache_loaded++;if(mode==4){last_error=126;return 0;}return backend;}
static int W deletefile(const uint16_t*p){assert(ends(p,"a39c58b38f7ee7ff.dll"));cache_deleted++;return 1;}
static void* W procaddr(H h,const char*n);
static int W mocked_backend_entry(H h,unsigned reason,void*reserved){
 assert(h==side);
 if(reason==1){assert(!backend_attached&&!workers);backend_attached=1;}else backend_thread_events++;
 return 1;
}
static H W va(void *a,size_t size,unsigned flags,unsigned p){assert(size==EXT_SIZE&&flags==0x3000&&p==4);allocs++;if(mode==16&&(uintptr_t)a>=(uintptr_t)side+0x600000)return 0;if(allocs<=3)return 0;extra=a;assert(extra>=m+IMAGE_SIZE&&extra+size<m+maplen);return a;}
static int W vf(void*a,size_t n,unsigned flags){assert(a==extra&&!n&&flags==0x8000);return 1;}
static int W vp(void*a,size_t size,unsigned protect,unsigned*old){
 protects++;assert(a>= (void*)m && a<(void*)(m+maplen));
 if(mode==13&&a==extra&&protect==0x20)sleep(5);
 if(a==m+0x1000){assert(!original_started);if(mode==12)return 0;}
 *old=0x20;return 1;
}
static int W flush(H h,const void*a,size_t n){return 1;}
static unsigned char W addtable(void*a,unsigned n,uint64_t b){assert(a==extra+UNWIND_OFFSET&&n==UNWIND_COUNT&&b==(uintptr_t)extra);unwinds++;uint32_t*v=a;for(unsigned i=0;i<n;i++){assert(v[i*3]<v[i*3+1]&&v[i*3+2]<EXT_SIZE);if(i)assert(v[i*3]>v[i*3-3]);}return 1;}
static unsigned char W deltable(void*a){unwinds--;return 1;}
/* Mock the launcher's independent message-only raw mouse sink. The genuine
   relocated Plus callback is executed through the ASI and native menu hook. */
typedef intptr_t(W*SinkProcMock)(H,uint32_t,uintptr_t,intptr_t);
typedef struct {uint16_t page,use;uint32_t flags;H hwnd;} MockRawDevice;
static int sink_case, sink_install_calls, sink_forward_calls, sink_default_calls, sink_raw_error;
static uint32_t sink_raw_type;
static H sink_window=(H)0x220;
static SinkProcMock sink_installed;
typedef intptr_t(W*SinkHookMock)(int,uintptr_t,intptr_t);
typedef struct {H hwnd;uint32_t msg,pad;uintptr_t wp;intptr_t lp;uint32_t time;int32_t x,y;uint32_t extra;} MockMouseMsg;
static SinkHookMock sink_thread_proc;
static int sink_hook_installs,sink_hook_chain,sink_hook_uninstalls;
static H W sink_set_hook(int id,SinkHookMock proc,H module,uint32_t tid){
 assert(id==3&&proc&&!module&&tid==77);
 if(sink_case!=6)return 0;
 assert(!sink_thread_proc);sink_thread_proc=proc;sink_hook_installs++;return (H)0x556;
}
static int W sink_unhook(H hook){assert(hook==(H)0x556);sink_thread_proc=0;sink_hook_uninstalls++;return 1;}
static intptr_t W sink_next(H hook,int code,uintptr_t w,intptr_t l){assert(!hook);sink_hook_chain++;return 0x9876;}
static intptr_t W sink_orig(H h,uint32_t msg,uintptr_t w,intptr_t l){
 assert(h==sink_window);sink_forward_calls++;return 0x1234;
}
static unsigned W sink_registered(MockRawDevice*r,unsigned*n,unsigned sz){
 assert(sz==sizeof(MockRawDevice)&&*n>=2);
 if(!sink_case){*n=0;return 0;}
 r[0]=(MockRawDevice){1,6,0x100,(H)0x330}; // keyboard never eligible
 r[1]=(MockRawDevice){1,2,sink_case==5?0x1000:0x100,sink_window};
 *n=2;return 2;
}
static unsigned W sink_pid(H h,unsigned*p){assert(h==sink_window);*p=sink_case==2?2:1;return 77;}
static int W sink_class(H h,uint16_t*name,int n){
 assert(h==sink_window&&n>=32);
 const char *cls=sink_case==1?"OtherProgramRawMouse":sink_case==5?"LarpRawMouseSink":"VodkaRawMouseInput";
 for(int i=0;i<=strlen(cls);i++)name[i]=cls[i];return strlen(cls);
}
static H W sink_find(H parent,H after,const uint16_t*cls,const uint16_t*title){
 assert(parent==(H)-3&&!title&&cls);
 return sink_case==3||after?0:sink_window;
}
static intptr_t W sink_get_proc(H h,int which){assert(h==sink_window&&which==-4);return (intptr_t)(sink_installed?sink_installed:sink_orig);}
static intptr_t W sink_set_proc(H h,int which,intptr_t target){
 assert(h==sink_window&&which==-4&&target&&!sink_installed);
 sink_install_calls++;sink_installed=(SinkProcMock)target;return (intptr_t)sink_orig;
}
static intptr_t W sink_call_proc(SinkProcMock prev,H h,uint32_t msg,uintptr_t w,intptr_t l){
 assert(prev==sink_orig);return prev(h,msg,w,l);
}
static intptr_t W sink_def_proc(H h,uint32_t msg,uintptr_t w,intptr_t l){
 assert(h==sink_window&&msg==0xff);sink_default_calls++;return 0x4321;
}
static unsigned W sink_get_data(H data,unsigned command,void*out,unsigned*size,unsigned hsz){
 assert(command==0x10000005u&&out&&*size==24&&hsz==24);
 if(sink_raw_error)return 0xffffffffu;
 memset(out,0,24);wr32(out,sink_raw_type);return 24;
}
static void* W sink_resolve(const char*n){
 #define SINK_API(name,fn) if(!strcmp(n,#name))return fn
 SINK_API(GetRegisteredRawInputDevices,sink_registered);
 SINK_API(GetWindowThreadProcessId,sink_pid);
 SINK_API(GetClassNameW,sink_class);
 SINK_API(FindWindowExW,sink_find);
 SINK_API(GetWindowLongPtrW,sink_get_proc);
 SINK_API(SetWindowLongPtrW,sink_set_proc);
 SINK_API(CallWindowProcW,sink_call_proc);
 SINK_API(DefWindowProcW,sink_def_proc);
 SINK_API(GetRawInputData,sink_get_data);
 SINK_API(SetWindowsHookExW,sink_set_hook);
 SINK_API(UnhookWindowsHookEx,sink_unhook);
 SINK_API(CallNextHookEx,sink_next);
 #undef SINK_API
 assert(!"unexpected mouse API");return 0;
}
static void* W procaddr(H h,const char*n){
 if(h==(H)14)return sink_resolve(n);
 if(h==(H)12){
   if(!strcmp(n,"LdrRegisterDllNotification"))return register_notice;
   if(!strcmp(n,"LdrUnregisterDllNotification"))return unregister_notice;
   assert(0);
 }
 assert(h==(H)10&&!strcmp(n,"RtlDeleteFunctionTable"));return deltable;
}
static H W snapshot(unsigned f,unsigned id){assert(f==4&&!id);snapshots++;return (H)4;}
static int W first(H h,uint32_t*e){assert(e[0]==28);enum_index=1;e[2]=(mode==10&&snapshots==2)?52:51;e[3]=1;return 1;}
static int W next(H h,uint32_t*e){if(mode==13&&enum_index<600){e[2]=51+enum_index++;return 1;}last_error=18;return 0;}
static unsigned W err(void){return last_error;}
static H W opent(unsigned access,int inh,unsigned id){open_calls++;if(mode==15 && (access&0x40)){last_error=5;return 0;}assert(access==0xA);assert(id==51||(mode==13&&id>=51&&id<651));if(mode==12&&open_calls==1){last_error=87;return 0;}if(mode==14){last_error=5;return 0;}return (H)5;}
static unsigned W suspend(H h){assert(h==(H)5);suspends++;return 0;}
static unsigned W resume(H h){assert(h==(H)5);resumes++;return 1;}
static int W ctx(H h,void*c){assert(((uintptr_t)c&15)==0&&rd32(c+0x30)==0x100001);uintptr_t rip=(mode==3||mode==11||(mode==9&&suspends<=45))?(uintptr_t)(m+0x1000):0x7ff000000000ULL;memcpy(c+0xf8,&rip,8);return 1;}
static int W disable(H h){return 1;}
static void *resolve(const char*name){
    assert(strcmp(name,"OpenThread")&&strcmp(name,"SuspendThread")&&strcmp(name,"ResumeThread")&&strcmp(name,"GetThreadContext")&&strcmp(name,"CreateToolhelp32Snapshot"));
#define API(n,f) if(!strcmp(name,#n))return f
    API(WaitForSingleObject,wait_thread);API(GetFileAttributesW,attributes);API(CloseHandle,closeh);API(CreateFileW,createfile);API(CreateDirectoryW,create_directory);API(CreateThread,thread);API(CreateToolhelp32Snapshot,snapshot);
    API(DisableThreadLibraryCalls,disable);API(FlushInstructionCache,flush);API(FreeLibrary,freelib);API(GetCurrentProcess,proc);
    API(GetCurrentProcessId,pid);API(GetLocalTime,disable);API(GetCurrentThreadId,tid);API(GetLastError,err);API(GetModuleFileNameW,filename);
    API(GetModuleHandleExW,getmodule);API(GetThreadContext,ctx);API(OpenThread,opent);API(ResumeThread,resume);
    API(RtlAddFunctionTable,addtable);API(RtlDeleteFunctionTable,deltable);API(Sleep,sleepfn);API(SuspendThread,suspend);
    API(Thread32First,first);API(Thread32Next,next);API(VirtualAlloc,va);API(VirtualFree,vf);API(VirtualProtect,vp);API(WriteFile,writefile);API(ReadFile,readfile);API(MoveFileExW,movefile);API(GetFileSizeEx,filesize);API(FlushFileBuffers,flushfile);API(AcquireSRWLockExclusive,lock_store);API(ReleaseSRWLockExclusive,unlock_store);API(GetModuleHandleW,getmodulew);API(GetProcAddress,procaddr);API(GetTempPathW,temppath);API(LoadLibraryW,loadlib);API(DeleteFileW,deletefile);
    fprintf(stderr,"Unexpected import %s\n",name);assert(!"unexpected primary ASI import");return 0;
}
static void map_pe(unsigned char*buf,const char*name,size_t len){
 FILE*f=fopen(name,"rb");assert(f);unsigned char*raw=malloc(45000000);size_t size=fread(raw,1,45000000,f);fclose(f);
 uint32_t pe=rd32(raw+60);uint16_t sections=rd16(raw+pe+6),opt=rd16(raw+pe+20);unsigned char*sec=raw+pe+24+opt;
 memcpy(buf,raw,rd32(raw+pe+24+60));
 for(int i=0;i<sections;i++,sec+=40){uint32_t va=rd32(sec+12),rs=rd32(sec+16),off=rd32(sec+20);assert((size_t)off+rs<=size&&(size_t)va+rs<=len);memcpy(buf+va,raw+off,rs);}free(raw);
}
static void stub(unsigned r,void*f){unsigned char c[]={0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};memcpy(c+2,&f,8);memcpy(m+r,c,sizeof c);}
static void W vanilla(void){native++;}
static void W logger(const char*s){assert(s);}
static char keys[100][256],rowgroups[100][256],rowlabels[100][256],rowhints[100][256];static int pages[100];static float value=25;
static void W row(void*p,int count){
 assert(count>=1&&count<=48);for(int j=0;j<count;j++,p+=80){const char*k=*(const char**)p;
 assert(k&&*k&&*(const char**)(p+16)&&*(const char**)(p+24)&&rows<100);
 if(!strcmp(k,"plus.garage.clone.nearest")||!strcmp(k,"plus.garage.save.nearest")||!strcmp(k,"plus.garage.rename"))assert(rd32(p+32)==7);
 if(!strcmp(k,"plus.screenshot.hotkey")){
   assert(rd32(p+32)==4&&*(float*)(p+44)==12.f&&rd32(p+72)==13);
   const char**choices=*(const char***)(p+64);
   assert(!strcmp(choices[0],"Print Screen")&&!strcmp(choices[1],"F1")&&!strcmp(choices[12],"F12"));
 }

 snprintf(rowlabels[rows],256,"%s",*(const char**)(p+24));if(*(const char**)(p+56))snprintf(rowhints[rows],256,"%s",*(const char**)(p+56));snprintf(keys[rows],256,"%s",k);snprintf(rowgroups[rows],256,"%s",*(const char**)(p+16));pages[rows]=rd32(p+8);settings[rows]=*(float*)(p+36);printf("ROW %2d page %d %s\n",rows,pages[rows],k);rows++;}
}
static int W lookup(const char*s){assert(s&&*s);bound++;for(int i=0;i<rows;i++)if(!strcmp(s,keys[i]))return i;return -1;}
static void W avail(int i,int on,void*p){assert(i>=0&&i<rows);available[i]=on;}
static float W getfloat(int i){assert(i>=0&&i<rows);return !strncmp(keys[i],"addon.blip.safe.",16)?settings[i]:i<48?value:settings[i];}
static int enabled; static int W getbool(int i){assert(i>=0&&i<rows);return !strncmp(keys[i],"addon.blip.safe.",16)?settings[i]!=0:i<48?(enabled && i<37):settings[i]!=0;}
static unsigned W pack(void*p){return 0xc8112233;}
static int W absent(unsigned f,const uint16_t*n,H*out){*out=0;return 0;}
static int refs;
static unsigned now;
static unsigned W clockfn(void){return now;}
static unsigned W gamestate(void){return 1;}
static unsigned char W readyfn(void){return 0;}
static void* W playerfn(void){return (void*)1;}
static unsigned char *guictx,*window,*dl;
static unsigned char vertices[20*8],rects[48*8],hudverts[20*3],hudrects[48*3];
static int textcalls,draw_phase,szcalls,poscalls;
static unsigned text_colors[8];static float text_xy[8][2],pos_xy[2];static unsigned pos_force;
static void W textbody(void*a,void*b,const float*xy,unsigned rgba,void*c,void*d){
 assert(a==(void*)1&&b==(void*)2&&c==(void*)3&&d==(void*)4&&textcalls<8);
 text_colors[textcalls]=rgba;text_xy[textcalls][0]=xy[0];text_xy[textcalls][1]=xy[1];textcalls++;
}
static void W sizebody(const float*xy,unsigned char force){assert(xy[0]==600&&xy[1]==400);szcalls++;}
static void W posbody(const float*xy,unsigned char force){pos_xy[0]=xy[0];pos_xy[1]=xy[1];pos_force=force;poscalls++;}
static unsigned char W tabsbody(void*a,void*b,void*c,void*d,int count){
 assert(a==(void*)1&&b==(void*)2&&c==(void*)3&&d==(void*)4&&count==5);
 wr32(dl+8,4);wr32(dl+0x38,4);return 1;
}
static void W menubody(unsigned char*open){
 assert(open&&*open);draw_phase++;
 float sz[2]={600,400},pos[2]={14,15};
 ((void(W*)(const float*,unsigned char))(extra+ADD_size_hook))(sz,0);
 ((void(W*)(const float*,unsigned char))(extra+ADD_position_hook))(pos,0);
 // Two HUD elements were already emitted. Add one menu item, a native tab span, and one more menu item.
 wr32(dl+8,3);wr32(dl+0x38,3);
 assert(((unsigned char(W*)(void*,void*,void*,void*,int))(extra+ADD_tabs_hook))((void*)1,(void*)2,(void*)3,(void*)4,5)==1);
 wr32(dl+8,5);wr32(dl+0x38,5);
 float xy[2]={3,7};
 ((void(W*)(void*,void*,const float*,unsigned,void*,void*))(m+0x2ee180))((void*)1,(void*)2,xy,0xc8112233,(void*)3,(void*)4);
}
static void putptr(unsigned char *p,void *v){memcpy(p,&v,8);}
static void drawlist(unsigned char*p,unsigned char*v,unsigned char*r,unsigned count,unsigned cap){
 putptr(p,v);putptr(p+0x30,r);wr32(p+8,count);wr32(p+0xc,cap);wr32(p+0x38,count);wr32(p+0x3c,cap);
}

// Preview 3: execute the relocated toolbar/Activated implementations with
// native GUI ABI mocks and a synthetic 1.0.6 registry.
static const char *page_names[20]={"Aimbot","Weapons","ESP","World ESP","Overlay","Camera","Player","Movement","Vehicles","World","Missions","NPCs & Companions","Wardrobe","Cheats","Spawner","Profiles","Keybinds","Theme","Entities","Diagnostics"};
static const char *click_label;
static float menu_width=480,cursor_y;
static int tab_depth,heading_count,group_depth,group_calls,group_closed,native_page_id=-1,keybind_calls,row_mask,row_calls,collapsed,tab_rows,tab_seen;
static unsigned char records[10*0x120],values[10*0x24];
static const char *testkeys[]={"player.active","player.active.range","player.off","player.off.range","player.standalone","player.default","player.unavailable","player.color","player.action","player.hidden"};
typedef struct {void *begin,*end,*cap;} TestVector;
typedef struct {const char *name;TestVector rows,cards;} TestGroup;
static int testindices[]={0,1,2,3,4,5,6,7,8,9};
static TestGroup testgroups[1];
static unsigned char W pageok(int p){assert(p>=0&&p<20);return 1;}
static const char* W title(int p){assert(p>=10&&p<=14);return page_names[p];}
static const char* W localized(const char*s){assert(s&&*s);return s;}
static float W widthfn(void){return menu_width;}
static float* W cursorfn(float*p){p[0]=10;p[1]=cursor_y;return p;}
static float* W measurefn(void*font,float*p,const char*s,const char*last){assert(font==guictx+0x2c0&&!last);p[0]=strlen(s)*7;p[1]=15;return p;}
static void W push(int id){assert(id>=0);tab_depth++;}
static void W pushstr(const char*s){assert(s&&*s);tab_depth++;}
static void W pop(void){assert(tab_depth>0);tab_depth--;}
static void W spacefn(void){cursor_y+=4;}
static void W heading(const char*s,const char*a,const char*b){assert(s&&*s&&!a&&!b);heading_count++;}
static unsigned char W navtabs(void*a,int*b,const char**labels,void*d,int n){
 assert(a&&b&&labels&&!d&&n>=1&&n<=8&&tab_depth>=1&&*b>=-1&&*b<n);
 int clicked=0;tab_rows++;tab_seen+=n;cursor_y+=24;
 for(int i=0;i<n;i++){assert(labels[i]&&*labels[i]);if(click_label&&!strcmp(click_label,labels[i])){*b=i;click_label=0;clicked=1;}}
 return clicked;
}
static int W active_lookup(const char*s){for(int i=0;i<10;i++)if(!strcmp(s,testkeys[i]))return i;return -1;}
static void W nop(void){}
static void W nativepage(int p){native_page_id=p;}
static void W keybinds(void){keybind_calls++;}
static int col_depth,col_calls,col_ends,last_col_n;
static unsigned char mockstyle[0x220];
static unsigned char* W stylefn(void){*(float*)(mockstyle+0x208)=12;return mockstyle;}
static void W columns(int n,float gap,float w){assert(!col_depth&&n==(menu_width>=650?2:1)&&gap==12&&w==96);col_depth++;col_calls++;last_col_n=n;}
static void W columnsend(void){assert(col_depth==1);col_depth--;col_ends++;}
static unsigned char W visiblemock(TestGroup*g){return g->rows.begin!=g->rows.end||g->cards.begin!=g->cards.end;}
static void W actualrow(int id){assert(tab_depth>=2&&group_depth==1&&id>=0&&id<10);row_mask|=1<<id;row_calls++;}
static unsigned char W groupbegin(int p,const char*a,const char*b){assert(p==6&&!strcmp(a,"Player")&&a==b&&tab_depth>=2&&!group_depth);group_depth++;group_calls++;return !collapsed;}
static void W groupend(void){assert(group_depth==1);group_depth--;group_closed++;}
static void navtest(void) {
 for(int i=0;i<20;i++)putptr(m+0x1b98f60+i*8,(void*)page_names[i]);
 stub(0x2d0cc0,pageok);stub(0x2d3db0,title);stub(0x2d9bb0,localized);
 stub(0x2e52c0,widthfn);stub(0x2e52e0,cursorfn);stub(0x2fa060,measurefn);
 stub(0x2e7b80,push);stub(0x2e7c20,pushstr);stub(0x2e7a50,pop);stub(0x2e8780,spacefn);
 stub(0x3127c0,heading);stub(0x318080,navtabs);stub(0x2c22d0,nativepage);stub(0x2c4090,keybinds);
 stub(0x2cb610,nop);stub(0x2cbae0,nop);stub(0x2c73d0,actualrow);
 stub(0x2b7190,groupbegin);stub(0x309b10,groupend);stub(0x2e1020,columns);stub(0x2e3ce0,columnsend);stub(0x2e5560,stylefn);stub(0x2bb700,visiblemock);
 void(W*toolbar)(void)=(void*)(extra+ADD_toolbar_render);
 void(W*header)(void)=(void*)(extra+ADD_render_header);
 void(W*selected)(int)=(void*)(extra+ADD_render_selected_page);
 int *current=(int*)(m+0x1b98f5c);
 *current=6;toolbar();assert(tab_seen==19&&tab_rows>=3&&!tab_depth&&*current==6);
 tab_rows=tab_seen=0;menu_width=1000;toolbar();assert(tab_seen==19&&tab_rows>=2&&!tab_depth);
 click_label="ESP";toolbar();assert(*current==2&&!click_label);
 click_label="World ESP";header();assert(*current==3&&!click_label);
 click_label="Vehicles";toolbar();assert(*current==8);
 click_label="ESP";toolbar();assert(*current==3);
 wr32(m+0x1b9f5c4,17);wr32(m+0x149a210,55);m[0x1b9f5e0]=1;m[0x1b97619]=1;
 click_label="Search";toolbar();assert(m[0x1b97618]&&!m[0x1b97619]&&!m[0x1b9f5e0]&&rd32(m+0x1b9f5c4)==0&&rd32(m+0x149a210)==0xffffffff&&*current==3);
 wr32(m+0x1b9f5c4,4);toolbar();assert(rd32(m+0x1b9f5c4)==4);
 m[0x1b97618]=0;*current=8;toolbar();selected(*current);assert(native_page_id==8);
 click_label="Config";toolbar();assert(*current==15);
 click_label="Keybinds";header();assert(*current==16);selected(*current);assert(keybind_calls==1);
 // Build records with active toggle, associated default slider, inactive toggle and changed
 // associated slider, changed standalone slider, unchanged standalone, unavailable,
 // standalone color, action, and hidden toggle.
 int types[]={0,2,0,2,2,2,0,5,7,0};
 for(int i=0;i<10;i++){unsigned char*r=records+i*0x120;putptr(r,(void*)testkeys[i]);wr32(r+0x20,types[i]);wr32(r+0x50,i==6?3:1);*(float*)(r+0x2c)=5;*(float*)(values+i*0x24+4)=5;}
 values[0]=1;values[6*0x24]=1;values[9*0x24]=1;records[9*0x120+0x4c]=2;
 *(float*)(values+3*0x24+4)=8;*(float*)(values+4*0x24+4)=8;
 putptr(m+0x1b919d0,records);putptr(m+0x1b919d8,records+sizeof records);putptr(m+0x1b97490,values);
 memset(m+0x1b919f0,0,20*24);
 testgroups[0].name="Player";testgroups[0].rows=(TestVector){testindices,testindices+10,testindices+10};
 putptr(m+0x1b919f0+6*24,testgroups);putptr(m+0x1b919f0+6*24+8,testgroups+1);putptr(m+0x1b919f0+6*24+16,testgroups+1);
 stub(0x2cc290,active_lookup);
 click_label="Activated";toolbar();assert(*current==16&&!m[0x1b97618]);
 header();selected(*current);
 assert(row_mask==0x13&&row_calls==3&&group_calls==1&&group_closed==1&&!tab_depth&&!group_depth&&col_calls==1&&col_ends==1&&last_col_n==2);
 collapsed=1;selected(*current);assert(row_calls==3&&group_calls==2&&group_closed==2&&!tab_depth&&!group_depth);
 collapsed=0;values[0]=0;*(float*)(values+4*0x24+4)=5;
 int old_head=heading_count;selected(*current);assert(row_calls==3&&heading_count==old_head+1);
 // Search jump and keyboard/native page changes invalidate virtual Activated mode.
 *current=6;toolbar();selected(*current);assert(row_calls==13&&!tab_depth&&!col_depth);
 assert(*(float*)(extra+ADD_preferred_menu_height)==1200);
 puts("PASS Preview 3 toolbar: wrapping, 19 groups, remembered subpage, native search reset/persistence, native keybinds and page IDs.");
 puts("PASS Preview 3 Activated: live enabled/modified values, associated settings, disabled/hidden/action filtering, balanced collapsed groups, empty state, native navigation.");
}
extern float W run_hitbox(void*,void*,float,float);
extern void W run_mode(void*,void*,void*,float,float,float,uint32_t);
extern void W run_drag(void*,void*,void*);
static float avail_height=500;
static int gripped,finished;
static float W heightfn(void){return avail_height;}
static unsigned char W beginroot(const char*name,unsigned char*open){assert(*name&&*open&&extra[ADD_root_resize_scope]);return 1;}
static void W layoutfinish(void){finished++;}
static unsigned W accent(const float*col){assert(col==(float*)(guictx+0xb4));return 0xff77ee55;}
static void W gripfill(void*d,const float*mn,const float*mx,unsigned color,float radius,int flags){
 assert(d==window+0x58&&mn[0]==666&&mx[0]==734&&mn[1]==1287&&mx[1]==1290&&radius==1.5f&&flags==15);
 assert(color==(gripped?0xe877ee55:0x9077ee55));gripped++;
}
static void resizetest(void){
 unsigned char *scope=extra+ADD_root_resize_scope,*mode=extra+ADD_vertical_drag;
 stub(0x2deee0,beginroot);stub(0x2e54a0,heightfn);stub(0x30a170,layoutfinish);
 stub(0x1cd50,accent);stub(0x2ed230,gripfill);
 *m=0x4d; // original mapped PE header is no longer used after this point
 m[0x2df948]=m[0x2df97a]=m[0x2df9d3]=0xc3;
 const unsigned char width_store[]={0xf3,0x0f,0x11,0x40,0x4c,0xc3};
 const unsigned char height_store[]={0xf3,0x0f,0x11,0x40,0x50,0xc3};
 memcpy(m+0x2df9af,width_store,6);memcpy(m+0x2df9e0,height_store,6);
 #define FF(p,r) (*(float*)((p)+(r)))
 FF(window,0x44)=200;FF(window,0x48)=100;FF(window,0x4c)=1000;FF(window,0x50)=1200;
 FF(guictx,0xa0)=1620;FF(m,0x1b992fc)=100;wr32(window,1234);
 assert(run_hitbox(extra+ADD_resize_hitbox,window,1200,16)==1184);
 *scope=1;assert(run_hitbox(extra+ADD_resize_hitbox,window,1200,16)==200);
 run_mode(extra+ADD_resize_mode,guictx,window,500,1200,16,1234);assert(*mode&&rd32(guictx+0x1fc3c)==1234);
 FF(guictx,0)=800;FF(guictx,0x1fca8)=500;run_drag(extra+ADD_resize_width,guictx,window);assert(FF(window,0x4c)==1000);
 FF(guictx,4)=1100;FF(guictx,0x1fcac)=100;run_drag(extra+ADD_resize_height,guictx,window);assert(FF(window,0x50)==1000);
 FF(guictx,4)=300;run_drag(extra+ADD_resize_height,guictx,window);assert(FF(window,0x50)==280);
 FF(guictx,4)=2000;run_drag(extra+ADD_resize_height,guictx,window);assert(FF(window,0x50)==1512);
 run_mode(extra+ADD_resize_mode,guictx,window,1192,1200,16,1234);assert(!*mode);run_drag(extra+ADD_resize_width,guictx,window);assert(FF(window,0x4c)==300);
 *scope=0;*mode=1;assert(run_hitbox(extra+ADD_resize_hitbox,window,500,16)==484);
 FF(guictx,0)=850;run_drag(extra+ADD_resize_width,guictx,window);assert(FF(window,0x4c)==350);
 FF(guictx,4)=200;run_drag(extra+ADD_resize_height,guictx,window);assert(FF(window,0x50)==100);
 float(W*content)(void)=(void*)(extra+ADD_content_height_hook);
 assert(content()==482);avail_height=9;assert(content()==1);
 FF(window,0x4c)=1000;FF(window,0x50)=1200;
 unsigned char opened=1;unsigned char(W*begin)(const char*,unsigned char*)=(void*)(extra+ADD_root_begin_hook);
 void(W*finish)(void)=(void*)(extra+ADD_finish_layout_hook);
 wr32(guictx+0x1fc3c,0);FF(guictx,0)=0;FF(guictx,4)=0;
 assert(begin("Trainer",&opened)&&!*scope);finish();assert(gripped==1&&finished==1);
 FF(guictx,0)=600;FF(guictx,4)=1290;
 assert(begin("Trainer",&opened)&&!*scope);finish();assert(gripped==2&&finished==2);
 puts("PASS Preview 3 resize: root-only bottom edge, height clamp, corner resize, non-root preservation, visible grip and footer spacing.");
}
static int W present(unsigned f,const uint16_t*n,H*out){assert(!f);*out=backend;refs++;return 1;}
static int W backendfree(H h){assert(h==backend&&refs==1);refs--;return 1;}
/* Invoke the actual original 1.0.6 native rectangle allocator via the
   relocated Plus hook. The layout uses a nonzero indentation deliberately.
   Set explicit widget height so no mocked font metrics are required. */
static int rect_visible=1;
static unsigned char W iconvisible(float*r){assert(r[3]>r[1]);return rect_visible;}
static void icon_geometry(float inset,float height){
 union {uint64_t u;float f[2];} sz={0};
 float rect[4];sz.f[1]=height;
 *(float*)(window+0x2d8)=30;
 window[0x2ec]=0;guictx[0x21378]=0;
 *(float*)(guictx+0x20c48)=0;
 float*(W*alloc)(float*,uint64_t,float)=(void*)(extra+ADD_row_rect_hook);
 assert(alloc(rect,sz.u,0)==rect);
 assert(rect[0]==40+inset&&rect[1]==30&&rect[2]==1035&&rect[3]==30+height);
 assert(*(float*)(window+0x2d8)>=30+height);
 *(float*)(window+0x2d8)=30;
}
#include "test_tuning106.h"
#include "test_world106.h"
#include "test_extra106.h"
#include "test_favorites106.h"
#include "test_saved106.h"
#include "test_garage_restore106.h"
#include "test_garage_controls106.h"
#include "test_body106.h"
#include "test_features106.h"
/* Invoke the relocated title-call target with the same six-argument
   native text ABI. Credit pointer remains a single native LEA; root Begin
   name remains the original global, so native hashing is unchanged. */
static int branding_calls,branding_lines,branding_polys;
static void W branding_text(void*a,void*b,const float*xy,uint32_t col,const char*c,const char*d){
 assert(a==(void*)1&&b==(void*)2&&xy[1]==22&&col==0xffabcdefu);
 const char*expect[]={"GTA VI","Plus Enhanced","Other window","GTA VI"};
 assert(branding_calls<4&&!strcmp(c,expect[branding_calls]));
 assert(xy[0]==(branding_calls==1?77:11));
 if(branding_calls==1||branding_calls==2)assert(d==c+strlen(c));else assert(!d);
 branding_calls++;
}
static float* W branding_measure(void*font,float*out,const char*c,const char*d){
 assert(font==(void*)2&&!strcmp(c,"GTA VI")&&!d);out[0]=42;out[1]=14;return out;
}
static void W branding_line(void*dl,const float*a,const float*b,uint32_t col,float width){
 assert(dl==(void*)1&&a[0]>=58&&a[0]<=72&&b[0]>=58&&b[0]<=72);
 assert(a[1]>=22&&a[1]<=36&&b[1]>=22&&b[1]<=36&&width>0&&col);branding_lines++;
}
static void W branding_poly(void*dl,const float*points,int count,uint32_t col){
 assert(dl==(void*)1&&count==4&&points[0]==65&&points[1]==22&&points[2]==72&&points[3]==29&&col);branding_polys++;
}
static void branding_test(void){
 assert(!memcmp(m+0x2c1846,"\x48\x8d\x0d",3));
 const char*credit=(const char*)(m+0x2c184d+(int32_t)rd32(m+0x2c1849));
 assert((const unsigned char*)credit>=extra&&(const unsigned char*)credit<extra+EXT_SIZE);
 assert(!strcmp(credit,"Made by Travers. Enhanced by Bigdaddy2142"));
 assert(!memcmp(m+0x2c1855,"\x48\x8b\x0d\xd4\x85\x1d\x01",7));
 assert(!strcmp((char*)m+0x712454,"GTA VI")&&!strcmp((char*)m+0x10f7fa8,"Made by Travers"));
 assert(m[0x2e0439]==0xe8);
 void(W*draw)(void*,void*,const float*,uint32_t,const char*,const char*)=(void*)(m+0x2e043e + (int32_t)rd32(m+0x2e043a));
 unsigned rvas[]={0x2ee18d,0x2fa060,0x2ec8a0,0x2f0940};
 void* fns[]={branding_text,branding_measure,branding_line,branding_poly};
 unsigned char old[4][16];for(int i=0;i<4;i++){memcpy(old[i],m+rvas[i],16);stub(rvas[i],fns[i]);}
 const char *title=(char*)m+0x712454;float xy[]={11,22};
 extra[ADD_root_resize_scope]=1;
 draw((void*)1,(void*)2,xy,0xffabcdefu,title,0);
 const char *other="Other window";
 draw((void*)1,(void*)2,xy,0xffabcdefu,other,other+strlen(other));
 extra[ADD_root_resize_scope]=0;
 draw((void*)1,(void*)2,xy,0xffabcdefu,title,0);
 assert(branding_calls==4&&branding_lines==8&&branding_polys==1);
 for(int i=0;i<4;i++)memcpy(m+rvas[i],old[i],16);
 puts("PASS branding: original title, measured neon emblem (15px), Plus Enhanced separated; native author hover, non-root title and root identity preserved.");
}
int main(int argc,char**argv){
 assert(argc>=5);mode=atoi(argv[3]);
 FILE*bf=fopen(argv[4],"rb");assert(bf);assert(fread(rawbackend,1,sizeof rawbackend,bf)==sizeof rawbackend&&fgetc(bf)==EOF);fclose(bf);
 backend=mmap(0,0x600000,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(backend!=MAP_FAILED);map_pe(backend,argv[4],0x600000);
 if(mode==5||mode==8){memcpy(cachebytes,rawbackend,sizeof cachebytes);cache_size=sizeof cachebytes;if(mode==5)cachebytes[1234]^=1;}
 m=mmap(0,maplen,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(m!=MAP_FAILED);side=m+0x3000000;
 map_pe(m,argv[1],maplen);map_pe(side,argv[2],0x600000);
 assert(exact_header(m)&&hash_text(m)==TEXT_FNV&&ready_to_patch(m)&&expected_patches(m));
 if(mode==1)m[0x1997ad5]=1;
 if(mode==2)m[0x1000]^=1;
 unsigned pe=rd32(side+60),opt=pe+24,dir=rd32(side+opt+112+8);
 unsigned char *imp=side+dir;
 for(;rd32(imp);imp+=20){unsigned ilt=rd32(imp),iat=rd32(imp+16);
  for(unsigned j=0;rd32(side+ilt+j*8);j++){const char*n=(char*)side+rd32(side+ilt+j*8)+2;void*f=resolve(n);if(f)memcpy(side+iat+j*8,&f,8);}
 }
 // The actual primary Plus DllMain is called without any backend CRT.
 int(W*entry)(H,unsigned,H)=(void*)(side+rd32(side+opt+16));
 assert(entry(side,1,0)==1);
 unsigned oldworkers=workers;
 assert(entry(side,2,0)==1&&workers==oldworkers);assert(entry(side,3,0)==1&&workers==oldworkers);
 assert(!open_calls&&!suspends&&!resumes&&!snapshots);
 if(mode>=4&&mode<=7){
   assert(active==1&&!refused&&pins==1&&unwinds==1&&cache_loaded==(mode==4));
   assert(cache_writes==(mode==4));
   H out=(H)123;int (W*cb)(unsigned,const uint16_t*,H*)=*(void**)(extra+0x20020);assert(!cb(0,0,&out)&&!out);
   printf("PASS controlled fallback mode %d: Plus active; failed or duplicate backend never exposed.\n",mode);return 0;
 }
 if((mode>=1&&mode<=3)||(mode>=9&&mode<=14)||mode==17||(mode>=19&&mode<=21)){
   assert(pins==1&&!cache_loaded&&!cache_writes&&!active&&refused==1&&!unwinds);
   if(mode!=14)assert(expected_patches(m));
   if(mode!=2&&mode!=14)assert(hash_text(m)==TEXT_FNV);
   if(mode==3||mode==9||(mode>=19&&mode<=21))assert(!original_loads&&!registered&&workers==1);
   if(mode==13)assert(original_started&&joined&&unregistered&&allocs==4);
   printf("PASS controlled refusal mode %d; no late writes, no denied thread access.\n",mode);return 0;
 }
 assert(active==1&&!refused&&!freed&&unwinds==1&&(mode==16?allocs>4:allocs==4)&&workers==2);
 assert(registered==1&&unregistered==1&&notify_calls==1&&joined==1&&original_started==1);
 assert(pins==2&&cache_loaded==1&&cache_writes==(mode!=8)&&cache_pos==sizeof rawbackend);
 puts("PASS controlled-load handoff: original entry after patch and callback table; no thread access APIs.");
 if(mode==15){puts("PASS long-path prefix matching.");return 0;}
 if(mode==16){puts("PASS fallback nearby allocation when pre-reservation unavailable.");return 0;}
 if(mode==18)puts("PASS GTA6.asi selected and patched before original initialization.");
 assert(rd32(m+0x2a39e0)==0x24);
 int64_t delta=(uintptr_t)extra-(uintptr_t)m-EXT_START;assert(delta>=0x30000);
 assert(prepare_native(delta));
 for(int i=0;i<COUNT(patches);i++)assert(same_bytes(m+patches[i].rva,prepared[i],patches[i].size));
 /* The three original Force Everyone Out native call sites must be
    byte-identical in meaning to the original trainer, not dispatch Plus. */
 const unsigned stock_calls[]={0x1ae7af,0x1b74fa,0x1ae853};
 const unsigned stock_targets[]={0x1ac9c0,0x1ae590,0x1b9530};
 for(unsigned i=0;i<3;i++)assert(m[stock_calls[i]]==0xe8&&stock_calls[i]+5+(int32_t)rd32(m+stock_calls[i]+1)==stock_targets[i]);
 puts("PASS Force Everyone Out: all three stock action calls restored.");
 branding_test();

 stub(0x3ef270,vanilla);stub(0x2d7ea0,vanilla);stub(0x263760,row);stub(0x2aa5c0,logger);stub(0x2cc290,lookup);stub(0x2d86d0,avail);
 stub(0x2da1c0,getfloat);stub(0x2d09d0,getbool);stub(0x1cd50,pack);stub(0x4f92c0,vanilla);stub(0x4ffb00,vanilla);
 ((void(W*)(void))(extra+0x50000))();
 assert(rows==66&&native==1);
 int shot_on_id=lookup("plus.screenshot.enabled"),shot_key_id=lookup("plus.screenshot.hotkey");
 assert(shot_on_id>=0&&shot_key_id>=0&&pages[shot_on_id]==15&&pages[shot_key_id]==15&&!settings[shot_on_id]&&!settings[shot_key_id]&&!strcmp(rowgroups[shot_on_id],"Screenshots")&&!strcmp(rowgroups[shot_key_id],"Screenshots"));
 int capture=lookup("plus.input.capture");
 assert(capture>=0&&pages[capture]==15&&settings[capture]==1&&!strcmp(rowgroups[capture],"Input"));
 puts("PASS screenshot settings registered on Config: toggle Off and hotkey Print Screen; persistent mouse capture defaults On.");

 const char*safe_keys[]={"on","enemies","vehicles","people","dead","wreck","range","maxped","maxveh"};
 const float defaults[]={1,1,0,0,0,0,1,12,8};
 int safeids[9];for(int i=0;i<9;i++){char k[100];snprintf(k,sizeof k,"addon.blip.safe.%s",safe_keys[i]);safeids[i]=lookup(k);assert(safeids[i]>=0&&settings[safeids[i]]==defaults[i]);}
 assert(!strcmp(rowlabels[safeids[1]],"Enemies"));
 for(int i=2;i<=5;i++)assert(strstr(rowlabels[safeids[i]],"stability risk")&&strstr(rowhints[safeids[i]],"WARNING"));
 assert(lookup("addon.blip.vehicles")==-1&&lookup("addon.blip.hostile")==-1);
 puts("PASS safe MapBlips registration: enemy-only defaults, migrated keys, explicit warning labels/hints.");
 for(int i=0;i<rows;i++){assert(!strstr(keys[i],"indoor"));for(int j=i+1;j<rows;j++)assert(strcmp(keys[i],keys[j]));}
 ((void(W*)(void))(extra+0x50040))();
 assert(native==2&&bound>=66);
 assert(available[shot_on_id]==1&&available[shot_key_id]==1&&available[capture]==1);
 ((void(W*)(void))(extra+ADD_screenshot_tick))();
 // Other tests install unrelated fixture registry callbacks. Disable the screenshot
 // dispatch while those mocks are in use.
 putptr(extra+0x20030,0);
 opacity=lookup("ui.menu.opacity");shadow=lookup("theme.textshadow");position=lookup("theme.screenposition");bounce=lookup("veh.bounce");
 assert(pages[opacity]==17&&pages[shadow]==17&&pages[position]==17&&pages[bounce]==8);
 assert(available[opacity]==1&&available[shadow]==1&&available[position]==1&&available[bounce]==3);
 float(W*factor)(const char*)=(void*)(extra+0x48485);
 assert(factor("addon.blip.size")==0.25f);value=100;assert(factor("addon.blip.size")==1);value=-10;assert(factor("addon.blip.size")==0);assert(factor("unknown")==1);
 *(float*)(extra+0x51a00)=0.25;*(float*)(extra+0x51a04)=0.5;
 assert(((unsigned(W*)(void*))(extra+0x48524))(0)==0x32112233);
 assert(((unsigned(W*)(void*))(extra+0x48551))(0)==0x64112233);
 // Execute native 1.0.6 color reader with real 0x120 record stride and relocated return hooks.
 unsigned char reg[0x240]={0};float vals[18]={0};float out[4]={0};
 const char *key="esp.col.test";uintptr_t p=(uintptr_t)reg,q=p+sizeof(reg),v=(uintptr_t)vals;
 memcpy(reg+0x120,&key,8);wr32(reg+0x120+0x50,1);
 vals[12]=0.1f;vals[13]=0.2f;vals[14]=0.3f;vals[15]=0.8f;
 memcpy(m+0x1b919d0,&p,8);memcpy(m+0x1b919d8,&q,8);memcpy(m+0x1b97490,&v,8);
 value=50;((void*(W*)(float*,int))(m+0x2bc100))(out,1);
 assert(out[0]==vals[12]&&out[1]==vals[13]&&out[2]==vals[14]&&out[3]==0.4f);
 puts("PASS native 1.0.6 color reader: updated registry stride and 50% RGB-preserving opacity.");

 
 // Test actual menu wrapper, linked calls, both geometry buffers, scope, and anchored placement.
 guictx=calloc(1,0x22000);window=guictx+0x1c808;dl=window+0x58;
 putptr(m+0x1b9f890,guictx);putptr(guictx+0x1fa90,window);
 wr32(guictx+0x1fa88,1);wr32(window,123);window[0x2f5]=1;
 *(float*)(guictx+0x9c)=1920;*(float*)(guictx+0xa0)=1080;
 drawlist(dl,vertices,rects,2,8);
 drawlist(guictx+0x1fe68,hudverts,hudrects,3,3);
 memset(vertices,200,sizeof vertices);memset(rects,200,sizeof rects);memset(hudverts,200,sizeof hudverts);memset(hudrects,200,sizeof hudrects);
 stub(0x2c1200,menubody);stub(0x318080,tabsbody);stub(0x2ee18d,textbody);stub(0x2e86f0,sizebody);stub(0x2e86c0,posbody);
 putptr(m+0x6ba238,tid);
 settings[opacity]=50;settings[shadow]=1;settings[position]=8;
 unsigned char opened=1;((void(W*)(unsigned char*))(extra+ADD_menu_hook))(&opened);
 assert(draw_phase==1&&textcalls==2&&text_colors[0]==0xc8000000&&text_colors[1]==0xc8112233);
 assert(text_xy[0][0]==4&&text_xy[0][1]==8&&text_xy[1][0]==3&&text_xy[1][1]==7);
 assert(szcalls==1&&poscalls==1&&pos_force==1&&pos_xy[0]==1320&&pos_xy[1]==680);
 for(int i=0;i<5;i++){unsigned want=(i==2||i==4)?100:200;assert(vertices[20*i+11]==want&&rects[48*i+43]==want);}
 assert(hudverts[11]==200&&hudrects[43]==200);
 float xy[2]={3,7};((void(W*)(void*,void*,const float*,unsigned,void*,void*))(m+0x2ee180))((void*)1,(void*)2,xy,0xc8112233,(void*)3,(void*)4);
 assert(textcalls==3&&text_colors[2]==0xc8112233);
 settings[opacity]=100;settings[shadow]=0;settings[position]=0;
 wr32(dl+8,2);wr32(dl+0x38,2);memset(vertices,200,sizeof vertices);memset(rects,200,sizeof rects);
 ((void(W*)(unsigned char*))(extra+ADD_menu_hook))(&opened);
 assert(textcalls==4&&pos_force==0&&pos_xy[0]==14&&pos_xy[1]==15&&vertices[2*20+11]==200&&rects[4*48+43]==200);
 puts("PASS menu opacity: both geometry buffers, native navigation retained, prior HUD untouched; scoped shadow and bottom-right anchor; defaults unchanged.");
 void *f=absent;memcpy(m+0x6ba378,&f,8);

 ((void(W*)(void))(extra+0x50080))();
 ((void(W*)(void))(extra+0x500c0))();
 assert(native==4);
 {
 assert(!memcmp(backend+0x49d100,"MBSAFE3!",8));
 // Bridge startup publishes the magic only after its backend initialization completes.
 wr32(backend+0x484000,0x4d424c50);void*f=absent;memcpy(m+0x6ba378,&f,8);f=backendfree;memcpy(m+0x6ba3f0,&f,8);
 
 wr32(backend+0x484004,0x36434256);putptr(m+0x6ba2f0,clockfn);
 stub(0x20b070,readyfn);stub(0x19c9b0,playerfn);stub(0x4211c0,gamestate);
 wr32(m+0x229f15c,2);m[0x229f06a]=1;
 settings[bounce]=1;int bi=lookup("veh.bounce.intensity");settings[bi]=999;
 enabled=1;value=2;((void(W*)(void))(extra+0x50080))();assert(!refs&&backend[0x41e9a4]==1&&backend[0x41e9a5]==1);
 assert(!backend[0x41e9a6]&&backend[0x41e9a7]&&!backend[0x41e9a8]&&!backend[0x41e9a9]);
 assert(rd32(backend+0x41e9ac)==1&&rd32(backend+0x41e9b0)==12&&rd32(backend+0x41e9b4)==8);
 settings[safeids[1]]=0;((void(W*)(void))(extra+0x50080))();assert(!backend[0x41e9a5]&&backend[0x41e9a7]);
 settings[safeids[3]]=1;settings[safeids[2]]=1;settings[safeids[6]]=999;settings[safeids[7]]=999;settings[safeids[8]]=999;
 ((void(W*)(void))(extra+0x50080))();assert(backend[0x41e9a5]&&backend[0x41e9a6]&&!backend[0x41e9a7]);
 assert(rd32(backend+0x41e9ac)==2&&rd32(backend+0x41e9b0)==24&&rd32(backend+0x41e9b4)==12);
 for(int i=0;i<9;i++)settings[safeids[i]]=defaults[i];
 puts("PASS actual bridge: independent enemies/all-people/all-vehicles toggles, hostile inversion and hard cap.");
 
 assert(available[bounce]==1&&*(uint64_t*)(backend+0x484008)==0);
 for(now=500;now<=5000;now+=500)((void(W*)(void))(extra+0x50080))();
 assert(!refs&&*(uint64_t*)(backend+0x484008)==((5000ULL<<32)|0x10000|200));
 settings[bounce]=0;((void(W*)(void))(extra+0x50080))();assert(!refs&&*(uint64_t*)(backend+0x484008)==0);
 settings[bounce]=1;wr32(m+0x229f2ac,1);((void(W*)(void))(extra+0x50080))();assert(*(uint64_t*)(backend+0x484008)==0);
 wr32(m+0x229f2ac,0);settings[bounce]=0;
 puts("PASS Vehicle Bounce: compatible backend availability, 5-second readiness, clamp, disable, and game loading gate.");
 enabled=0;settings[safeids[0]]=0;((void(W*)(void))(extra+0x50080))();assert(!refs&&backend[0x41e9a4]==0);
 backend[0x49d100]=0;((void(W*)(void))(extra+0x50080))();assert(!refs&&available[bounce]==3);
 puts("PASS bundled MapBlips backend, actual bridge writes, enable/disable, no external lookup or reference churn, and invalid marker refusal.");
 }
 worldtest();refilltest();navtest();favoritestest();emblemtest();virtualtest();moneytest();cheattest();resizetest();tuning_test();autotest();bodytest();savedvehicletest();garage_restore_test();garage_controls_test();featuretest();
 printf("PASS %u patches, %u fixups, %d registered rows, %d lookups; marker/text alpha; bundled backend; disabled siren.\n",(unsigned)COUNT(patches),(unsigned)(COUNT(addon_fix)+COUNT(native_fix)),rows,bound);
}
