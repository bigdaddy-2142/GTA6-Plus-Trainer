/* Expanded garage records are version-locked native snapshots; the original
 * 16-record INI remains a compatibility mirror, not the 100-slot authority. */
#define GARAGE_COUNT 100
#define GARAGE_RECORD 0x498
#define GEX __attribute__((section(".bodytext")))
extern u8 native_garage_write(void),native_garage_read(void);
extern u8 native_garage_slots[];
extern u64 native_garage_lock;
extern int (*garage_json_sync)(u8*,void*,int);
extern void (*paint_lock_exclusive)(void*),(*paint_unlock_exclusive)(void*);
extern volatile u32 garage_generation,garage_dirty,garage_ready,garage_save_request,garage_spawn_request,garage_delete_request;
extern volatile u32 garage_spawn_state;
extern void garage_request_write(void);
extern void garage_notice(int,const char*,...);
extern u8 native_garage_name_input(const char*,char*,u64);
extern char garage_edit_name[48],garage_submit_name[48];
extern int native_garage_ids[26];
extern int garage_get_slot(int);
extern void native_set_value(int,float);
extern void native_heading(const char*,const char*,const char*);
extern void native_garage_tick(void*);
extern void native_garage_spawn(int,void*);
extern volatile u8 native_menu_open;
extern u8 garage_native_handle(u64,u64*);
extern void garage_ctx_init(void*),garage_ctx_handle(void*,const u64*),garage_ctx_u32(void*,u32);
extern u8 garage_ctx_invoke(void*,u64);
extern u64* garage_ctx_result_handle(void*,u64*);
extern u8 garage_slot_names[100][64];
extern const char *garage_slot_choices[100];
extern u8 garage_number_names[100][8];
extern const char *garage_number_choices[100];
static volatile u32 garage_move_request,garage_move_generation,garage_move_result;
static int drag_slot=-1;
static u32 drag_generation,drag_frame;
static float drag_x,drag_y;
static u8 drag_moved;
static u8 garage_occupied[GARAGE_COUNT];
extern u8 native_scroll_begin(const char*,const float*,u8,u8);
extern void native_scroll_end(void);
extern const float *native_clip(void*);
void garage_list_cancel(void){drag_slot=-1;drag_moved=0;}
static GEX int garage_ui_idle(void){
 return !garage_move_request&&!garage_spawn_state&&!garage_save_request&&!garage_delete_request&&!garage_spawn_request;
}
static int inside_id=-1;
static u8 clone_capture_mode,clone_pending;
static u8 clone_captured;
#define CLONE_SLOT GARAGE_COUNT
/* The 101st scratch record is outside the UI, JSON, and native 16-slot mirror. */
FEX u8* feature_commit_record(const u8*record){
 if(clone_capture_mode){
   u8*dst=native_garage_slots+CLONE_SLOT*GARAGE_RECORD;
   for(unsigned i=0;i<GARAGE_RECORD;i++)dst[i]=record[i];
   clone_captured=record[0]!=0;
   return 0;
 }
 paint_lock_exclusive(&native_garage_lock);return native_garage_slots;
}

static u64 inside_player,inside_target;
static u8 inside_armed;
GEX u8 garage_write_hook(void){
 if(garage_json_sync&&!garage_json_sync(native_garage_slots,&native_garage_lock,1))return 0;
 return native_garage_write();
}
GEX u8 garage_read_hook(void){
 u8 ok=native_garage_read();
 return garage_json_sync?garage_json_sync(native_garage_slots,&native_garage_lock,ok?0:-1):ok;
}
static GEX void garage_number(char *d,unsigned n){
 d[0]='0'+n/100;d[1]='0'+(n/10)%10;d[2]='0'+n%10;d[3]=0;
}
GEX void garage_register_rows(Row*r,int n){
 if(r&&n==26&&r[0].type==4){
   for(unsigned i=0;i<GARAGE_COUNT;i++){
     garage_number((char*)garage_number_names[i],i+1);
     garage_number_choices[i]=(const char*)garage_number_names[i];
   }
   r[0].max=99;r[0].choices=garage_number_choices;r[0].choice_count=GARAGE_COUNT;
   r[0].description="Choose one of 100 persistent custom vehicle slots.";
 }
 register_rows(r,n);

}
GEX void garage_bind_inside(void){inside_id=lookup("plus.garage.inside");if(inside_id>=0)set_avail(inside_id,1,0);}
static GEX int garage_selection(void){
 int s=native_garage_ids[0]>=0?garage_get_slot(native_garage_ids[0]):0;
 return (unsigned)s<GARAGE_COUNT?s:0;
}
static GEX void garage_copy_name(char*d,const char*s){
 unsigned i=0;for(;i<47&&s[i];i++)d[i]=s[i];for(;i<48;i++)d[i]=0;
}
/* Rename is a metadata-only operation, on the same thread and under the
   same lock as the stock garage worker. The canonical 100-slot store and
   legacy/JSON mirrors are synchronized by the normal write path. */
static FEX void garage_rename_selected(void){
 int slot=native_garage_ids[0]>=0?garage_get_slot(native_garage_ids[0]):-1;
 if((unsigned)slot>=GARAGE_COUNT){garage_notice(2,"Select a valid saved vehicle slot.");return;}
 int result=0;
 paint_lock_exclusive(&native_garage_lock);
 char name[48];garage_copy_name(name,garage_submit_name);
 int meaningful=0;
 for(unsigned i=0;i<47&&name[i];i++)
   if((u8)name[i]>32&&(u8)name[i]!=127){meaningful=1;break;}
 u8 *record=native_garage_slots+slot*GARAGE_RECORD;
 if(!record[0])result=1;
 else if(!meaningful)result=2;
 else{
   int changed=0;
   for(unsigned i=0;i<48;i++)if(record[1+i]!=(u8)name[i]){changed=1;break;}
   if(changed){
     garage_copy_name((char*)record+1,name);
     __atomic_add_fetch(&garage_generation,1,__ATOMIC_ACQ_REL);
     result=3;
   }else result=4;
 }
 paint_unlock_exclusive(&native_garage_lock);
 if(result==3){
   garage_request_write();
   __atomic_store_n(&garage_dirty,1,__ATOMIC_RELEASE);
   garage_notice(0,"Saved vehicle renamed.");
 }else if(result==1)garage_notice(2,"Select an occupied saved vehicle slot to rename.");
 else if(result==2)garage_notice(2,"Enter a vehicle name first.");
 else if(result==4)garage_notice(0,"Saved vehicle already has that name.");
}
static FEX void feature_garage_tick(void*p){
 if(clone_pending&&!garage_spawn_request&&!garage_spawn_state)clone_pending=0;
 /* Native action consumption is on the same game thread as the garage.
    Never save while moving, restoring or when the native context is unavailable. */
 int clone=clone_near_id>=0&&native_consume(clone_near_id);
 int save=save_near_id>=0&&native_consume(save_near_id);
 int rename=rename_vehicle_id>=0&&native_consume(rename_vehicle_id);
 if(!clone&&!save&&!rename)return;
 if(!garage_ready){garage_notice(2,"Saved vehicle records are still loading.");return;}
 if(rename){
   if(clone||save||!garage_ui_idle()||clone_pending||__atomic_load_n(&garage_move_result,__ATOMIC_ACQUIRE)){garage_notice(2,"A garage operation is already pending.");return;}
   garage_rename_selected();return;
 }
 if(!feature_ready()){
   garage_notice(2,"Player or native vehicle context is unavailable.");
   logmsg("[PlusGarage] Nearby action: native context=%d player=%p",native_game_context_ready(),game_player());return;
 }
 if(!garage_ui_idle()||clone_pending){
   garage_notice(2,"A garage operation is already pending.");
   logmsg("[PlusGarage] Nearby action blocked: move=%u state=%u save=%u delete=%u spawn=%u clone=%u",garage_move_request,garage_spawn_state,garage_save_request,garage_delete_request,garage_spawn_request,clone_pending);return;
 }
 u64 v=feature_nearest();
 if(!v){garage_notice(2,"No readable vehicle within 50 m.");logmsg("[PlusGarage] Nearby action: no vehicle passed pool/position validation.");return;}
 logmsg("[PlusGarage] Nearby action: selected vehicle %p (clone=%d)",(void*)v,clone);
 if(clone){
   clone_captured=0;clone_capture_mode=1;
   native_garage_save(v,CLONE_SLOT);
   clone_capture_mode=0;
   if(!clone_captured){garage_notice(2,"Could not capture nearest vehicle.");return;}
   clone_pending=1;
   __atomic_store_n(&garage_spawn_request,1,__ATOMIC_RELEASE);
 }else native_garage_save(v,garage_selection());
}
GEX void garage_card100(void){
 if(!garage_ready){native_heading("Loading saved vehicles...",0,0);return;}
 unsigned result=__atomic_exchange_n(&garage_move_result,0,__ATOMIC_ACQ_REL);
 if(result&&result<=GARAGE_COUNT&&native_garage_ids[0]>=0)native_set_value(native_garage_ids[0],(float)(result-1));
 int icon=garage_emblem_scope?emblem_begin():0;
 u8 edited=native_garage_name_input("Vehicle name (optional)",garage_edit_name,48);
 emblem_end(icon);
 if(edited){
   paint_lock_exclusive(&native_garage_lock);garage_copy_name(garage_submit_name,garage_edit_name);paint_unlock_exclusive(&native_garage_lock);
 }
 if(inside_id<0){inside_id=lookup("plus.garage.inside");if(inside_id>=0)set_avail(inside_id,1,0);}
 if(inside_id>=0)favorite_row(inside_id);
}
static GEX void garage_list_text(u8*dl,u8*ctx,float*xy,u32 c,const char*name,float width){
 unsigned first=rd(dl,8);int valid=valid_count(dl,0);
 native_extended_text(dl,ctx+0x2c0,xy,c,name,width/1.12f,0);
 if(!valid||!valid_count(dl,0)||rd(dl,8)<first||rd(dl,8)-first>1024)return;
 u8*v=ptr(dl,0);
 for(unsigned i=first;i<rd(dl,8);i++){
   float*p=(float*)(v+20*i);
   p[0]=xy[0]+(p[0]-xy[0])*1.12f;p[1]=xy[1]+(p[1]-xy[1])*1.12f;
 }
}
GEX void garage_list_draw(void){
 if(!garage_ready||!gui_context||native_garage_ids[0]<0){garage_list_cancel();return;}
 u8 *ctx=gui_context;
 u8 *w=ptr(ctx,0x1fa90);
 if(!w){garage_list_cancel();return;}
 int selected=garage_selection(),idle=garage_ui_idle(),hovered=-1;
 unsigned count=0;
 u32 generation,frame=rd(ctx,0x1fcfc);
 paint_lock_exclusive(&native_garage_lock);
 generation=garage_generation;
 for(unsigned i=0;i<GARAGE_COUNT;i++){
   char *d=(char*)garage_slot_names[i];const u8*s=native_garage_slots+i*GARAGE_RECORD;
   garage_number(d,i+1);d[3]=' ';d[4]='-';d[5]=' ';
   garage_occupied[i]=s[0]!=0;count+=garage_occupied[i];
   const char *name=s[0]?(const char*)(s[1]?s+1:s+0x38):"Empty";
   unsigned j=0;for(;j<47&&name[j];j++)d[6+j]=name[j];d[6+j]=0;
 }
 paint_unlock_exclusive(&native_garage_lock);
 if(drag_slot>=0&&(!idle||generation!=drag_generation||(u32)(frame-drag_frame)>1))garage_list_cancel();
 float mx=*(float*)ctx,my=*(float*)(ctx+4);
 int down=ctx[8]!=0;
 if(drag_slot>=0){
   float dx=mx-drag_x,dy=my-drag_y;
   if(dx*dx+dy*dy>25.f)drag_moved=1;
   drag_frame=frame;
 }
 char status[]="000 / 100 saved - click to select, drag to reorder";
 garage_number(status,count);status[3]=' ';native_heading(status,0,0);
 /* Allocate all remaining content height; retain a minimum scroll region
    when the parent menu is very short. */
 float h=native_avail_height()-12.f;
 if(!(h>=160.f))h=160.f;else if(h>1600.f)h=1600.f;
 float size[2]={0,h};
 int opened=native_scroll_begin("##plus_live_garage",size,1,1);
 if(opened){
   void*dl=current_dl();
   const float*clip=dl?native_clip(dl):0;
   if(dl&&clip){
     u32 accent=native_pack((float*)(ctx+0xb4))&0xffffffu;
     u32 half=(accent&0xfefefeu)>>1,quarter=(half&0xfefefeu)>>1;
     u32 fg=native_pack((float*)(ctx+0x144))&0xffffffu;
     for(int i=0;i<GARAGE_COUNT;i++){
       union{u64 bits;float f[2];}sz={0};sz.f[0]=-1.f;sz.f[1]=26.f;
       float bb[4];native_rect(bb,sz.bits,0);
       if(!native_rect_visible(bb))continue;
       u8 hover=0,held=0;
       int clicked=native_behavior(bb,0x685a1000+i,&hover,&held);
       int hit=mx>=bb[0]&&mx<bb[2]&&my>=bb[1]&&my<bb[3]&&mx>=clip[0]&&mx<clip[2]&&my>=clip[1]&&my<clip[3];
       if(hit&&hover)hovered=i;
       if(idle&&drag_slot<0&&held&&hit&&garage_occupied[i]&&ctx[0x1fce3]){
         drag_slot=i;drag_generation=generation;drag_frame=frame;drag_x=mx;drag_y=my;drag_moved=0;
       }
       if(idle&&clicked&&drag_slot<0){native_set_value(native_garage_ids[0],(float)i);selected=i;}
       int target=hit&&hover&&drag_slot>=0&&drag_moved&&i!=drag_slot;
       u32 bg=target?(0xd0000000u|half):i==selected?(0xc0000000u|half):i==drag_slot?(0xa0000000u|quarter):hover?(0x90000000u|quarter):i&1?0x301f1f1fu:0x20141414u;
       native_fill(dl,bb,bb+2,bg,2,15);
       if(target||i==selected||i==drag_slot){
         float bar[2]={bb[0]+3,bb[3]};native_fill(dl,bb,bar,0xff000000u|accent,2,15);
       }
       float xy[2]={bb[0]+8,bb[1]+3};
       float width=bb[2]-bb[0]-16;
       if(width>12)garage_list_text(dl,ctx,xy,fg|(garage_occupied[i]?0xff000000u:0x90000000u),(const char*)garage_slot_names[i],width);
     }
   }
 }
 native_scroll_end();
 if(drag_slot>=0&&!down){
   if(idle&&generation==drag_generation&&hovered>=0&&ctx[0x1fce6]){
     if(drag_moved&&hovered!=drag_slot){
       garage_move_generation=generation;
       __atomic_store_n(&garage_move_request,((unsigned)(drag_slot+1)<<8)|(unsigned)(hovered+1),__ATOMIC_RELEASE);
     }else if(hovered==drag_slot){native_set_value(native_garage_ids[0],(float)drag_slot);}
   }
   garage_list_cancel();
 }
}

static GEX void garage_move_tick(void){
 unsigned q=__atomic_exchange_n(&garage_move_request,0,__ATOMIC_ACQ_REL);
 if(!q)return;
 unsigned a=(q>>8)-1,b=(q&255)-1;
 if(a>=GARAGE_COUNT||b>=GARAGE_COUNT||a==b||!garage_ready||garage_spawn_state||garage_save_request||garage_delete_request||garage_spawn_request)return;
 int moved=0;
 paint_lock_exclusive(&native_garage_lock);
 u8 *s=native_garage_slots+a*GARAGE_RECORD,*d=native_garage_slots+b*GARAGE_RECORD;
 if(garage_generation==garage_move_generation&&s[0]){
   if(!d[0]){
     for(unsigned i=0;i<GARAGE_RECORD;i++){u8 x=s[i];s[i]=d[i];d[i]=x;}
   }else{
     /* Rotate the entire interval, preserving every byte and list order. */
     int step=b>a?1:-1;
     for(int pos=(int)a;pos!=(int)b;pos+=step){
       u8 *x=native_garage_slots+pos*GARAGE_RECORD,*y=x+step*GARAGE_RECORD;
       for(unsigned i=0;i<GARAGE_RECORD;i++){u8 c=x[i];x[i]=y[i];y[i]=c;}
     }
   }
   __atomic_add_fetch(&garage_generation,1,__ATOMIC_ACQ_REL);moved=1;
 }
 paint_unlock_exclusive(&native_garage_lock);
 if(moved){garage_request_write();__atomic_store_n(&garage_dirty,1,__ATOMIC_RELEASE);__atomic_store_n(&garage_move_result,b+1,__ATOMIC_RELEASE);}
}
GEX void garage_spawn_hook(int slot,void*p){
 if(clone_pending)slot=CLONE_SLOT;
 /* Capture the player at the accepted spawn request, not at a random later tick. */
 if(!garage_spawn_state){
   inside_target=0;
   inside_armed=inside_id>=0&&get_bool(inside_id);
   inside_player=inside_armed?(u64)game_player():0;
 }
 native_garage_spawn(slot,p);
 if(clone_pending&&(garage_spawn_state||!garage_spawn_request))clone_pending=0;
 if(!garage_spawn_state){inside_armed=0;inside_player=0;}
}
static GEX void garage_seat(u64 v){
 if(!inside_armed)return;
 inside_armed=0;
 if(!inside_player||inside_player!=(u64)game_player()||game_loading||game_blocked())return;
 u64 ctx[40] __attribute__((aligned(16))),ped[2]={0,0},veh[2]={0,0},driver[2]={0,0};
 if(!garage_native_handle(v,veh)||!(veh[0]|veh[1]))return;
 garage_ctx_init(ctx);
 if(!garage_ctx_invoke(ctx,0x6471f11ff69d8a77ULL))return;
 garage_ctx_result_handle(ctx,ped);
 if(!(ped[0]|ped[1])||inside_player!=(u64)game_player())return;
 /* Refuse to displace somebody who entered during restoration. */
 garage_ctx_init(ctx);garage_ctx_handle(ctx,veh);garage_ctx_u32(ctx,0xffffffffu);
 if(!garage_ctx_invoke(ctx,0x8f49ac9944bf22ddULL))return;
 garage_ctx_result_handle(ctx,driver);
 if(driver[0]|driver[1])return;
 garage_ctx_init(ctx);garage_ctx_handle(ctx,ped);garage_ctx_handle(ctx,veh);garage_ctx_u32(ctx,0xffffffffu);
 if(garage_ctx_invoke(ctx,0xee3a097b6582f6ebULL))logmsg("[PlusGarage] Spawn Inside: driver seat request submitted.");
}
GEX void garage_tick_hook(void*p){
 garage_move_tick();feature_garage_tick(p);native_garage_tick(p);
 if(inside_target){u64 v=inside_target;inside_target=0;garage_seat(v);}
}
