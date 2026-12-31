/* Real relocated menu rendering: mock the native group, row and card API. */
static TestGroup grouped_player[]={{"Player"},{"Wanted level"},{"Clothing"},{"Partner"}};
static TestGroup grouped_world[]={{"World"},{"Police response"},{"Audio controls"},{"Keypad codes"},{"Things to find"},{"Fishing and hunting"},{"Crowd"},{"Cut Content"}};
static TestGroup grouped_cheats[]={{"The game's own cheats"},{"Combat"},{"Player"},{"Vehicles"},{"World"}};
static TestGroup grouped_vehicles[]={{"Add-ons - Vehicle Appearance"},{"Garage and special models"},{"Wheels"}};
static TestGroup grouped_overlay[]={{"Addons - People Appearance"},{"Tactical radar & minimap"},{"Overlay"}};
static TestGroup grouped_esp[]={{"Colours"},{"Key & Valuable Finder"}};
static TestGroup grouped_style[]={{"Clothes and other people"},{"Take over somebody"},{"Become somebody else"},{"Profile and relationship"}};
static int group_ids[]={0,1,2,3,4,5,6,7,8,9};
static unsigned long long visible_mask;
static int visible_calls;
typedef struct {int p;const char*name;} Seen;
static Seen seen[64];static int seen_count;
static unsigned char W original_visible(TestGroup*g){return 1;}
static int card_calls,card_disabled,card_de,card_hidden;
static unsigned char mockcards[2*0x48];
static int cardids[]={0,1};
static unsigned char W cardhidden(void*c){return card_hidden&&c==mockcards+0x48;}
static void W disabledmock(unsigned char x){assert(x==1&&!card_disabled);card_disabled=1;}
static void W disabledend(void){assert(card_disabled);card_disabled=0;card_de++;}
static void W cardcallback(void){card_calls++;}
static unsigned char W groupbegin2(int p,const char*a,const char*b){
 assert(a&&b&&tab_depth>=2&&!group_depth&&seen_count<64);
 seen[seen_count++]=(Seen){p,a};group_depth++;return 1;
}
static void W row2(int id){assert(id>=0&&id<10&&group_depth==1);}
static void set_groups(int p,TestGroup*g,int n){
 for(int i=0;i<n;i++)g[i].rows=(TestVector){group_ids,group_ids+1,group_ids+1};
 putptr(m+0x1b919f0+p*24,g);putptr(m+0x1b919f0+p*24+8,g+n);
}
static void virtualtest(void){
 memset(m+0x1b919f0,0,20*24);
 set_groups(6,grouped_player,4);set_groups(9,grouped_world,8);set_groups(3,grouped_esp,2);
 set_groups(13,grouped_cheats,5);set_groups(8,grouped_vehicles,3);set_groups(4,grouped_overlay,3);set_groups(12,grouped_style,4);
 stub(0x2bb700,original_visible);stub(0x2b7190,groupbegin2);stub(0x2c73d0,row2);
 stub(0x2cd2c0,cardhidden);stub(0x2e12a0,disabledmock);stub(0x2e3ec0,disabledend);
 putptr(m+0x1b91970,mockcards);putptr(m+0x1b91978,mockcards+sizeof mockcards);
 putptr(mockcards+0x10,cardcallback);putptr(mockcards+0x48+0x10,cardcallback);
 mockcards[0x48+0x18]=3;memcpy(mockcards+0x48+0x20,"missing",8);
 *(uint64_t*)(mockcards+0x48+0x30)=7;*(uint64_t*)(mockcards+0x48+0x38)=15;
 grouped_world[1].cards=(TestVector){cardids,cardids+1,cardids+1};
 grouped_world[2].cards=(TestVector){cardids+1,cardids+2,cardids+2};
 void(W*toolbar)(void)=(void*)(extra+ADD_toolbar_render);
 void(W*header)(void)=(void*)(extra+ADD_render_header);
 void(W*selected)(int)=(void*)(extra+ADD_render_selected_page);
 int *page=(int*)(m+0x1b98f5c);
 #define MENU(label,n) do{seen_count=0;click_label=label;toolbar();assert(!click_label);selected(*page);assert(seen_count==n&&!tab_depth&&!group_depth&&!col_depth);}while(0)
 int old_cols=col_calls;
 MENU("Police & Wanted",2);assert(seen[0].p==6&&seen[1].p==9&&col_calls==old_cols+1&&card_calls==1);
 MENU("Cheats",5);for(int i=0;i<5;i++)assert(seen[i].p==13);
 MENU("NPCs & Companions",6);
 MENU("Discovery",4);int finder=0;for(int i=0;i<4;i++)if(seen[i].p==3)finder++;assert(finder==1);
 MENU("Spawner",1);assert(!strcmp(seen[0].name,"Garage and special models"));
 click_label="Overlay & Map";toolbar();click_label="Map & Radar";header();seen_count=0;selected(*page);assert(seen_count==3&&!tab_depth&&!col_depth);
 MENU("Audio & Media",1);assert(card_calls==2&&card_de==1);
 MENU("Cut Content",1);assert(!strcmp(seen[0].name,"Cut Content"));
 click_label="Search";toolbar();assert(m[0x1b97618]);
 wr32(records+8,13);putptr(records+16,"Vehicles");wr32(m+0x1499e4c,0);
 *page=13;m[0x1b97618]=0;toolbar();seen_count=0;selected(*page);
 assert(seen_count==5&&(*page==13)&&!tab_depth);
 int(W*cat)(int,const char*)=(void*)(extra+ADD_category_for_group);
 int npc=cat(6,"Partner"),discovery=cat(9,"Things to find"),cheats=cat(13,"Combat");
 const char*names[]={"Enemies","Crowd","Gangs","People around you","Ragdoll","Clothes and other people","Take over somebody","Become somebody else","Profile and relationship"};
 for(int i=0;i<9;i++)assert(cat(9,names[i])==npc);
 assert(cat(13,"Vehicles")==cheats&&cat(8,"Vehicles")!=cheats&&cat(3,"Key and valuables finder")==discovery);
 menu_width=480;MENU("Discovery",4);assert(last_col_n==1);menu_width=1000;
 puts("PASS layout: shared columns across native source pages, original row/card callbacks, full-width cards, disabled gates, narrow-window fallback, all requested destinations, Cheats rail and search.");
}
static void W cheatregmock(void*v,int n){
 unsigned char*p=v;assert(n==2&&*(float*)(p+36)==1&&*(float*)(p+80+36)==0);
}
static void cheattest(void){
 unsigned char rows[160]={0};putptr(rows,"cheat.notaint");putptr(rows+80,"cheat.ammo.inf");
 stub(0x263760,cheatregmock);
 ((void(W*)(void*,int))(extra+ADD_register_cheats_default))(rows,2);
 puts("PASS Keep my save clean registration defaults ON, other native cheats unchanged.");
}
extern void run_auto_mark(void*,void*,int,int*,int);
static int manual_click;
static unsigned char W manual_mock(int id){if(id!=123){assert(id>=0&&id<rows);return 0;}return manual_click;}
static void autotest(void){
 unsigned char slot[0xa8]={0};int list[]={-1,99};int cat=2;
 stub(0x2cc410,manual_mock);
 putptr(m+0x2374900+cat*0xa0,slot);putptr(m+0x2374900+cat*0xa0+8,slot+sizeof slot);
 wr32(slot+0x34,3);wr32(slot+0x38,3);wr32(m+0x2376400,0);wr32(m+0x14baa68,~0u);wr32(m+0x2376b84,0);
 wr32(extra+ADD_auto_consume_cat,cat);extra[ADD_auto_consume_busy]=0;
 unsigned char(W*consume)(int)=(void*)(extra+ADD_auto_consume);
 run_auto_mark(extra+ADD_auto_mark,slot,1,list,cat);
 assert(rd32(slot+0xa0)==1&&rd32(slot+0x38)==99&&(rd32(extra+ADD_auto_mask)&4));
 wr32(m+0x2376400,1);assert(!consume(123)&&(rd32(extra+ADD_auto_mask)&4));
 wr32(m+0x2376400,0);assert(consume(123)&&!(rd32(extra+ADD_auto_mask)&4));assert(!consume(123));
 run_auto_mark(extra+ADD_auto_mark,slot,0,list,cat);assert(rd32(slot+0x38)==~0u&&consume(123));
 run_auto_mark(extra+ADD_auto_mark,slot,1,list,cat);assert(rd32(extra+ADD_auto_mask)&4);
 wr32(m+0x23762e8,11);assert(!consume(123)&&!rd32(extra+ADD_auto_mask));
 manual_click=1;assert(consume(123));
 puts("PASS Mod Shop auto-apply: actual selection detour, fitted mismatch, stock removal, worker busy, one-shot, generation invalidation, manual apply.");
}
