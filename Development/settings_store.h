/* A single durable container for the Plus-owned Favorites and Body Shape stores.
 * Fixed-size sections retain their original binary layouts for compatibility. */
#define FAVORITES_BYTES (16u+2048u*8u)
#define BODY_BYTES (8u+2u*44u*4u)
#define PLUS_STORE_MAGIC 0x36504c47u /* "GLP6" */
#define PLUS_STORE_VERSION 1u
typedef struct {
    uint32_t magic,version,valid,reserved;
    uint32_t fav_size,body_size,fav_crc,body_crc;
    unsigned char fav[FAVORITES_BYTES];
    unsigned char body[BODY_BYTES];
} PlusStore;
_Static_assert(sizeof(PlusStore)==16792,"stable store size");
static PlusStore combined,staged;
static uintptr_t store_lock;
static unsigned store_loaded,store_readonly,legacy_migrated;
static WCHAR binpath[1024],bintemp[1024],favpath[1024],bodypath[1024],favbackup[1024],bodybackup[1024];
static const WCHAR binfile[]={'g','t','a','6','p','l','u','s','.','b','i','n',0};
static const WCHAR tempbin[]={'g','t','a','6','p','l','u','s','.','t','m','p',0};
static const WCHAR favfile[]={'G','T','A','6',' ','P','l','u','s',' ','F','a','v','o','r','i','t','e','s','.','b','i','n',0};
static const WCHAR bodyfile[]={'G','T','A','6',' ','P','l','u','s',' ','B','o','d','y','S','h','a','p','e','.','b','i','n',0};
static const WCHAR oldfav[]={'G','T','A','6',' ','P','l','u','s',' ','F','a','v','o','r','i','t','e','s','.','b','i','n','.','b','a','k',0};
static const WCHAR oldbody[]={'G','T','A','6',' ','P','l','u','s',' ','B','o','d','y','S','h','a','p','e','.','b','i','n','.','b','a','k',0};
static void set_path(WCHAR*dst,const WCHAR*dir,DWORD n,const WCHAR*file){
    for(unsigned i=0;i<n;i++)dst[i]=dir[i];
    for(unsigned i=0;;i++){dst[n+i]=file[i];if(!file[i])break;}
}
static void store_paths(const WCHAR*dir,DWORD n){
    if(!dir[0]||!n)return;
    set_path(binpath,dir,n,binfile);set_path(bintemp,dir,n,tempbin);
    set_path(favpath,dir,n,favfile);set_path(bodypath,dir,n,bodyfile);
    set_path(favbackup,dir,n,oldfav);set_path(bodybackup,dir,n,oldbody);
}
/* CRC32, with no runtime libraries or process-address dependent fields. */
static uint32_t store_crc(const unsigned char*p,DWORD n){
    uint32_t h=~0u;
    while(n--){h^=*p++;for(unsigned b=0;b<8;b++)h=(h>>1)^(0xedb88320u&-(h&1u));}
    return ~h;
}
static uint64_t read64(const unsigned char*p){return (uint64_t)rd32(p)|((uint64_t)rd32(p+4)<<32);}
static int valid_favorites(const unsigned char*p){
    if(rd32(p)!=0x36564146u||rd32(p+4)!=1)return 0;
    unsigned count=rd32(p+8);if(count>2048)return 0;
    uint64_t old=0;
    for(unsigned i=0;i<count;i++){uint64_t key=read64(p+16+i*8);if(key<=old)return 0;old=key;}
    return 1;
}
static int valid_body(const unsigned char*p){
    if(rd32(p)!=0x36504842u||rd32(p+4)!=1)return 0;
    for(unsigned i=0;i<88;i++){int32_t v=(int32_t)rd32(p+8+4*i);if(v<-100||v>100)return 0;}
    return 1;
}
/* 1=exact valid length read, 0=missing, -1=existing invalid/unreadable.
 * Never replace an unknown-size/unknown-version consolidated store. */
static int exact_read(const WCHAR*path,void*dst,DWORD size){
    if(!path[0])return -1;
    HANDLE h=CreateFileW(path,0x80000000u,1,0,3,0x80,0);
    if(h==BAD_HANDLE){DWORD e=GetLastError();return e==2||e==3?0:-1;}
    int64_t length=0;DWORD n=0;
    BOOL ok=GetFileSizeEx(h,&length)&&length==size&&ReadFile(h,dst,size,&n,0)&&n==size;
    CloseHandle(h);return ok?1:-1;
}
static int valid_combined(const PlusStore*s){
    return s->magic==PLUS_STORE_MAGIC&&s->version==PLUS_STORE_VERSION&&!s->reserved&&!(s->valid&~3u)&&
      s->fav_size==FAVORITES_BYTES&&s->body_size==BODY_BYTES&&
      (!(s->valid&1)||(s->fav_crc==store_crc(s->fav,FAVORITES_BYTES)&&valid_favorites(s->fav)))&&
      (!(s->valid&2)||(s->body_crc==store_crc(s->body,BODY_BYTES)&&valid_body(s->body)));
}
static void store_copy(void*d,const void*s,DWORD n){copy_bytes(d,s,n);}
static void store_zero(void*d,DWORD n){unsigned char*p=d;while(n--)*p++=0;}
static int save_combined(const PlusStore*s){
    if(store_readonly||!binpath[0]||!bintemp[0])return 0;
    HANDLE h=CreateFileW(bintemp,0x40000000u,0,0,2,0x80,0);
    if(h==BAD_HANDLE)return 0;
    DWORD n=0;BOOL ok=WriteFile(h,s,sizeof *s,&n,0)&&n==sizeof *s&&FlushFileBuffers(h);CloseHandle(h);
    if(!ok||!MoveFileExW(bintemp,binpath,9))return 0;
    /* Old files are renamed only after a complete, flushed replacement.
       Never overwrite an existing backup, and leave failed renames alone. */
    if(legacy_migrated&1u){MoveFileExW(favpath,favbackup,8);legacy_migrated&=~1u;}
    if(legacy_migrated&2u){MoveFileExW(bodypath,bodybackup,8);legacy_migrated&=~2u;}
    return 1;
}
static void ensure_store(void){
    if(store_loaded)return;store_loaded=1;
    int result=exact_read(binpath,&combined,sizeof combined);
    if(result==1&&valid_combined(&combined))return;
    if(result!=0){store_readonly=1;logline("WARNING: gta6plus.bin unreadable or incompatible; original retained, Plus store writes disabled.");}
    store_zero(&combined,sizeof combined);
    combined.magic=PLUS_STORE_MAGIC;combined.version=PLUS_STORE_VERSION;
    combined.fav_size=FAVORITES_BYTES;combined.body_size=BODY_BYTES;
    if(exact_read(favpath,combined.fav,FAVORITES_BYTES)==1&&valid_favorites(combined.fav)){
        combined.valid|=1;combined.fav_crc=store_crc(combined.fav,FAVORITES_BYTES);legacy_migrated|=1;
    }else store_zero(combined.fav,FAVORITES_BYTES);
    if(exact_read(bodypath,combined.body,BODY_BYTES)==1&&valid_body(combined.body)){
        combined.valid|=2;combined.body_crc=store_crc(combined.body,BODY_BYTES);legacy_migrated|=2;
    }else store_zero(combined.body,BODY_BYTES);
    if(legacy_migrated&&!store_readonly){
       if(save_combined(&combined))logline("ACTIVE: legacy Favorites/Body Shape settings migrated into gta6plus.bin.");
       else logline("WARNING: could not migrate gta6plus.bin; original settings retained for retry.");
    }
}
static int section_read(void*dst,DWORD n,unsigned which){
    DWORD size=which==1?FAVORITES_BYTES:BODY_BYTES;if(n!=size||!dst)return -1;
    AcquireSRWLockExclusive(&store_lock);ensure_store();
    int ret=-1;if(combined.valid&which){store_copy(dst,which==1?combined.fav:combined.body,n);ret=n;}
    ReleaseSRWLockExclusive(&store_lock);return ret;
}
static int section_write(const void*src,DWORD n,unsigned which){
    DWORD size=which==1?FAVORITES_BYTES:BODY_BYTES;
    if(n!=size||!src||(which==1?!valid_favorites(src):!valid_body(src)))return 0;
    AcquireSRWLockExclusive(&store_lock);ensure_store();
    int ok=0;
    if(!store_readonly){
       store_copy(&staged,&combined,sizeof staged);
       unsigned char*p=which==1?staged.fav:staged.body;
       store_copy(p,src,n);staged.valid|=which;
       uint32_t crc=store_crc(p,n);if(which==1)staged.fav_crc=crc;else staged.body_crc=crc;
       if(save_combined(&staged)){store_copy(&combined,&staged,sizeof combined);ok=1;}
    }
    ReleaseSRWLockExclusive(&store_lock);return ok;
}
static int W fav_read(void*dst,DWORD n){return section_read(dst,n,1);}
static int W fav_write(const void*src,DWORD n){return section_write(src,n,1);}
static int W shape_read(void*dst,DWORD n){return section_read(dst,n,2);}
static int W shape_write(const void*src,DWORD n){return section_write(src,n,2);}
