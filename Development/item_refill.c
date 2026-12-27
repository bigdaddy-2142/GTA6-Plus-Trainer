/* Native inventory drain callback; original always runs first. Only the two
   verified item IDs are touched, and only when quantity is zero. */
extern void native_inventory_tick(void);
extern int64_t native_item_count(u32);
extern int native_item_grant(u32,int64_t,int64_t*);
extern volatile u32 inventory_ready,inventory_fault;
static int parachute_id=-1,knives_id=-1;
static void *refill_player;
static u32 refill_since,refill_last,refill_poll;
static u8 refill_seen;
static void register_refills(void){
 add_row("plus.parachute.unlimited",6,"Survival","Unlimited Parachutes",0,0,0,1,0,"Keeps one parachute backpack available using the native inventory grant. Resumes after gameplay is ready.");
 add_row("plus.knives.unlimited",1,"Weapon mods","Unlimited Knives",0,0,0,1,0,"Replenishes the standard throwing-knife inventory when empty. Other ammo is untouched.");
}
static void bind_refills(void){
 parachute_id=lookup("plus.parachute.unlimited");knives_id=lookup("plus.knives.unlimited");
 if(parachute_id>=0)set_avail(parachute_id,1,0);
 if(knives_id>=0)set_avail(knives_id,1,0);
 refill_seen=0;refill_player=0;
}
static void top_up(u32 hash){
 if(native_item_count(hash)!=0)return;
 int64_t actual=0;
 native_item_grant(hash,1,&actual);
}
void inventory_tick_hook(void){
 native_inventory_tick();
 int p=parachute_id>=0&&get_bool(parachute_id),k=knives_id>=0&&get_bool(knives_id);
 if(!p&&!k){refill_seen=0;return;}
 if(!inventory_ready||inventory_fault||game_loading||game_blocked()||game_status!=2||
    !(game_ready_a||game_ready_b)||game_state()!=1){refill_seen=0;return;}
 void *player=game_player();
 if(!player){refill_seen=0;return;}
 u32 now=tick_count();
 if(!refill_seen||player!=refill_player||(u32)(now-refill_last)>2000){
   refill_since=now;refill_poll=now;refill_seen=1;refill_player=player;
 }
 refill_last=now;
 if((u32)(now-refill_since)<5000||(u32)(now-refill_poll)<1000)return;
 refill_poll=now;
 if(p)top_up(0x02874ce7u); /* TOOL_PARACHUTE_BACKPACK, native teleport supply */
 if(k)top_up(0x9e620bd9u); /* ammo_throwing_knives, native item catalogue */
}
