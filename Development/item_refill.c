/* Parachutes use native item inventory. Melee weapons use the separate
   stock weapon picker path, which verifies the actual weapon instance. */
#include <stdbool.h>
#define PARACHUTE_HASH 0x02874ce7u
// Verified in the native weapon name table and the actual player log.
#define UNARMED_SPEC 0x5595784fu
#define BASKETBALL_SPEC 0x665a20b5u
extern void logmsg(const char*,...);
static const u32 knife_specs[]={0x1f1a340cu,0x3def9f33u,0x4969611cu,0x6b992eeeu,
 0x8a545ec9u,0x8d6185fcu,0x98e79c22u,0xa17b7528u,0xbb98e9a9u,0xec26da4au,0xd5b28de0u};
extern u32 native_held_melee(void*);
extern u32 native_weapon_owner(void*);
extern bool readmem(u64,void*,u64);
extern unsigned char native_weapon_lookup(void*,u32,void**,void*,u32*,u8*,u32*);
extern int native_weapon_snapshot(void*);
extern unsigned char native_weapon_roots(void*,int,void**,void**);
extern unsigned char native_weapon_enqueue(int,int,int);
extern void native_weapon_picker_tick(void*);
extern volatile int weapon_catalog_count,weapon_catalog_ready,weapon_picker_ready,weapon_queue_count,weapon_give_pending;
extern u8 weapon_catalog[];
extern volatile int weapon_pending_index,weapon_queue_head;
extern void native_weapon_toast(int,const char*,...);
static int knives_id=-1,basketball_id=-1;
static int silent_index=-1,silent_head;
static u32 silent_spec;
static u8 silent_inflight;
static void clear_silent(void){silent_index=-1;silent_inflight=0;}
// Only our single FIFO request may mute a successful native Give toast.
// Manual requests and all failures retain their normal notification.
static int silent_success(int kind){
 if(kind!=1||silent_index<0||!weapon_give_pending||weapon_pending_index!=silent_index||
    silent_index>=weapon_catalog_count||*(u32*)(weapon_catalog+silent_index*0x44)!=silent_spec)return 0;
 clear_silent();return 1;
}
void silent_give_toast5(int kind,const char*fmt,const char*a,const char*b,const char*c){
 if(!silent_success(kind))native_weapon_toast(kind,fmt,a,b,c);
}
void silent_give_toast4(int kind,const char*fmt,const char*a,const char*b){
 if(!silent_success(kind))native_weapon_toast(kind,fmt,a,b);
}
static int queue_silent_give(void*player,u32 spec,u32 owner){
 if(silent_index>=0||weapon_queue_count||weapon_give_pending||!weapon_catalog_ready)return 0;
 int n=weapon_catalog_count;
 if(n<=0||n>192)return 0;
 for(int i=0;i<n;i++){
   if(*(u32*)(weapon_catalog+i*0x44)!=spec)continue;
   if(player!=game_player()||native_weapon_owner(player)!=owner)return 0;
   int head=weapon_queue_head;
   if(!native_weapon_enqueue(i,0,0))return 0;
   silent_index=i;silent_spec=spec;silent_head=head;silent_inflight=0;
   logmsg("[PlusRefill] silent stock Give queued spec=%08X index=%d",spec,i);
   return 1;
 }
 return 0;
}
typedef struct {void*player;u32 owner,spec,last_held,missing_since,queued_at,last_poll,raw;u8 active,missing,queued,departed;int last_ownership;} KnifeState;
static KnifeState knife;
static u8 knife_enabled_logged;
static u32 knife_wait_report;
static void clear_knife(void){knife=(KnifeState){0};}
static int is_knife(u32 spec){
 for(unsigned i=0;i<sizeof knife_specs/sizeof knife_specs[0];i++)if(spec==knife_specs[i])return 1;
 return 0;
}
/* Positive ownership is the stock picker criterion (ownerId, fl65 bit 0).
   Return -1 if the inventory graph cannot be validated; no refill then. */
static int owned_knife(void*player,u32 spec,u32 owner){
 void *instance=0,*root=0,*alt=0;u8 slots[16]={0},flags=0;u32 actual=0;
 if(native_weapon_lookup(player,spec,&instance,slots,&actual,&flags,0)){
   if(actual==owner&&(flags&1)&&instance)return 1;
   // A thrown knife can still be in the registry, with owner=0/flags=0.
   // The stock reader also returns zeroes on read failure, so verify the
   // same instance fields with its checked reader before counting it lost.
   if(!actual&&!flags){
     u32 checked_owner=0;u8 checked_flags=0;
     if(!instance||!readmem((u64)instance+0x58,&checked_owner,4)||
        !readmem((u64)instance+0x65,&checked_flags,1))return -1;
     return checked_owner==owner&&(checked_flags&1)?1:0;
   }
   return instance?0:-1;
 }
 int n=native_weapon_snapshot(player);
 return n>0&&native_weapon_roots(player,n,&root,&alt)&&root?0:-1;
}
static void forget_knife(void){knife.spec=0;knife.missing=0;knife.queued=0;knife.departed=0;}
static void knife_tick(void*player,u32 now){
 if(knives_id<0||!get_bool(knives_id)){clear_knife();knife_enabled_logged=0;return;}
 if(!knife_enabled_logged){
   knife_enabled_logged=1;knife_wait_report=now;
   logmsg("[PlusKnife] enabled on stock weapon tick (picker=%d, catalog=%d)",weapon_picker_ready,weapon_catalog_ready);
 }
 if(!player||weapon_picker_ready!=1){clear_knife();return;}
 if(knife.active&&player==knife.player&&(u32)(now-knife.last_poll)<100u)return;
 u32 owner=native_weapon_owner(player);
 if(!owner){clear_knife();return;}
 if(!knife.active||player!=knife.player||owner!=knife.owner||(u32)(now-knife.last_poll)>5000u){
   clear_knife();knife.active=1;knife.player=player;knife.owner=owner;knife.raw=0xffffffffu;
   logmsg("[PlusKnife] weapon sampler active player=%p owner=%08X",player,owner);
 }
 knife.last_poll=now;
 u32 held=native_held_melee(player);
 if(knife.raw!=held){knife.raw=held;logmsg("[PlusKnife] held spec=%08X recognized=%d",held,is_knife(held));}
 if(knife.queued){
   int owned=owned_knife(player,knife.spec,owner);
   if(owned==1){logmsg("[PlusKnife] replacement confirmed spec=%08X held=%08X",knife.spec,held);forget_knife();}
   else if((u32)(now-knife.queued_at)>6000u){logmsg("[PlusKnife] picker confirmation timed out spec=%08X",knife.spec);forget_knife();}
   else return;
 }
 // A newly selected knife supersedes the old one. Retain only the last held.
 if(is_knife(held)&&held!=knife.spec){
   forget_knife();
   int owned=owned_knife(player,held,owner);
   if(owned==1){knife.spec=held;knife.last_held=now;logmsg("[PlusKnife] tracking carried spec=%08X",held);}
   else if((u32)(now-knife_wait_report)>=1000u){knife_wait_report=now;logmsg("[PlusKnife] held spec=%08X ownership=%d; waiting",held,owned);}
   return;
 }
 if(!knife.spec)return;
 if(held==knife.spec){knife.last_held=now;knife.missing=0;knife.departed=0;return;}
 if((u32)(now-knife.last_held)>5000u){logmsg("[PlusKnife] transition expired spec=%08X ownership=%d",knife.spec,knife.last_ownership);forget_knife();return;}
 // Don't replace a merely holstered knife, or override a new selected weapon.
 if(held&&held!=UNARMED_SPEC){logmsg("[PlusKnife] switched to other weapon %08X; no refill",held);forget_knife();return;}
 int owned=owned_knife(player,knife.spec,owner);
 if(!knife.departed||owned!=knife.last_ownership){
   knife.departed=1;knife.last_ownership=owned;
   logmsg("[PlusKnife] knife-to-unarmed spec=%08X held=%08X carried=%d",knife.spec,held,owned);
 }
 if(owned!=0){knife.missing=0;return;}
 if(!knife.missing){
   knife.missing=1;knife.missing_since=now;
   logmsg("[PlusKnife] departed and no longer carried spec=%08X",knife.spec);return;
 }
 if((u32)(now-knife.missing_since)<150u)return;
 if(queue_silent_give(player,knife.spec,owner)){knife.queued=1;knife.queued_at=now;}
}
typedef struct {void*player;u32 owner,last_poll,last_held,missing_since,queued_at;u8 initialized,tracked,missing,queued;} BallState;
static BallState ball;
static void basketball_tick(void*player,u32 now){
 if(basketball_id<0||!get_bool(basketball_id)||!player||weapon_picker_ready!=1){ball=(BallState){0};return;}
 if(ball.player==player&&(u32)(now-ball.last_poll)<100u)return;
 u32 owner=native_weapon_owner(player);
 if(!owner){ball=(BallState){0};return;}
 if(ball.player!=player||ball.owner!=owner){
   ball=(BallState){0};ball.player=player;ball.owner=owner;
 }
 ball.last_poll=now;
 u32 held=native_held_melee(player);
 if(ball.queued){
   int owned=owned_knife(player,BASKETBALL_SPEC,owner);
   if(owned==1){ball.queued=0;logmsg("[PlusBasketball] Give confirmed");}
   else if((u32)(now-ball.queued_at)>6000u){ball.queued=0;logmsg("[PlusBasketball] Give confirmation timed out");}
   else return;
 }
 if(!ball.initialized){
   int owned=owned_knife(player,BASKETBALL_SPEC,owner);
   if(owned==1)ball.initialized=1;
   else {
     if(owned==0&&queue_silent_give(player,BASKETBALL_SPEC,owner)){
       ball.initialized=1;ball.queued=1;ball.queued_at=now;
       logmsg("[PlusBasketball] initial Give queued");
     }
     return;
   }
 }
 if(held==BASKETBALL_SPEC){
   ball.last_held=now;
   int owned=owned_knife(player,BASKETBALL_SPEC,owner);
   if(owned==1){ball.tracked=1;ball.missing=0;return;}
   if(owned<0){ball.missing=0;return;}
 }else{
   if(!ball.tracked)return;
   if((u32)(now-ball.last_held)>5000u){ball.tracked=0;ball.missing=0;return;}
   if(owned_knife(player,BASKETBALL_SPEC,owner)!=0){ball.missing=0;return;}
 }
 if(!ball.tracked)return;
 if(!ball.missing){ball.missing=1;ball.missing_since=now;return;}
 if((u32)(now-ball.missing_since)>=150u&&queue_silent_give(player,BASKETBALL_SPEC,owner)){
   ball.queued=1;ball.queued_at=now;ball.tracked=0;ball.missing=0;
   logmsg("[PlusBasketball] replacement queued");
 }
}
void knife_picker_hook(void*player){
 u32 now=tick_count();
 knife_tick(player,now);
 basketball_tick(player,now);
 native_weapon_picker_tick(player);
 // After the stock callback, retire cancelled/finished automatic requests
 // even when a manual request was appended to the FIFO in the meantime.
 if(silent_index>=0){
   if(weapon_give_pending&&weapon_pending_index==silent_index)silent_inflight=1;
   else if(silent_inflight||!weapon_queue_count||weapon_queue_head!=silent_head)clear_silent();
 }
}
#define REFILL_POLL_MS 350u
#define REFILL_SETTLE_MS 1000u
#define REFILL_MAX_COUNT 128
extern void native_inventory_tick(void);
extern int native_inventory_context(void**,void**,u32*);
extern int native_item_counts(const u32*,int,int64_t*);
extern int native_item_grant(u32,int64_t,int64_t*);
extern volatile u32 inventory_ready,inventory_fault;
extern void logmsg(const char*,...);
static int parachute_id=-1;
typedef struct {
 int64_t target;
 u32 last_attempt,cooldown,last_report;
 u8 observed,attempted,reported;
} RefillSlot;
static RefillSlot refill_p;
static void *refill_component,*refill_player;
static u32 refill_since,refill_last,refill_poll,parachute_poll;
static u8 refill_seen,refill_logged;
static const u32 refill_hashes[1]={PARACHUTE_HASH};
static void register_refills(void){
 add_row("plus.parachute.unlimited",6,"Survival","Unlimited Parachutes",0,0,0,1,0,"Requires a parachute in your inventory initially. Replaces each used parachute, preserving your carried supply.");
 add_row("plus.knives.unlimited",1,"Weapon mods","Unlimited Knives",0,0,0,1,0,"Hold a melee knife first. When thrown, silently replenishes the exact knife last held, not throwing-knife ammunition.");
 add_row("plus.basketballs.unlimited",1,"Weapon mods","Unlimited Basketballs",0,0,0,1,0,"Silently gives a basketball when enabled if you do not have one, then replaces it after throwing.");
}
static void clear_refill(RefillSlot*s){
 s->observed=0;s->attempted=0;s->reported=0;s->target=0;
 s->last_attempt=0;s->cooldown=0;s->last_report=0;
}
static void reset_refills(void){
 refill_seen=0;refill_logged=0;refill_component=0;refill_player=0;
 clear_refill(&refill_p);parachute_poll=0;
}
static void bind_refills(void){
 parachute_id=lookup("plus.parachute.unlimited");knives_id=lookup("plus.knives.unlimited");
 if(parachute_id>=0)set_avail(parachute_id,1,0);
 if(knives_id>=0)set_avail(knives_id,1,0);
 basketball_id=lookup("plus.basketballs.unlimited");
 if(basketball_id>=0)set_avail(basketball_id,1,0);
 reset_refills();clear_knife();
}
static void top_up(RefillSlot*s,u32 hash,int64_t count,u32 now){
 // A nonsensical/negative count must never cause a grant.
 if(count<0||count>REFILL_MAX_COUNT)return;
 if(!s->observed){
   s->observed=1;s->target=count?count:1;
   logmsg("[PlusRefill] item=%08X count=%lld target=%lld",hash,count,s->target);
 }
 // If a legitimate pickup/purchase increased the supply, retain that stack.
 if(count>s->target)s->target=count;
 if(count>=s->target){s->attempted=0;return;}
 if(s->attempted&&(u32)(now-s->last_attempt)<s->cooldown)return;
 int64_t missing=s->target-count;
 if(missing>4)missing=4; // Bound each request; native planner clamps to capacity.
 int64_t actual=0;
 int result=native_item_grant(hash,missing,&actual);
 s->last_attempt=now;s->attempted=1;
 // Success is acknowledged by the native grant, but only readback updates
 // the observed supply. Leave time for the inventory transaction to settle.
 s->cooldown=(result==1&&actual>0)?750u:((result==-2)?500u:4000u);
 if(!s->reported||(u32)(now-s->last_report)>=4000u){
   logmsg("[PlusRefill] item=%08X count=%lld target=%lld requested=%lld result=%d added=%lld",hash,count,s->target,missing,result,actual);
   s->last_report=now;s->reported=1;
 }
}
void inventory_tick_hook(void){
 native_inventory_tick();
 stay_clean_tick();
 screenshot_tick();
 int p=parachute_id>=0&&get_bool(parachute_id);
 if(!p){reset_refills();return;}
 if(!inventory_ready||inventory_fault){reset_refills();return;}
 u32 now=tick_count();
 if(refill_seen&&(u32)(now-refill_poll)<REFILL_POLL_MS)return;
 void *component=0,*groups=0,*player=game_player();u32 group_count=0;
 // The actual native inventory reader refuses missing components and malformed
 // tables. Zero groups during a character/save load are not a usable inventory.
 if(!player||native_inventory_context(&component,&groups,&group_count)!=0||
    !component||!groups||!group_count||group_count>4096){
   reset_refills();return;
 }
 if(!refill_seen||component!=refill_component||player!=refill_player||
    (u32)(now-refill_last)>10000u){
   reset_refills();refill_seen=1;refill_component=component;refill_player=player;
   refill_since=now;refill_last=now;refill_poll=now;return;
 }
 refill_last=now;refill_poll=now;
 if((u32)(now-refill_since)<REFILL_SETTLE_MS)return;
 int64_t counts[1]={0};
 // Same native bulk reader used by base trainer; scan once, not once per item.
 if(native_item_counts(refill_hashes,1,counts)<0){reset_refills();return;}
 // Count may be read just as the game switches character. Recheck identity
 // before issuing any writes; don't inherit a depleted/other player's target.
 void *again=0,*table=0;u32 n=0;
 if(player!=game_player()||native_inventory_context(&again,&table,&n)!=0||
    again!=component||!table||!n||n>4096||!inventory_ready||inventory_fault){
   reset_refills();return;
 }
 if(!refill_logged){
   logmsg("[PlusRefill] inventory ready; tracking parachutes=%d",p);
   refill_logged=1;
 }
 if(p&&(u32)(now-parachute_poll)>=REFILL_POLL_MS){parachute_poll=now;top_up(&refill_p,PARACHUTE_HASH,counts[0],now);}
}
