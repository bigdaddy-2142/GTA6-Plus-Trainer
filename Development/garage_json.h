/* Version-locked native garage snapshot, serialized as independent JSON files.
 * Run only on the original garage's background read/write path.  The native
 * store remains authoritative for the in-menu spawn list.  No game pointers
 * or padding bytes are serialized; native part hashes retain full fidelity.
 */
#include "garage_slots.h"
#define GARAGE_SLOTS 100u
#define GARAGE_STRIDE 0x498u
#define GARAGE_JSON_CAP 8192u
static WCHAR garage_dir[1024],garage_path[1024],garage_temp[1024];
static unsigned garage_dir_length;
static uintptr_t garage_io_lock;
static unsigned char garage_snapshot[GARAGE_SLOTS*GARAGE_STRIDE];
static unsigned char garage_prior[GARAGE_SLOTS*GARAGE_STRIDE];
static unsigned char garage_seen[GARAGE_SLOTS];
/* The entire garage is committed atomically. This is necessary for a swap
 * crossing the original 16-slot boundary: no pair of independently written
 * files can make such a swap transactional. */
#define G100_MAGIC 0x30303147u /* G100 */
typedef struct {
 uint32_t magic,version,count,crc;
 unsigned char records[GARAGE_SLOTS*GARAGE_STRIDE];
} Garage100;
static Garage100 garage_disk;
static WCHAR garage_bin[1024],garage_bin_temp[1024];
static unsigned garage_loaded,garage_readonly;
static const WCHAR garage_bin_name[]={'\\','g','a','r','a','g','e','1','0','0','.','b','i','n',0};
static const WCHAR garage_bin_tmp[]={'\\','g','a','r','a','g','e','1','0','0','.','t','m','p',0};

static char garage_json[GARAGE_JSON_CAP];
static unsigned garage_pos;
extern BOOL W CreateDirectoryW(const WCHAR*,void*);
static const WCHAR garage_folder[]={'S','a','v','e','d',' ','V','e','h','i','c','l','e','s',0};
static void garage_paths(const WCHAR*dir,unsigned n){
    if(!n||n+40>=1024)return;
    set_path(garage_dir,dir,n,garage_folder);
    garage_dir_length=n+sizeof(garage_folder)/sizeof(WCHAR)-1;
    set_path(garage_bin,garage_dir,garage_dir_length,garage_bin_name);
    set_path(garage_bin_temp,garage_dir,garage_dir_length,garage_bin_tmp);
}
static void garage_slot_paths(unsigned slot){
    WCHAR filename[]={'\\','S','l','o','t','-','0','0','0','.','j','s','o','n',0};
    unsigned n=slot+1,j=6;
    if(n>=100)filename[j++]='0'+n/100;
    filename[j++]='0'+(n/10)%10;filename[j++]='0'+n%10;
    filename[j++]='.';filename[j++]='j';filename[j++]='s';filename[j++]='o';filename[j++]='n';filename[j]=0;
    set_path(garage_path,garage_dir,garage_dir_length,filename);
    filename[j-4]='t';filename[j-3]='m';filename[j-2]='p';filename[j-1]=0;
    set_path(garage_temp,garage_dir,garage_dir_length,filename);
}
static void gj_char(char c){if(garage_pos<GARAGE_JSON_CAP)garage_json[garage_pos++]=c;}
static void gj_text(const char*s){while(*s)gj_char(*s++);}
static void gj_uint(uint32_t v){
    char b[10];unsigned n=0;do{b[n++]='0'+v%10;v/=10;}while(v);
    while(n)gj_char(b[--n]);
}
static void gj_hexbyte(unsigned c){
    const char*digits="0123456789abcdef";
    gj_text("\\u00");gj_char(digits[(c>>4)&15]);gj_char(digits[c&15]);
}
/* Preserve well-formed UTF-8 and escape controls and malformed bytes. */
static unsigned gj_utf8(const unsigned char*s,unsigned n){
    unsigned c=s[0],k=c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:0;
    if(!k||k>n)return 0;
    for(unsigned i=1;i<k;i++)if((s[i]&0xc0)!=0x80)return 0;
    if((c==0xe0&&s[1]<0xa0)||(c==0xed&&s[1]>=0xa0)||(c==0xf0&&s[1]<0x90)||(c==0xf4&&s[1]>=0x90))return 0;
    return k;
}
static void gj_string(const unsigned char*s,unsigned max){
    gj_char('"');
    for(unsigned i=0;i<max&&s[i];i++){
       unsigned c=s[i];
       if(c=='"'||c=='\\'){gj_char('\\');gj_char((char)c);}
       else if(c<32||c==127)gj_hexbyte(c);
       else if(c<128)gj_char((char)c);
       else{unsigned k=gj_utf8(s+i,max-i);if(!k)gj_hexbyte(c);else{for(unsigned j=0;j<k;j++)gj_char((char)s[i+j]);i+=k-1;}}
    }
    gj_char('"');
}
static void gj_flag(unsigned c){gj_text(c?"true":"false");}
static void gj_field(const char*key,uint32_t v){gj_text(",\n  \"");gj_text(key);gj_text("\": ");gj_uint(v);}
/* Exact binary32 bits are the authoritative fields; decimal previews allow
 * humans to inspect tuning without any floating-point code in the loader. */
static void gj_float(uint32_t v){
    unsigned e=(v>>23)&255,m=(v&0x7fffff)|(e?0x800000:0);
    if(e==255||e>145){gj_text("null");return;}
    int shift=(int)e-150;uint64_t scaled=(uint64_t)m*1000000;
    if(e==0||shift<=-63)scaled=0;
    else if(shift<0)scaled=(scaled+(1ull<<(-shift-1)))>>-shift;
    else scaled<<=shift;
    if(v>>31)gj_char('-');
    gj_uint((uint32_t)(scaled/1000000));gj_char('.');
    unsigned frac=scaled%1000000;for(unsigned d=100000;d;d/=10)gj_char('0'+(frac/d)%10);
}
static void gj_float_field(const char*key,uint32_t v){
    gj_text(",\n  \"");gj_text(key);gj_text("\": ");gj_float(v);
    gj_text(",\n  \"");gj_text(key);gj_text("_bits\": ");gj_uint(v);
}
static unsigned garage_encode(const unsigned char*s,unsigned slot){
    unsigned count=rd32(s+0x68);if(s[0]!=1||count>256||!rd32(s+0x34))return 0;
    garage_pos=0;gj_text("{\n  \"schema\": \"gta6plus.vehicle.v1\"");gj_field("slot",slot+1);
    gj_text(",\n  \"name\": ");gj_string(s+1,48);
    gj_field("model_hash",rd32(s+0x34));gj_text(",\n  \"model_name\": ");gj_string(s+0x38,48);
    uint32_t kit=0,preset=0;
    uint32_t hashes[256];
    for(unsigned i=0;i<count;i++)hashes[i]=rd32(s+0x6c+4*i);
    if(garage_factory_decode(hashes,count,&kit,&preset)){
      gj_field("factory_kit",kit);gj_field("factory_preset",preset);
    }
    gj_text(",\n  \"installed_mod_hashes\": [");
    unsigned emitted=0;
    for(unsigned i=0;i<count;i++){
      uint32_t h=rd32(s+0x6c+4*i);
      if(!h||garage_metadata(h)||garage_tracker_hash(h))continue;
      if(emitted++)gj_text(", ");gj_uint(h);
    }
    gj_text("],\n  \"stock_mod_slots\": [");emitted=0;
    for(unsigned i=0;i<count;i++){
      uint32_t slotid=garage_marker_slot(rd32(s+0x6c+4*i));
      if(!slotid)continue;
      if(emitted++)gj_text(", ");gj_uint(slotid);
    }
    gj_text("],\n  \"plate\": ");gj_string(s+0x46c,9);
    gj_text(",\n  \"neon_enabled\": ");gj_flag(s[0x475]);
    gj_field("neon_rgb",rd32(s+0x478)&0xffffff);
    gj_text(",\n  \"wheel_snapshot_valid\": ");gj_flag(s[0x47c]);
    gj_float_field("wheel_size",rd32(s+0x480));
    gj_float_field("wheel_width",rd32(s+0x484));
    gj_float_field("wheel_spacing",rd32(s+0x488));
    gj_float_field("wheel_camber",rd32(s+0x48c));
    gj_text(",\n  \"ride_height_snapshot_valid\": ");gj_flag(s[0x490]);
    gj_float_field("ride_height_offset",rd32(s+0x494));
    gj_text("\n}\n");
    return garage_pos<GARAGE_JSON_CAP?garage_pos:0;
}
static int garage_equal(const unsigned char*a,const unsigned char*b){
    for(unsigned i=0;i<GARAGE_STRIDE;i++)if(a[i]!=b[i])return 0;
    return 1;
}
static int garage_write_file(unsigned n){
    HANDLE h=CreateFileW(garage_temp,0x40000000u,0,0,2,0x80,0);
    if(h==BAD_HANDLE)return 0;
    DWORD wrote=0;BOOL ok=WriteFile(h,garage_json,n,&wrote,0)&&wrote==n&&FlushFileBuffers(h);
    CloseHandle(h);
    if(!ok||!MoveFileExW(garage_temp,garage_path,9)){DeleteFileW(garage_temp);return 0;}
    return 1;
}
static int garage_valid_records(const unsigned char*slots){
 for(unsigned i=0;i<GARAGE_SLOTS;i++){
   const unsigned char*s=slots+i*GARAGE_STRIDE;
   if(s[0]>1||(s[0]&&(!rd32(s+0x34)||rd32(s+0x68)>256)))return 0;
   if(s[0]&&(s[48]||s[0x67]||s[0x474]))return 0;
 }
 return 1;
}
static int garage_save_disk(void){
 if(garage_readonly||!garage_valid_records(garage_snapshot))return 0;
 if(garage_loaded==2&&garage_disk.crc==store_crc(garage_snapshot,sizeof garage_snapshot)){
   unsigned i=0;for(;i<sizeof garage_snapshot;i++)if(garage_disk.records[i]!=garage_snapshot[i])break;
   if(i==sizeof garage_snapshot)return 1;
 }
 garage_disk.magic=G100_MAGIC;garage_disk.version=1;garage_disk.count=GARAGE_SLOTS;
 copy_bytes(garage_disk.records,garage_snapshot,sizeof garage_snapshot);
 garage_disk.crc=store_crc(garage_disk.records,sizeof garage_disk.records);
 HANDLE h=CreateFileW(garage_bin_temp,0x40000000u,0,0,2,0x80,0);
 if(h==BAD_HANDLE){garage_loaded=1;return 0;}
 DWORD wrote=0;BOOL ok=WriteFile(h,&garage_disk,sizeof garage_disk,&wrote,0)&&wrote==sizeof garage_disk&&FlushFileBuffers(h);
 CloseHandle(h);
 if(!ok||!MoveFileExW(garage_bin_temp,garage_bin,9)){DeleteFileW(garage_bin_temp);garage_loaded=1;return 0;}
 garage_loaded=2;return 1;
}
static int W garage_sync(unsigned char*slots,void*lock,int flush){
    int ok=0;
    if(!garage_dir_length||!slots||!lock)return 0;
    AcquireSRWLockExclusive(&garage_io_lock);
    if(!CreateDirectoryW(garage_dir,0)&&GetLastError()!=183){
       logline("WARNING: Saved Vehicles directory creation failed.");goto done;
    }
    if(flush<=0&&!garage_loaded&&!garage_readonly){
       int found=exact_read(garage_bin,&garage_disk,sizeof garage_disk);
       if(found==1&&garage_disk.magic==G100_MAGIC&&garage_disk.version==1&&garage_disk.count==GARAGE_SLOTS
        &&garage_disk.crc==store_crc(garage_disk.records,sizeof garage_disk.records)&&garage_valid_records(garage_disk.records)){
          AcquireSRWLockExclusive(lock);
          copy_bytes(slots,garage_disk.records,sizeof garage_disk.records);
          ReleaseSRWLockExclusive(lock);
          garage_loaded=2;
          logline("ACTIVE: expanded 100-slot garage loaded.");
       }else if(found!=0){
          garage_readonly=1;logline("WARNING: garage100.bin invalid; preserved. Garage changes disabled until recovery.");
       }else if(flush==0){garage_loaded=1;logline("ACTIVE: legacy 16-slot garage migrated in memory; 100 slots available.");}
    }
    if(!garage_loaded||garage_readonly)goto done;
    AcquireSRWLockExclusive(lock);
    copy_bytes(garage_snapshot,slots,sizeof garage_snapshot);
    ReleaseSRWLockExclusive(lock);
    if(flush>0&&!garage_save_disk()){
       logline("WARNING: expanded garage write failed; previous disk version retained; retry scheduled.");goto done;
    }
    unsigned failures=0,changed=0;
    for(unsigned i=0;i<GARAGE_SLOTS;i++){
       const unsigned char*s=garage_snapshot+i*GARAGE_STRIDE;
       unsigned char*previous=garage_prior+i*GARAGE_STRIDE;
       if(garage_seen[i]&&garage_equal(s,previous))continue;
       garage_slot_paths(i);
       if(s[0]){
          unsigned n=garage_encode(s,i);
          if(!n||!garage_write_file(n)){failures++;continue;}
          changed++;
       }else if(garage_seen[i]&&previous[0]){
          if(!DeleteFileW(garage_path)&&GetLastError()!=2&&GetLastError()!=3){failures++;continue;}
          changed++;
       }
       copy_bytes(previous,s,GARAGE_STRIDE);garage_seen[i]=1;
    }
    if(changed)logline("ACTIVE: Saved Vehicles JSON snapshots synchronized.");
    if(failures)logline("WARNING: Saved Vehicles JSON synchronization incomplete; expanded garage retained.");
    ok=1;
done:
    ReleaseSRWLockExclusive(&garage_io_lock);return ok;
}
