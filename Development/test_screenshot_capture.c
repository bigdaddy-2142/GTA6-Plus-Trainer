#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
typedef void* HANDLE;
typedef uint32_t DWORD;
typedef uint16_t WCHAR;
typedef int BOOL;
#define W
#define BAD_HANDLE ((HANDLE)(intptr_t)-1)
static void set_path(WCHAR*d,const WCHAR*s,DWORD n,const WCHAR*f){memcpy(d,s,n*2);for(unsigned i=0;;i++){d[n+i]=f[i];if(!f[i])break;}}
static unsigned char file[54+64*48*4];
static unsigned pos,creates,deletes,files,threads,err,logs;
static int focused=1,key_down,blt_ok=1,flush_ok=1,write_ok=1;
static HANDLE GetModuleHandleW(const WCHAR*p){(void)p;return 0;}
static HANDLE LoadLibraryW(const WCHAR*p){(void)p;return 0;}
static void* GetProcAddress(HANDLE h,const char*s){(void)h;(void)s;return 0;}
static BOOL CreateDirectoryW(const WCHAR*p,void*x){assert(p[0]&&x==0);return 1;}
static DWORD GetLastError(void){return err;}
static HANDLE CreateFileW(const WCHAR*p,DWORD a,DWORD sh,void*s,DWORD c,DWORD f,HANDLE t){
 assert(a==0x40000000u&&!sh&&!s&&c==1&&f==0x80&&!t&&p[0]);
 size_t n=0;while(p[n])n++;assert(n>4&&p[n-4]=='.'&&p[n-3]=='b'&&p[n-2]=='m'&&p[n-1]=='p');
 pos=0;creates++;return (HANDLE)7;
}
static BOOL WriteFile(HANDLE h,const void*p,DWORD bytes,DWORD*n,void*o){
 assert(h==(HANDLE)7&&!o&&pos+bytes<=sizeof file);if(!write_ok){*n=0;return 0;}
 memcpy(file+pos,p,bytes);pos+=bytes;*n=bytes;return 1;
}
static BOOL FlushFileBuffers(HANDLE h){assert(h==(HANDLE)7);files++;return 1;}
static BOOL CloseHandle(HANDLE h){assert(h==(HANDLE)7||h==(HANDLE)9);return 1;}
static BOOL DeleteFileW(const WCHAR*p){assert(p[0]);deletes++;return 1;}
static HANDLE CreateThread(void*a,size_t b,DWORD(*fn)(void*),void*arg,DWORD f,DWORD*i){
 assert(!a&&!b&&!f&&!i);threads++;fn(arg);return (HANDLE)9;
}
static void logline(const char*s){assert(strstr(s,"[PlusScreenshot]"));logs++;}
#include "screenshot_capture.h"
DWORD GetCurrentProcessId(void){return 88;}
void GetLocalTime(ShotTime*t){*t=(ShotTime){2026,12,4,31,1,2,3,456};}
static HANDLE foreground(void){return focused?(HANDLE)1:(HANDLE)2;}
static DWORD window_pid(HANDLE h,DWORD*p){*p=h==(HANDLE)1?88:99;return 1;}
static short key(int vk){assert(vk==0x2c||vk==0x7b);return key_down?0x8000:0;}
static BOOL rect(HANDLE h,ShotRect*r){assert(h==(HANDLE)1);*r=(ShotRect){0,0,64,48};return 1;}
static BOOL screen(HANDLE h,ShotPoint*p){assert(h==(HANDLE)1);*p=(ShotPoint){10,20};return 1;}
static int metric(int i){return i==76||i==77?0:1024;}
static HANDLE dc(HANDLE h){assert(!h);return (HANDLE)3;}
static int release(HANDLE h,HANDLE d){assert(!h&&d==(HANDLE)3);return 1;}
static HANDLE compatible(HANDLE h){assert(h==(HANDLE)3);return (HANDLE)4;}
static unsigned char pixels[64*48*4];
static unsigned read32(const void*p){unsigned x;memcpy(&x,p,4);return x;}
static HANDLE dib(HANDLE h,const void*info,DWORD u,void**p,HANDLE s,DWORD off){
 assert(h==(HANDLE)3&&!u&&!s&&!off&&read32(info)==40&&read32((char*)info+4)==64&&read32((char*)info+8)==(uint32_t)-48);
 memset(pixels,0x5a,sizeof pixels);*p=pixels;return (HANDLE)5;
}
static HANDLE select_obj(HANDLE h,HANDLE b){assert(h==(HANDLE)4&&(b==(HANDLE)5||b==(HANDLE)6));return b==(HANDLE)5?(HANDLE)6:(HANDLE)5;}
static BOOL blt(HANDLE h,int x,int y,int w,int z,HANDLE src,int sx,int sy,DWORD flags){
 assert(h==(HANDLE)4&&!x&&!y&&w==64&&z==48&&src==(HANDLE)3&&sx==10&&sy==20&&flags==0x40cc0020u);return blt_ok;
}
static BOOL delete_obj(HANDLE h){assert(h==(HANDLE)5);return 1;}
static BOOL delete_dc(HANDLE h){assert(h==(HANDLE)4);return 1;}
static BOOL flush(void){return flush_ok;}
int main(void){
 WCHAR dir[]={'X',':','\\',0};shot_paths(dir,3);
 shot_resolved=1;shot_foreground=foreground;shot_pid=window_pid;shot_key=key;shot_rect=rect;shot_screen=screen;shot_metric=metric;
 shot_dc=dc;shot_release=release;shot_compatible=compatible;shot_dib=dib;shot_select=select_obj;shot_blt=blt;shot_delete=delete_obj;shot_delete_dc=delete_dc;shot_flush=flush;
 shot_poll(0);key_down=1;shot_poll(0x2c);assert(!threads); // enable while pressed: no phantom shot
 key_down=0;shot_poll(0x2c);key_down=1;shot_poll(0x2c);assert(threads==1&&files==1&&creates==1&&pos==sizeof file&&logs==1&&!shot_busy);
 assert(file[0]=='B'&&file[1]=='M'&&read32(file+2)==sizeof file&&read32(file+10)==54&&read32(file+18)==64&&read32(file+22)==(uint32_t)-48&&!memcmp(file+54,pixels,sizeof pixels));
 shot_poll(0x2c);assert(threads==1); // no repeat while held
 focused=0;key_down=0;shot_poll(0x2c);key_down=1;shot_poll(0x2c);assert(threads==1);
 focused=1;shot_poll(0x2c);assert(threads==1);
 key_down=0;shot_poll(0x7b);key_down=1;shot_poll(0x7b);assert(threads==2&&files==2);
 key_down=0;shot_poll(0x7b);blt_ok=0;key_down=1;shot_poll(0x7b);assert(threads==3&&files==2&&creates==2&&!shot_busy);
 key_down=0;shot_poll(0x7b);blt_ok=1;write_ok=0;key_down=1;shot_poll(0x7b);assert(threads==4&&creates==3&&deletes==1&&!shot_busy);
 shot_poll(0);key_down=0;shot_poll(0);key_down=1;shot_poll(0);assert(threads==4);
 puts("PASS screenshot hotkey edge/debounce, enable and hotkey change, foreground-process restriction, worker capture and BMP header/pixels, failed capture and partial-file cleanup.");
}
