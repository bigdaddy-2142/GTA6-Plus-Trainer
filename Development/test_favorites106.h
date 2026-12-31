/* Native inventory test: keep original 22cc30 and 2240d0 functions live,
   including actual native group/slot/hash scanning. Mock only game pointers,
   checked memory access, and the mutation boundary (native AddItem). */
static int inventory_original,grant_p,grant_k,grant_b,toast_count,attempt_p,attempt_k,inventory_person,fail_read,fail_grant,invalid_dropped_read;
static unsigned char inv_fixture[2][0x800] __attribute__((aligned(16)));
static const unsigned inv_keys[4]={0x02874ce7u,0x3def9f33u,0x4969611cu,0x9e4ad291u};
static unsigned held_spec;
static unsigned char weapon_fixture[0x1900] __attribute__((aligned(16)));
static int64_t* quantity(int i){return (int64_t*)(inv_fixture[inventory_person]+0x318+i*0x80);}
static void W native_inventory_mock(void){inventory_original++;}
static void* W inv_player(void){return inv_fixture[inventory_person]+0x40;}
static void* W inv_component(void*p,int x){assert(x==0x26&&p==inv_player());return inv_fixture[inventory_person];}
static unsigned char W inv_read(const void*p,void*out,uint64_t n){
 uintptr_t a=(uintptr_t)p,start=(uintptr_t)inv_fixture[inventory_person];
 if(a>=(uintptr_t)weapon_fixture&&n<=sizeof weapon_fixture&&a-(uintptr_t)weapon_fixture<=sizeof weapon_fixture-n){memcpy(out,p,n);return 1;}
 if(a<start||n>sizeof inv_fixture[0]||a-start>sizeof inv_fixture[0]-n)return 0;
 if(fail_read&&p==inv_fixture[inventory_person]+0x100&&n==0x190)return 0;
 if(invalid_dropped_read&&p==inv_fixture[inventory_person]+0x558&&n==4)return 0;
 memcpy(out,p,n);return 1;
}
static void inv_setup(int j,int64_t p,int64_t k){
 unsigned char*b=inv_fixture[j];memset(b,0,sizeof inv_fixture[0]);
 putptr(b+0x10,b+0x80);wr32(b+0xe0,1);putptr(b+0xe8,b+0x100);
 memset(b+0x100,0xff,16);
 for(int i=0;i<4;i++){
   b[0x100+i]=0;unsigned char*item=b+0x300+i*0x80,*def=b+0x600+i*0x20;
   putptr(b+0x120+i*24,item);putptr(item+0x38,def);wr32(def+8,inv_keys[i]);
   *(int64_t*)(item+0x18)=i==0?p:i==1?k:i==2?1:7;
 }
}
static int W itemgrantmock(unsigned key,int64_t n,int64_t*out){
 assert(n>=1&&n<=4&&out&&key==inv_keys[0]);
 attempt_p++;*out=n;*quantity(0)+=n;grant_p++;return 1;
}
/* Feed the actual native GetHeldWeaponSpec pointer chain, not a mocked
   hash result. Only game component resolution and bounded reads are mocked. */
static void* W weapon_component(void*p,int id){
 assert(p==inv_player()&&id==0x4b);
 unsigned char*b=weapon_fixture;
 memset(b,0,sizeof weapon_fixture);
 putptr(b+0x1488,b+0x1500);b[0x1498]=0;
 putptr(b+0x1500,b+0x1600);putptr(b+0x1620,b+0x1700);
 wr32(b+0x1628,held_spec);wr32(b+0x1720,held_spec);
 return b;
}
/* The held identity chain is the same reader used by the stock give
   confirmation. The game inventory snapshot/ownership boundary is simulated. */
static unsigned char W weapon_readable(void*p,int n){
 uintptr_t a=(uintptr_t)p,b=(uintptr_t)weapon_fixture;
 return a>=b&&n>=0&&(unsigned)n<=sizeof weapon_fixture&&a-b<=sizeof weapon_fixture-n;
}
static int carried[2][5]={{1,1,1,1,0},{1,1,1,1,0}}; // 2 = dropped instance still in registry
static int invalid_snapshot,original_picker;
static const unsigned actual_knives[5]={0x3def9f33u,0x4969611cu,0xd5b28de0u,0xa17b7528u,0x665a20b5u};
static const unsigned actual_unarmed=0x5595784fu;
static unsigned W weaponownermock(void*p){assert(p==inv_player());return 0xc0000003u+(unsigned)inventory_person;}
static unsigned char W weaponlookupmock(void*p,unsigned key,void**inst,void*slots,unsigned*owner,unsigned char*flags,unsigned*related){
 assert(p==inv_player()&&inst&&slots&&owner&&flags&&!related);
 for(int i=0;i<5;i++)if(actual_knives[i]==key&&carried[inventory_person][i]&&!invalid_snapshot){
   if(carried[inventory_person][i]==2){
     unsigned char*drop=inv_fixture[inventory_person]+0x500;
     wr32(drop+0x58,0);drop[0x65]=0;*inst=drop;*owner=0;*flags=0;return 1;
   }
   *inst=p;*owner=weaponownermock(p);*flags=5;return 1;
 }
 return 0;
}
static int W weaponsnapshotmock(void*p){assert(p==inv_player());return invalid_snapshot?0:4;}
static unsigned char W weaponrootsmock(void*p,int n,void**root,void**alt){assert(p==inv_player()&&n==4);*root=p;*alt=0;return 1;}
static void W toastmock(int kind,const char*fmt,const char*a,const char*b,const char*c){
 assert(kind==1&&fmt&&a&&b);toast_count++;
}
static int manual_give,delay_give,cancel_give,partial_give;
static void W nativepickermock(void*p){
 assert(p==inv_player());original_picker++;
 // Exercise the actual native queue insertion, then simulate vanilla
 // processing the request plus equip on the same callback.
 unsigned n=*(unsigned*)(m+0x23bf52c);
 unsigned i;
 if(!n){
   if(!*(unsigned*)(m+0x23c0558)||delay_give)return;
   i=*(unsigned*)(m+0x23c0550);
 }else{
 assert(n==1);unsigned head=*(unsigned*)(m+0x23bf528);
 unsigned*entry=(unsigned*)(m+0x23bf530+head*16);
 assert(entry[0]<5&&entry[1]==0&&entry[2]==0&&entry[3]==0);
 i=entry[0];wr32(m+0x23bf52c,0);wr32(m+0x23bf528,(head+1)&255);
 wr32(m+0x23c0550,i);wr32(m+0x23c0558,1);
 if(delay_give)return;
 }
 if(cancel_give){wr32(m+0x23c0558,0);return;}
 if(i==4)grant_b++;else {attempt_k++;grant_k++;}
 carried[inventory_person][i]=1;held_spec=actual_knives[i];
 int before=toast_count;
 if(partial_give)((void(W*)(int,const char*,const char*,const char*))(extra+ADD_silent_give_toast4))(1,"%s %s","Gave you","item");
 else ((void(W*)(int,const char*,const char*,const char*,const char*))(extra+ADD_silent_give_toast5))(1,"%s %s%s","Gave you","item","");
 assert(toast_count==before+(manual_give?1:0));
 wr32(m+0x23c0558,0);
}
static void refilltest(void){
 int p=lookup("plus.parachute.unlimited"),k=lookup("plus.knives.unlimited"),b=lookup("plus.basketballs.unlimited");
 assert(p>=0&&k>=0&&pages[p]==6&&pages[k]==1&&!strcmp(rowgroups[p],"Survival")&&!strcmp(rowgroups[k],"Weapon mods"));
 assert(b==k+1&&pages[b]==1&&!strcmp(rowgroups[b],"Weapon mods"));
 assert(!settings[p]&&!settings[k]&&!settings[b]&&available[p]==1&&available[k]==1&&available[b]==1);
 inv_setup(0,1,0);inv_setup(1,1,0); // item count for switchblade is zero despite native ownership
 stub(0x224540,native_inventory_mock);stub(0x226900,itemgrantmock);
 stub(0x19c9b0,inv_player);stub(0x19ab70,inv_component);stub(0x16e50,inv_read);
 stub(0x19ac10,weapon_component);stub(0x19f8c0,weapon_readable);
 stub(0x5ee140,weaponownermock);stub(0x5e0890,weaponlookupmock);stub(0x5f3010,weaponsnapshotmock);
 stub(0x5d8860,weaponrootsmock);stub(0x5e5b30,nativepickermock);stub(0x5ee610,toastmock);
 wr32(m+0x23bf450,5);wr32(m+0x23bf454,1);wr32(m+0x23b3cc0,1);
 for(int i=0;i<5;i++){wr32(m+0x23bc150+i*0x44,actual_knives[i]);}
 putptr(m+0x6ba2f0,clockfn);wr32(m+0x19d07c8,1);
 wr32(m+0x229f15c,0);m[0x229f06a]=0;m[0x229f06c]=0;wr32(m+0x229f2ac,1);
 void(W*tick)(void)=(void*)(extra+ADD_inventory_tick_hook);
 void(W*weapon)(void*)=(void*)(extra+ADD_knife_picker_hook);
 #define KNIFE_TIME(t) do{now=(t);weapon(inv_player());}while(0)
 unsigned(W*identity)(void*)=(void*)(m+0x5fe2d0);
 held_spec=actual_knives[0];assert(identity(inv_player())==actual_knives[0]);held_spec=0;
 assert(!identity(inv_player()));
 settings[p]=settings[k]=1;
 now=1000;tick();now=1500;tick();now=2000;tick();assert(!grant_p&&!grant_k);
 held_spec=actual_knives[0];KNIFE_TIME(2100);
 // Ordinary holster: ownership remains, so no replacement.
 held_spec=actual_unarmed;KNIFE_TIME(2300);KNIFE_TIME(2500);assert(!grant_k);
 held_spec=actual_knives[0];KNIFE_TIME(2600);
 // A thrown switchblade is replenished even though generic item count is zero.
 carried[0][0]=0;held_spec=actual_unarmed;KNIFE_TIME(2700);assert(!grant_k);
 KNIFE_TIME(2900);assert(grant_k==1&&held_spec==actual_knives[0]&&carried[0][0]);
 KNIFE_TIME(3100);assert(grant_k==1);
 held_spec=actual_knives[1];KNIFE_TIME(3200);
 held_spec=actual_unarmed;carried[0][1]=0;KNIFE_TIME(3300);KNIFE_TIME(3500);
 assert(grant_k==2&&held_spec==actual_knives[1]);KNIFE_TIME(3700);
 // Cleaver is a supported melee weapon.
 held_spec=actual_knives[2];KNIFE_TIME(3800);
 held_spec=actual_unarmed;carried[0][2]=0;KNIFE_TIME(3900);KNIFE_TIME(4100);
 assert(grant_k==3&&held_spec==actual_knives[2]);KNIFE_TIME(4300);
 // Invalid inventory and character changes must not grant.
 held_spec=actual_knives[0];KNIFE_TIME(4400);
 held_spec=actual_unarmed;carried[0][0]=0;invalid_snapshot=1;KNIFE_TIME(4500);KNIFE_TIME(4700);
 assert(grant_k==3);
 inventory_person=1;invalid_snapshot=0;KNIFE_TIME(4900);KNIFE_TIME(5100);assert(grant_k==3);
 // No refill when another weapon is explicitly selected.
 held_spec=actual_knives[1];KNIFE_TIME(5200);carried[1][1]=0;held_spec=0x12345678;
 KNIFE_TIME(5300);KNIFE_TIME(5500);assert(grant_k==3);
 // Reproduce all 11 Survival Knife -> Unarmed transitions in the user's log.
 // The game leaves an instance with cleared owner/flags in its registry.
 held_spec=actual_knives[3];KNIFE_TIME(5700);
 carried[1][3]=2;held_spec=actual_unarmed;invalid_dropped_read=1;
 KNIFE_TIME(5800);KNIFE_TIME(6000);assert(grant_k==3);
 invalid_dropped_read=0;KNIFE_TIME(6200);KNIFE_TIME(6400);
 assert(grant_k==4&&held_spec==actual_knives[3]);
 KNIFE_TIME(6600);
 for(unsigned j=0;j<10;j++){
   unsigned t=6800+j*700;
   carried[1][3]=2;held_spec=actual_unarmed;KNIFE_TIME(t);KNIFE_TIME(t+200);
   assert(grant_k==5+(int)j&&held_spec==actual_knives[3]);KNIFE_TIME(t+400);
 }
 // Parachute refill still uses independent inventory tracking.
 inventory_person=0;now=14000;tick();now=15000;tick();*quantity(0)=0;now=15500;tick();
 assert(grant_p==1&&*quantity(0)==1&&*quantity(3)==7);
 settings[p]=settings[k]=0;*quantity(0)=0;now=16000;tick();KNIFE_TIME(16100);
 assert(grant_p==1&&grant_k==14&&original_picker>10&&!toast_count);
 // Initial basketball grant is silent, even when holding a different item.
 settings[b]=1;held_spec=actual_unarmed;delay_give=1;KNIFE_TIME(16200);
 assert(!grant_b&&*(unsigned*)(m+0x23c0558));KNIFE_TIME(16400);delay_give=0;
 KNIFE_TIME(16600);assert(grant_b==1&&held_spec==actual_knives[4]&&!toast_count);
 KNIFE_TIME(16800);
 // Holstering does not duplicate the ball.
 held_spec=actual_unarmed;KNIFE_TIME(17000);KNIFE_TIME(17200);assert(grant_b==1);
 held_spec=actual_knives[4];KNIFE_TIME(17400);
 // Dropped ball, including a registry entry whose ownership was cleared.
 carried[0][4]=2;held_spec=actual_unarmed;KNIFE_TIME(17600);partial_give=1;
 KNIFE_TIME(17800);assert(grant_b==2&&!toast_count);partial_give=0;
 KNIFE_TIME(18000);
 carried[0][4]=0;held_spec=0x12345678;KNIFE_TIME(18200);
 KNIFE_TIME(18400);assert(grant_b==3&&!toast_count);KNIFE_TIME(18600);
 // A manual Give of the exact same spec must not be muted.
 manual_give=1;
 assert(((unsigned char(W*)(int,int,int))(m+0x5e0320))(4,0,0));
 KNIFE_TIME(18800);assert(grant_b==4&&toast_count==1);manual_give=0;
 settings[b]=0;carried[0][4]=0;held_spec=actual_unarmed;KNIFE_TIME(19000);KNIFE_TIME(19200);
 assert(grant_b==4);
 settings[b]=1;KNIFE_TIME(19400);assert(grant_b==5&&toast_count==1);
 KNIFE_TIME(19600);settings[b]=0;KNIFE_TIME(19800);
 settings[b]=1;KNIFE_TIME(20000);assert(grant_b==5); // already owned
 // Aborted automatic request must not leave a stale mute token.
 settings[b]=0;KNIFE_TIME(20200);carried[0][4]=0;held_spec=actual_unarmed;
 settings[b]=1;cancel_give=1;KNIFE_TIME(20400);cancel_give=0;
 manual_give=1;assert(((unsigned char(W*)(int,int,int))(m+0x5e0320))(4,0,0));
 KNIFE_TIME(20600);assert(grant_b==6&&toast_count==2);manual_give=0;
 KNIFE_TIME(20800);
 carried[0][4]=2;KNIFE_TIME(21000);KNIFE_TIME(21200);
 assert(grant_b==7&&toast_count==2);settings[b]=0;KNIFE_TIME(21400);
 puts("PASS silent automatic knife and basketball Give; delayed native completion, partial success, cancellation, same-item manual toast, initial basketball, ownership loss, holster, re-enable and no duplicates.");
 wr32(m+0x19d07c8,0);wr32(m+0x229f2ac,0);
 #undef KNIFE_TIME
 puts("PASS unlimited items: stock held reader and actual native weapon enqueue; zero generic item count with valid melee ownership; exact replacements with real Unarmed 5595784F; 11 identical Survival Knife -> Unarmed transitions replayed, including zero-owner dropped instance with checked reads; holster, failed reads, changed character and different weapon do not grant; parachute unchanged.");
}
static float tested_height=30;
static int star_click,star_lines,star_tris,emblem_lines,emblem_diamonds,tagged_row,label_test,icon_label_draws;
static float icon_test_y=30,icon_test_h;
static const char* label_test_name="Actual option label";
static void W actual_label_text(void*d,void*f,const float*xy,unsigned c,void*label,void*end){
 assert(d==window+0x58&&f==guictx+0x2c0&&c==0xffffffffu&&!end);
 if(label==label_test_name){assert(xy[0]==40+(tagged_row?39:20)&&xy[1]==icon_test_y);icon_label_draws++;}
 else assert(xy[0]==900);
}
static void W actual_extended_text(void*d,void*f,const float*xy,unsigned c,const char*label,float w,const char*end){
 actual_label_text(d,f,xy,c,(void*)label,(void*)end);
 if(label==label_test_name)assert(w==200-(tagged_row?39:20));
}
static unsigned char W starbehavior(float*b,int id,unsigned char*h,unsigned char*held){
 assert(b[0]==40&&b[1]==(label_test?icon_test_y:30)&&b[2]==60&&b[3]==(label_test?icon_test_y+15:30+tested_height)&&id);*h=1;*held=0;
 int result=star_click;star_click=0;return result;
}
static void W starline(void*d,const float*a,const float*b,unsigned c,float w){
 assert(d==window+0x58&&w>0);
 for(int i=0;i<2;i++){assert(a[i]>=0&&b[i]>=0);}
 float center=label_test?icon_test_y+7.5f:30+tested_height*0.5f;
 assert(a[1]>=center-7.01f&&a[1]<=center+7.01f&&b[1]>=center-7.01f&&b[1]<=center+7.01f);
 if(c==0xffbd45ffu||c==0xffefd740u||c==0xfff1ceffu){if(tagged_row)assert(a[0]>=62&&b[0]>=62&&a[0]<79&&b[0]<79);else assert(a[0]>=42&&b[0]>=42&&a[0]<57&&b[0]<57);emblem_lines++;}
 else {assert(a[0]>=42&&b[0]>=42&&a[0]<=56&&b[0]<=56);star_lines++;}
}
static void W starpoly(void*d,const float*a,int n,unsigned c){
 assert(d==window+0x58);
 if(n==4){assert(a[1]==(label_test?icon_test_y+7.5f:30+tested_height*0.5f)-7&&c==0xe63e1730u&&a[0]==a[4]&&a[2]-a[6]==14&&a[5]-a[1]==14);emblem_diamonds++;}
 else {assert(n==3&&a[0]==49&&a[1]==(label_test?icon_test_y+7.5f:30+tested_height*0.5f));star_tris++;}
}
static void W starrow(int i){
 assert(i==0||i==8);
 float width=((float(W*)(void))(extra+ADD_favorite_width_hook))();
 float inset=tagged_row?39:20;
 assert(width==1000-inset&&*(float*)(window+0x2d4)==40+inset&&*(float*)(window+0x2cc)==1000-inset&&*(float*)(window+0x2c8)==35+inset);
 icon_geometry(inset,tested_height);
 // A second native allocation in the same logical option must not draw another icon.
 icon_geometry(inset,tested_height);
 if(label_test){
   const char*(W*tr)(const char*)=(void*)(extra+ADD_row_label_translate);
   assert(tr(label_test_name)==label_test_name);
   float xy[2]={40,icon_test_y},value[2]={900,icon_test_y};
   void(W*simple)(void*,void*,const float*,unsigned,void*,void*)=(void*)(m+0x2ee180);
   void(W*extended)(void*,void*,const float*,unsigned,const char*,float,const char*)=(void*)(extra+ADD_row_extended_text);
   if(label_test==1){simple(window+0x58,guictx+0x2c0,xy,0xffffffffu,(void*)label_test_name,0);simple(window+0x58,guictx+0x2c0,value,0xffffffffu,"Value",0);}
   else {extended(window+0x58,guictx+0x2c0,xy,0xffffffffu,label_test_name,200,0);extended(window+0x58,guictx+0x2c0,value,0xffffffffu,"Value",200,0);}
 }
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
 puts("PASS Favorites: clickable leading stars, original row dimensions restored, actions supported, shared persistent container, reload, remove and two-column Favorites. Money mixed-section routing and ESP/cheat preservation.");
}

static void emblemtest(void){
 int(W*match)(const char*)=(void*)(extra+ADD_plus_emblem_key);
 for(int i=0;i<rows;i++)assert(match(keys[i]));
 const char*stock[]={"pl.money.set","cheat.notaint","wesp.loot.dist","veh.ejectnear","veh.repair","esp.enabled","addon.blip.on.extra","plus.knives","theme.textshadowx","",0};
 for(unsigned i=0;i<sizeof stock/sizeof stock[0];i++)assert(!match(stock[i]));
 assert(rows==66);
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
 // Simulate native text being reset to the ORIGINAL X, even after the allocator moved.
 stub(0x2ee18d,actual_label_text);stub(0x2ee220,actual_extended_text);
 icon_test_y=41;label_test=1;draw(0);assert(icon_label_draws==1);
 label_test=2;draw(0);assert(icon_label_draws==2);
 label_test=0;putptr(records,old);tagged_row=0;stub(0x2c73d0,actualrow);
 stub(0x2ee18d,textbody);
 puts("PASS actual label boundary: native basic and extended text with reset X corrected to after star/Plus; actual label Y controls icon alignment; right-side values unchanged.");
 puts("PASS Plus provenance: all 66 registered keys match; unrelated and similarly named native keys excluded; actual original rectangle allocator confirms leading space (including nonzero native indentation), right edge unchanged, vertical centering at different row heights, one icon per row, clipped rows ignored, and row origin/width/cursor restored.");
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
