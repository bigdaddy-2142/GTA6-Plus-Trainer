/* GTA6 Plus saved garage: preset-first + delta restore.
 * Workflow adapted from VISE 1.2.2 (MIT), garage_menu.cpp and
 * vehicle_factory_read.hpp. Copyright (c) 2026 letilav0. See VISE-LICENSE.
 * Travers's validated game-thread spawn result and native bridge are retained;
 * no VISE runtime, external DLL, global repair, or hidden vehicles required.
 */
#define GARAGE_CODE __attribute__((section(".bodytext")))
#include "garage_slots.h"
#define G_MAX 256
#define G_SCAN 512
#define G_DEADLINE 28000u
#define G_ADD 0xf8d9720ab9633c40ULL
#define G_REMOVE 0xbaf45734dd937c4eULL
#define G_PRELOAD 0x813bb26fb97959b2ULL
#define G_PRESET 0x6641a3e95c5a9bcfULL
#define G_GET_SLOT 0xac7e989ca0303b7aULL
#define G_GET_ACTIVE 0x5f92584040affa8bULL
#define G_DELETE 0x18df83e9a16b15f6ULL
extern u8 garage_native_handle(u64,u64*);
extern void garage_ctx_init(void*),garage_ctx_handle(void*,const u64*),garage_ctx_u32(void*,u32);
extern u8 garage_ctx_invoke(void*,u64);
extern int garage_native_snapshot(u64,u32*,int);
extern u32 garage_native_slot(u32);
extern u8 garage_native_filter(u32);
extern u8 native_garage_pending_record[];
extern volatile u64 garage_native_started,garage_spawn_target;
extern volatile u32 garage_native_cursor,garage_native_attempted,garage_native_confirmed;
extern volatile u32 garage_spawn_state,garage_spawn_tag,garage_spawn_guid;
extern void garage_notice(int,const char*,...);
static u32 garage_live[G_SCAN];
static struct {
 u64 target,started,next;
 u32 kit,preset,live_count,count,missing,cursor,pass,mask_saved,added,removed;
 u8 active,phase,captured,cleaned,tracker_tries,stock_tries,changed,legacy_mask,paint_done;
 u32 paint_old[4];
 u8 category[G_MAX],order[G_MAX];
} job;
enum {GP_INIT,GP_CLASSIFY,GP_PLAN,GP_LOAD,GP_ADD,GP_STOCK,GP_FINAL};

static GARAGE_CODE int garage_has(const u32 *a,u32 n,u32 h){
 for(u32 i=0;i<n;i++)if(a[i]==h)return 1;
 return 0;
}
static GARAGE_CODE int garage_call(u64 v,u64 hash,u32 val,u8 arg,u32*out){
 u64 ctx[40] __attribute__((aligned(16))),handle[2]={0,0};
 garage_ctx_init(ctx);
 if(v){
   if(!garage_native_handle(v,handle)||!handle[0])return 0;
   garage_ctx_handle(ctx,handle);
 }
 if(arg)garage_ctx_u32(ctx,val);
 if(hash==G_ADD)garage_ctx_u32(ctx,0); /* VISE: no notification/shop action. */
 if(!garage_ctx_invoke(ctx,hash))return 0;
 if(out)*out=(u32)ctx[36];
 return 1;
}
static GARAGE_CODE u32 garage_slot(u32 h){
 u32 slot=0;
 if(!h||garage_metadata(h))return 0;
 if(garage_call(0,G_GET_SLOT,h,1,&slot))return slot==0xffffffffu?0:slot;
 return garage_native_slot(h);
}
static GARAGE_CODE int garage_active(u64 v,u32 slot,u32*out){
 return garage_call(v,G_GET_ACTIVE,slot,1,out)&&*out!=0xffffffffu;
}
/* The stock trainer's validated component accessor resolves the same
 * CVehicleModComponent used by VISE. Read kit+preset together at +0x2E0. */
static GARAGE_CODE int garage_factory_read(u64 v,u32 *kit,u32 *preset){
 u32 values[2]={0,0};u64 c=component(v,0x1e);
 *kit=*preset=0;
 if(!valid_ptr(c)||!owner(c,v)||!readmem(c+0x2e0,values,8)||!owner(c,v))return 0;
 if(values[0]==0xffffffffu||values[1]==0xffffffffu)return 0;
 *kit=values[0];*preset=values[1];return 1;
}
static GARAGE_CODE u8 garage_appearance(u32 slot){
 if(slot==G_SLOT_MASK)return 3;
 if(slot==G_SLOT_LIVERY)return 2;
 switch(slot){
 case 0x312aab15u:case 0x75139cd6u:case 0x8148c386u:case 0x84fc20a8u:
 case 0x8fa5bfc6u:case 0x55ec5a10u:case 0x1ead7c99u:return 4;
 case 0x673756c7u:case 0x607f6345u:case 0x3125cf57u:case 0x12b3c14cu:
 case 0x22c10b34u:case 0x24cff432u:case 0x2b768e01u:case 0x32e44efbu:
 case 0x39cb466bu:case 0x5247aae2u:case 0x5461695bu:case 0x62193769u:
 case 0x6efc5677u:case 0x7fb0f9ccu:case 0x97b2584cu:case 0xa8729566u:return 2;
 default:return 1;
 }
}
static GARAGE_CODE int garage_restricted(u32 h,u32 slot){
 return !h||garage_metadata(h)||garage_tracker_hash(h)||slot==G_SLOT_TRACKER||garage_native_filter(h);
}
GARAGE_CODE u8 garage_capture_filter(u32 h){
 /* Capture has already checked the live items; preserve private tokens only
  * in the INI. The filter is also used by native capture's second loop. */
 return garage_metadata(h)?0:garage_restricted(h,0);
}
static GARAGE_CODE int garage_capture_failed(void){
 logmsg("[PlusGarage] Capture refused: incomplete/unstable vehicle data or exceeded capacity.");
 garage_notice(2,"Vehicle data not ready or too many parts. Saved vehicle unchanged.");
 return -1;
}
GARAGE_CODE int garage_capture(u64 v,u32*out,int cap){
 if(!out||cap!=G_MAX)return garage_native_snapshot(v,out,cap);
 u32 raw[G_SCAN],selected[G_STOCK_COUNT],k0=0,p0=0,k1=0,p1=0;
 u8 known[G_STOCK_COUNT];
 if(!garage_factory_read(v,&k0,&p0))return garage_capture_failed();
 int n=garage_native_snapshot(v,raw,G_SCAN);
 if(n<0||n>=G_SCAN||(!n&&!k0))return garage_capture_failed();
 int used=0;
 if(k0){
   for(unsigned i=0;i<G_FACTORY_COUNT;i++)out[used++]=garage_factory_word(i,k0,p0);
 }
 /* VISE preserves the complete physical item list. For appearance slots
  * only, the effective selection overrides stale dependencies in that slot.
  * In particular, Stock Livery (2) must be saved as an explicit zero. */
 for(unsigned i=0;i<G_STOCK_COUNT;i++){
   u32 h=0,slot=garage_stock_slots[i];known[i]=0;selected[i]=0;
   if(!garage_active(v,slot,&h)){
      if(slot==G_SLOT_MASK){for(int j=0;j<n;j++)if(garage_slot(raw[j])==slot)return garage_capture_failed();}
      continue;
   }
   if(h&&(garage_slot(h)!=slot||garage_restricted(h,slot))){
      if(slot==G_SLOT_MASK)return garage_capture_failed();
      continue;
   }
   known[i]=1;selected[i]=h;
   if(used==cap)return garage_capture_failed();
   out[used++]=h?h:G_STOCK_BASE+i;
 }
 for(int i=0;i<n;i++){
   u32 h=raw[i],slot=garage_slot(h);int keep=1;
   if(garage_metadata(h))return garage_capture_failed(); /* never reinterpret live item as metadata */
   if(garage_restricted(h,slot)||garage_has(out,used,h))continue;
   for(unsigned j=0;j<G_STOCK_COUNT;j++)
     if(known[j]&&slot==garage_stock_slots[j]&&h!=selected[j]){keep=0;break;}
   if(keep){if(used==cap)return garage_capture_failed();out[used++]=h;}
 }
 if(!garage_factory_read(v,&k1,&p1)||k0!=k1||p0!=p1)return garage_capture_failed();
 /* Corroborate the actual physical list at the end, not only kit identity. */
 u32 *check=garage_live;int n2=garage_native_snapshot(v,check,G_SCAN);
 if(n2!=n)return garage_capture_failed();
 for(int i=0;i<n;i++)if(check[i]!=raw[i])return garage_capture_failed();
 logmsg("[PlusGarage] VISE capture: kit %08X preset %08X; %d installed; %d entries; Livery (2) %08X; tracker excluded.",k0,p0,n,used,selected[0]);
 return used;
}
static GARAGE_CODE u32 garage_hash(u32 i){
 return *(const u32*)(native_garage_pending_record+0x6c+4*i);
}
static GARAGE_CODE int garage_saved(u32 h){
 return garage_has((const u32*)(native_garage_pending_record+0x6c),job.count,h);
}
static GARAGE_CODE int garage_read(u64 v){
 int n=garage_native_snapshot(v,garage_live,G_SCAN);
 if(n<0||n>=G_SCAN){job.live_count=0;return 0;}
 job.live_count=(u32)n;return 1;
}
static GARAGE_CODE void garage_reset(u64 v,u64 now,u32 count){
 job.target=v;job.started=garage_native_started;job.next=now+64;job.active=1;
 job.count=count;job.phase=GP_INIT;job.pass=job.missing=job.cursor=job.added=job.removed=0;
 job.cleaned=job.tracker_tries=job.stock_tries=job.changed=job.paint_done=0;
 for(unsigned i=0;i<4;i++)job.paint_old[i]=0;job.legacy_mask=1;job.mask_saved=0;
 job.captured=garage_factory_decode((const u32*)(native_garage_pending_record+0x6c),count,&job.kit,&job.preset);
 for(u32 i=0;i<count;i++)job.category[i]=0;
 logmsg("[PlusGarage] VISE preset-first spawn: kit %08X preset %08X, record %u entries (capture %d).",job.kit,job.preset,count,job.captured);
}
/* Only touch hashes from the validated live snapshot; remove a tracker early
 * and verify it again after all stock defaults have settled. */
static GARAGE_CODE int garage_tracker(u64 v,u32 *out){
 if(!garage_active(v,G_SLOT_TRACKER,out))return 0;
 if(!*out){
   for(u32 i=0;i<job.live_count;i++)
     if(garage_tracker_hash(garage_live[i])){
       *out=garage_live[i];break;
     }
 }
 return 1;
}
static GARAGE_CODE int garage_remove(u64 v,u32 h){
 if(!h||garage_metadata(h))return 0;
 int ok=garage_call(v,G_REMOVE,h,1,0);
 if(ok)job.removed++;
 return ok;
}
static GARAGE_CODE u8 garage_cancel(u64 v,const char *why){
 /* VISE cancels incomplete/unreadable tracker-bearing garage spawns.
  * Defer deletion of only the stock worker's validated new vehicle. */
 int sent=garage_call(v,G_DELETE,0,0,0);
 logmsg("[PlusGarage] Garage cancelled: %s; deferred deletion %s.",why,sent?"submitted":"unavailable");
 garage_notice(2,"Garage spawn cancelled: %s",why);
 job.active=0;garage_spawn_state=0;garage_spawn_tag=garage_spawn_guid=0;
 garage_spawn_target=garage_native_started=0;
 garage_native_cursor=garage_native_attempted=garage_native_confirmed=0;
 return 0; /* stock worker's normal pending epilogue restores all registers */
}
/* Build a compact ordered list of missing parts only. 1 physical, 2 primary
 * livery, 3 independent mask, 4 tint. No game writes during readback. */
static GARAGE_CODE void garage_classify(u32 i){
 u32 h=garage_hash(i),stock=garage_marker_slot(h),slot=stock?stock:garage_slot(h);
 u8 c=0;
 if(stock){if(stock==G_SLOT_MASK){job.legacy_mask=0;job.mask_saved=0;}}
 else if(!garage_restricted(h,slot)&&slot&&!garage_has((const u32*)(native_garage_pending_record+0x6c),i,h)){
    c=garage_appearance(slot);
    if(slot==G_SLOT_MASK){job.legacy_mask=0;job.mask_saved=h;}
 }
 job.category[i]=c;
}
static GARAGE_CODE void garage_plan(u64 v){
 job.missing=job.cursor=0;
 for(unsigned c=1;c<=4;c++){
   for(u32 i=0;i<job.count;i++){
      if(job.category[i]!=c)continue;
      u32 h=garage_hash(i),active=0;
      if(c>1&&garage_active(v,garage_slot(h),&active)){if(active==h)continue;}
      else if(garage_has(garage_live,job.live_count,h))continue;
      job.order[job.missing++]=(u8)i;
   }
 }
}
/* VISE's four independently fitted paint color slots. If direct install
 * fails once, vacate only the actual conflicting paint, remember it, and
 * restore it on a failed retry rather than leaving an empty paint slot. */
static const u32 garage_paint_slots[]={0xfdb508cbu,0x96853611u,0x32a87bf6u,0x5a3d8325u};
static GARAGE_CODE unsigned garage_paint_swap(u64 v){
 unsigned removed=0;
 for(u32 i=0;i<job.missing;i++){
   u32 desired=garage_hash(job.order[i]),slot=garage_slot(desired);
   for(unsigned j=0;j<4;j++){
     if(slot!=garage_paint_slots[j]||job.paint_old[j])continue;
     u32 old=0;
     if(garage_active(v,slot,&old)&&old&&old!=desired&&!garage_saved(old)&&
        garage_has(garage_live,job.live_count,old)&&!garage_restricted(old,slot)){
       if(garage_remove(v,old)){job.paint_old[j]=old;removed++;}
     }
   }
 }
 return removed;
}
/* Remove only surplus fitted parts after the saved kit has had a chance to
 * assemble, following VISE. Never strip the chassis, unknown/restricted
 * items, or general defaults for old incomplete Plus snapshots. */
static GARAGE_CODE unsigned garage_clean(u64 v){
 unsigned removed=0;
 if(!job.captured)return 0;
 for(u32 i=0;i<job.live_count&&removed<4;i++){
   u32 h=garage_live[i];
   if(garage_saved(h))continue;
   u32 slot=garage_slot(h);
   if(!slot||slot==0xd418625eu||garage_restricted(h,slot))continue;
   if(garage_remove(v,h))removed++;
 }
 return removed;
}
/* Explicit empty slots are reconciled after fitting, including legacy
 * no-mask records. Primary is cleared first, then tinted glass, then mask
 * last, so a tint/layout change cannot leave a random pattern behind. */
static GARAGE_CODE unsigned garage_clear_stock(u64 v){
 unsigned cleared=0;
 for(unsigned phase=1;phase<=4;phase++){
   unsigned want=phase==1?2:phase==2?4:phase==3?1:3;
   for(u32 i=0;i<job.count&&cleared<4;i++){
     u32 slot=garage_marker_slot(garage_hash(i)),active=0;
     if(!slot||garage_appearance(slot)!=want||!garage_active(v,slot,&active)||!active)continue;
     if(garage_slot(active)==slot&&garage_remove(v,active))cleared++;
   }
 }
 u32 mask=0;
 if(cleared<4&&job.legacy_mask&&garage_active(v,G_SLOT_MASK,&mask)&&mask&&garage_slot(mask)==G_SLOT_MASK)
   if(garage_remove(v,mask))cleared++;
 return cleared;
}
static GARAGE_CODE u8 garage_finish(u64 v,int expired){
 if(!garage_read(v))return garage_cancel(v,"installed parts could not be read");
 u32 tracker=0;
 if(!garage_tracker(v,&tracker)||tracker)return garage_cancel(v,"tracker-free state could not be verified");
 u32 good=1,eligible=1,kit=0,preset=0;
 if(job.captured&&job.preset){
   eligible++;
   if(garage_factory_read(v,&kit,&preset)&&kit==job.kit&&preset==job.preset)good++;
   else logmsg("[PlusGarage] Factory mismatch: expected %08X/%08X actual %08X/%08X.",job.kit,job.preset,kit,preset);
 }
 for(u32 i=0;i<job.count;i++){
   u32 h=garage_hash(i),stock=garage_marker_slot(h),slot=stock?stock:(job.category[i]!=1?garage_slot(h):0),active=0;
   if(!stock&&garage_restricted(h,slot))continue;
   if(garage_has((const u32*)(native_garage_pending_record+0x6c),i,h))continue;
   eligible++;
   if(stock||job.category[i]>1){
     if(garage_active(v,slot,&active)&&active==(stock?0:h))good++;
     else logmsg("[PlusGarage] Slot mismatch %08X expected %08X actual %08X.",slot,stock?0:h,active);
   }else if(garage_has(garage_live,job.live_count,h))good++;
   else logmsg("[PlusGarage] Missing item %08X.",h);
 }
 if(job.legacy_mask){u32 mask=0;if(garage_active(v,G_SLOT_MASK,&mask)){eligible++;if(!mask)good++;}}
 if(job.captured){
   unsigned extra=0;
   for(u32 i=0;i<job.live_count;i++){
     u32 h=garage_live[i];
     if(!garage_saved(h)&&!garage_restricted(h,0)){
       u32 slot=garage_slot(h);
       if(slot&&slot!=0xd418625eu&&slot!=G_SLOT_TRACKER){extra++;logmsg("[PlusGarage] Extra item %08X.",h);}
     }
   }
   eligible+=extra;
 }
 garage_native_cursor=job.count;garage_native_attempted=eligible;garage_native_confirmed=good;
 job.active=0;
 if(!expired&&good==eligible&&inside_armed)inside_target=v;else inside_armed=0;
 logmsg("[PlusGarage] VISE-style spawn %s: %u/%u verified; %u adds, %u removes, %u passes; no repair.",expired?"timed out":"finished",good,eligible,job.added,job.removed,job.pass);
 return 1;
}
/* The factory preset usually supplies the bulk of the car. The fallback
 * only requests missing assets (12 at a time) and submits missing adds
 * (6 at a time), as in VISE 1.2.2. No repeated full-part rebuild/repair. */
GARAGE_CODE u8 garage_restore_step(u64 v,u64 elapsed,u32 count){
 if(count>G_MAX)count=G_MAX;
 if(!job.active||job.target!=v||job.started!=garage_native_started)garage_reset(v,elapsed,count);
 if(elapsed>=G_DEADLINE)return garage_finish(v,1);
 if(elapsed<job.next)return 0;
 if(worker_busy||manual_pending>=0||misc_pending||game_pending(v,0,0))return 0;
 if(job.phase==GP_INIT){
   u32 kit=0,preset=0,tracker=0;
   if(!garage_read(v)||!garage_factory_read(v,&kit,&preset)){job.next=elapsed+100;return 0;}
   if(garage_tracker(v,&tracker)&&tracker&&job.tracker_tries<2){
      job.tracker_tries++;garage_remove(v,tracker);job.next=elapsed+350;return 0;
   }
   if(job.captured&&job.preset&&(kit!=job.kit||preset!=job.preset)){
     int sent=garage_call(v,G_PRESET,job.preset,1,0);
     logmsg("[PlusGarage] Apply captured factory preset %08X: %s.",job.preset,sent?"submitted":"unavailable");
     job.phase=GP_CLASSIFY;job.next=elapsed+100;return 0;
   }
   job.phase=GP_CLASSIFY;
 }
 if(job.phase==GP_CLASSIFY){
   unsigned end=job.cursor+24;if(end>count)end=count;
   for(;job.cursor<end;job.cursor++)garage_classify(job.cursor);
   if(job.cursor<count){job.next=elapsed+16;return 0;}
   job.phase=GP_PLAN;
 }
 if(job.phase==GP_PLAN){
   if(!garage_read(v)){job.next=elapsed+100;return 0;}
   garage_plan(v);
   /* Up to three differential passes, not unconditional replay. */
   if(job.missing&&job.pass<3){
      if(job.pass==1&&!job.paint_done){
        job.paint_done=1;
        if(garage_paint_swap(v)){job.next=elapsed+350;return 0;}
      }
      job.pass++;job.phase=GP_LOAD;job.cursor=0;
      logmsg("[PlusGarage] Delta pass %u: %u missing of %u entries.",job.pass,job.missing,count);
   }else{
      if(!job.cleaned&&(!job.missing||job.missing<=3)){
        if(job.changed<32&&garage_clean(v)){job.changed++;job.next=elapsed+350;return 0;}
        job.cleaned=1;
      }
      job.phase=GP_STOCK;
   }
 }
 if(job.phase==GP_LOAD){
   unsigned end=job.cursor+12;if(end>job.missing)end=job.missing;
   for(;job.cursor<end;job.cursor++){
      u32 h=garage_hash(job.order[job.cursor]);
      if(!garage_metadata(h)&&!garage_tracker_hash(h))garage_call(0,G_PRELOAD,h,1,0);
   }
   if(job.cursor==job.missing){job.cursor=0;job.phase=GP_ADD;job.next=elapsed+150;}
   else job.next=elapsed+16;
   return 0;
 }
 if(job.phase==GP_ADD){
   /* Stop a batch at category boundary: let the base kit settle before
    * primary graphics, then independent mask, then tint. */
   u8 c=job.category[job.order[job.cursor]];unsigned sent=0;
   while(job.cursor<job.missing&&sent<6&&job.category[job.order[job.cursor]]==c){
      u32 h=garage_hash(job.order[job.cursor++]);
      if(garage_call(v,G_ADD,h,1,0))job.added++;
      sent++;
   }
   if(job.cursor==job.missing){job.phase=GP_PLAN;job.next=elapsed+450;}
   else job.next=elapsed+(job.category[job.order[job.cursor]]==c?16:150);
   return 0;
 }
 if(job.phase==GP_STOCK){
   if(!garage_read(v)){job.next=elapsed+100;return 0;}
   if(job.stock_tries<4&&garage_clear_stock(v)){
      job.stock_tries++;job.next=elapsed+350;return 0;
   }
   /* Re-read after explicit removals; dependencies may have changed. */
   if(job.pass<3){
      garage_plan(v);
      if(job.missing){job.phase=GP_PLAN;return 0;}
   }
   job.phase=GP_FINAL;job.next=elapsed+550;return 0;
 }
 if(job.phase==GP_FINAL){
   if(!garage_read(v)){job.next=elapsed+100;return 0;}
   u32 tracker=0;
   if(!garage_tracker(v,&tracker)){job.next=elapsed+100;return 0;}
   if(tracker){
      if(job.tracker_tries>=6)return garage_cancel(v,"tracker still present");
      job.tracker_tries++;garage_remove(v,tracker);job.next=elapsed+500;return 0;
   }
   if(job.stock_tries<4&&garage_clear_stock(v)){
      job.stock_tries++;job.next=elapsed+350;return 0;
   }
   if(job.pass<3){garage_plan(v);if(job.missing){job.phase=GP_PLAN;return 0;}}
   unsigned restored=0;
   for(unsigned i=0;i<4;i++)if(job.paint_old[i]){
     u32 current=0;
     if(garage_active(v,garage_paint_slots[i],&current)&&!current){
       if(garage_call(v,G_ADD,job.paint_old[i],1,0))restored++;
     }
     job.paint_old[i]=0;
   }
   if(restored){job.next=elapsed+350;return 0;}
   return garage_finish(v,0);
 }
 return 0;
}
