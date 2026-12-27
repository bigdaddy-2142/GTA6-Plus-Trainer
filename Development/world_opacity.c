/* World ESP: native category indexes verified against the 1.0.6 label table.
   Grouped pickups contain only item families, as checked in the native switch. */
enum {W_ITEMS,W_VEHICLES,W_OBJECTIVES,W_ANIMALS,W_PLACES,W_SECTIONS};
static int world_global_ids[2];
static float section_factors[W_SECTIONS][2];
static float global_factors[2];
static int world_initialized;
int world_pending_type;
extern float world_marker_factor,world_text_factor;
extern void native_world_first(void*,void*);
extern int native_world_inventory(void*,void*);
extern int native_world_grouped(void*);
extern void native_poly(void*,const float*,int,u32);
extern int native_world_target(void*);
extern void native_world_label(void*,void*,const char*,float,float*,int,int,int);
extern void native_world_objective(int,void*,int,const char*,float,float*);
extern void native_world_text(void*,void*,float,float,const char*,const float*,float,u8);
extern void native_circle(void*,const float*,float,u32,int);
extern void native_line(void*,const float*,const float*,u32,float);
static void register_world_sections(void){} /* Global Colours rows already registered. */
static void bind_world_sections(void){
 world_global_ids[0]=lookup("wesp.opacity.marker");world_global_ids[1]=lookup("wesp.opacity.text");
 world_initialized=1;
}
static float world_factor(int id){
 if(id<0)return 1;
 float v=get_value(id);
 if(!(v>=0))return 0;
 return v>=100?1:v*.01f;
}
static void world_refresh(void){
 for(int t=0;t<2;t++){
  global_factors[t]=world_initialized?world_factor(world_global_ids[t]):1;
  for(int i=0;i<W_SECTIONS;i++)section_factors[i][t]=global_factors[t];
 }
 world_marker_factor=global_factors[0];world_text_factor=global_factors[1];
}
static int world_section(int type){
 switch(type){
 case 8:return W_ANIMALS;
 case 9:case 16:return W_VEHICLES;
 case 4:case 7:case 11:case 12:case 13:case 14:case 15:return W_PLACES;
 case 17:case 19:return W_OBJECTIVES;
 default:return W_ITEMS;
 }
}
static void world_scope(int section){world_marker_factor=section_factors[section][0];world_text_factor=section_factors[section][1];}
static void world_restore(float m,float t){world_marker_factor=m;world_text_factor=t;}
void world_first(void*a,void*b){world_refresh();native_world_first(a,b);}
int world_inventory(void*a,void*b){
 float m=world_marker_factor,t=world_text_factor;world_scope(W_OBJECTIVES);
 int r=native_world_inventory(a,b);world_restore(m,t);return r;
}
int world_grouped(void*a){
 float m=world_marker_factor,t=world_text_factor;world_scope(W_ITEMS);
 int r=native_world_grouped(a);world_restore(m,t);return r;
}
int world_target(void*a){
 float m=world_marker_factor,t=world_text_factor;world_scope(W_OBJECTIVES);
 int r=native_world_target(a);world_restore(m,t);return r;
}
static void world_label_scoped(int sec,void*a,void*b,const char*c,float d,float*e,int f,int g,int h){
 float m=world_marker_factor,t=world_text_factor;world_scope(sec);
 native_world_label(a,b,c,d,e,f,g,h);
 world_restore(m,t);
}
void world_label_dynamic(void*a,void*b,const char*c,float d,float*e,int f,int g,int h){
 world_label_scoped(world_section(world_pending_type),a,b,c,d,e,f,g,h);
}
void world_label_items(void*a,void*b,const char*c,float d,float*e,int f,int g,int h){
 world_label_scoped(W_ITEMS,a,b,c,d,e,f,g,h);
}
void world_label_objectives(void*a,void*b,const char*c,float d,float*e,int f,int g,int h){
 world_label_scoped(W_OBJECTIVES,a,b,c,d,e,f,g,h);
}
void world_label_animals(void*a,void*b,const char*c,float d,float*e,int f,int g,int h){
 world_label_scoped(W_ANIMALS,a,b,c,d,e,f,g,h);
}
void world_objective(int a,void*b,int c,const char*d,float e,float*f){
 float m=world_marker_factor,t=world_text_factor;world_scope(W_OBJECTIVES);
 native_world_objective(a,b,c,d,e,f);world_restore(m,t);
}
static u32 alpha_mul(u32 col,float factor){
 unsigned alpha=(unsigned)((float)(col>>24)*factor+.5f);
 return (col&0xffffff)|(alpha<<24);
}
void world_poly(void*a,const float*b,int n,u32 col){native_poly(a,b,n,alpha_mul(col,world_marker_factor));}
void world_circle(void*a,const float*b,float c,u32 color,int n){native_circle(a,b,c,alpha_mul(color,world_marker_factor),n);}
void world_line(void*a,const float*b,const float*c,u32 color,float w){native_line(a,b,c,alpha_mul(color,world_marker_factor),w);}
void world_label_fill(void*a,const float*b,const float*c,u32 color,float r,int flags){native_fill(a,b,c,alpha_mul(color,world_text_factor),r,flags);}
void world_label_direct(void*a,void*b,const float*xy,u32 color,void*c,void*d){text_hook(a,b,xy,alpha_mul(color,world_text_factor),c,d);}
void world_label_text(void*a,void*b,float x,float y,const char*label,const float*rgba,float size,u8 shadow){
 /* Scale the newly appended label geometry, including its built-in shadow/background.
    This avoids mutating the shared colour context and preserves original RGB. */
 u8*dl=a;
 if(world_text_factor>=1||!dl||!valid_count(dl,0)||!valid_count(dl,0x30)){
  native_world_text(a,b,x,y,label,rgba,size,shadow);return;
 }
 if(world_text_factor<=0)return;
 unsigned v=rd(dl,8),r=rd(dl,0x38);
 native_world_text(a,b,x,y,label,rgba,size,shadow);
 if(!valid_count(dl,0)||!valid_count(dl,0x30))return;
 u8*vb=ptr(dl,0),*rb=ptr(dl,0x30);
 for(unsigned i=v;i<rd(dl,8);i++){u8*p=vb+i*20+11;*p=(u8)((float)*p*world_text_factor+.5f);}
 for(unsigned i=r;i<rd(dl,0x38);i++){u8*p=rb+i*48+43;*p=(u8)((float)*p*world_text_factor+.5f);}
}
