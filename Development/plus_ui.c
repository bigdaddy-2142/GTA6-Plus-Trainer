/* V1.0.6 specific additive features. All symbols resolved at verified RVAs
   by the build-time linker; runtime relocation is done by the guarded loader. */
#include <stdint.h>
typedef unsigned char u8;
typedef uint32_t u32;
typedef uint64_t u64;
typedef struct {
 const char *key; u64 page; const char *group,*label;
 u32 type; float initial,min,max;
 const char *format,*description; const char **choices; u32 choice_count,flags;
} Row;
_Static_assert(sizeof(Row)==80,"registration ABI");
extern void register_rows(Row*,int);
extern int lookup(const char*);
extern void set_avail(int,int,const char*);
extern float get_value(int);
extern u8 get_bool(int);
extern void native_menu(u8*);
extern u8 native_tabs(void*,void*,void*,void*,int);
extern void text_impl(void*,void*,const float*,u32,void*,void*);
extern void native_position(const float*,u8), native_size(const float*,u8);
extern u8 *gui_context;
extern volatile u32 game_loading,game_status;
extern volatile u8 game_ready_a,game_ready_b;
extern u8 game_blocked(void);
extern void *game_player(void);
extern int game_state(void);
extern u32 (*tick_count)(void), (*thread_id)(void);
extern int (*free_library)(void*);
extern u32 bridge_status;
static int opacity_id=-1,shadow_id=-1,bounce_id=-1,intensity_id=-1,position_id=-1;
static int bounce_status=-1, anchor_last=-1;
static u32 started, last_tick;
static u8 game_seen;
static const char *positions[9];
static float root_size[2],last_display[2];
static u32 menu_thread;
u8 shadow_active;
static u8 menu_active;
typedef struct {u8 *dl;u32 v0,v1,r0,r1;} NavSpan;
static NavSpan spans[32];
static unsigned span_count;
static int skip_alpha;
static int nav_style_scope,nav_box_index;
static int *nav_box_selected;
extern u8 native_behavior(float*,int,u8*,u8*);
extern u32 native_pack(const float*);
extern void native_fill(void*,const float*,const float*,u32,float,int);

static void add_row(const char *key,u64 page,const char *group,const char *label,
                    u32 type,float def,float min,float max,const char *fmt,const char *desc) {
 Row r;
 r.key=key;r.page=page;r.group=group;r.label=label;r.type=type;
 r.initial=def;r.min=min;r.max=max;r.format=fmt;r.description=desc;
 r.choices=0;r.choice_count=0;r.flags=0;
 register_rows(&r,1);
}
static void register_world_sections(void),bind_world_sections(void);
void register_cheats_default(Row *r,int count){
 /* Native registration owns page 13 and the original cheat callbacks.
    Change only the initial value of the existing save-clean toggle. */
 if(r&&count>0&&count<=512)for(int i=0;i<count;i++){
   const char*a=r[i].key,*b="cheat.notaint";
   if(a&&r[i].type==0){while(*a&&*a==*b){a++;b++;}if(!*a&&!*b)r[i].initial=1.0f;}
 }
 register_rows(r,count);
}

#include "screenshot_ui.c"
/* Frame-scoped input capture is registered independently of the garage. */
static int capture_id=-1;
volatile u8 capture_setting=1;
extern volatile u8 native_menu_open;
extern volatile u32 native_input_teardown;
extern void (*mouse_sink_sync)(volatile u8*,volatile u8*,volatile u32*);
extern u8 native_window_filter(u32,void*);
extern u32 (*native_raw_input_data)(void*,u32,void*,u32*,u32);
__attribute__((section(".bodytext")))
static void capture_refresh(void){
 if(capture_id>=0)capture_setting=!!get_bool(capture_id);
 if(mouse_sink_sync)mouse_sink_sync(&native_menu_open,&capture_setting,&native_input_teardown);
}
/* Called after Travers passes the message to the GUI. Block ONLY physical
   mouse messages from reaching the game; stock keyboard/controller policy
   and DefWindowProc RAWINPUT cleanup remain untouched. No global hooks. */
__attribute__((section(".bodytext")))
u8 capture_window_filter(u32 msg,void* data){
 if(native_menu_open&&capture_setting){
   if(msg>=0x200&&msg<=0x20e)return 1;
   if(msg==0xff&&native_raw_input_data){
     u64 header[3]={0};u32 bytes=24;
     if(native_raw_input_data(data,0x10000005u,header,&bytes,24)==24&&
        (u32)header[0]==0)return 1;
   }
 }
 return native_window_filter(msg,data);
}
#include "plus_features.c"
#include "item_refill.c"
#include "body_shape.c"
#include "mapblips_safe.c"
extern void garage_bind_inside(void);
void register_plus2(void) {
 register_world_sections();
 add_row("ui.menu.opacity",17,"Theme","Menu Opacity (%)",2,100,25,100,"%.0f%%","Overall transparency of the trainer menu. Navigation tabs retain their native opacity.");
 add_row("theme.textshadow",17,"Theme","Text drop shadow",0,0,0,1,0,"Add a one-pixel dark shadow to menu text.");
 add_row("veh.bounce",8,"Vehicle","Vehicle Bounce",0,0,0,1,0,"Bounce on contact while driving. Requires the compatible MapBlips backend.");
 add_row("veh.bounce.intensity",8,"Vehicle","Bounce Intensity (%)",2,25,25,200,"%.0f%%","Collision bounce intensity.");
 positions[0]="Free / manual";positions[1]="Left";positions[2]="Right";positions[3]="Top";
 positions[4]="Bottom";positions[5]="Top left";positions[6]="Top right";
 positions[7]="Bottom left";positions[8]="Bottom right";
 Row r;
 r.key="theme.screenposition";r.page=17;r.group="Theme";r.label="Screen position";
 r.type=4;r.initial=0;r.min=0;r.max=8;r.format=0;r.description="Anchor the menu to a screen edge or corner.";
 r.choices=positions;r.choice_count=9;r.flags=0x20;
 register_rows(&r,1);
 register_refills();
 feature_register();
 register_body();
 add_row("plus.garage.inside",8,"Saved vehicle garage","Spawn Inside",0,0,0,1,0,"Enter the driver seat after the selected saved vehicle is restored. Off leaves you outside.");
 screenshot_register();
 add_row("plus.input.capture",15,"Input","Capture mouse input",0,1,0,1,0,"Capture the physical mouse while the menu is open, without disabling controller look. Saved with trainer settings. Off removes the Plus capture layer.");
}
static void availability(int status) {
 if(bounce_status==status)return;
 bounce_status=status;
 const char *why=status==1?0:"Requires the compatible MapBlips backend (VBC6).";
 if(bounce_id>=0)set_avail(bounce_id,status,why);
 if(intensity_id>=0)set_avail(intensity_id,status,why);
}
void bind_plus2(void) {
 bind_refills();
 feature_bind();
 screenshot_bind();
 capture_id=lookup("plus.input.capture");if(capture_id>=0)set_avail(capture_id,1,0);capture_refresh();
 bind_body();
 garage_bind_inside();
 bind_world_sections();
 opacity_id=lookup("ui.menu.opacity");shadow_id=lookup("theme.textshadow");
 bounce_id=lookup("veh.bounce");intensity_id=lookup("veh.bounce.intensity");
 position_id=lookup("theme.screenposition");
 if(opacity_id>=0)set_avail(opacity_id,1,0);
 if(shadow_id>=0)set_avail(shadow_id,1,0);
 if(position_id>=0)set_avail(position_id,1,0);
 bounce_status=-1;availability(3);
 game_seen=0;anchor_last=-1;
}
static unsigned percent(int id,unsigned def,unsigned lo,unsigned hi) {
 if(id<0)return def;
 float v=get_value(id);
 if(!(v>=lo))return lo;
 if(v>hi)return hi;
 return (unsigned)(v+0.5f);
}
void bounce_tick(u8 *backend) {
 /* The compatible backend is held by the primary Plus loader. */
 if(!backend)return;
 if(*(volatile u32*)(backend+0x484004)!=0x36434256) {
   availability(3);game_seen=0;return;
 }
 availability(1);
 u64 word=0;
 u32 now=tick_count();
 int ready=!game_loading&&!game_blocked()&&game_status==2
      &&(game_ready_a||game_ready_b)&&game_state()==1&&game_player()!=0;
 if(!ready){game_seen=0;}
 else {
   if(!game_seen||(u32)(now-last_tick)>1000){started=now;game_seen=1;}
   last_tick=now;
   if((u32)(now-started)>=5000&&bounce_id>=0&&intensity_id>=0&&get_bool(bounce_id)){
     word=((u64)now<<32)|0x10000u|percent(intensity_id,25,25,200);
   }
 }
 *(volatile u64*)(backend+0x484008)=word;
}
void check_bounce_absence(void) {
 if(bridge_status!=1){availability(3);game_seen=0;}
}
static u32 rd(u8 *p,unsigned off){return *(u32*)(p+off);}
static u8 *ptr(u8 *p,unsigned off){return *(u8**)(p+off);}
static int valid_count(u8 *dl,unsigned off) {
 u32 n=rd(dl,off+8),cap=rd(dl,off+12);
 return n<=cap&&n<=0x100000&&(!n||ptr(dl,off));
}
typedef struct{u32 id,v,r;u8 valid;} Snapshot;
static void snapshot(Snapshot *s,u8 *dl,u32 id){
 s->id=id;s->valid=valid_count(dl,0)&&valid_count(dl,0x30);
 s->v=rd(dl,8);s->r=rd(dl,0x38);
}
static u8* current_dl(void) {
 u8 *ctx=gui_context;
 if(!ctx)return 0;
 u8 *window=ptr(ctx,0x1fa90);
 return window?window+0x58:0;
}
/* Record the two native tab call sites, keeping their geometry outside the opacity pass. */
u8 tabs_hook(void *a,void*b,void*c,void*d,int n) {
 if(!menu_active)return native_tabs(a,b,c,d,n);
 u8 *dl=current_dl();
 u32 v=dl?rd(dl,8):0,r=dl?rd(dl,0x38):0;
 nav_style_scope=1;nav_box_index=0;nav_box_selected=b;
 u8 res=native_tabs(a,b,c,d,n);
 nav_style_scope=0;nav_box_selected=0;
 if(dl&&dl==current_dl()&&span_count<32) {
    u32 vend=rd(dl,8),rend=rd(dl,0x38);
    if(v<=vend&&r<=rend) {
      NavSpan *s=spans+span_count++;s->dl=dl;s->v0=v;s->v1=vend;s->r0=r;s->r1=rend;
    }else skip_alpha=1;
 }else if(dl)skip_alpha=1;
 return res;
}
static int is_nav(u8 *dl,unsigned i,int rect){
 for(unsigned j=0;j<span_count;j++) {
    NavSpan *p=spans+j;
    if(p->dl==dl&&i>=(rect?p->r0:p->v0)&&i<(rect?p->r1:p->v1))return 1;
 }
 return 0;
}
static void fade(u8*dl,Snapshot *s,unsigned pct,u32 id){
 if(!s->valid||!valid_count(dl,0)||!valid_count(dl,0x30))return;
 /* Ignore recycled windows unless the earlier buffer was truly empty. */
 if(s->id!=id&&(s->v||s->r))return;
 u32 nv=rd(dl,8),nr=rd(dl,0x38);
 if(nv<s->v||nr<s->r)return;
 u8 *v=ptr(dl,0),*r=ptr(dl,0x30);
 for(unsigned j=s->v;j<nv;j++)if(!is_nav(dl,j,0)){
    u8 *p=v+j*20+11;*p=(unsigned)*p*pct/100;
 }
 for(unsigned j=s->r;j<nr;j++)if(!is_nav(dl,j,1)){
    u8 *p=r+j*48+43;*p=(unsigned)*p*pct/100;
 }
}
static const float *row_label_xy(void*,void*,const float*,const char*,float*);
void text_hook(void*a,void*b,const float*xy,u32 rgba,void*c,void*d) {
 float adjusted[2];
 xy=row_label_xy(a,b,xy,c,adjusted);
 if(shadow_active&&xy&&(rgba>>24)&&menu_thread==thread_id()) {
   float offset[2];offset[0]=xy[0]+1.0f;offset[1]=xy[1]+1.0f;
   text_impl(a,b,offset,rgba&0xff000000u,c,d);
 }
 text_impl(a,b,xy,rgba,c,d);
}
void size_hook(const float*sz,u8 force) {
 if(menu_active&&sz){root_size[0]=sz[0];root_size[1]=sz[1];}
 native_size(sz,force);
}
void position_hook(const float*p,u8 force) {
 if(!menu_active||position_id<0||!gui_context){native_position(p,force);return;}
 unsigned choice=percent(position_id,0,0,8);
 if(!choice){anchor_last=0;native_position(p,force);return;}
 float w=*(float*)(gui_context+0x9c),h=*(float*)(gui_context+0xa0);
 float sw=root_size[0],sh=root_size[1];
 if(!(w>0&&h>0&&w<32768&&h<32768&&sw>0&&sh>0)){native_position(p,force);return;}
 if(!force&&anchor_last==(int)choice&&last_display[0]==w&&last_display[1]==h){native_position(p,force);return;}
 float dx=w-sw,dy=h-sh;
 if(dx<0)dx=0;if(dy<0)dy=0;
 float px=dx*0.5f,py=dy*0.5f;
 if(choice==1||choice==5||choice==7)px=0;
 if(choice==2||choice==6||choice==8)px=dx;
 if(choice==3||choice==5||choice==6)py=0;
 if(choice==4||choice==7||choice==8)py=dy;
 float out[2];out[0]=px;out[1]=py;
 anchor_last=(int)choice;last_display[0]=w;last_display[1]=h;
 native_position(out,1);
}
extern void garage_list_cancel(void);
void menu_hook(u8 *open){
 if(!open||!*open)garage_list_cancel();
 u8 *ctx=gui_context;
 if(!open||!*open||!ctx||rd(ctx,0x1fa88)>16){native_menu(open);capture_refresh();if(!open||!*open)anchor_last=-1;return;}
 Snapshot before[19];unsigned count=rd(ctx,0x1fa88);
 unsigned pct=percent(opacity_id,100,25,100);
 if(pct<100) {
   for(unsigned i=0;i<16;i++){
     u8 *w=ctx+0x1c808+i*0x328;
     if(i<count&&w[0x2f5])snapshot(before+i,w+0x58,rd(w,0));
     else{before[i].id=0;before[i].valid=1;before[i].v=before[i].r=0;}
   }
   for(unsigned i=0;i<3;i++)snapshot(before+16+i,ctx+0x1fe68+i*0x270,0);
 }
 span_count=0;skip_alpha=0;menu_thread=thread_id();menu_active=1;
 shadow_active=shadow_id>=0&&get_bool(shadow_id);
 ViceThemeFrame theme;theme_begin(&theme,ctx);
 native_menu(open);
 theme_end(&theme,gui_context);
 capture_refresh();
 shadow_active=0;menu_active=0;
 if(pct==100||skip_alpha||gui_context!=ctx||rd(ctx,0x1fa88)>16)return;
 for(unsigned i=0;i<rd(ctx,0x1fa88);i++) {
   u8 *w=ctx+0x1c808+i*0x328;
   if(w[0x2f5])fade(w+0x58,before+i,pct,rd(w,0));
 }
 for(unsigned i=0;i<3;i++)fade(ctx+0x1fe68+i*0x270,before+16+i,pct,0);
}
#include "plus_nav.c"

/* Only the trainer tab renderer is restyled; native IDs and interaction stay unchanged. */
u8 nav_behavior(float*rect,int id,u8*hover,u8*held) {
 u8 clicked=native_behavior(rect,id,hover,held);
 if(nav_style_scope&&menu_thread==thread_id()&&rect&&nav_box_selected&&gui_context){
   int selected=nav_box_index++==*nav_box_selected||clicked;
   u8*dl=current_dl();
   if(dl&&rect[2]-rect[0]>4&&rect[3]-rect[1]>4){
     u32 accent=native_pack((float*)(gui_context+0xb4))&0xffffff;
     float a[2]={rect[0]+1,rect[1]+1},b[2]={rect[2]-1,rect[3]-1};
     u32 half=(accent&0xfefefe)>>1,quarter=(half&0xfefefe)>>1,eighth=(half&0xfcfcfc)>>2;
     native_fill(dl,a,b,0xff000000u|(selected||*hover?accent:half),2,15);
     a[0]+=1;a[1]+=1;b[0]-=1;b[1]-=1;
     native_fill(dl,a,b,0xff000000u|(selected?half:*hover?quarter+eighth:quarter),1,15);
   }
 }
 return clicked;
}
void nav_text(void*a,void*b,const float*xy,u32 col,void*c,void*d){
 text_hook(a,b,xy,nav_style_scope&&menu_thread==thread_id()?0xffffffffu:col,c,d);
}
#include "tuning.c"

#include "world_opacity.c"
#include "saved_vehicles.c"

#include "garage_restore.c"

