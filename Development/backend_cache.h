/* Single installed ASI; checked cache of embedded, unchanged guarded backend.
   Keep cache out of loader-scanned plugin directories. Do not overwrite or
   load a different DLL that happens to have the same filename. */
static WCHAR cache_path[1024];
static const WCHAR cache_name[]={
 'G','T','A','6','P','l','u','s','-','M','a','p','B','l','i','p','s','-',
 'a','3','9','c','5','8','b','3','8','f','7','e','e','7','f','f','.','d','l','l',0};
static unsigned char verify_chunk[16384];
static int equal_chunk(const unsigned char*a,const unsigned char*b,DWORD n){
    for(DWORD i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;
}
static void start_backend(void){
    if(GetModuleHandleW(legacy_backend_name)){
       logline("WARNING: standalone MapBlips.asi is loaded; embedded backend skipped. Remove that ASI and restart.");
       return;
    }
    DWORD n=GetTempPathW(950,cache_path);
    if(!n||n>=950){logline("WARNING: cannot get TEMP directory; Plus is active without MapBlips.");return;}
    if(cache_path[n-1]!='\\'&&cache_path[n-1]!='/')cache_path[n++]='\\';
    set_path(cache_path,cache_path,n,cache_name);
    DWORD size=(DWORD)(backend_end-backend_begin);
    if(size!=4717568u){logline("WARNING: invalid bundled MapBlips length; Plus is active without MapBlips.");return;}
    // If absent, create without overwriting any file at that path.
    HANDLE file=CreateFileW(cache_path,0x80000000u,1,0,3,0x80,0);
    if(file==BAD_HANDLE){
       DWORD e=GetLastError();
       if(e!=2&&e!=3){logline("WARNING: cannot read MapBlips cache; Plus is active without MapBlips.");return;}
       HANDLE create=CreateFileW(cache_path,0x40000000u,0,0,1,0x80,0);
       if(create!=BAD_HANDLE){
          DWORD written=0;
          BOOL ok=WriteFile(create,backend_begin,size,&written,0)&&written==size&&FlushFileBuffers(create);
          CloseHandle(create);
          if(!ok){DeleteFileW(cache_path);logline("WARNING: cannot write MapBlips cache; Plus is active without MapBlips.");return;}
       }
       // Also handles a concurrent process that has already created the cache.
       file=CreateFileW(cache_path,0x80000000u,1,0,3,0x80,0);
       if(file==BAD_HANDLE){logline("WARNING: cannot open MapBlips cache; Plus is active without MapBlips.");return;}
    }
    int64_t length=0;
    BOOL good=GetFileSizeEx(file,&length)&&length==size;
    for(DWORD off=0;good&&off<size;){
       DWORD take=size-off;if(take>sizeof verify_chunk)take=sizeof verify_chunk;
       DWORD got=0;
       good=ReadFile(file,verify_chunk,take,&got,0)&&got==take&&equal_chunk(verify_chunk,backend_begin+off,take);
       off+=take;
    }
    if(!good){CloseHandle(file);logline("WARNING: MapBlips cache differs from embedded copy; it was not loaded. Delete the versioned GTA6Plus-MapBlips cache DLL in TEMP and restart.");return;}
    // Hold read sharing only during OS loading: no concurrent replacement.
    HANDLE h=LoadLibraryW(cache_path);
    CloseHandle(file);
    if(!h){logline("WARNING: Windows could not load bundled MapBlips; Plus is active without MapBlips.");return;}
    HANDLE pin=0;
    if(!GetModuleHandleExW(5,(const WCHAR*)h,&pin)){
       // Keep the LoadLibrary reference anyway; Plus never unloads it.
       logline("WARNING: MapBlips pin failed; owning LoadLibrary reference retained.");
    }
    __atomic_store_n(&backend_handle,(uintptr_t)h,__ATOMIC_RELEASE);
    logline("MapBlips: embedded cache verified and loaded. Waiting for native readiness.");
}
