/* Neon Plus provenance emblem. Exact keys are the full registration list
   emitted by this build's 1.0.6 Plus registration harness. Vanilla keys,
   shifted native groups, existing cheat defaults and native menu rows
   are intentionally excluded. Match stable keys, never translated labels. */
extern void native_line(void*,const float*,const float*,u32,float);
extern void native_poly(void*,const float*,int,u32);
static const char plus_option_keys[] =
 "addon.blip.a0.icon\0"
 "addon.blip.a0.pulse\0"
 "addon.blip.a0.style\0"
 "addon.blip.a1.icon\0"
 "addon.blip.a1.pulse\0"
 "addon.blip.a1.style\0"
 "addon.blip.a2.icon\0"
 "addon.blip.a2.pulse\0"
 "addon.blip.a2.style\0"
 "addon.blip.a3.icon\0"
 "addon.blip.a3.pulse\0"
 "addon.blip.a3.style\0"
 "addon.blip.a4.icon\0"
 "addon.blip.a4.pulse\0"
 "addon.blip.a4.style\0"
 "addon.blip.a5.icon\0"
 "addon.blip.a5.pulse\0"
 "addon.blip.a5.style\0"
 "addon.blip.a6.icon\0"
 "addon.blip.a6.pulse\0"
 "addon.blip.a6.style\0"
 "addon.blip.a7.icon\0"
 "addon.blip.a7.pulse\0"
 "addon.blip.a7.style\0"
 "addon.blip.a8.icon\0"
 "addon.blip.a8.pulse\0"
 "addon.blip.a8.style\0"
 "addon.blip.dead\0"
 "addon.blip.hostile\0"
 "addon.blip.maxped\0"
 "addon.blip.maxveh\0"
 "addon.blip.on\0"
 "addon.blip.people\0"
 "addon.blip.range\0"
 "addon.blip.size\0"
 "addon.blip.vehicles\0"
 "addon.blip.wreck\0"
 "esp.opacity.colours\0"
 "esp.opacity.faction\0"
 "esp.opacity.gang\0"
 "esp.opacity.tag\0"
 "plus.knives.unlimited\0"
 "plus.parachute.unlimited\0"
 "plus.siren.env.directional\0"
 "plus.siren.env.enabled\0"
 "plus.siren.env.intensity\0"
 "plus.siren.env.npc\0"
 "plus.siren.env.range\0"
 "theme.screenposition\0"
 "theme.textshadow\0"
 "ui.menu.opacity\0"
 "veh.bounce\0"
 "veh.bounce.intensity\0"
 "wesp.opacity.marker\0"
 "wesp.opacity.text\0"
 ;
int plus_emblem_key(const char*k){
 if(!k||!*k)return 0;
 const char *p=plus_option_keys;
 while(*p){
   const char*a=p,*b=k;
   while(*a&&*b&&*a==*b){a++;b++;}
   if(!*a&&!*b)return 1;
   while(*p)p++;
   p++;
 }
 return 0;
}
static void emblem_line(void*dl,float ax,float ay,float bx,float by,u32 color,float width){
 float a[2]={ax,ay},b[2]={bx,by};
 native_line(dl,a,b,color,width);
}
/* 15px original neon sign: cyan and hot-pink diamond outline, electric
   offset shadow and high-contrast plus. All coordinates are logical GUI
   pixels and use the native clipped draw list. No texture or font assets. */
void plus_emblem_draw(void*dl,float x,float y){
 const u32 pink=0xffbd45ffu,cyan=0xffefd740u,core=0xfff1ceffu;
 float diamond[8]={x,y-7.0f,x+7.0f,y,x,y+7.0f,x-7.0f,y};
 native_poly(dl,diamond,4,0xe63e1730u);
 emblem_line(dl,x,y-7,x+7,y,pink,1.25f);
 emblem_line(dl,x+7,y,x,y+7,pink,1.25f);
 emblem_line(dl,x,y+7,x-7,y,cyan,1.25f);
 emblem_line(dl,x-7,y,x,y-7,cyan,1.25f);
 emblem_line(dl,x-2.4f,y+0.75f,x+3.6f,y+0.75f,cyan,2.6f);
 emblem_line(dl,x+0.75f,y-2.4f,x+0.75f,y+3.6f,cyan,2.6f);
 emblem_line(dl,x-3,y,x+3,y,core,2.1f);
 emblem_line(dl,x,y-3,x,y+3,core,2.1f);
}

/* Native AllocateWidget (2e60a0) uses window+2c8 PLUS the context
   indentation (20c4c), NOT the exported cursor at window+2d4.
   Reserve the real left edge and keep the native right edge unchanged.
   Use the allocated rectangle itself for the icon and hit-box Y. */
extern float *native_rect(float*,u64,float);
extern u8 native_rect_visible(float*);
static void favorite_draw_slot(void*,float*,u64);
typedef struct {
 u8 *window; float base,cursor,width,inset,left,y; u64 key; u8 plus,drawn;
} RowIconLayout;
static RowIconLayout icon_scope;
static int row_icons_begin(float width,u64 key,int plus){
 if(icon_scope.window||!gui_context||!(width>=96&&width<32768))return 0;
 u8*w=ptr(gui_context,0x1fa90);if(!w)return 0;
 float base=*(float*)(w+0x2c8),cursor=*(float*)(w+0x2d4),y=*(float*)(w+0x2d8);
 float left=base+*(float*)(gui_context+0x20c4c);
 float inset=(key?20.0f:0)+(plus?19.0f:0);
 if(!inset||!(left>-32768&&left<32768&&cursor>-32768&&cursor<32768&&y>-32768&&y<32768))return 0;
 icon_scope=(RowIconLayout){w,base,cursor,*(float*)(w+0x2cc),inset,left,y,key,plus,0};
 *(float*)(w+0x2c8)=base+inset;
 *(float*)(w+0x2d4)=cursor+inset;
 *(float*)(w+0x2cc)=width-inset;
 return 1;
}
static void row_icons_end(void){
 RowIconLayout*l=&icon_scope;
 if(l->window&&gui_context&&ptr(gui_context,0x1fa90)==l->window){
   *(float*)(l->window+0x2c8)=l->base;
   *(float*)(l->window+0x2d4)=l->cursor;
   *(float*)(l->window+0x2cc)=l->width;
 }
 l->window=0;
}
float *row_rect_hook(float*out,u64 size,float minimum){
 float *r=native_rect(out,size,minimum);
 RowIconLayout*l=&icon_scope;
 if(!l->window||l->drawn||!r||!gui_context||ptr(gui_context,0x1fa90)!=l->window)return r;
 float x=l->left,y=r[1],h=r[3]-y,dx=r[0]-(x+l->inset),dy=y-l->y;
 /* Ignore nested/right-side control allocations, and clipped rows. */
 if(!(dx>=-1&&dx<=1&&dy>=-1&&dy<=1&&h>=14&&h<128&&r[2]>r[0]))return r;
 l->drawn=1;
 if(!native_rect_visible(r))return r;
 float cy=y+h*0.5f;
 if(l->key){float bb[4]={x,y,x+20,r[3]};favorite_draw_slot(l->window+0x58,bb,l->key);}
 if(l->plus)plus_emblem_draw(l->window+0x58,x+(l->key?29.0f:9.0f),cy);
 return r;
}
static int emblem_begin(void){return row_icons_begin(native_width(),0,1);}
static void emblem_end(int begun){if(begun)row_icons_end();}
