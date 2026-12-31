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
extern void *W GetCurrentProcess(void);
extern BOOL W GetModuleHandleExW(DWORD,const WCHAR*,HANDLE*);
extern DWORD W GetModuleFileNameW(HANDLE,WCHAR*,DWORD);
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
extern DWORD W GetLastError(void);
extern BOOL W DisableThreadLibraryCalls(HANDLE);
extern const unsigned char payload_begin[],payload_end[],backend_begin[],backend_end[];
static HANDLE self;
static WCHAR logpath[1024];

static const WCHAR asiname[]={ 'G','T','A','6','.','a','s','i',0 };
static const WCHAR dllname[]={ 'G','T','A','6','.','d','l','l',0 };
static WCHAR original_dll_path[1024],original_asi_path[1024];
static const WCHAR *original_path;
static const WCHAR original_dll_rel[]={'G','T','A','6','P','l','u','s','O','r','i','g','i','n','a','l','\\','G','T','A','6','.','d','l','l',0};
static const WCHAR original_asi_rel[]={'G','T','A','6','P','l','u','s','O','r','i','g','i','n','a','l','\\','G','T','A','6','.','a','s','i',0};
static const WCHAR ntdllname[]={'n','t','d','l','l','.','d','l','l',0};
static const WCHAR logfile[]={ 'G','T','A','6',' ','P','l','u','s','.','l','o','g',0 };
static void logline(const char*);
#include "settings_store.h"
#include "garage_json.h"
#include "screenshot_capture.h"
#include "mouse_sink.h"
static const WCHAR legacy_backend_name[]={'M','a','p','B','l','i','p','s','.','a','s','i',0};
static void start_log(void){
    DWORD n=GetModuleFileNameW(self,logpath,1000);
    if(!n||n>=960){logpath[0]=0;return;}
    while(n&&logpath[n-1]!='\\'&&logpath[n-1]!='/')n--;
    if(!n){logpath[0]=0;return;}
    store_paths(logpath,n);
    garage_paths(logpath,n);
    shot_paths(logpath,n);
    set_path(original_dll_path,logpath,n,original_dll_rel);
    set_path(original_asi_path,logpath,n,original_asi_rel);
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
static unsigned char *allocate_after(unsigned char *m,size_t image_size){
    uintptr_t first=((uintptr_t)m+image_size+0xffffu)&~(uintptr_t)0xffffu;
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
           VirtualProtect(a+0x72000,0xa000,RX,&old)&&
           FlushInstructionCache(GetCurrentProcess(),a,EXT_SIZE);
}
/* Loader notification: called before dynamic linking/CRT startup.
   The notification itself calls ONLY code in this module. A dedicated
   worker prepares the payload outside the notification, then claims a
   short commit window while the target is still held by the OS loader.
   No thread handles, suspension, foreign thread context, or disk patch. */
typedef struct {
    uint16_t length,maximum;
    uint32_t padding;
    const WCHAR *buffer;
} uni_string;
typedef struct {
    DWORD flags,padding;
    const uni_string *full,*name;
    void *base;
    DWORD size;
} load_notice;
typedef void (W *notice_fn)(DWORD,const load_notice*,void*);
typedef int32_t (W *reg_fn)(DWORD,notice_fn,void*,void**);
typedef int32_t (W *unreg_fn)(void*);
extern DWORD W WaitForSingleObject(HANDLE,DWORD);
extern DWORD W GetFileAttributesW(const WCHAR*);
enum {G_ARMED,G_MAPPED,G_COMMIT,G_DONE,G_REFUSED,G_CANCELLED};
enum {E_NONE,E_IDENTITY,E_READY,E_ALLOC,E_PREP,E_PERMS,E_UNWIND,E_CHANGED,E_TEXT,E_RESTORE};
static volatile unsigned gate=G_ARMED,worker_ready=0;
static unsigned failure=0,unwind_registered=0,patch_written=0;
static uintptr_t target_base=0;
static unsigned char *staged_addon=0,*preallocated=0;
static unsigned pre_unwind=0;
/* Prefer to reserve the extension near Plus and register its stable
   unwind records BEFORE acquiring the loader lock. The notification
   worker only needs to fix relative references if the original lands
   within reach. This avoids doing table registration during notification
   on the usual same-region DLL load path. */
static void reserve_before_load(void){
    unsigned char *a=allocate_after((unsigned char*)self,0x600000);
    if(!a)return;
    copy_bytes(a,payload_begin,EXT_SIZE);
    if(!RtlAddFunctionTable(a+UNWIND_OFFSET,UNWIND_COUNT,(uint64_t)(uintptr_t)a)){
        VirtualFree(a,0,0x8000);return;
    }
    preallocated=a;pre_unwind=1;
}
static int adjust_reserved(unsigned char *a,int64_t delta){
    if(!prepare_native(delta))return 0;
    for(unsigned i=0;i<COUNT(addon_fix);i++){
        unsigned char *at=a+addon_fix[i].off;uint32_t d;
        if(!displacement(rd32(at),addon_fix[i].sign,delta,&d))return 0;
        wr32(at,d);
    }
    return 1;
}
static void discard_unused_reservation(void){
    if(!preallocated||preallocated==staged_addon)return;
    if(pre_unwind&&!RtlDeleteFunctionTable(preallocated+UNWIND_OFFSET)){
        logline("WARNING: unused reservation unwind table retained.");return;
    }
    VirtualFree(preallocated,0,0x8000);preallocated=0;pre_unwind=0;
}
static unsigned gate_read(void){return __atomic_load_n(&gate,__ATOMIC_ACQUIRE);}
static void gate_write(unsigned state){__atomic_store_n(&gate,state,__ATOMIC_RELEASE);}
static int gate_change(unsigned old,unsigned state){
    return __atomic_compare_exchange_n(&gate,&old,state,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
static void cpu_pause(void){__asm__ volatile("pause" ::: "memory");}
static uint64_t ticks(void){
    uint32_t lo,hi;
    __asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));
    return ((uint64_t)hi<<32)|lo;
}
static WCHAR fold(WCHAR c){return c>='A'&&c<='Z'?(WCHAR)(c+('a'-'A')):(c=='/'?'\\':c);}
static int path_matches(const uni_string *s){
    if(!s||!s->buffer||s->length%2||s->length>2046)return 0;
    unsigned n=s->length/2,i=0,j=0;
    // Accept standard DOS/NT long-path prefix variants only.
    if(n>=4&&s->buffer[0]=='\\'&&(s->buffer[1]=='\\'||s->buffer[1]=='?')&&s->buffer[2]=='?'&&s->buffer[3]=='\\')i=4;
    if(original_path[0]=='\\'&&(original_path[1]=='\\'||original_path[1]=='?')&&original_path[2]=='?'&&original_path[3]=='\\')j=4;
    for(;i<n&&original_path[j];i++,j++)if(fold(s->buffer[i])!=fold(original_path[j]))return 0;
    return i==n&&!original_path[j];
}
static void W on_notice(DWORD why,const load_notice *info,void *ctx){
    (void)ctx;
    if(why!=1||!info||gate_read()!=G_ARMED||!path_matches(info->full))return;
    unsigned char*m=info->base;
    // Read/validate the target ONLY here, while the OS guarantees that
    // the just-mapped image is still mapped and not initialized.
    if(!m||info->size!=IMAGE_SIZE||!exact_header(m)||hash_text(m)!=TEXT_FNV||!expected_patches(m)){
        failure=E_IDENTITY;gate_write(G_REFUSED);return;
    }
    if(!ready_to_patch(m)){failure=E_READY;gate_write(G_REFUSED);return;}
    target_base=(uintptr_t)m;
    gate_write(G_MAPPED);
    uint64_t until=ticks()+6000000000ULL;
    for(;;){
        unsigned state=gate_read();
        if(state==G_DONE||state==G_REFUSED||state==G_CANCELLED)return;
        // Cancel before commit if a preparation API stalls, e.g. because
        // it needs the loader lock. The worker may not write after cancel.
        if(state==G_MAPPED&&ticks()>=until&&gate_change(G_MAPPED,G_CANCELLED))return;
        // Once COMMIT is claimed, the worker uses only core VM/protection
        // and instruction-cache operations. Do not release this image
        // in the middle of publication.
        cpu_pause();
    }
}
static DWORD W prepare_worker(void *unused){
    (void)unused;
    __atomic_store_n(&worker_ready,1,__ATOMIC_RELEASE);
    while(gate_read()==G_ARMED)Sleep(1);
    if(gate_read()!=G_MAPPED)return 0;
    unsigned char*m=(unsigned char*)target_base;
    // No dereference of m during cancellable preparation.
    unsigned char*a=preallocated;
    int64_t delta=a?(int64_t)((uintptr_t)a-(uintptr_t)m)-EXT_START:0;
    if(a&&adjust_reserved(a,delta)){
        staged_addon=a;unwind_registered=pre_unwind;
    }else{
        a=allocate_after(m,IMAGE_SIZE);
        staged_addon=a;
        if(!a){failure=E_ALLOC;goto refused;}
        delta=(int64_t)((uintptr_t)a-(uintptr_t)m)-EXT_START;
        if(!prepare_addon(a,payload_begin,delta)||!prepare_native(delta)){failure=E_PREP;goto refused;}
    }
    *(uintptr_t*)(a+0x20000)=(uintptr_t)fav_read;
    *(uintptr_t*)(a+0x20008)=(uintptr_t)fav_write;
    *(uintptr_t*)(a+0x20010)=(uintptr_t)shape_read;
    *(uintptr_t*)(a+0x20018)=(uintptr_t)shape_write;
    *(uintptr_t*)(a+0x20020)=(uintptr_t)embedded_backend;
    *(uintptr_t*)(a+0x20028)=(uintptr_t)garage_sync;
    *(uintptr_t*)(a+0x20030)=(uintptr_t)shot_poll;
    *(uintptr_t*)(a+0x20038)=(uintptr_t)mouse_sink_poll;
    if(!set_addon_perms(a)){failure=E_PERMS;goto refused;}
    if(!unwind_registered){
        if(!RtlAddFunctionTable(a+UNWIND_OFFSET,UNWIND_COUNT,(uint64_t)(uintptr_t)a)){failure=E_UNWIND;goto refused;}
        unwind_registered=1;
    }
    // A cancelled notification cannot be revived by a late worker.
    if(!gate_change(G_MAPPED,G_COMMIT))return 0;
    // The callback now holds the target before initialization until
    // commit finishes. No code has executed in this target image yet.
    if(!ready_to_patch(m)||!expected_patches(m)){
        failure=E_CHANGED;gate_write(G_REFUSED);return 0;
    }
    DWORD oldtext,tmp;
    if(!VirtualProtect(m+0x1000,TEXT_END-0x1000,RWX,&oldtext)){
        failure=E_TEXT;gate_write(G_REFUSED);return 0;
    }
    write_patches(m);
    patch_written=1;
    BOOL p2=VirtualProtect(m+0x1000,TEXT_END-0x1000,oldtext,&tmp);
    BOOL p3=FlushInstructionCache(GetCurrentProcess(),m+0x1000,TEXT_END-0x1000);
    if(!p2||!p3)failure=E_RESTORE;
    gate_write(G_DONE);return 0;
refused:
    gate_change(G_MAPPED,G_REFUSED);
    return 0;
}
static void cleanup_stage(void){
    if(!staged_addon)return;
    if(unwind_registered&&!RtlDeleteFunctionTable(staged_addon+UNWIND_OFFSET)){
        // Never free memory if Windows still owns references to its table.
        logline("WARNING: could not deregister unused unwind table; allocation retained.");
        return;
    }
    if(staged_addon==preallocated){preallocated=0;pre_unwind=0;}
    VirtualFree(staged_addon,0,0x8000);staged_addon=0;
}
static const char *why_failed(unsigned code){
    switch(code){
        case E_IDENTITY:return "REFUSED: mapped original is not exact Travers 1.0.6.";
        case E_READY:return "REFUSED: original initialization flags were set before notification.";
        case E_ALLOC:return "REFUSED: no compatible nearby addon memory.";
        case E_PREP:return "REFUSED: payload preparation failed.";
        case E_PERMS:return "REFUSED: addon page protection failed.";
        case E_UNWIND:return "REFUSED: addon unwind registration failed.";
        case E_CHANGED:return "REFUSED: original changed before commit.";
        case E_TEXT:return "REFUSED: original text protection could not be changed.";
        case E_RESTORE:return "WARNING: original text protection/cache restoration failed; exit and send log.";
        default:return "REFUSED: early-load preparation failed.";
    }
}
/* Only an actual missing file is an acceptable absent candidate. Do not
   guess which trainer to load if the other candidate cannot be inspected. */
static int original_file_status(const WCHAR *path){
    if(!path[0])return -1;
    DWORD attr=GetFileAttributesW(path);
    if(attr==0xffffffffu){
        DWORD err=GetLastError();
        return (err==2||err==3)?0:-1;
    }
    return (attr&0x10)?-1:1;
}
static DWORD W start(void *arg){
    (void)arg;
    start_log();logline("[GTA6 Plus 1.0.6 v1.4] Startup.");
    HANDLE pin=0;
    if(!GetModuleHandleExW(5,(const WCHAR*)self,&pin)){logline("REFUSED: could not pin Plus module.");return 0;}
    // The original must not be automatically loaded by another ASI loader.
    if(GetModuleHandleW(asiname)||GetModuleHandleW(dllname)){
        logline("REFUSED: GTA6.asi/GTA6.dll is already loaded. Move the untouched original into GTA6PlusOriginal and restart.");
        return 0;
    }
    int dll=original_file_status(original_dll_path),asi=original_file_status(original_asi_path);
    if(dll<0||asi<0){
        logline("REFUSED: cannot inspect an original trainer candidate (access error or non-file). Check GTA6PlusOriginal.");return 0;
    }
    if(dll&&asi){
        logline("REFUSED: both GTA6.asi and GTA6.dll exist inside GTA6PlusOriginal. Keep exactly one original.");return 0;
    }
    if(!dll&&!asi){
        logline("REFUSED: missing GTA6PlusOriginal\\GTA6.asi or GTA6.dll beside Plus. Move the untouched original there.");return 0;
    }
    original_path=dll?original_dll_path:original_asi_path;
    logline(dll?"CONTROLLED: selected original GTA6.dll.":"CONTROLLED: selected original GTA6.asi.");
    HANDLE nt=GetModuleHandleW(ntdllname);
    reg_fn reg=nt?(reg_fn)GetProcAddress(nt,"LdrRegisterDllNotification"):0;
    unreg_fn unreg=nt?(unreg_fn)GetProcAddress(nt,"LdrUnregisterDllNotification"):0;
    if(!reg||!unreg){
        logline("REFUSED: unavailable loader notification support. Loading stock trainer only.");
        LoadLibraryW(original_path);return 0;
    }
    reserve_before_load();
    HANDLE worker=CreateThread(0,0,prepare_worker,0,0,0);
    if(!worker){
        discard_unused_reservation();
        logline("REFUSED: preparation worker unavailable. Loading stock trainer only.");
        LoadLibraryW(original_path);return 0;
    }
    for(unsigned i=0;i<2000&&!__atomic_load_n(&worker_ready,__ATOMIC_ACQUIRE);i++)Sleep(1);
    void*cookie=0;
    if(!__atomic_load_n(&worker_ready,__ATOMIC_ACQUIRE)||reg(0,on_notice,0,&cookie)!=0){
        gate_write(G_CANCELLED);
        WaitForSingleObject(worker,0xffffffffu);CloseHandle(worker);
        discard_unused_reservation();
        logline("REFUSED: early notification registration failed. Loading stock trainer only.");
        LoadLibraryW(original_path);return 0;
    }
    logline("CONTROLLED: loading untouched original from GTA6PlusOriginal.");
    HANDLE original=LoadLibraryW(original_path);
    // LoadLibrary returns only after the notification and original entry.
    // Stop a waiting worker if the callback never matched.
    gate_change(G_ARMED,G_CANCELLED);
    if(unreg(cookie)!=0)logline("WARNING: loader notification deregistration failed; inert callback retained.");
    DWORD wait=WaitForSingleObject(worker,5000);CloseHandle(worker);
    if(wait!=0){
        logline("REFUSED: preparation worker did not return after load. No late commit is allowed; allocation retained.");
        return 0;
    }
    unsigned state=gate_read();
    discard_unused_reservation();
    if(!original){
        logline("REFUSED: Windows failed to load the original trainer; check the original trainer/launcher logs.");
        cleanup_stage();return 0;
    }
    if(state!=G_DONE||!patch_written||original!=(HANDLE)target_base){
        if(state==G_CANCELLED)logline("REFUSED: early notification did not match or preparation timed out. Original loaded without Plus.");
        else logline(why_failed(failure));
        if(!patch_written)cleanup_stage();
        return 0;
    }
    if(failure==E_RESTORE){logline(why_failed(failure));return 0;}
    // Retain the original module reference and extension for lifetime.
    logline("ACTIVE: controlled pre-initialization Plus patch installed in memory; original trainer file was not changed.");
    AcquireSRWLockExclusive(&store_lock);ensure_store();ReleaseSRWLockExclusive(&store_lock);
    start_backend();
    return 0;
}
BOOL W DllMain(HANDLE h,DWORD why,void *reserved){
    (void)reserved;
    if(why==1){self=h;DisableThreadLibraryCalls(h);HANDLE t=CreateThread(0,0,start,0,0,0);if(t)CloseHandle(t);else{start_log();logline("REFUSED: failed to create Plus startup worker.");}}
    return 1;
}
