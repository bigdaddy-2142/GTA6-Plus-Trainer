#ifndef PLUS_ENGINE_H
#define PLUS_ENGINE_H
#include <stdint.h>
#include <stddef.h>
#include "patches.h"
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static void copy_bytes(void *dst,const void *src,size_t n){unsigned char *d=dst;const unsigned char*s=src;for(size_t i=0;i<n;i++)d[i]=s[i];}
static int same_bytes(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;for(size_t i=0;i<n;i++)if(x[i]!=y[i])return 0;return 1;}
static uint16_t rd16(const void *p){const unsigned char *b=p;return (uint16_t)(b[0]|(b[1]<<8));}
static uint32_t rd32(const void *p){const unsigned char *b=p;return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);}
static void wr32(void *p,uint32_t v){unsigned char*b=p;for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(v>>(8*i));}
static uint64_t hash_text(const unsigned char *base){uint64_t h=14695981039346656037ULL;for(size_t i=0x1000;i<TEXT_END;i++){h^=base[i];h*=1099511628211ULL;}return h;}
static int exact_header(const unsigned char *b){
    if(rd16(b)!=0x5a4d)return 0;
    unsigned n=rd32(b+60);
    if(n>0x300||rd32(b+n)!=0x4550||rd16(b+n+4)!=0x8664||rd16(b+n+6)!=7||rd16(b+n+24)!=0x20b)return 0;
    return rd32(b+n+24+56)==IMAGE_SIZE&&rd32(b+n+24+16)==ENTRY_RVA;
}
static int ready_to_patch(const unsigned char*m){
    // Trainer's original renderer/registry initialization flags and static page vector array.
    if(m[0x1997ad5]||m[0x1997ad6]||rd32(m+0x1a355e8))return 0;
    for(unsigned i=0;i<24;i++)if(m[0x1b919d0+i])return 0;
    return 1;
}
static int expected_patches(const unsigned char *m){
    for(unsigned i=0;i<COUNT(patches);i++)
       if(!same_bytes(m+patches[i].rva,patches[i].expected,patches[i].size))return 0;
    return 1;
}
static int displacement(uint32_t value,int sign,int64_t delta,uint32_t *out){
    int64_t result=(int64_t)(int32_t)value+sign*delta;
    if(result<INT32_MIN||result>INT32_MAX)return 0;
    *out=(uint32_t)(int32_t)result;return 1;
}
static int prepare_addon(unsigned char *ext,const unsigned char *payload,int64_t delta){
    copy_bytes(ext,payload,EXT_SIZE);
    for(unsigned i=0;i<COUNT(addon_fix);i++){
        unsigned char *at=ext+addon_fix[i].off;uint32_t d;
        if(!displacement(rd32(at),addon_fix[i].sign,delta,&d))return 0;
        wr32(at,d);
    }
    return 1;
}
// Stage all replacement bytes separately before touching the target module.
static unsigned char prepared[COUNT(patches)][176];
static int prepare_native(int64_t delta){
    for(unsigned i=0;i<COUNT(patches);i++)copy_bytes(prepared[i],patches[i].newbytes,patches[i].size);
    for(unsigned j=0;j<COUNT(native_fix);j++){
        unsigned i=0;while(i<COUNT(patches)&&!(native_fix[j].off>=patches[i].rva&&native_fix[j].off+4<=patches[i].rva+patches[i].size))i++;
        if(i==COUNT(patches))return 0;
        unsigned char *at=prepared[i]+native_fix[j].off-patches[i].rva;uint32_t d;
        if(!displacement(rd32(at),native_fix[j].sign,delta,&d))return 0;
        wr32(at,d);
    }return 1;
}
static void write_patches(unsigned char *m){
    for(unsigned i=0;i<COUNT(patches);i++)copy_bytes(m+patches[i].rva,prepared[i],patches[i].size);
}
#endif
