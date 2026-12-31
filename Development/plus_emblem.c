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
 "addon.blip.safe.dead\0"
 "addon.blip.safe.people\0"
 "addon.blip.safe.maxped\0"
 "addon.blip.safe.maxveh\0"
 "addon.blip.safe.on\0"
 "addon.blip.safe.enemies\0"
 "addon.blip.safe.range\0"
 "addon.blip.size\0"
 "addon.blip.safe.vehicles\0"
 "addon.blip.safe.wreck\0"
 "esp.opacity.colours\0"
 "esp.opacity.faction\0"
 "esp.opacity.gang\0"
 "esp.opacity.tag\0"
 "plus.knives.unlimited\0"
 "plus.basketballs.unlimited\0"
 "plus.body.character\0"
 "plus.garage.inside\0"
 "plus.screenshot.enabled\0"
 "plus.screenshot.hotkey\0"
 "plus.input.capture\0"
 "plus.theme.preset\0"
 "plus.player.stayclean\0"
 "plus.garage.clone.nearest\0"
 "plus.garage.save.nearest\0"
 "plus.garage.rename\0"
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
 u8 *window; float base,cursor,width,inset,left,y; u64 key; u8 plus,drawn,rect_valid;
 const char *label; float rect[4];
} RowIconLayout;
static RowIconLayout icon_scope;
u8 row_label_active;
static int row_icons_begin(float width,u64 key,int plus){
 if(icon_scope.window||!gui_context||!(width>=96&&width<32768))return 0;
 u8*w=ptr(gui_context,0x1fa90);if(!w)return 0;
 float base=*(float*)(w+0x2c8),cursor=*(float*)(w+0x2d4),y=*(float*)(w+0x2d8);
 float left=base+*(float*)(gui_context+0x20c4c);
 float inset=(key?20.0f:0)+(plus?19.0f:0);
 if(!inset||!(left>-32768&&left<32768&&cursor>-32768&&cursor<32768&&y>-32768&&y<32768))return 0;
 icon_scope=(RowIconLayout){.window=w,.base=base,.cursor=cursor,.width=*(float*)(w+0x2cc),.inset=inset,.left=left,.y=y,.key=key,.plus=plus};
 *(float*)(w+0x2c8)=base+inset;
 *(float*)(w+0x2d4)=cursor+inset;
 *(float*)(w+0x2cc)=width-inset;
 row_label_active=1;
 return 1;
}
static void row_draw_icons(RowIconLayout*l,float y,float h){
 if(l->drawn)return;
 l->drawn=1;
 float bb[4]={l->left,y,l->left+l->inset,y+h};
 if(!native_rect_visible(bb))return;
 if(l->key){bb[2]=l->left+20;favorite_draw_slot(l->window+0x58,bb,l->key);}
 if(l->plus)plus_emblem_draw(l->window+0x58,l->left+(l->key?29.0f:9.0f),y+h*0.5f);
}
static void row_icons_end(void){
 RowIconLayout*l=&icon_scope;
 if(l->window&&gui_context&&ptr(gui_context,0x1fa90)==l->window){
   if(!l->drawn&&l->rect_valid)row_draw_icons(l,l->rect[1],l->rect[3]-l->rect[1]);
   *(float*)(l->window+0x2c8)=l->base;
   *(float*)(l->window+0x2d4)=l->cursor;
   *(float*)(l->window+0x2cc)=l->width;
 }
 l->window=0;row_label_active=0;
}
/* The first real row rectangle is only a fallback for unlabelled rows.
   Native same-line allocations can use a cached right origin rather than
   window+2c8, so also check the actual rendered label below. */
float *row_rect_hook(float*out,u64 size,float minimum){
 float *r=native_rect(out,size,minimum);
 RowIconLayout*l=&icon_scope;
 if(!l->window||l->rect_valid||!r||!gui_context||ptr(gui_context,0x1fa90)!=l->window)return r;
 float x=l->left,y=r[1],h=r[3]-y,dx=r[0]-x,dy=y-l->y;
 if(!(dx>=-1&&dx<=l->inset+1&&dy>=-1&&dy<=1&&h>=14&&h<128&&r[2]>x+l->inset+8))return r;
 if(r[0]<x+l->inset)r[0]=x+l->inset;
 for(int i=0;i<4;i++)l->rect[i]=r[i];
 l->rect_valid=1;
 return r;
}
const char *row_label_translate(const char*s){
 const char*t=translate(s);
 if(row_label_active)icon_scope.label=t;
 return t;
}
static int row_label_equal(const char*a,const char*b){
 if(!a||!b||!*a||!*b)return 0;
 if(a==b)return 1;
 for(unsigned i=0;i<240;i++){
   int ae=!a[i]||(a[i]=='#'&&a[i+1]=='#'),be=!b[i]||(b[i]=='#'&&b[i+1]=='#');
   if(ae||be)return ae&&be;
   if(a[i]!=b[i])return 0;
 }
 return 0;
}
/* Both basic and clipped/truncated native font renderers use this boundary.
   Align icons to the actual label baseline, not an earlier sub-widget, and
   clamp the label origin if the native same-line path reset the left inset.
   Do not move values, hotkeys, buttons, tooltips or unrelated text. */
static const float *row_label_xy(void*dl,void*font,const float*xy,const char*label,float*out){
 RowIconLayout*l=&icon_scope;
 if(!row_label_active||!xy||!l->window||!gui_context||ptr(gui_context,0x1fa90)!=l->window||
    dl!=l->window+0x58||!row_label_equal(l->label,label))return xy;
 float x=xy[0],y=xy[1];
 if(!(x>=l->left-8&&x<=l->left+l->inset+20&&y>=l->y-4&&y<l->y+96))return xy;
 float target=l->left+l->inset;
 if(!l->drawn){
   float h[2]={0,0};if(font)measure_text(font,h,label,0);
   if(!(h[1]>=8&&h[1]<=48))h[1]=14;
   row_draw_icons(l,y,h[1]);
 }
 if(x<target){out[0]=target;out[1]=y;return out;}
 return xy;
}
extern void native_extended_text(void*,void*,const float*,u32,const char*,float,const char*);
void row_extended_text(void*dl,void*font,const float*xy,u32 rgba,const char*label,float maxwidth,const char*end){
 float adjusted[2];const float*pos=row_label_xy(dl,font,xy,label,adjusted);
 if(pos!=xy&&maxwidth>0){float d=pos[0]-xy[0];maxwidth=maxwidth>d?maxwidth-d:1;}
 native_extended_text(dl,font,pos,rgba,label,maxwidth,end);
}
static int emblem_begin(void){return row_icons_begin(native_width(),0,1);}
static void emblem_end(int begun){if(begun)row_icons_end();}
