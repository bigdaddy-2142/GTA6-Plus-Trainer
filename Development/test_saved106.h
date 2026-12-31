static int garage_calls,garage_mode,garage_success;
static unsigned char W garage_native_result(void){return garage_success;}
static int garage_disk_success;
static int W garage_callback(unsigned char*s,void*l,int flush){
 assert(s==extra+0x52000&&l==m+0x1983ac8);garage_calls++;garage_mode=flush;return garage_disk_success;
}
static const char*garagekeys[]={"gar.save.slot","gar.save.now","gar.save.spawn","gar.save.delete","veh.spawn"};
static int W garage_lookup(const char*s){for(int i=0;i<5;i++)if(!strcmp(s,garagekeys[i]))return i;return -1;}
static unsigned char W garage_pageok(int p){return p!=8;}
static unsigned char W garage_gate_native(const char*s){assert(!strcmp(s,garagekeys[1]));return 0;}
static int garage_card_calls;
static int selected_slot=0,garage_write_requested;
static int W garage_get_selected(int id){assert(id==0);return selected_slot;}
static void W garage_set_selected(int id,float v){assert(id==0&&v>=0&&v<=99);selected_slot=(int)v;}
static unsigned char W garage_name_mock(const char*l,char*d,uint64_t n){
 assert(group_depth==1&&tab_depth>=2&&n==48&&l&&d);
 unsigned char(W*gate)(const char*)=(void*)(extra+ADD_saved_card_gate);
 assert(gate(garagekeys[1])==1);garage_card_calls++;return 0;
}
static int list_started,list_row,list_scroll,list_drawn,list_held=-1;
static float list_clip[4]={0,0,500,588};
static unsigned list_theme=0x3377cc, list_theme_seen;
static int list_emit;
static unsigned char list_vtx[80];
static unsigned W list_pack(const float*p){
 if(p==(float*)(guictx+0xb4))return 0xff000000|list_theme;
 assert(p==(float*)(guictx+0x144));return 0xfff1e2d3;
}
static unsigned char W list_begin(const char*s,const float*sz,unsigned char a,unsigned char b){
 assert(!strcmp(s,"##plus_live_garage")&&sz[0]==0&&sz[1]==list_clip[3]&&a==1&&b==1&&!list_started);
 list_started=1;list_row=list_drawn=0;return 1;
}
static void W list_end(void){assert(list_started&&list_row==100&&list_drawn>0);list_started=0;}
static const float* W list_clipfn(void*dl){assert(dl==window+0x58);return list_clip;}
static float* W list_rectfn(float*bb,uint64_t z,float min){
 union{uint64_t u;float f[2];}sz={z};assert(list_started&&sz.f[0]==-1&&sz.f[1]==26&&min==0);
 bb[0]=0;bb[1]=(list_row++-list_scroll)*26;bb[2]=500;bb[3]=bb[1]+26;return bb;
}
static unsigned char W list_visible(float*bb){return bb[3]>0&&bb[1]<list_clip[3];}
static unsigned char W list_behavior(float*bb,int id,unsigned char*h,unsigned char*held){
 int slot=id-0x685a1000;assert(slot>=0&&slot<100&&list_started);
 float x=*(float*)guictx,y=*(float*)(guictx+4);
 *h=x>=bb[0]&&x<bb[2]&&y>=bb[1]&&y<bb[3]&&y<list_clip[3];
 if(*h&&guictx[0x1fce3])list_held=slot;
 *held=guictx[8]&&list_held==slot;
 if(guictx[0x1fce6]&&list_held==slot){list_held=-1;return *h;}
 return 0;
}
static void W list_fill(void*d,const float*a,const float*b,unsigned color,float rounding,int flags){
 assert(d==window+0x58&&b[1]>a[1]&&rounding==2&&flags==15);
 if(b[0]-a[0]==3){assert((color&0xffffff)==list_theme);list_theme_seen++;}

}
static void W list_text(void*d,void*f,const float*xy,unsigned color,const char*s,float width,const char*end){
 assert(d==window+0x58&&f==guictx+0x2c0&&width>0&&s&&!end&&(color&0xffffff)==0xf1e2d3);list_drawn++;
 if(list_emit){
   assert(width>89&&width<90); // 100 / 1.12
   ((float*)list_vtx)[5]=xy[0]+10;((float*)list_vtx)[6]=xy[1]+20;
   wr32(d+8,2);
 }

}
static void list_mouse(int frame,int scroll,int row,int down,int press,int release){
 wr32(guictx+0x1fcfc,frame);list_scroll=scroll;
 *(float*)guictx=100;*(float*)(guictx+4)=(row-scroll)*26+10;
 guictx[8]=down;guictx[0x1fce3]=press;guictx[0x1fce6]=release;
}
static void W garage_request_mock(void){garage_write_requested++;}
static void W garage_tick_mock(void*p){(void)p;}
static void savedvehicletest(void){
 unsigned char(W*wr)(void)=(void*)(extra+ADD_garage_write_hook), (W*rd)(void)=(void*)(extra+ADD_garage_read_hook);
 stub(0x1b9820,garage_native_result);stub(0x1b02a0,garage_native_result);
 void*old=*(void**)(extra+0x20028);putptr(extra+0x20028,garage_callback);
 garage_success=0;garage_disk_success=0;assert(!wr()&&!rd()&&garage_calls==2&&garage_mode==-1);
 garage_disk_success=1;assert(rd()&&garage_calls==3&&garage_mode==-1);
 garage_success=1;assert(rd()&&garage_calls==4&&!garage_mode);assert(wr()&&garage_calls==5&&garage_mode==1);
 putptr(extra+0x20028,old);
 puts("PASS garage hooks preserve native return value, expanded array and canonical store; recover even when legacy read fails.");
 int(W*dest)(int,const char*,const char*)=(void*)(extra+ADD_record_destination);
 int saved=dest(8,"Saved vehicle garage","gar.save.slot"),spawner=dest(8,"Garage and special models","veh.spawn");
 assert(saved==spawner+1&&saved!=dest(8,"Body","veh.paint")&&saved==dest(8,"Renamed section","gar.save.spawn"));
 static TestGroup groups[2]={{"Garage and special models"},{"Garage and special models"}};
 static int a[]={0,1,2,3},b[]={4};
 memset(records,0,sizeof records);memset(values,0,sizeof values);
 for(int i=0;i<5;i++){
   unsigned char*r=records+i*0x120;
   putptr(r,(void*)garagekeys[i]);wr32(r+8,8);putptr(r+16,"Garage and special models");wr32(r+0x50,i==1?3:1);
 }
 putptr(m+0x1b919d0,records);putptr(m+0x1b919d8,records+sizeof records);putptr(m+0x1b97490,values);
 for(int i=0;i<4;i++)wr32(m+0x1983d40+i*4,i);
 memset(m+0x1b919f0,0,20*24);
 void(W*toolbar)(void)=(void*)(extra+ADD_toolbar_render);
 void(W*selected)(int)=(void*)(extra+ADD_render_selected_page);
 unsigned char(W*gate)(const char*)=(void*)(extra+ADD_saved_card_gate);
 stub(0x2cc290,garage_lookup);stub(0x2d0cc0,garage_pageok);
 ((void(W*)(void))(extra+ADD_garage_bind_inside))();
 stub(0x2a8980,garage_gate_native);stub(0x30f260,garage_name_mock);stub(0x2cd3e0,garage_get_selected);
 stub(0x2d8a40,garage_set_selected);
 stub(0x2e0a70,list_begin);stub(0x2e33e0,list_end);stub(0x2ef020,list_clipfn);
 stub(0x2e60a0,list_rectfn);stub(0x2e6040,list_visible);stub(0x2e1880,list_behavior);
 stub(0x2ed230,list_fill);stub(0x2ee220,list_text);stub(0x1cd50,list_pack);
 stub(0x2e54a0,heightfn);avail_height=600;
 list_mouse(0,0,-1,0,0,0);

 stub(0x1ad1a0,garage_request_mock);stub(0x1b7d30,garage_tick_mock);
 putptr(m+0x6ba218,lock_store);putptr(m+0x6ba208,unlock_store);
 wr32(m+0x1983b58,1);wr32(m+0x1983b5c,0);wr32(m+0x1983a40,0);wr32(m+0x1983a44,0);wr32(m+0x1983a48,0);
 m[0x1997ad0]=0;
 stub(0x2c73d0,actualrow);stub(0x2b7190,groupbegin2);menu_width=1000;
 int *page=(int*)(m+0x1b98f5c);
 int oldpage=native_page_id;
 // Reproduce missing group and unavailable native Vehicles page; save action unavailable on foot.
 click_label="Saved Vehicles";toolbar();row_mask=row_calls=seen_count=0;selected(*page);
 assert(!click_label&&*page==8&&row_mask==14&&row_calls==3&&garage_card_calls==1&&native_page_id==oldpage&&!gate(garagekeys[1]));
 assert(!group_depth&&!tab_depth&&!col_depth&&list_theme_seen);
 // Binding mismatch: the tab remains available, but no native callback runs.
 wr32(m+0x1983d44,100);row_mask=row_calls=seen_count=0;int oldheads=heading_count;
 toolbar();selected(*page);assert(row_calls==0&&garage_card_calls==1&&heading_count==oldheads+1);
 wr32(m+0x1983d44,1);
 // Recovered groups with changed names and stock card must not duplicate in Spawner.
 stub(0x2d0cc0,pageok);groups[0].rows=(TestVector){a,a+4,a+4};groups[1].rows=(TestVector){b,b+1,b+1};
 groups[0].cards=(TestVector){cardids,cardids+1,cardids+1};
 memset(mockcards,0,sizeof mockcards);putptr(mockcards+0x10,m+0x1aeee0);memcpy(mockcards+0x20,"gar.save.now",13);*(uint64_t*)(mockcards+0x30)=12;*(uint64_t*)(mockcards+0x38)=15;
 putptr(m+0x1b91970,mockcards);putptr(m+0x1b91978,mockcards+sizeof mockcards);
 putptr(m+0x1b919f0+8*24,groups);putptr(m+0x1b919f0+8*24+8,groups+2);
 click_label="Spawner";toolbar();row_mask=row_calls=seen_count=0;selected(*page);
 assert(!click_label&&row_mask==16&&row_calls==1&&garage_card_calls==1);
 click_label="Saved Vehicles";toolbar();row_mask=row_calls=seen_count=0;selected(*page);
 assert(!click_label&&row_mask==14&&row_calls==3&&garage_card_calls==2&&!gate(garagekeys[1])&&!tab_depth);
 // Click-select an empty slot, then drag an occupied record across the old limit.
 unsigned char *slots=extra+0x52000;slots[0]=1;slots[1]='A';slots[0x497]=0x51;
 slots[99*0x498]=1;slots[99*0x498+1]='B';
 slots[1*0x498]=1;slots[1*0x498+1]='C';
 // Live theme changes and available height are applied on the next render.
 list_theme=0xcc4466;list_theme_seen=0;avail_height=740;list_clip[3]=728;
 selected(*page);assert(list_theme_seen);avail_height=600;list_clip[3]=588;
 list_mouse(1,0,3,1,1,0);selected(*page);
 list_mouse(2,0,3,0,0,1);selected(*page);assert(selected_slot==3);
 list_mouse(3,0,0,1,1,0);selected(*page);
 list_mouse(4,90,98,1,0,0);selected(*page);
 list_mouse(5,90,99,0,0,1);selected(*page);
 void(W*tick)(void*)=(void*)(extra+ADD_garage_tick_hook);tick(0);
 assert(slots[1]=='C'&&slots[98*0x498+1]=='B'&&slots[99*0x498+1]=='A'&&slots[99*0x498+0x497]==0x51&&garage_write_requested==1&&rd32(m+0x1983b50)==1);
 list_mouse(6,90,99,0,0,0);selected(*page);assert(selected_slot==99);
 // Drag from 99 into an empty slot; preserve the other vehicle records.
 list_mouse(7,90,99,1,1,0);selected(*page);
 list_mouse(8,90,95,0,0,1);selected(*page);tick(0);
 list_mouse(9,90,95,0,0,0);selected(*page);
 assert(selected_slot==95&&slots[95*0x498+1]=='A'&&!slots[99*0x498]&&slots[98*0x498+1]=='B'&&garage_write_requested==2);
 // Generation mismatch cancels a drag with no storage side effect.
 list_mouse(10,90,95,1,1,0);selected(*page);
 wr32(m+0x1983b30,rd32(m+0x1983b30)+1);
 list_mouse(11,90,97,0,0,1);selected(*page);tick(0);
 assert(garage_write_requested==2&&slots[95*0x498+1]=='A');
 list_mouse(12,90,95,1,1,0);selected(*page);
 list_mouse(13,90,95,0,0,0);selected(*page);tick(0);
 assert(garage_write_requested==2);
 // Directly exercise scoped glyph scaling. Existing vertex stays unchanged.
 unsigned char*dl=window+0x58;void*oldptr=*(void**)dl;unsigned oldcount=rd32(dl+8),oldcap=rd32(dl+12);
 putptr(dl,list_vtx);wr32(dl+8,1);wr32(dl+12,4);
 ((float*)list_vtx)[0]=3;((float*)list_vtx)[1]=4;
 float anchor[2]={10,20};list_emit=1;
 ((void(W*)(void*,void*,float*,unsigned,const char*,float))(extra+ADD_garage_list_text))(dl,guictx,anchor,0xfff1e2d3u,"Car",100);
 list_emit=0;
 assert(((float*)list_vtx)[0]==3&&((float*)list_vtx)[1]==4);
 assert(((float*)list_vtx)[5]>21.19f&&((float*)list_vtx)[5]<21.21f&&((float*)list_vtx)[6]>42.39f&&((float*)list_vtx)[6]<42.41f);
 putptr(dl,oldptr);wr32(dl+8,oldcount);wr32(dl+12,oldcap);
 puts("PASS garage layout: two-column top, dynamic list height, live theme highlights, 12% larger text; prior geometry untouched.");
 puts("PASS live scroll region: all 100 row allocations, clipped rows, click selection, cross-boundary drag insertion, empty-slot drag and stale/cancelled release safety.");
 puts("PASS Saved Vehicles always visible even without native groups/on foot; exact bindings, scoped card, unavailable actions remain native, graceful initialization, no duplicate rows/cards.");
}
