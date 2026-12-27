static int inventory_original,grant_p,grant_k,read_p,read_k;
static int64_t count_p,count_k;
static void W native_inventory_mock(void){inventory_original++;}
static int64_t W itemcountmock(unsigned key){
 if(key==0x02874ce7u){read_p++;return count_p;}
 assert(key==0x9e620bd9u);read_k++;return count_k;
}
static int W itemgrantmock(unsigned key,int64_t n,int64_t*out){
 assert(n==1&&out);*out=1;
 if(key==0x02874ce7u){assert(count_p==0);grant_p++;count_p=1;}
 else{assert(key==0x9e620bd9u&&count_k==0);grant_k++;count_k=1;}
 return 1;
}
static void refilltest(void){
 int p=lookup("plus.parachute.unlimited"),k=lookup("plus.knives.unlimited");
 assert(p>=0&&k>=0&&pages[p]==6&&pages[k]==1&&!strcmp(rowgroups[p],"Survival")&&!strcmp(rowgroups[k],"Weapon mods"));
 assert(!settings[p]&&!settings[k]&&available[p]==1&&available[k]==1);
 stub(0x224540,native_inventory_mock);stub(0x2240c0,itemcountmock);stub(0x226900,itemgrantmock);
 stub(0x20b070,readyfn);stub(0x19c9b0,playerfn);stub(0x4211c0,gamestate);
 putptr(m+0x6ba2f0,clockfn);wr32(m+0x229f15c,2);m[0x229f06a]=1;
 wr32(m+0x19d07c8,1);
 void(W*tick)(void)=(void*)(extra+ADD_inventory_tick_hook);
 settings[p]=1;now=1000;
 for(;now<=6000;now+=1000)tick();
 assert(grant_p==1&&grant_k==0&&read_p==1&&read_k==0);
 tick();assert(grant_p==1&&read_p==2);
 settings[k]=1;now=8000;tick();assert(grant_k==1&&grant_p==1);
 count_k=0;count_p=0;settings[p]=0;now=9000;tick();assert(grant_k==2&&grant_p==1);
 count_k=0;wr32(m+0x229f2ac,1);now=10000;tick();assert(grant_k==2);
 wr32(m+0x229f2ac,0);count_k=-1;
 for(now=11000;now<=16000;now+=1000)tick();assert(grant_k==2);
 count_k=0;settings[k]=0;tick();assert(grant_k==2&&inventory_original==17);
 wr32(m+0x19d07c8,0);puts("PASS unlimited items: native inventory tick retained, separate toggles, zero-only grants, negative count rejection, loading delay and cooldown.");
}
static float tested_height=30;
static int star_click,star_lines,star_tris,emblem_lines,emblem_diamonds,tagged_row;
static unsigned char W starbehavior(float*b,int id,unsigned char*h,unsigned char*held){
 assert(b[0]==40&&b[1]==30&&b[2]==60&&b[3]==30+tested_height&&id);*h=1;*held=0;
 int result=star_click;star_click=0;return result;
}
static void W starline(void*d,const float*a,const float*b,unsigned c,float w){
 assert(d==window+0x58&&w>0);
 for(int i=0;i<2;i++){assert(a[i]>=0&&b[i]>=0);}
 float center=30+tested_height*0.5f;
 assert(a[1]>=center-7.01f&&a[1]<=center+7.01f&&b[1]>=center-7.01f&&b[1]<=center+7.01f);
 if(c==0xffbd45ffu||c==0xffefd740u||c==0xfff1ceffu){if(tagged_row)assert(a[0]>=62&&b[0]>=62&&a[0]<79&&b[0]<79);else assert(a[0]>=42&&b[0]>=42&&a[0]<57&&b[0]<57);emblem_lines++;}
 else {assert(a[0]>=42&&b[0]>=42&&a[0]<=56&&b[0]<=56);star_lines++;}
}
static void W starpoly(void*d,const float*a,int n,unsigned c){
 assert(d==window+0x58);
 if(n==4){assert(a[1]==30+tested_height*0.5f-7&&c==0xe63e1730u&&a[0]==a[4]&&a[2]-a[6]==14&&a[5]-a[1]==14);emblem_diamonds++;}
 else {assert(n==3&&a[0]==49&&a[1]==30+tested_height*0.5f);star_tris++;}
}
static void W starrow(int i){
 assert(i==0||i==8);
 float width=((float(W*)(void))(extra+ADD_favorite_width_hook))();
 float inset=tagged_row?39:20;
 assert(width==1000-inset&&*(float*)(window+0x2d4)==40+inset&&*(float*)(window+0x2cc)==1000-inset&&*(float*)(window+0x2c8)==35+inset);
 icon_geometry(inset,tested_height);
 // A second native allocation in the same logical option must not draw another icon.
 icon_geometry(inset,tested_height);
}
static void favoritestest(void){
 // Actual relocated star insertion and native width/cursor restoration.
 stub(0x2c73d0,starrow);stub(0x2e1880,starbehavior);stub(0x2ec8a0,starline);stub(0x2f0940,starpoly);stub(0x2e6040,iconvisible);
 *(float*)(window+0x2c8)=35;*(float*)(guictx+0x20c4c)=5;
 *(float*)(window+0x2d4)=40;*(float*)(window+0x2d8)=30;*(float*)(window+0x2cc)=1000;
 void(W*row_with_star)(int)=(void*)(extra+ADD_favorite_row);
 star_click=1;row_with_star(0);
 assert(star_tris==10&&fav_writes==1&&*(float*)(window+0x2d4)==40&&*(float*)(window+0x2cc)==1000&&*(float*)(window+0x2c8)==35);
 tested_height=38;star_click=1;row_with_star(8);assert(fav_writes==2&&star_tris==20);
 // Force a fresh load from the mock disk, and render the Favorites page.
 extra[ADD_favorites_loaded]=0;memset(extra+ADD_favorite_store,0,sizeof fav_file);
 stub(0x2c73d0,actualrow);
 void(W*toolbar)(void)=(void*)(extra+ADD_toolbar_render);
 void(W*selected)(int)=(void*)(extra+ADD_render_selected_page);
 int *page=(int*)(m+0x1b98f5c);
 click_label="Favorites";toolbar();row_mask=0;row_calls=0;selected(*page);
 assert(!click_label&&row_mask==0x101&&row_calls==2&&last_col_n==2);
 stub(0x2c73d0,starrow);star_click=1;row_with_star(0);
 assert(fav_writes==3&&star_lines==10);
 stub(0x2c73d0,actualrow);row_mask=0;row_calls=0;selected(*page);
 assert(row_mask==0x100&&row_calls==1);
 click_label="Player";toolbar();assert(!click_label);
 // Direct row destination checks, including mixed groups and protected tabs.
 int(W*dest)(int,const char*,const char*)=(void*)(extra+ADD_record_destination);
 int money=dest(6,"Money","pl.money.bank"),player=dest(6,"Player","pl.health");
 assert(money!=player&&dest(6,"Survival","pl.money.set")==money&&dest(9,"World","rob.cashmult")==money);
 assert(dest(9,"World","loot.override.pick")==money&&dest(9,"World","econ.sellall")==money&&dest(6,"Player","shop.discount")==money);
 assert(dest(6,"Player","pl.money")==money&&dest(6,"Player","inv.cashcap")==money&&dest(12,"Statistics","stat.bank")==money);
 assert(dest(3,"Items","wesp.loot.dist")!=money&&dest(13,"Player","pl.money.set")!=money);
 puts("PASS Favorites: clickable leading stars, original row dimensions restored, actions supported, separate persistent file, reload, remove and two-column Favorites. Money mixed-section routing and ESP/cheat preservation.");
}

static void emblemtest(void){
 int(W*match)(const char*)=(void*)(extra+ADD_plus_emblem_key);
 for(int i=0;i<rows;i++)assert(match(keys[i]));
 const char*stock[]={"pl.money.set","cheat.notaint","wesp.loot.dist","veh.repair","esp.enabled","addon.blip.on.extra","plus.knives","theme.textshadowx","",0};
 for(int i=0;i<10;i++)assert(!match(stock[i]));
 assert(rows==55);
 int before_lines=emblem_lines,before_diamonds=emblem_diamonds;
 // Stock row: a favorite star only, no brand mark or extra indentation.
 stub(0x2c73d0,starrow);
 void(W*draw)(int)=(void*)(extra+ADD_favorite_row);
 tagged_row=0;draw(0);assert(before_lines==emblem_lines&&before_diamonds==emblem_diamonds);
 // Same row slot with one genuine Plus key; badge and favorite coexist.
 void*old=*(void**)records;putptr(records,keys[53]);
 tagged_row=1;draw(0);
 assert(emblem_lines==before_lines+8&&emblem_diamonds==before_diamonds+1);
 assert(*(float*)(window+0x2d4)==40&&*(float*)(window+0x2cc)==1000&&*(float*)(window+0x2c8)==35);
 // A clipped native rectangle neither draws nor handles a star click.
 int before=emblem_diamonds,writes=fav_writes;
 rect_visible=0;star_click=1;draw(0);assert(emblem_diamonds==before&&fav_writes==writes&&star_click==1);
 rect_visible=1;star_click=0;
 putptr(records,old);tagged_row=0;stub(0x2c73d0,actualrow);
 puts("PASS Plus provenance: all 55 registered keys match; unrelated and similarly named native keys excluded; actual original rectangle allocator confirms leading space (including nonzero native indentation), right edge unchanged, vertical centering at different row heights, one icon per row, clipped rows ignored, and row origin/width/cursor restored.");
}

static void moneytest(void){
 static TestGroup mixed[2]={{"Survival"},{"Robberies and loot"}};
 static int mix_ids[]={0,1},rob_ids[]={2};
 putptr(records,"pl.money.set");putptr(records+0x120,"pl.health");putptr(records+2*0x120,"rob.cashmult");
 mixed[0].rows=(TestVector){mix_ids,mix_ids+2,mix_ids+2};mixed[1].rows=(TestVector){rob_ids,rob_ids+1,rob_ids+1};
 memset(m+0x1b919f0,0,20*24);
 putptr(m+0x1b919f0+6*24,mixed);putptr(m+0x1b919f0+6*24+8,mixed+2);
 void(W*toolbar)(void)=(void*)(extra+ADD_toolbar_render);
 void(W*selected)(int)=(void*)(extra+ADD_render_selected_page);
 stub(0x2c73d0,actualrow);stub(0x2b7190,groupbegin2);
 int *page=(int*)(m+0x1b98f5c);menu_width=1000;
 click_label="Money";toolbar();row_mask=0;row_calls=0;seen_count=0;selected(*page);
 assert(!click_label&&*page==6&&row_mask==5&&row_calls==2&&seen_count==2&&last_col_n==2);
 click_label="Player";toolbar();row_mask=0;row_calls=0;seen_count=0;selected(*page);
 assert(!click_label&&row_mask==2&&row_calls==1&&seen_count==1);
 puts("PASS Money tab: mixed-section money rows moved, robbery group included, unrelated player row remains under Player, two-column render.");
}
