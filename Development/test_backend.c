/* Execute actual linked MS ABI wrappers in a mapped PE image with fake game natives. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <math.h>
#include <sys/mman.h>
#define W __attribute__((ms_abi))
#include "safety_symbols.h"
static unsigned char *m;
static unsigned checks,reads,sets,creates,clears,scans,updates,removes,blipchecks;
static bool live=true,bvalid=true,suppressed=false,badpos=false;
static double update_time;
static uint32_t rd32(const void*p){uint32_t x;memcpy(&x,p,4);return x;}
static uint16_t rd16(const void*p){uint16_t x;memcpy(&x,p,2);return x;}
static void stub(unsigned at,void*f){unsigned char code[]={0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};memcpy(code+2,&f,8);memcpy(m+at,code,sizeof code);}
static void map(const char*name){
 FILE*f=fopen(name,"rb");assert(f);unsigned char *raw=malloc(6000000);size_t n=fread(raw,1,6000000,f);fclose(f);
 m=mmap(0,0x600000,7,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(m!=MAP_FAILED);
 unsigned p=rd32(raw+60),opt=p+24,ofs=p+24+rd16(raw+p+20),cnt=rd16(raw+p+6);
 memcpy(m,raw,rd32(raw+opt+60));
 for(unsigned i=0;i<cnt;i++,ofs+=40){
   unsigned va=rd32(raw+ofs+12),rs=rd32(raw+ofs+16),off=rd32(raw+ofs+20);
   assert(off+rs<=n&&va+rs<=0x600000);memcpy(m+va,raw+off,rs);
 }
 free(raw);
}
typedef struct{uint64_t handle[2];uint32_t blip;uint8_t rest[20];} Record;
static unsigned char W exists(const void*a){checks++;assert(a&&((uint64_t*)a)[0]==123);return live;}
static float* W coords(float* out,const void*a){reads++;assert(a&&live);out[0]=badpos?NAN:100;out[1]=200;out[2]=300;return out;}
static void W set(uint32_t blip,const float*p){sets++;assert(blip==77&&p[0]==100&&p[1]==200&&p[2]==300);}
static uint32_t W create(const float*p,int style){creates++;assert(style==55&&p[0]==100&&p[1]==200&&p[2]==300);return 77;}
static unsigned char W suppress(void){return suppressed;}
static void W clear(void){clears++;memcpy(m+0x45e6f0,m+0x45e6e8,8);}
static void W scan(void){scans++;}
static void W update(double now){updates++;update_time=now;}
static unsigned char W blip_exists(int n){blipchecks++;assert(n==77);return bvalid;}
static void W remove_blip(uint32_t*p){removes++;assert(*p==77&&bvalid);*p=0;}
int main(int argc,char**argv){
 assert(argc==2);map(argv[1]);
 assert(!memcmp(m+0x49d100,"MBSAFE3!",8)&&*(double*)(m+scan_interval)==0.75);
 stub(0x04db80,exists);stub(0x04eb60,coords);stub(0x04e6f0,set);stub(0x04ce00,create);
 stub(0x151940,suppress);stub(0x1a9570,clear);stub(0x1abcb0,scan);stub(0x1a9a50,update);
 stub(0x04db30,blip_exists);stub(0x04eda0,remove_blip);
 void(W*refresh)(Record*)=(void*)(m+safe_update);
 uint32_t(W*add)(float*,int)=(void*)(m+safe_create);
 float*(W*candidate)(float*,void*)=(void*)(m+safe_candidate_coords);
 void(W*cycle)(double)=(void*)(m+safe_scan);
 void(W*retire)(uint32_t*)=(void*)(m+safe_remove);
 Record r={{123,456},77,{0}},zero={{0,0},77,{0}};
 refresh(&r);assert(checks==1&&reads==1&&sets==1);
 live=false;refresh(&r);assert(checks==2&&reads==1&&sets==1);refresh(&zero);assert(checks==2);
 live=true;badpos=true;refresh(&r);assert(checks==3&&reads==2&&sets==1);
 badpos=false;
 float p[3]={100,200,300};assert(add(p,55)==77&&creates==1);
 p[1]=INFINITY;assert(add(p,55)==0&&creates==1);
 assert(candidate(p,&r)==p&&p[0]==100&&p[1]==200&&p[2]==300);
 live=false;assert(candidate(p,&r)==p&&p[0]>1e8&&p[1]>1e8&&p[2]>1e8);
 live=true;badpos=true;assert(candidate(p,&r)==p&&p[0]>1e8);
 puts("PASS actual backend wrappers: live entity validation, null handle, stale entity, invalid coordinates, and coordinate creation.");
 uintptr_t begin=(uintptr_t)&r,end=begin+40;memcpy(m+0x45e6e8,&begin,8);memcpy(m+0x45e6f0,&end,8);
 m[0x41e9a4]=1;m[0x41ea7d]=0;suppressed=true;cycle(12);assert(clears==1&&!scans&&!updates);cycle(13);assert(clears==1&&!scans);
 suppressed=false;cycle(14);assert(scans==1&&updates==1&&update_time==14);
 m[0x41e9a4]=0;cycle(15);assert(scans==2&&updates==1);
 puts("PASS suppression gate: clear owned records before scanning; skip scan while suppressed; preserve allowed scanning.");
 uint32_t b=77;bvalid=false;retire(&b);assert(blipchecks==1&&!removes);
 bvalid=true;retire(&b);assert(blipchecks==2&&removes==1&&!b);
 retire(&b);assert(blipchecks==2&&removes==1);
 puts("PASS retirement: check current owned handle, one synchronous removal, skip empty/invalid handles.");
 return 0;
}
