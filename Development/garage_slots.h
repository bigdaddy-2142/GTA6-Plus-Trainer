#ifndef PLUS_GARAGE_SLOTS_H
#define PLUS_GARAGE_SLOTS_H
/* Stable private record tokens. These are serialization metadata, never native
 * game modification hashes. Keep the mapping append-only. */
#define G_STOCK_BASE 0xf4e78c00u
#define G_SLOT_MASK 0x46268feeu
#define G_SLOT_LIVERY 0x805d8f10u
#define G_SLOT_TRACKER 0x8c570222u
static const uint32_t garage_stock_slots[]={
  G_SLOT_MASK,G_SLOT_LIVERY,
  0x312aab15u,0x75139cd6u,0x8148c386u,0x84fc20a8u,0x8fa5bfc6u,0x55ec5a10u,0x1ead7c99u,
  0x673756c7u,0x607f6345u,0x3125cf57u,0x12b3c14cu,0x22c10b34u,0x24cff432u,0x2b768e01u,0x32e44efbu,
  0x39cb466bu,0x5247aae2u,0x5461695bu,0x62193769u,0x6efc5677u,0x7fb0f9ccu,0x97b2584cu,0xa8729566u
};
#define G_STOCK_COUNT (sizeof(garage_stock_slots)/sizeof(garage_stock_slots[0]))
static inline uint32_t garage_marker_slot(uint32_t h){
 return h-G_STOCK_BASE<G_STOCK_COUNT?garage_stock_slots[h-G_STOCK_BASE]:0;
}
static inline int garage_tracker_hash(uint32_t h){
 return h==0x24532939u||h==0x2ad1965bu||h==0x2650b00fu||h==0xac17b5f3u||
        h==0x8bc8be8du||h==0x3a402c7eu||h==0xbcd8a25fu||h==0x2147f71cu||h==0x6cfddd3eu;
}

/* Factory-state metadata in the legacy native garage record. Eight distinct
 * byte-indexed tokens preserve all 64 bits, with no raw preset/kit hash ever
 * mistaken for a shop item. The JSON has dedicated factory fields instead. */
#define G_FACTORY_BASE 0xf5d92000u
#define G_FACTORY_COUNT 8u
static inline int garage_factory_token(uint32_t h){
 return h-G_FACTORY_BASE<0x800u;
}
static inline uint32_t garage_factory_word(unsigned i,uint32_t kit,uint32_t preset){
 return G_FACTORY_BASE+(i<<8)+(((i<4?kit:preset)>>((i&3)*8))&255u);
}
static inline int garage_factory_decode(const uint32_t *items,unsigned n,uint32_t *kit,uint32_t *preset){
 uint32_t a=0,b=0,seen=0;
 *kit=*preset=0;
 for(unsigned i=0;i<n;i++){
   uint32_t h=items[i];if(!garage_factory_token(h))continue;
   unsigned k=(h-G_FACTORY_BASE)>>8;
   if(seen&(1u<<k))return 0;
   seen|=1u<<k;
   if(k<4)a|=(h&255u)<<(k*8);else b|=(h&255u)<<((k-4)*8);
 }
 if(seen!=255||!a||a==0xffffffffu||b==0xffffffffu)return 0;
 *kit=a;*preset=b;return 1;
}
static inline int garage_metadata(uint32_t h){return garage_marker_slot(h)||garage_factory_token(h);}
#endif
