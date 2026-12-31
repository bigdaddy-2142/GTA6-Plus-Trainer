/* Renderer-independent visible-client capture. Worker thread performs all
   GDI and file I/O; no per-frame frame-buffer readback or file operations.
   Only the foreground window owned by this process is eligible. */
typedef struct {int32_t l,t,r,b;} ShotRect;
typedef struct {int32_t x,y;} ShotPoint;
typedef struct {uint16_t year,month,dow,day,hour,minute,second,ms;} ShotTime;
extern DWORD W GetCurrentProcessId(void);
extern void W GetLocalTime(ShotTime*);
static WCHAR shot_dir[1024],shot_path[1024];
static unsigned shot_busy,shot_serial,shot_resolved,shot_vk,shot_down;
static HANDLE shot_window;
static HANDLE (W *shot_foreground)(void);
static DWORD (W *shot_pid)(HANDLE,DWORD*);
static short (W *shot_key)(int);
static BOOL (W *shot_rect)(HANDLE,ShotRect*);
static BOOL (W *shot_screen)(HANDLE,ShotPoint*);
static int (W *shot_metric)(int);
static HANDLE (W *shot_dc)(HANDLE);
static int (W *shot_release)(HANDLE,HANDLE);
static HANDLE (W *shot_compatible)(HANDLE);
static HANDLE (W *shot_dib)(HANDLE,const void*,DWORD,void**,HANDLE,DWORD);
static HANDLE (W *shot_select)(HANDLE,HANDLE);
static BOOL (W *shot_blt)(HANDLE,int,int,int,int,HANDLE,int,int,DWORD);
static BOOL (W *shot_delete)(HANDLE);
static BOOL (W *shot_delete_dc)(HANDLE);
static BOOL (W *shot_flush)(void);
static const WCHAR user32name[]={'u','s','e','r','3','2','.','d','l','l',0};
static const WCHAR gdi32name[]={'g','d','i','3','2','.','d','l','l',0};
static const WCHAR shot_folder[]={'S','c','r','e','e','n','s','h','o','t','s',0};
static void shot_paths(const WCHAR *path,DWORD n){set_path(shot_dir,path,n,shot_folder);}
static int shot_resolve(void){
 if(shot_resolved)return shot_resolved==1;
 HANDLE u=GetModuleHandleW(user32name),g=GetModuleHandleW(gdi32name);
 if(!u)u=LoadLibraryW(user32name);
 if(!g)g=LoadLibraryW(gdi32name);
 if(!u||!g){shot_resolved=2;return 0;}
 #define SHOT_API(module,dst,name) dst=(void*)GetProcAddress(module,name);if(!dst){shot_resolved=2;return 0;}
 SHOT_API(u,shot_foreground,"GetForegroundWindow");
 SHOT_API(u,shot_pid,"GetWindowThreadProcessId");
 SHOT_API(u,shot_key,"GetAsyncKeyState");
 SHOT_API(u,shot_rect,"GetClientRect");
 SHOT_API(u,shot_screen,"ClientToScreen");
 SHOT_API(u,shot_metric,"GetSystemMetrics");
 SHOT_API(u,shot_dc,"GetDC");
 SHOT_API(u,shot_release,"ReleaseDC");
 SHOT_API(g,shot_compatible,"CreateCompatibleDC");
 SHOT_API(g,shot_dib,"CreateDIBSection");
 SHOT_API(g,shot_select,"SelectObject");
 SHOT_API(g,shot_blt,"BitBlt");
 SHOT_API(g,shot_delete,"DeleteObject");
 SHOT_API(g,shot_delete_dc,"DeleteDC");
 SHOT_API(g,shot_flush,"GdiFlush");
 #undef SHOT_API
 shot_resolved=1;
 return 1;
}
static HANDLE shot_active(void){
 DWORD p=0;HANDLE h=shot_foreground();
 return h&&shot_pid(h,&p)&&p==GetCurrentProcessId()?h:0;
}
static void shot_num(WCHAR **p,unsigned n,unsigned count){
 WCHAR *d=*p;for(unsigned i=count;i;i--){d[i-1]='0'+n%10;n/=10;}*p+=count;
}
static void shot_name(void){
 WCHAR *p=shot_path;
 const WCHAR *d=shot_dir;while(*d)*p++=*d++;
 *p++='\\';
 ShotTime t={0};GetLocalTime(&t);
 shot_num(&p,t.year,4);shot_num(&p,t.month,2);shot_num(&p,t.day,2);*p++='-';
 shot_num(&p,t.hour,2);shot_num(&p,t.minute,2);shot_num(&p,t.second,2);*p++='-';
 shot_num(&p,t.ms,3);*p++='-';shot_num(&p,++shot_serial,6);
 *p++='.';*p++='b';*p++='m';*p++='p';*p=0;
}
static void shot_u16(unsigned char*p,unsigned x){p[0]=x;p[1]=x>>8;}
static void shot_u32(unsigned char*p,unsigned x){shot_u16(p,x);shot_u16(p+2,x>>16);}
static void shot_header(unsigned char*b,unsigned width,unsigned height){
 for(unsigned i=0;i<54;i++)b[i]=0;
 b[0]='B';b[1]='M';shot_u32(b+2,54+width*height*4);shot_u32(b+10,54);
 shot_u32(b+14,40);shot_u32(b+18,width);shot_u32(b+22,0u-height);
 shot_u16(b+26,1);shot_u16(b+28,32);shot_u32(b+34,width*height*4);
}
static int shot_save(void *pixels,unsigned w,unsigned h){
 if(!shot_dir[0])return 0;
 if(!CreateDirectoryW(shot_dir,0)&&GetLastError()!=183)return 0;
 unsigned char b[54];shot_header(b,w,h);
 HANDLE f=BAD_HANDLE;
 for(unsigned i=0;i<8;i++){
   shot_name();f=CreateFileW(shot_path,0x40000000u,0,0,1,0x80,0);
   if(f!=BAD_HANDLE)break;
   if(GetLastError()!=80&&GetLastError()!=183)return 0;
 }
 if(f==BAD_HANDLE)return 0;
 DWORD bytes=w*h*4,n=0;
 BOOL ok=WriteFile(f,b,54,&n,0)&&n==54&&WriteFile(f,pixels,bytes,&n,0)&&n==bytes&&FlushFileBuffers(f);
 CloseHandle(f);
 if(!ok)DeleteFileW(shot_path);
 return ok;
}
static DWORD W shot_worker(void *arg){
 HANDLE want=arg,screen=0,mem=0,bm=0,old=0;
 void*bits=0;int ok=0;
 ShotRect r={0};ShotPoint p={0};
 if(!want||shot_active()!=want||!shot_rect(want,&r)||!shot_screen(want,&p))goto done;
 int w=r.r-r.l,h=r.b-r.t;
 int vx=shot_metric(76),vy=shot_metric(77),vw=shot_metric(78),vh=shot_metric(79);
 if(w<32||h<32||w>8192||h>8192||vw<=0||vh<=0||p.x<vx||p.y<vy||
   (int64_t)p.x+w>(int64_t)vx+vw||(int64_t)p.y+h>(int64_t)vy+vh)goto done;
 unsigned char header[54];uint32_t info[10];shot_header(header,(unsigned)w,(unsigned)h);
 for(unsigned i=0;i<40;i++)((unsigned char*)info)[i]=header[14+i];
 screen=shot_dc(0);if(!screen)goto done;
 mem=shot_compatible(screen);if(!mem)goto done;
 bm=shot_dib(screen,info,0,&bits,0,0);if(!bm||!bits)goto done;
 old=shot_select(mem,bm);if(!old||old==BAD_HANDLE){old=0;goto done;}
 if(shot_active()!=want||!shot_blt(mem,0,0,w,h,screen,p.x,p.y,0x40cc0020u)||!shot_flush()||shot_active()!=want)goto done;
 /* The bitmap is top-down BGRX, a standard uncompressed 32-bit BMP. */
 ok=shot_save(bits,(unsigned)w,(unsigned)h);
done:
 if(old)shot_select(mem,old);
 if(bm)shot_delete(bm);
 if(mem)shot_delete_dc(mem);
 if(screen)shot_release(0,screen);
 logline(ok?"[PlusScreenshot] Saved a game-window BMP in Screenshots.":"[PlusScreenshot] Capture failed or game window lost focus.");
 __atomic_store_n(&shot_busy,0,__ATOMIC_RELEASE);
 return 0;
}
static void W shot_poll(unsigned vk){
 if(!vk){shot_vk=0;shot_down=0;return;}
 if(!shot_resolve())return;
 int down=(shot_key(vk)&0x8000)!=0;
 HANDLE h=shot_active();
 if(!h||vk!=shot_vk){shot_vk=vk;shot_down=down;return;}
 int pressed=down&&!shot_down;shot_down=down;
 if(!pressed||__atomic_exchange_n(&shot_busy,1,__ATOMIC_ACQ_REL))return;
 shot_window=h;
 HANDLE t=CreateThread(0,0,shot_worker,shot_window,0,0);
 if(t)CloseHandle(t);else __atomic_store_n(&shot_busy,0,__ATOMIC_RELEASE);
}
