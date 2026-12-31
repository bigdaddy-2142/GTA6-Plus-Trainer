/* Additive, version-locked Plus settings. Never retain game entity pointers
 * between ticks. The transient clone record is not part of the 100-slot store. */
extern void logmsg(const char*,...);
#define FEX __attribute__((section(".featuretext")))
static int vice_theme_id=-1,stay_clean_id=-1,clone_near_id=-1,save_near_id=-1,rename_vehicle_id=-1;
static const char *vice_theme_choices[2];
static FEX void feature_register(void){
 Row r={"plus.theme.preset",17,"Theme","Plus menu theme",4,0,0,1,0,
 "Plus / Vice City uses a tropical neon palette. Travers preset uses the original theme and its color settings.",
 vice_theme_choices,2,0x20};
 vice_theme_choices[0]="Plus / Vice City";vice_theme_choices[1]="Travers preset";
 register_rows(&r,1);
 add_row("plus.player.stayclean",6,"Clean and dirty","Stay Clean",0,0,0,1,0,
 "Periodically clears blood and environmental dirt without changing wet clothes or sweat.");
 add_row("plus.garage.clone.nearest",8,"Saved vehicle garage","Clone Nearest Vehicle",7,0,0,0,"Clone",
 "Copy the nearest vehicle within 50 m using the saved-vehicle restoration system. Does not use a save slot or copy trackers.");
 add_row("plus.garage.save.nearest",8,"Saved vehicle garage","Save Nearest Vehicle",7,0,0,0,"Save",
 "Save the nearest vehicle within 50 m to the selected slot, using the entered name. Replaces that slot; trackers are excluded.");
 add_row("plus.garage.rename",8,"Saved vehicle garage","Rename Vehicle",7,0,0,0,"Rename",
 "Rename the selected saved vehicle using the Vehicle name field. Does not change any modifications or require a live vehicle.");
}
static FEX void feature_bind(void){
 vice_theme_id=lookup("plus.theme.preset");stay_clean_id=lookup("plus.player.stayclean");
 clone_near_id=lookup("plus.garage.clone.nearest");save_near_id=lookup("plus.garage.save.nearest");
 rename_vehicle_id=lookup("plus.garage.rename");
 int ids[]={vice_theme_id,stay_clean_id,clone_near_id,save_near_id,rename_vehicle_id};
 for(unsigned i=0;i<5;i++)if(ids[i]>=0)set_avail(ids[i],1,0);
}
/* Stock theme role offsets, verified against the native 28-entry role table.
 * Scope the palette to Plus menu drawing so native presets remain unmodified.
 * Preserve the native opacity of window and shadow roles. */
static const unsigned short vice_offsets[]={0x00,0x20,0x10,0x104,0x30,0x40,0x50,0x174,
 0x60,0x70,0x124,0x134,0x144,0x80,0x164,0x1a4,0x154,0x1b4,0x1c4,0x90,0xa0,0x184,0x1e8,0x194,0xb0,0x114,0xc0,0xd0};
static const unsigned int vice_colors[]={
 0x39e5dc,0xff55b4,0xa83682,0x171326,0x160f25,0x20152e,0x38203c,0x21162e,
 0x30233f,0x593454,0x33263e,0xa93483,0xff95d3,0x65405f,0xff67b9,0x9f648f,
 0x100a18,0xef80d1,0x42263c,0xfff2fa,0xcdb6d5,0x806c8b,0x100817,0x783c7a,
 0xff5578,0x180b20,0xffc46b,0x5ee8ad};
typedef struct { u8*style;float prev[28][4],applied[28][4]; } ViceThemeFrame;
extern void native_set_value(int,float);
extern u8 native_theme_combo(const char*,int*,const char*const*,int);
static FEX int vice_theme_active(void){
 /* The stock Theme page draws its own widgets, not registered row widgets. */
 if(vice_theme_id<0)vice_theme_id=lookup("plus.theme.preset");
 return vice_theme_id<0||get_value(vice_theme_id)<0.5f;
}
static FEX void vice_theme_apply(u8*ctx){
 if(!ctx||!vice_theme_active())return;
 for(unsigned i=0;i<28;i++){
   float*p=(float*)(ctx+0xb4+vice_offsets[i]);unsigned c=vice_colors[i];
   p[0]=(float)((c>>16)&255)/255.f;p[1]=(float)((c>>8)&255)/255.f;p[2]=(float)(c&255)/255.f;
 }
}
/* Hook the native seven-choice Preset control itself. Keep the original
   stored native preset index in range, and persist the Plus choice in the
   existing per-profile Plus setting. No native profile schema changes. */
FEX u8 feature_theme_combo(const char*label,int*selected,const char*const*choices,int count){
 if(!selected||!choices||count!=7)return native_theme_combo(label,selected,choices,count);
 const char*all[8];for(int i=0;i<7;i++)all[i]=choices[i];all[7]="Plus / Vice City";
 int chosen=vice_theme_active()?7:*selected;
 if((unsigned)chosen>7)chosen=7;
 if(!native_theme_combo(label,&chosen,all,8))return 0;
 if(chosen==7){
   if(vice_theme_id>=0)native_set_value(vice_theme_id,0.f);
   vice_theme_apply(gui_context);
   return 0; /* no out-of-range index passed back to Travers */
 }
 if((unsigned)chosen>=7)return 0;
 if(vice_theme_id>=0)native_set_value(vice_theme_id,1.f);
 *selected=chosen;return 1;
}
static FEX void theme_begin(ViceThemeFrame*f,u8*ctx){
 f->style=0;
 if(!ctx||!vice_theme_active())return;
 f->style=ctx+0xb4;
 for(unsigned i=0;i<28;i++){
   float *p=(float*)(f->style+vice_offsets[i]);
   unsigned c=vice_colors[i];
   for(unsigned n=0;n<4;n++)f->prev[i][n]=p[n];
   p[0]=(float)((c>>16)&255)/255.f;p[1]=(float)((c>>8)&255)/255.f;p[2]=(float)(c&255)/255.f;
   for(unsigned n=0;n<4;n++)f->applied[i][n]=p[n];
 }
}
static FEX void theme_end(ViceThemeFrame*f,u8*ctx){
 if(!f->style||!ctx||f->style!=ctx+0xb4)return;
 /* If the original theme changed during this draw, do not overwrite its newly
  * computed colors. Restore only unmodified Plus colors. */
 for(unsigned i=0;i<28;i++){
   float *p=(float*)(f->style+vice_offsets[i]);int same=1;
   for(unsigned n=0;n<4;n++)if(p[n]!=f->applied[i][n])same=0;
   if(same)for(unsigned n=0;n<4;n++)p[n]=f->prev[i][n];
 }
}
extern u8 native_game_context_ready(void);
static FEX int feature_ready(void){
 /* The stock vehicle tick already validates this exact native context.
    Do not depend on the unrelated map/overlay/game-state flags: they may
    remain unset or blocked during ordinary on-foot gameplay. */
 return native_game_context_ready()&&game_player()!=0;
}
extern void garage_ctx_init(void*),garage_ctx_handle(void*,const u64*),garage_ctx_u32(void*,u32);
extern u8 garage_ctx_invoke(void*,u64);
extern u64*garage_ctx_result_handle(void*,u64*);
static FEX int feature_handle(void*ctx,u64 hash,u64*h){
 if(!garage_ctx_invoke(ctx,hash))return 0;
 garage_ctx_result_handle(ctx,h);return 1;
}
static FEX int feature_ped(u64*ped){
 u64 ctx[40] __attribute__((aligned(16)));
 garage_ctx_init(ctx);
 return feature_handle(ctx,0x6471f11ff69d8a77ULL,ped)&&(ped[0]|ped[1]);
}
static u32 clean_next;
static FEX void stay_clean_tick(void){
 if(stay_clean_id<0||!get_bool(stay_clean_id)||game_loading||!feature_ready()){clean_next=0;return;}
 u32 now=tick_count();
 if(clean_next&&(int32_t)(now-clean_next)<0)return;
 clean_next=now+750;
 u64 ped[2]={0},ctx[40] __attribute__((aligned(16)));
 if(!feature_ped(ped))return;
 garage_ctx_init(ctx);garage_ctx_handle(ctx,ped);
 garage_ctx_invoke(ctx,0x5a5ba7e8701dd98aULL); /* CLEAR_PED_BLOOD_DAMAGE */
 garage_ctx_init(ctx);garage_ctx_handle(ctx,ped);
 garage_ctx_invoke(ctx,0x597bad5a9a7a26aaULL); /* CLEAR_PED_ENV_DIRT */
}
/* The native Take a car worker scans the live vehicle pool. Use its
 * validated enumerator and coordinate accessor for the nearest-car actions. */
extern u8 feature_pool(u32,void*),feature_pool_valid(void*,u32),feature_position(u64,float*);
extern u64 feature_pool_at(void*,u32);
extern int feature_entity_kind(u64);
extern _Bool valid_vehicle(u64,u32*);
extern u8 garage_native_handle(u64,u64*);
extern u8 native_consume(int);
extern void native_garage_save(u64,int);
static FEX int handle_same(const u64*a,const u64*b){return a[0]==b[0]&&a[1]==b[1];}
static FEX u64 feature_nearest(void){
 u64 player=(u64)game_player(),best=0;float origin[3],pos[3],dist=2500.f;
 u8 pool[40]={0};
 if(!player||!feature_position(player,origin)||!feature_pool(0xabbe8c8u,pool))return 0;
 u32 count=*(u32*)(pool+12);if(count>0x20000u)return 0;
 for(u32 i=0;i<count;i++){
   if(!feature_pool_valid(pool,i))continue;
   u64 v=feature_pool_at(pool,i);
   u32 model=0;if(!v||feature_entity_kind(v)!=2||!feature_position(v,pos))continue;
   float x=pos[0]-origin[0],y=pos[1]-origin[1],z=pos[2]-origin[2],d=x*x+y*y+z*z;
   if(d>=0&&d<dist&&valid_vehicle(v,&model)){best=v;dist=d;}
 }
 return best;
}
