#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#define W
typedef uint16_t WCHAR;
typedef uint32_t DWORD;
typedef int BOOL;
typedef void* HANDLE;
#define BAD_HANDLE ((HANDLE)(intptr_t)-1)
static int fail_write,fail_move,lock_depth,logs;
static int code;
static void pathstr(char*out,const WCHAR*path){while(*path){*out++=*path=='\\'?'/':(char)*path;path++;}*out=0;}
static void set_path(WCHAR*d,const WCHAR*base,DWORD n,const WCHAR*s){for(unsigned i=0;i<n;i++)d[i]=base[i];while((* (d+n++)=*s++));}
static DWORD GetLastError(void){return code;}
static HANDLE CreateFileW(const WCHAR*p,DWORD a,DWORD b,void*c,DWORD d,DWORD e,HANDLE h){char s[1024];pathstr(s,p);int f=open(s,O_CREAT|O_TRUNC|O_WRONLY,0600);return f<0?BAD_HANDLE:(HANDLE)(intptr_t)f;}
static BOOL WriteFile(HANDLE h,const void*p,DWORD n,DWORD*ret,void*ov){if(fail_write)return 0;ssize_t k=write((int)(intptr_t)h,p,n);*ret=k;return k>=0;}
static BOOL FlushFileBuffers(HANDLE h){return fsync((int)(intptr_t)h)==0;}
static BOOL CloseHandle(HANDLE h){return close((int)(intptr_t)h)==0;}
static BOOL MoveFileExW(const WCHAR*a,const WCHAR*b,DWORD flag){char x[1024],y[1024];pathstr(x,a);pathstr(y,b);if(fail_move)return 0;return rename(x,y)==0;}
static BOOL DeleteFileW(const WCHAR*p){char s[1024];pathstr(s,p);if(!unlink(s))return 1;code=errno==ENOENT?2:5;return 0;}
static BOOL CreateDirectoryW(const WCHAR*p,void*sec){char s[1024];pathstr(s,p);if(!mkdir(s,0700))return 1;code=errno==EEXIST?183:5;return 0;}
static void AcquireSRWLockExclusive(void*p){assert(lock_depth<2);lock_depth++;}
static void ReleaseSRWLockExclusive(void*p){assert(lock_depth);lock_depth--;}
static uint32_t rd32(const void*p){uint32_t v;memcpy(&v,p,4);return v;}
static void copy_bytes(void*d,const void*s,size_t n){memcpy(d,s,n);}
static void logline(const char*s){logs++;puts(s);}
static uint32_t store_crc(const unsigned char*p,DWORD n){uint32_t h=~0u;while(n--){h^=*p++;for(unsigned b=0;b<8;b++)h=(h>>1)^(0xedb88320u&-(h&1u));}return ~h;}
static int exact_read(const WCHAR*p,void*d,DWORD n){char s[1024];pathstr(s,p);FILE*f=fopen(s,"rb");if(!f)return errno==ENOENT?0:-1;size_t got=fread(d,1,n,f);int extra=fgetc(f);fclose(f);return got==n&&extra==EOF?1:-1;}
#include "garage_json.h"
static unsigned char slots[GARAGE_SLOTS*GARAGE_STRIDE];
static void put32(unsigned char*p,uint32_t n){memcpy(p,&n,4);}
static void make_record(unsigned char*s,unsigned count){
 s[0]=1;memcpy(s+1,"Test \"build\" \\ \xe2\x98\x83",19);
 put32(s+0x34,0xf1234567);memcpy(s+0x38,"Police car",10);
 put32(s+0x68,count);for(unsigned i=0;i<count&&i<256;i++)put32(s+0x6c+4*i,0xffffffffu-i);
 memcpy(s+0x46c,"AB123456",8);s[0x475]=1;put32(s+0x478,0x123456);
 s[0x47c]=1;put32(s+0x480,0x3fc00000);put32(s+0x484,0x3f800000);
 put32(s+0x488,0x3e800000);put32(s+0x48c,0xbf000000);s[0x490]=1;put32(s+0x494,0xbe800000);
}
static int exists(unsigned i){garage_slot_paths(i);char s[1024];pathstr(s,garage_path);return access(s,F_OK)==0;}
static void sample(void){unsigned n=garage_encode(slots,0);assert(n>3000&&n<8192);FILE*f=fopen("garage-sample.json","wb");assert(f);assert(fwrite(garage_json,1,n,f)==n);fclose(f);}
int main(void){
 char root[]="/tmp/plus-garage-XXXXXX";assert(mkdtemp(root));WCHAR wide[1024]={0};
 unsigned n=strlen(root);for(unsigned i=0;i<n;i++)wide[i]=root[i];wide[n++]='/';garage_paths(wide,n);
 make_record(slots,256);make_record(slots+15*GARAGE_STRIDE,0);make_record(slots+99*GARAGE_STRIDE,2);sample();
 unsigned char meta[GARAGE_STRIDE]={0};make_record(meta,12);
 for(unsigned i=0;i<8;i++)put32(meta+0x7c+4*i,garage_factory_word(i,0x12345678,0x87654321));
 put32(meta+0x6c,G_STOCK_BASE);put32(meta+0x70,0x24532939);put32(meta+0x74,0xf1234567);put32(meta+0x78,G_STOCK_BASE+2);
 unsigned mn=garage_encode(meta,4);assert(mn);garage_json[mn]=0;
 char expected[256];snprintf(expected,sizeof expected,"\"stock_mod_slots\": [%u, %u]",G_SLOT_MASK,garage_stock_slots[2]);
 assert(strstr(garage_json,expected));
 snprintf(expected,sizeof expected,"\"installed_mod_hashes\": [%u]",0xf1234567u);assert(strstr(garage_json,expected));
 assert(strstr(garage_json,"\"factory_kit\": 305419896")&&strstr(garage_json,"\"factory_preset\": 2271560481"));
 FILE *mf=fopen("garage-stock-sample.json","wb");assert(mf&&fwrite(garage_json,1,mn,mf)==mn);fclose(mf);
 puts("PASS JSON separates stock livery-mask and tint slots from installed hashes and excludes tracker.");
 garage_sync(slots,&n,0);assert(exists(0)&&exists(15)&&exists(99)&&!exists(1)&&!lock_depth);
 unsigned old=logs;garage_sync(slots,&n,1);assert(logs==old);
 puts("PASS 256-part snapshot, empty slot skipped, 16th and 100th slots, stable repeat.");
 // Failed replacement leaves the previous version intact, then retries.
 slots[1]='U';fail_move=1;garage_sync(slots,&n,1);assert(exists(0)&&garage_prior[1]=='T');fail_move=0;
 garage_sync(slots,&n,1);assert(garage_prior[1]=='U');
 slots[1]='Z';fail_write=1;garage_sync(slots,&n,1);assert(garage_prior[1]=='U');fail_write=0;
 garage_sync(slots,&n,1);assert(garage_prior[1]=='Z');
 puts("PASS atomic write failures preserve previous snapshot and retry.");
 // Invalid mod count must never replace existing JSON.
 put32(slots+0x68,257);garage_sync(slots,&n,1);assert(rd32(garage_prior+0x68)==256);
 put32(slots+0x68,256);memset(slots,0,GARAGE_STRIDE);garage_sync(slots,&n,1);assert(!exists(0)&&exists(15));
 // Fresh process with an empty native garage does not delete an orphan backup.
 memset(garage_seen,0,sizeof garage_seen);garage_loaded=0;memset(slots,0,sizeof slots);
 assert(garage_sync(slots,&n,-1)&&slots[15*GARAGE_STRIDE]==1&&slots[99*GARAGE_STRIDE]==1&&exists(15));
 // Reload complete canonical store, including a cross-boundary swap.
 unsigned char t[GARAGE_STRIDE];memcpy(t,slots+15*GARAGE_STRIDE,sizeof t);
 memcpy(slots+15*GARAGE_STRIDE,slots+99*GARAGE_STRIDE,sizeof t);memcpy(slots+99*GARAGE_STRIDE,t,sizeof t);
 assert(garage_sync(slots,&n,1));garage_loaded=0;memset(slots,0,sizeof slots);
 assert(garage_sync(slots,&n,-1)&&rd32(slots+15*GARAGE_STRIDE+0x68)==2&&rd32(slots+99*GARAGE_STRIDE+0x68)==0);
 puts("PASS cross-boundary reorder persisted, slot 100 reloaded even without legacy INI.");
 // Rename only the persisted name field; verify both canonical binary and
 // JSON mirror update and the remaining native snapshot stays byte-identical.
 unsigned char *last=slots+99*GARAGE_STRIDE;
 unsigned char prior[GARAGE_STRIDE];memcpy(prior,last,sizeof prior);
 memset(last+1,0,48);memcpy(last+1,"Renamed slot 100",16);
 assert(garage_sync(slots,&n,1));garage_slot_paths(99);
 char json_path[1024];pathstr(json_path,garage_path);
 FILE*changed=fopen(json_path,"rb");assert(changed);char contents[8192];
 size_t bytes=fread(contents,1,sizeof contents-1,changed);fclose(changed);contents[bytes]=0;
 assert(strstr(contents,"\"name\": \"Renamed slot 100\""));
 garage_loaded=0;memset(slots,0,sizeof slots);assert(garage_sync(slots,&n,-1));
 assert(last[0]==prior[0]&&!strcmp((char*)last+1,"Renamed slot 100")&&!memcmp(last+49,prior+49,GARAGE_STRIDE-49));
 puts("PASS renamed slot 100 persists across restart in canonical binary and JSON, other bytes unchanged.");
 puts("PASS invalid count refused, deleted slot removed, startup preserves orphan backup.");
 char corrupt_path[1024];pathstr(corrupt_path,garage_bin);
 FILE*bad=fopen(corrupt_path,"r+b");assert(bad&&fseek(bad,100,SEEK_SET)==0);int oldbyte=fgetc(bad);assert(oldbyte>=0);assert(fseek(bad,100,SEEK_SET)==0&&fputc(oldbyte^0x80,bad)>=0);fclose(bad);
 garage_loaded=0;assert(!garage_sync(slots,&n,0)&&garage_readonly);assert(!garage_sync(slots,&n,1));
 bad=fopen(corrupt_path,"rb");assert(bad&&fseek(bad,100,SEEK_SET)==0&&fgetc(bad)==(oldbyte^0x80));fclose(bad);
 puts("PASS corrupted garage100.bin preserved, native writes refused.");
 garage_slot_paths(15);assert(DeleteFileW(garage_path));garage_slot_paths(99);assert(DeleteFileW(garage_path));assert(DeleteFileW(garage_bin));char path[1024];pathstr(path,garage_dir);rmdir(path);rmdir(root);
 return 0;
}
