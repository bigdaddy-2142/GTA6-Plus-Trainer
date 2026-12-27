// Execute relocated World ESP scope and alpha code, not a parallel reimplementation.
static float seen_marker,seen_label;
static int label_draws;
static unsigned seen_poly;
static void capture_world(void){
 seen_marker=*(float*)(extra+0x51a00);seen_label=*(float*)(extra+0x51a04);
}
static void W world_first_mock(void*a,void*b){capture_world();}
static int W world_group_mock(void*a){capture_world();return 17;}
static int W world_keypad_mock(void*a,void*b){capture_world();return 19;}
static void W world_label_mock(void*a,void*b,const char*c,float d,float*e,int f,int g,int h){capture_world();}
static void W world_text_mock(void*a,void*b,float x,float y,const char*s,const float*c,float sz,unsigned char sh){
 unsigned n=rd32(a+8),r=rd32(a+0x38);
 unsigned char*vb=*(unsigned char**)a,*rb=*(unsigned char**)(a+0x30);
 vb[n*20+11]=rb[r*48+43]=200;wr32(a+8,n+1);wr32(a+0x38,r+1);label_draws++;
}
static void W world_poly_mock(void*a,const float*b,int n,unsigned c){seen_poly=c;}
static int near(float a,float b){float d=a-b;return d<.0001f&&d>-.0001f;}
static void worldtest(void){
 const char*sections[]={"items","vehicles","objectives","animals","places"};
 int kinds[]={0,9,19,8,4};
 stub(0x62e950,world_first_mock);stub(0x62ef80,world_label_mock);
 stub(0x62c0b0,world_group_mock);stub(0x62cd10,world_keypad_mock);
 stub(0x30e140,world_text_mock);stub(0x2f0940,world_poly_mock);
 for(int i=0;i<5;i++){
  char k[96];snprintf(k,sizeof k,"wesp.%s.markeropacity",sections[i]);assert(lookup(k)<0);
  snprintf(k,sizeof k,"wesp.%s.labelopacity",sections[i]);assert(lookup(k)<0);
 }
 int mi=lookup("wesp.opacity.marker"),ti=lookup("wesp.opacity.text");
 assert(mi>=0&&ti>=0&&pages[mi]==3&&pages[ti]==3&&available[mi]&&available[ti]);
 assert(!strcasecmp(rowgroups[mi],"Colours")&&!strcasecmp(rowgroups[ti],"Colours"));
 value=80;
 ((void(W*)(void*,void*))(extra+ADD_world_first))(0,0);assert(near(seen_marker,.8f)&&near(seen_label,.8f));
 for(int i=0;i<5;i++){
  wr32(extra+ADD_world_pending_type,kinds[i]);
  ((void(W*)(void*,void*,const char*,float,float*,int,int,int))(extra+ADD_world_label_dynamic))(0,0,"label",1,0,0,0,0);
  assert(near(seen_marker,.8f)&&near(seen_label,.8f));
  assert(near(*(float*)(extra+0x51a00),.8f)&&near(*(float*)(extra+0x51a04),.8f));
 }
 assert(((int(W*)(void*))(extra+ADD_world_grouped))(0)==17&&near(seen_marker,.8f)&&near(seen_label,.8f));
 assert(((int(W*)(void*,void*))(extra+ADD_world_inventory))(0,0)==19&&near(seen_marker,.8f)&&near(seen_label,.8f));
 *(float*)(extra+0x51a00)=.25f;
 ((void(W*)(void*,const float*,int,unsigned))(extra+ADD_world_poly))(0,0,4,0xc8112233);assert(seen_poly==0x32112233);
 unsigned char list[0x40]={0},v[60]={0},r[144]={0};drawlist(list,v,r,1,3);v[11]=r[43]=167;
 void(W*draw)(void*,void*,float,float,const char*,const float*,float,unsigned char)=(void*)(extra+ADD_world_label_text);
 *(float*)(extra+0x51a04)=.5f;draw(list,0,0,0,"label",0,12,1);
 assert(label_draws==1&&v[11]==167&&r[43]==167&&v[31]==100&&r[91]==100);
 *(float*)(extra+0x51a04)=0;draw(list,0,0,0,"label",0,12,1);assert(label_draws==1);
 *(float*)(extra+0x51a04)=1;draw(list,0,0,0,"label",0,12,1);assert(label_draws==2&&v[51]==200&&r[139]==200);
 value=100;
 puts("PASS World ESP: only two global Colours controls, all five categories, shared marker and label scopes, grouped items/keypads, polygon alpha, new label geometry only, zero and full opacity.");
}
