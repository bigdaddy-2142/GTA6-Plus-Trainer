#include "engine.h"
typedef void *HANDLE;
typedef uint32_t DWORD;
typedef int BOOL;
typedef uint16_t WCHAR;
#define W __attribute__((ms_abi))
#define BAD_HANDLE ((HANDLE)(intptr_t)-1)
#define RW 4u
#define RX 0x20u
#define RWX 0x40u
#define RO 2u
#define COUNT_MAX 512
extern void *W GetCurrentProcess(void);
extern DWORD W GetCurrentProcessId(void);
extern DWORD W GetCurrentThreadId(void);
extern BOOL W GetModuleHandleExW(DWORD,const WCHAR*,HANDLE*);
extern DWORD W GetModuleFileNameW(HANDLE,WCHAR*,DWORD);
extern BOOL W FreeLibrary(HANDLE);
extern HANDLE W CreateThread(void*,size_t,DWORD(W*)(void*),void*,DWORD,DWORD*);
extern BOOL W CloseHandle(HANDLE);
extern void W Sleep(DWORD);
extern HANDLE W CreateFileW(const WCHAR*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
extern BOOL W WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
extern BOOL W ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
extern BOOL W MoveFileExW(const WCHAR*,const WCHAR*,DWORD);
extern void *W VirtualAlloc(void*,size_t,DWORD,DWORD);
extern BOOL W VirtualFree(void*,size_t,DWORD);
extern BOOL W VirtualProtect(void*,size_t,DWORD,DWORD*);
extern BOOL W FlushInstructionCache(HANDLE,const void*,size_t);
extern unsigned char W RtlAddFunctionTable(void*,DWORD,uint64_t);
extern HANDLE W GetModuleHandleW(const WCHAR*);
extern void *W GetProcAddress(HANDLE,const char*);
extern BOOL W GetFileSizeEx(HANDLE,int64_t*);
extern BOOL W FlushFileBuffers(HANDLE);
extern void W AcquireSRWLockExclusive(void*);
extern void W ReleaseSRWLockExclusive(void*);
extern unsigned char W RtlDeleteFunctionTable(void*);
extern DWORD W GetTempPathW(DWORD,WCHAR*);
extern HANDLE W LoadLibraryW(const WCHAR*);
extern BOOL W DeleteFileW(const WCHAR*);
extern HANDLE W CreateToolhelp32Snapshot(DWORD,DWORD);
extern BOOL W Thread32First(HANDLE,void*);
extern BOOL W Thread32Next(HANDLE,void*);
extern HANDLE W OpenThread(DWORD,BOOL,DWORD);
extern DWORD W SuspendThread(HANDLE);
extern DWORD W ResumeThread(HANDLE);
extern BOOL W GetThreadContext(HANDLE,void*);
extern DWORD W GetLastError(void);
extern BOOL W DisableThreadLibraryCalls(HANDLE);
extern const unsigned char payload_begin[],payload_end[],backend_begin[],backend_end[];
static HANDLE self;
static WCHAR logpath[1024];
static HANDLE handles[COUNT_MAX];
static DWORD tids[COUNT_MAX];
static DWORD suspended=0, thread_count=0;
static const WCHAR asiname[]={ 'G','T','A','6','.','a','s','i',0 };
static const WCHAR dllname[]={ 'G','T','A','6','.','d','l','l',0 };
static const WCHAR logfile[]={ 'G','T','A','6',' ','P','l','u','s','.','l','o','g',0 };
static void logline(const char*);
#include "settings_store.h"
static const WCHAR legacy_backend_name[]={'M','a','p','B','l','i','p','s','.','a','s','i',0};
static void start_log(void){
    DWORD n=GetModuleFileNameW(self,logpath,1000);
    if(!n||n>=1000){logpath[0]=0;return;}
    while(n&&logpath[n-1]!='\\'&&logpath[n-1]!='/')n--;
    if(!n){logpath[0]=0;return;}
    store_paths(logpath,n);
    set_path(logpath,logpath,n,logfile);
}
/* Backend deliberately loads AFTER the original Plus hook succeeds.
   The exact guarded DLL is embedded in the ASI and normally loaded from
   a verified version-specific cache in the per-user TEMP directory.
   Atomic publication of the handle; never release while hooks are active. */
static uintptr_t backend_handle;
static BOOL W embedded_backend(DWORD flags,const WCHAR*name,HANDLE*out){
    (void)flags;(void)name;
    *out=(HANDLE)__atomic_load_n(&backend_handle,__ATOMIC_ACQUIRE);
    return *out!=0;
}
static void logline(const char *msg){
    HANDLE f=CreateFileW(logpath,4,3,0,4,0x80,0);if(f==BAD_HANDLE)return;
    DWORD n=0,w=0;while(msg[n])n++;WriteFile(f,msg,n,&w,0);WriteFile(f,"\r\n",2,&w,0);CloseHandle(f);
}
#include "backend_cache.h"
typedef struct {DWORD size,usage,tid,pid;int base,delta;DWORD flags;} thread_entry;
static void thaw(void){
    while(suspended){--suspended;ResumeThread(handles[suspended]);}
    for(DWORD i=0;i<thread_count;i++)CloseHandle(handles[i]);
    thread_count=0;
}
static int freeze(unsigned char *m){
    // Prepare handles before suspension. Conservative: refuse if snapshot or any operation fails.
    HANDLE snap=CreateToolhelp32Snapshot(4,0);if(snap==BAD_HANDLE)return 0;
    DWORD me=GetCurrentThreadId(),pid=GetCurrentProcessId();
    thread_entry e={sizeof(e),0,0,0,0,0,0};
    BOOL ok=Thread32First(snap,&e);if(!ok){CloseHandle(snap);return 0;}
    do {
       if(e.pid!=pid||e.tid==me)continue;
       if(thread_count>=COUNT_MAX){CloseHandle(snap);thaw();return 0;}
       HANDLE th=OpenThread(0x0002|0x0008|0x0040,0,e.tid);
       if(!th){CloseHandle(snap);thaw();return 0;}
       handles[thread_count]=th;tids[thread_count++]=e.tid;
    } while(Thread32Next(snap,&e));
    DWORD err=GetLastError();CloseHandle(snap);
    if(err!=18){thaw();return 0;}
    for(DWORD i=0;i<thread_count;i++){
       if(SuspendThread(handles[i])==0xffffffffu){thaw();return 0;}
       suspended++;
    }
    // Windows x64 CONTEXT: flags at 0x30 and RIP at 0xf8.
    for(DWORD i=0;i<thread_count;i++){
       unsigned char ctx[1232] __attribute__((aligned(16)));
       for(unsigned j=0;j<sizeof(ctx);j++)ctx[j]=0;
       wr32(ctx+0x30,0x100001);
       if(!GetThreadContext(handles[i],ctx)){thaw();return 0;}
       uint64_t rip=rd32(ctx+0xf8)|((uint64_t)rd32(ctx+0xfc)<<32);
       if(rip>=(uintptr_t)m+0x1000&&rip<(uintptr_t)m+TEXT_END){thaw();return 0;}
    }
    return 1;
}
static unsigned char *allocate_near(unsigned char *m){
    uintptr_t first=((uintptr_t)m+IMAGE_SIZE+0xffffu)&~(uintptr_t)0xffffu;
    // Keep positive image-relative offsets within signed disp32 reach.
    for(uintptr_t i=0;i<0x30000000u;i+=0x10000u){
       unsigned char *a=VirtualAlloc((void*)(first+i),EXT_SIZE,0x3000,RW);
       if(a==(void*)(first+i))return a;
       if(a)VirtualFree(a,0,0x8000);
    }return 0;
}
static int set_addon_perms(unsigned char *a){
    DWORD old;
    // RX code; RW settings/queue; unwind table read only. No RWX addon pages.
    return VirtualProtect(a,0x8000,RX,&old)&&
           VirtualProtect(a+0xc000,0x5000,RO,&old)&&
           VirtualProtect(a+0x11000,0xf000,RX,&old)&&
           VirtualProtect(a+0x25000,0x22000,RO,&old)&&
           VirtualProtect(a+0x47000,0xa000,RX,&old)&&
           FlushInstructionCache(GetCurrentProcess(),a,EXT_SIZE);
}
static DWORD W start(void *arg){
    (void)arg;
    start_log();logline("[GTA6 Plus V1.0.6 Consolidated Hook Fix] Startup; waiting for original vanilla 1.0.6.");
    // Pin the companion for the process lifetime: it has no safe live-unload path.
    HANDLE pin=0;
    if(!GetModuleHandleExW(5,(const WCHAR*)self,&pin)){logline("REFUSED: could not pin Plus module.");return 0;}
    HANDLE original=0,other=0;
    for(unsigned n=0;n<600;n++){
       BOOL a=GetModuleHandleExW(0,asiname,&original);
       BOOL b=GetModuleHandleExW(0,dllname,&other);
       if(a&&b){
          if(original==other)FreeLibrary(other);
          else{FreeLibrary(original);FreeLibrary(other);logline("REFUSED: both GTA6.asi and GTA6.dll loaded. Use one vanilla trainer.");return 0;}
       }else if(b)original=other;
       if(a||b)break;
       Sleep(50);
    }
    if(!original){logline("REFUSED: vanilla GTA6.asi/GTA6.dll not found within 30 seconds.");return 0;}
    unsigned char*m=original;
    if(!exact_header(m)||hash_text(m)!=TEXT_FNV||!expected_patches(m)){logline("REFUSED: original trainer is not the exact supported vanilla 1.0.6 (or is already modified).");goto release;}
    if(!ready_to_patch(m)){logline("REFUSED: original registry/render initialization has already started. Full restart required; no native bytes changed.");goto release;}
    unsigned char *a=allocate_near(m);
    if(!a){logline("REFUSED: no compatible nearby memory range.");goto release;}
    int64_t delta=(int64_t)((uintptr_t)a-(uintptr_t)m)-EXT_START;
    if(!prepare_addon(a,payload_begin,delta)||!prepare_native(delta)){
       logline("REFUSED: payload preparation failed.");goto free_addon;
    }
    *(uintptr_t*)(a+0x20000)=(uintptr_t)fav_read;
    *(uintptr_t*)(a+0x20008)=(uintptr_t)fav_write;
    *(uintptr_t*)(a+0x20010)=(uintptr_t)shape_read;
    *(uintptr_t*)(a+0x20018)=(uintptr_t)shape_write;
    *(uintptr_t*)(a+0x20020)=(uintptr_t)embedded_backend;
    if(!set_addon_perms(a)){
       logline("REFUSED: payload preparation/protection failed.");goto free_addon;
    }
    if(!RtlAddFunctionTable(a+UNWIND_OFFSET,UNWIND_COUNT,(uint64_t)(uintptr_t)a)){
       logline("REFUSED: registering x64 unwind table failed.");goto free_addon;
    }
    // Never write when host initialization already started. Retry short busy intervals only.
    for(unsigned retry=0;retry<40;retry++){
       if(!ready_to_patch(m))break;
       if(!freeze(m)){Sleep(25);continue;}
       if(!ready_to_patch(m)||!expected_patches(m)){thaw();break;}
       DWORD oldtext,tmp;
       if(!VirtualProtect(m+0x1000,(TEXT_END-0x1000),RWX,&oldtext)){thaw();break;}
       write_patches(m);
       BOOL p2=VirtualProtect(m+0x1000,(TEXT_END-0x1000),oldtext,&tmp);
       BOOL p3=FlushInstructionCache(GetCurrentProcess(),m+0x1000,(TEXT_END-0x1000));
       thaw();
       if(p2&&p3){
          logline("ACTIVE: selective V1.0.6 Plus port installed; original GTA6 file was not changed. Open menu with your saved key or Home.");
          AcquireSRWLockExclusive(&store_lock);ensure_store();ReleaseSRWLockExclusive(&store_lock);
          start_backend();
       }
       else logline("WARNING: patch installed but protection/cache restoration reported failure; exit and send this log.");
       // Original reference and addon allocation intentionally retained; full process restart to remove.
       return 0;
    }
    logline("REFUSED: trainer already initializing or threads not quiescent; original bytes unchanged.");
    RtlDeleteFunctionTable(a+UNWIND_OFFSET);
free_addon:
    VirtualFree(a,0,0x8000);
release:
    FreeLibrary(original);
    return 0;
}
BOOL W DllMain(HANDLE h,DWORD why,void *reserved){
    (void)reserved;
    if(why==1){self=h;DisableThreadLibraryCalls(h);HANDLE t=CreateThread(0,0,start,0,0,0);if(t)CloseHandle(t);else{start_log();logline("REFUSED: failed to create Plus startup worker.");}}
    return 1;
}
