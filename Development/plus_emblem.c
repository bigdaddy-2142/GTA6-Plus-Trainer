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
/* Custom Plus controls don't have registry rows. Use the same badge on
   their existing native combo widgets without changing labels/IDs. */
typedef struct {u8 *window;float x,width;} EmblemLayout;
static EmblemLayout emblem_begin(void){
 EmblemLayout l={0,0,0};
 if(!gui_context)return l;
 u8*w=ptr(gui_context,0x1fa90);if(!w)return l;
 float width=native_width(),x=*(float*)(w+0x2d4),y=*(float*)(w+0x2d8);
 if(!(width>=96&&width<32768&&x>-32768&&x<32768&&y>-32768&&y<32768))return l;
 l.window=w;l.x=x;l.width=*(float*)(w+0x2cc);
 plus_emblem_draw(w+0x58,x+9,y+10);
 *(float*)(w+0x2d4)=x+19;*(float*)(w+0x2cc)=width-19;
 return l;
}
static void emblem_end(const EmblemLayout*l){
 if(l->window&&gui_context&&ptr(gui_context,0x1fa90)==l->window){
   *(float*)(l->window+0x2d4)=l->x;*(float*)(l->window+0x2cc)=l->width;
 }
}
