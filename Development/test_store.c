#define _GNU_SOURCE
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <assert.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <pthread.h>
#define W
typedef void* HANDLE;
typedef uint32_t DWORD;
typedef int BOOL;
typedef uint16_t WCHAR;
#define BAD_HANDLE ((HANDLE)(intptr_t)-1)
static char root[512];
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static int fail_move,fail_flush,log_count;
static int fd(HANDLE h){return (int)(intptr_t)h;}
static void pathstr(char*out,const WCHAR*name){size_t i=0;for(;name[i];i++){assert(i<1023&&name[i]<128);out[i]=(char)name[i];}out[i]=0;}
static DWORD GetLastError(void){return errno==ENOENT?2:5;}
static HANDLE CreateFileW(const WCHAR*name,DWORD access,DWORD sharing,void*sec,DWORD create,DWORD attr,HANDLE templ){
 char path[1024];pathstr(path,name);int f=open(path,access==0x80000000u?O_RDONLY:O_WRONLY|O_CREAT|O_TRUNC,0600);return f<0?BAD_HANDLE:(HANDLE)(intptr_t)f;
}
static BOOL ReadFile(HANDLE h,void*p,DWORD n,DWORD*ret,void*ov){ssize_t got=read(fd(h),p,n);if(got<0)return 0;*ret=got;return 1;}
static BOOL WriteFile(HANDLE h,const void*p,DWORD n,DWORD*ret,void*ov){ssize_t got=write(fd(h),p,n);if(got<0)return 0;*ret=got;return 1;}
static BOOL GetFileSizeEx(HANDLE h,int64_t*sz){struct stat st;if(fstat(fd(h),&st))return 0;*sz=st.st_size;return 1;}
static BOOL CloseHandle(HANDLE h){return close(fd(h))==0;}
static BOOL FlushFileBuffers(HANDLE h){return !fail_flush&&!fsync(fd(h));}
static BOOL MoveFileExW(const WCHAR*a,const WCHAR*b,DWORD flags){
 char x[1024],y[1024];pathstr(x,a);pathstr(y,b);
 if(fail_move)return 0;
 if(!(flags&1)&&access(y,F_OK)==0)return 0;
 return rename(x,y)==0;
}
static void AcquireSRWLockExclusive(void*p){assert(!pthread_mutex_lock(&mutex));}
static void ReleaseSRWLockExclusive(void*p){assert(!pthread_mutex_unlock(&mutex));}
static uint32_t rd32(const void*p){uint32_t r;memcpy(&r,p,4);return r;}
static void copy_bytes(void*d,const void*s,size_t n){memcpy(d,s,n);}
static void logline(const char*s){log_count++;puts(s);}
#include "settings_store.h"
static void put32(void*p,uint32_t n){memcpy(p,&n,4);}
static void wrfile(const WCHAR*p,const void*data,size_t n){
 char path[1024];pathstr(path,p);FILE*f=fopen(path,"wb");assert(f&&fwrite(data,1,n,f)==n);fclose(f);
}
static int present(const WCHAR*p){char path[1024];pathstr(path,p);return !access(path,F_OK);}
static void restart(void){
 store_loaded=store_readonly=legacy_migrated=0;
 memset(&combined,0,sizeof combined);memset(&staged,0,sizeof staged);
}
static unsigned char a[FAVORITES_BYTES],b[BODY_BYTES],fout[FAVORITES_BYTES],bout[BODY_BYTES];
static void make_legacy(void){
 memset(a,0,sizeof a);memset(b,0,sizeof b);
 put32(a,0x36564146);put32(a+4,1);put32(a+8,2);put32(a+16,12);put32(a+24,99);
 put32(b,0x36504842);put32(b+4,1);put32(b+8,25);put32(b+8+44*4,(uint32_t)-31);
 wrfile(favpath,a,sizeof a);wrfile(bodypath,b,sizeof b);
}
static void* fav_loop(void*unused){for(int i=0;i<16;i++){put32(a+16,12+i);assert(fav_write(a,sizeof a));}return 0;}
static void* body_loop(void*unused){for(int i=0;i<16;i++){put32(b+8,30+i);assert(shape_write(b,sizeof b));}return 0;}
int main(void){
 strcpy(root,"/tmp/plus-store-test-XXXXXX");assert(mkdtemp(root));
 strcat(root,"/");WCHAR wide[1024]={0};for(unsigned i=0;i<strlen(root);i++)wide[i]=(unsigned char)root[i];
 store_paths(wide,strlen(root));make_legacy();
 fail_move=1;assert(fav_read(fout,sizeof fout)==sizeof fout&&!memcmp(fout,a,sizeof a));
 assert(!present(binpath)&&present(favpath)&&present(bodypath)); // failed migration leaves originals
 fail_move=0;restart();
 assert(shape_read(bout,sizeof bout)==sizeof bout&&!memcmp(bout,b,sizeof b));
 assert(fav_read(fout,sizeof fout)==sizeof fout&&!memcmp(fout,a,sizeof a));
 assert(present(binpath)&&!present(favpath)&&!present(bodypath)&&present(favbackup)&&present(bodybackup));
 puts("PASS migrate both legacy bins, preserving exact byte content and non-overwritten backups; failed rename retains originals.");
 // Reload from the single file, then independently update each section.
 restart();assert(fav_read(fout,sizeof fout)==sizeof fout&&!memcmp(fout,a,sizeof a));assert(shape_read(bout,sizeof bout)==sizeof bout&&!memcmp(bout,b,sizeof b));
 put32(b+8,45);assert(shape_write(b,sizeof b));restart();
 assert(fav_read(fout,sizeof fout)==sizeof fout&&!memcmp(fout,a,sizeof a));assert(shape_read(bout,sizeof bout)==sizeof bout&&!memcmp(bout,b,sizeof b));
 fail_flush=1;put32(a+16,55);assert(!fav_write(a,sizeof a));fail_flush=0;restart();
 assert(fav_read(fout,sizeof fout)==sizeof fout&&rd32(fout+16)==12);assert(shape_read(bout,sizeof bout)==sizeof bout&&!memcmp(bout,b,sizeof b));
 fail_move=1;assert(!fav_write(a,sizeof a));fail_move=0;restart();
 assert(fav_read(fout,sizeof fout)==sizeof fout&&rd32(fout+16)==12);
 puts("PASS atomic, flushed section updates; simulated failure does not lose the last committed data.");
 pthread_t t1,t2;assert(!pthread_create(&t1,NULL,fav_loop,NULL)&&!pthread_create(&t2,NULL,body_loop,NULL));
 pthread_join(t1,NULL);pthread_join(t2,NULL);restart();
 assert(fav_read(fout,sizeof fout)==sizeof fout&&rd32(fout+16)==27);
 assert(shape_read(bout,sizeof bout)==sizeof bout&&rd32(bout+8)==45);
 puts("PASS concurrent Favorites/Body Shape writers preserve both sections.");
 PlusStore corrupt=combined;corrupt.fav[16]^=1;wrfile(binpath,&corrupt,sizeof corrupt);
 restart();assert(fav_read(fout,sizeof fout)==-1&&store_readonly);
 assert(!fav_write(a,sizeof a)&&!shape_write(b,sizeof b));
 PlusStore disk;assert(exact_read(binpath,&disk,sizeof disk)==1&&!memcmp(&disk,&corrupt,sizeof disk));
 puts("PASS CRC-corrupted consolidated file is retained byte-for-byte; writes disabled.");
 puts("PASS all single-container persistence tests.");
 char p[1024];const WCHAR*paths[]={binpath,bintemp,favpath,bodypath,favbackup,bodybackup};
 for(int i=0;i<6;i++){pathstr(p,paths[i]);unlink(p);}root[strlen(root)-1]=0;rmdir(root);
 return 0;
}
