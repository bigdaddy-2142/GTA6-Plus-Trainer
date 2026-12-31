#include "garage_slots.h"
#define U32(r) (*(U*)(m+(r)))
#define U64(r) (*(Q*)(m+(r)))
static U g_parts[512],g_actions[512],g_slots[512],g_preloads[512],g_base[512];
static int g_n,g_base_n,g_fit_n,g_remove_n,g_preload_n,g_preset_n,g_delete_n,g_notices,g_readfail,g_tracker_stuck,g_reject_once,g_mask_on_tint,g_factory_fail,g_mutate_capture,g_paint_block,g_paint_never;
static U g_kit,g_preset,g_want_kit,g_want_preset;
static Q g_time,g_vehicle;
static int W g_snapshot(Q v,U*out,int cap){
 assert(v==g_vehicle&&cap==512);
 if(g_readfail)return -1;
 memcpy(out,g_parts,g_n*4);
 if(g_mutate_capture)g_parts[0]++;
 return g_n;
}
static U W g_slot(U h){return h<512?g_slots[h]:0;}
static unsigned char W g_filter(U h){return h==499||!h;}
static bool W g_pending_fn(Q v,U*a,U*b){assert(v==g_vehicle);return false;}
static int g_has(U h){for(int i=0;i<g_n;i++)if(g_parts[i]==h)return 1;return 0;}
static void g_rm(U h){
 if(h==305&&g_tracker_stuck)return;
 for(int i=0;i<g_n;i++)if(g_parts[i]==h){
    memmove(g_parts+i,g_parts+i+1,(g_n-i-1)*4);g_n--;return;
 }
}
static void g_fit(U h){
 if(g_reject_once==h){g_reject_once=0;return;}
 if(h==310&&(g_paint_never||(g_paint_block&&g_has(311))))return;
 for(int i=0;i<g_n;i++)if(g_slot(h)&&g_slot(g_parts[i])==g_slot(h)&&g_parts[i]!=h){g_rm(g_parts[i]);i--;}
 if(!g_has(h))g_parts[g_n++]=h;
 if(g_mask_on_tint&&h==301&&!g_has(304))g_parts[g_n++]=304;
}
static unsigned char W g_handle(Q v,Q*out){assert(v==g_vehicle);out[0]=v;out[1]=1;return 1;}
static void W g_ctx_init(Q*c){memset(c,0,320);}
static void W g_ctx_handle(Q*c,Q*h){assert(h[0]==g_vehicle&&h[1]==1);c[4]=h[0];}
static void W g_ctx_u32(Q*c,U h){if(!c[6])c[6]=h;else c[7]=h;}
static Q W g_component(Q v,int id){assert(v==g_vehicle&&id==0x1e);return (Q)t_comp;}
static bool W g_owner(Q c,Q v){return c==(Q)t_comp&&v==g_vehicle;}
static bool W g_readmem(Q p,void*d,Q sz){
 if(g_factory_fail)return false;
 assert(p==(Q)t_comp+0x2e0&&sz==8);((U*)d)[0]=g_kit;((U*)d)[1]=g_preset;return true;
}
static void W g_notice(int kind,const char*s,...){assert(kind==2&&s);g_notices++;}
static unsigned char W g_invoke(Q*c,Q hash){
 U h=(U)c[6];assert(!garage_metadata(h));
 if(!c[4]){
   if(hash==0xac7e989ca0303b7aULL){c[36]=g_slot(h);return 1;}
   assert(hash==0x813bb26fb97959b2ULL&&g_slot(h)&&g_slot(h)!=G_SLOT_TRACKER&&h!=499);
   g_preloads[g_preload_n++]=h;return 1;
 }
 assert(c[4]==g_vehicle);
 if(hash==0x6641a3e95c5a9bcfULL){
    assert(h==g_want_preset);g_preset_n++;g_kit=g_want_kit;g_preset=g_want_preset;
    memcpy(g_parts,g_base,g_base_n*4);g_n=g_base_n;return 1;
 }
 if(hash==0xf8d9720ab9633c40ULL){assert(g_slot(h)&&g_slot(h)!=G_SLOT_TRACKER&&h!=499&&!c[7]);g_actions[g_fit_n++]=h;g_fit(h);return 1;}
 if(hash==0xbaf45734dd937c4eULL){g_remove_n++;g_rm(h);return 1;}
 if(hash==0x18df83e9a16b15f6ULL){g_delete_n++;return 1;}
 assert(hash==0x5f92584040affa8bULL);c[36]=0;
 for(int i=g_n-1;i>=0;i--)if(g_slot(g_parts[i])==h){c[36]=g_parts[i];break;}
 return 1;
}
static unsigned char(W*g_step)(Q,Q,U);
static int g_run(U n,int limit){
 for(int i=0;i<limit;i++){
   g_time+=20;
   int a=g_fit_n,r=g_remove_n,p=g_preload_n;
   int ret=g_step(g_vehicle,g_time,n);
   assert(g_fit_n-a<=6&&g_remove_n-r<=4&&g_preload_n-p<=12);
   if(ret)return 1;
   if(!U32(0x1983b5c))return -1;
 }
 return 0;
}
static void g_begin(void){
 g_n=g_base_n=g_fit_n=g_remove_n=g_preload_n=g_preset_n=g_delete_n=g_notices=0;
 g_readfail=g_tracker_stuck=g_reject_once=g_mask_on_tint=g_factory_fail=g_mutate_capture=g_paint_block=g_paint_never=0;
 g_kit=0x12345678;g_preset=0x87654321;g_want_kit=0xABCDEF01;g_want_preset=0x10203040;
 g_time=0;U64(0x1983b80)++;
 U32(0x1983b5c)=3;U32(0x1983b88)=U32(0x1983b8c)=U32(0x1983b90)=0;
 U32(0x2376400)=0;U32(0x14baa68)=~0u;U32(0x2376b84)=0;
}
static int g_meta(U*record,U kit,U preset){
 for(unsigned i=0;i<8;i++)record[i]=garage_factory_word(i,kit,preset);
 return 8;
}
static void garage_restore_test(void){
 int(W*capture)(Q,U*,int)=(void*)(extra+ADD_garage_capture);
 g_step=(void*)(extra+ADD_garage_restore_step);
 stub(0x578390,g_snapshot);stub(0x5810e0,g_slot);stub(0x1b01d0,g_filter);
 stub(0x57add0,g_handle);stub(0x2a13a0,g_ctx_init);stub(0x2a1120,g_ctx_handle);stub(0x2a1150,g_ctx_u32);stub(0x2a0aa0,g_invoke);
 stub(0x57c900,g_pending_fn);stub(0x2aa5c0,t_logmsg);stub(0x19ac10,g_component);stub(0x49c710,g_owner);stub(0x16e50,g_readmem);stub(0x1b9530,g_notice);
 g_vehicle=(Q)t_car;
 for(int i=1;i<300;i++)g_slots[i]=0x10000000u+i;
 g_slots[300]=G_SLOT_LIVERY;g_slots[301]=0x84fc20a8;g_slots[302]=0x673756c7;g_slots[303]=0x75139cd6;g_slots[304]=G_SLOT_MASK;g_slots[305]=G_SLOT_TRACKER;g_slots[306]=G_SLOT_MASK;g_slots[307]=G_SLOT_LIVERY;
 g_slots[308]=0xd418625e;g_slots[309]=0x10000001u;g_slots[310]=g_slots[311]=0xfdb508cbu;
 g_begin();
 for(int i=1;i<=120;i++)g_parts[g_n++]=i;
 g_parts[g_n++]=307;g_parts[g_n++]=300;g_parts[g_n++]=301;g_parts[g_n++]=305;g_parts[g_n++]=499;
 U out[256],k,p;
 int nc=capture(g_vehicle,out,256);
 assert(nc>120&&nc<=256&&garage_factory_decode(out,nc,&k,&p)&&k==g_kit&&p==g_preset);
 assert(out[8]==G_STOCK_BASE&&out[9]==300);
 for(int i=0;i<nc;i++)assert(out[i]!=305&&out[i]!=307&&out[i]!=499);
 puts("PASS coherent factory kit/preset + all installed parts, explicit stock livery mask, stale same-slot and tracker excluded.");
 g_readfail=1;assert(capture(g_vehicle,out,256)==-1&&g_notices==1);g_readfail=0;
 g_mutate_capture=1;assert(capture(g_vehicle,out,256)==-1&&g_notices==2);g_mutate_capture=0;
 g_n=0;for(int i=1;i<=260;i++)g_parts[g_n++]=i;
 assert(capture(g_vehicle,out,256)==-1&&g_notices==3);
 puts("PASS refused unreadable/changed/overflowing captures instead of truncating a save.");
 U*record=(U*)(m+0x146be00+0x6c);
 // Factory preset contains 150 parts. Only the actual custom graphics and glass are different.
 g_begin();int n=g_meta(record,g_want_kit,g_want_preset);
 for(int i=1;i<=150;i++){record[n++]=i;g_base[g_base_n++]=i;}
 record[n++]=300;record[n++]=G_STOCK_BASE;record[n++]=301;
 g_base[g_base_n++]=304;g_base[g_base_n++]=305;g_base[g_base_n++]=307;
 g_parts[g_n++]=309;g_parts[g_n++]=305;g_mask_on_tint=1;
 U32(0x2376400)=1;assert(!g_run(n,20)&&!g_preset_n&&!g_fit_n);U32(0x2376400)=0;
 assert(g_run(n,1500)==1&&g_preset_n==1&&g_fit_n==2&&g_preload_n==2);
 assert(g_actions[0]==300&&g_actions[1]==301&&!g_has(304)&&!g_has(305)&&g_has(300)&&g_has(301));
 for(int i=1;i<=150;i++)assert(g_has(i));
 assert(U32(0x1983b90)==U32(0x1983b8c)&&g_time<4000);
 puts("PASS factory preset supplies 150 parts; only TWO custom adds and TWO preloads; full mask and tracker stripped; <=4s simulated game time.");
 // Car already matches captured factory, no need to reapply preset or replay a single part.
 g_begin();n=g_meta(record,g_kit,g_preset);record[n++]=300;record[n++]=306;record[n++]=301;
 g_parts[g_n++]=300;g_parts[g_n++]=306;g_parts[g_n++]=301;
 assert(g_run(n,300)==1&&!g_preset_n&&!g_fit_n&&!g_preload_n&&!g_remove_n);
 puts("PASS already-matching saved car takes zero part mutations.");
 // Legacy missing parts are batched, actual mask distinct, no global repair.
 g_begin();n=0;for(int i=1;i<=27;i++)record[n++]=i;
 record[n++]=300;record[n++]=306;record[n++]=301;record[n++]=305;
 g_parts[g_n++]=304;g_parts[g_n++]=305;g_parts[g_n++]=31;g_reject_once=301;
 assert(g_run(n,1500)==1&&g_fit_n==31&&g_preload_n==31&&g_preset_n==0);
 assert(g_actions[27]==300&&g_actions[28]==306&&g_actions[29]==301&&g_actions[30]==301);
 assert(g_has(306)&&!g_has(304)&&!g_has(305)&&g_has(31));
 assert(U32(0x1983b90)==U32(0x1983b8c));
 puts("PASS legacy delta fallback: 12 preloads / 6 adds per tick, missing-only retry, custom mask ordered ahead of tint, keeps unknown legacy default parts.");
 // Current record cleanup after custom install, protect chassis.
 g_begin();n=g_meta(record,g_kit,g_preset);record[n++]=300;record[n++]=G_STOCK_BASE;
 g_parts[g_n++]=308;g_parts[g_n++]=32;g_parts[g_n++]=300;g_parts[g_n++]=304;
 assert(g_run(n,500)==1&&g_has(308)&&!g_has(32)&&!g_has(304)&&!g_fit_n);
 puts("PASS surplus removal for new coherent save, no chassis removal, explicit Stock mask.");
 // VISE paint conflict: retry only missing, evacuate actual old color
 // once if direct native add failed; roll back if no replacement takes.
 g_begin();n=g_meta(record,g_kit,g_preset);record[n++]=310;g_parts[g_n++]=311;g_paint_block=1;
 assert(g_run(n,1000)==1&&g_has(310)&&!g_has(311)&&g_fit_n==2);
 g_begin();n=g_meta(record,g_kit,g_preset);record[n++]=310;g_parts[g_n++]=311;g_paint_never=1;
 assert(g_run(n,1000)==1&&!g_has(310)&&g_has(311)&&U32(0x1983b90)<U32(0x1983b8c));
 puts("PASS VISE paint swap after rejected direct add; original color restored if replacement never fits.");
 // All five VISE tracker tiers and existing Plus tracker aliases are excluded.
 U tiers[]={0x8BC8BE8D,0x3A402C7E,0xBCD8A25F,0x2147F71C,0x6CFDDD3E,0x24532939,0x2AD1965B,0x2650B00F,0xAC17B5F3};
 for(unsigned i=0;i<sizeof(tiers)/4;i++)assert(garage_tracker_hash(tiers[i]));
 // Capture before the mask fix: no explicit mask record must not get random mask.
 g_begin();record[0]=300;g_parts[g_n++]=300;g_parts[g_n++]=304;
 assert(g_run(1,500)==1&&!g_has(304));
 puts("PASS older no-mask records default to full livery rather than random stripes.");
 // A tracker that refuses to disappear cancels instead of claiming success.
 g_begin();record[0]=300;g_parts[g_n++]=300;g_parts[g_n++]=305;g_tracker_stuck=1;
 assert(g_run(1,1500)==-1&&g_delete_n==1&&g_notices==1&&!U32(0x1983b5c));
 puts("PASS tracker failure cancels and submits deferred deletion of only the validated spawn.");
 g_begin();record[0]=300;g_readfail=1;
 assert(!g_run(1,50)&&!g_fit_n);
 g_time=28000;assert(g_step(g_vehicle,g_time,1)==0&&g_delete_n==1&&!U32(0x1983b5c));
 puts("PASS unreadable spawn times out and is cancelled, no unverified part writes.");
}
