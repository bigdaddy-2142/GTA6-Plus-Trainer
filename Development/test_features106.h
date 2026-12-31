/* Relocated production callbacks, not a separately reimplemented algorithm. */
static int f_clean_calls,f_clean_blood,f_clean_dirt,f_action,f_saved_slot,f_spawned_slot,f_unreadable;
static int f_rename_id,f_rename_writes,f_notice_kind,f_slot_value=27;
static int f_clone_id,f_save_id,f_native_ready=1,f_theme_choose=-1,f_theme_label;
static unsigned char W f_native_context(void){return f_native_ready;}
static unsigned char W f_theme_dropdown(const char*label,int*chosen,const char*const*choices,int count){
 assert(!strcmp(label,"##theme")&&count==8&&!strcmp(choices[7],"Plus / Vice City"));
 f_theme_label=*chosen;
 if(f_theme_choose<0)return 0;
 *chosen=f_theme_choose;return 1;
}
static void W f_theme_setting(int id,float v){assert(id==lookup("plus.theme.preset"));settings[id]=v;}
static Q f_player=0x11111000,f_vehicle=0x22222000,f_peers[]={0x22222000,0x22223000,0x22224000};
static Q f_save_target;
static const Q f_ped=101;
static Q W f_player_fn(void){return f_player;}
static unsigned char W f_pool(U kind,void*p){assert(kind==0xabbe8c8);memset(p,0,40);wr32((unsigned char*)p+12,3);return !f_unreadable;}
static unsigned char W f_pool_valid(void*p,U i){assert(i<3);return 1;}
static Q W f_pool_at(void*p,U i){return f_peers[i];}
static unsigned char W f_position(Q v,float*out){
 out[0]=v==f_player?0:v==f_peers[0]?18:v==f_peers[1]?6:90;out[1]=out[2]=0;return 1;
}
static int W f_kind(Q v){return 2;}
static _Bool W f_valid(Q v,U*model){*model=7;return 1;}
static void W f_ctx_init(Q*c){memset(c,0,320);}
static void W f_ctx_handle(Q*c,const Q*h){c[0]=h[0];c[1]=h[1];}
static void W f_ctx_u32(Q*c,U value){c[2]=value;}
static Q* W f_result(Q*c,Q*out){memcpy(out,c+36,16);return out;}
static unsigned char W f_invoke(Q*c,Q hash){
 switch(hash){
 case 0x6471f11ff69d8a77ULL:c[36]=f_ped;c[37]=1;return 1;
 case 0x5a5ba7e8701dd98aULL:assert(c[0]==f_ped);f_clean_blood++;f_clean_calls++;return 1;
 case 0x597bad5a9a7a26aaULL:assert(c[0]==f_ped);f_clean_dirt++;f_clean_calls++;return 1;
 default:assert(!"unexpected native");return 0;
 }
}
static unsigned char W f_consume(int id){
 if(id!=f_action)return 0;f_action=-1;return 1;
}
static int W f_slot(int id){assert(id==0);return f_slot_value;}
static void W f_saved(Q v,int slot){
 f_save_target=v;f_saved_slot=slot;
 if(slot==100){
   unsigned char record[0x498];memset(record,0x5a,sizeof record);record[0]=1;
   void*(W*commit)(const unsigned char*)=(void*)(extra+ADD_feature_commit_record);
   assert(!commit(record));
 }
}
static void W f_spawn(int slot,void*p){f_spawned_slot=slot;wr32(m+0x1983a44,0);wr32(m+0x1983b5c,1);}
static void W f_notice(int kind,const char*s,...){assert(s&&(kind==0||kind==2));f_notice_kind=kind;}
static void W f_rename_write(void){f_rename_writes++;}
static const char* W f_original_translate(const char*s){return !strcmp(s,"Everybody nearby gets out")?"Force Everyone Out":s;}
static void featuretest(void){
 int theme=lookup("plus.theme.preset"),clean=lookup("plus.player.stayclean");
 f_clone_id=lookup("plus.garage.clone.nearest");f_save_id=lookup("plus.garage.save.nearest");
 f_rename_id=lookup("plus.garage.rename");
 assert(theme>=0&&clean>=0&&f_clone_id>=0&&f_save_id>=0&&f_rename_id>=0);
 assert(pages[f_rename_id]==8&&!strcmp(rowgroups[f_rename_id],"Saved vehicle garage")&&!strcmp(rowlabels[f_rename_id],"Rename Vehicle"));
 assert(pages[theme]==17&&settings[theme]==0&&pages[clean]==6&&!settings[clean]);
 assert(pages[f_clone_id]==8&&pages[f_save_id]==8);
 assert(!strcmp(rowgroups[clean],"Clean and dirty")&&!strcmp(rowgroups[f_clone_id],"Saved vehicle garage"));
 stub(0x2da1c0,getfloat);stub(0x2d09d0,getbool);
 unsigned char frame[1024]={0},context[1024]={0},before[1024];
 for(int i=0;i<1024/4;i++)((float*)context)[i]=0.42f;
 memcpy(before,context,1024);
 void(W*theme_start)(void*,void*)=(void*)(extra+ADD_theme_begin);
 void(W*theme_finish)(void*,void*)=(void*)(extra+ADD_theme_end);
 theme_start(frame,context);assert(memcmp(context,before,1024));
 assert(*(float*)(context+0xb4)<0.3f&&*(float*)(context+0xb8)>0.8f);
 theme_finish(frame,context);assert(!memcmp(context,before,1024));
 settings[theme]=1;theme_start(frame,context);assert(!memcmp(context,before,1024));theme_finish(frame,context);settings[theme]=0;
 stub(0x3056f0,f_theme_dropdown);stub(0x2d8a40,f_theme_setting);
 unsigned char(W*dropdown)(const char*,int*,const char*const*,int)=(void*)(extra+ADD_feature_theme_combo);
 const char*choices[7]={"a","b","c","d","e","f","g"};int stock=2;
 /* Execute actual patched native call target wrapper: same stock combo sees 8 choices. */
 assert(!dropdown("##theme",&stock,choices,7)&&f_theme_label==7&&stock==2);
 f_theme_choose=4;assert(dropdown("##theme",&stock,choices,7)&&stock==4&&settings[theme]==1);
 f_theme_choose=-1;assert(!dropdown("##theme",&stock,choices,7)&&f_theme_label==4);
 f_theme_choose=7;assert(!dropdown("##theme",&stock,choices,7)&&stock==4&&settings[theme]==0);
 void(W*apply)(void*)=(void*)(extra+ADD_vice_theme_apply);
 memcpy(context,before,sizeof context);apply(context);assert(*(float*)(context+0xb4)<0.3f);
 puts("PASS Plus theme: actual native preset control receives eighth choice, default, stock switching, re-selection, and root palette application; restores original frame palette.");
 stub(0x19c9b0,f_player_fn);stub(0x20b070,readyfn);stub(0x4211c0,gamestate);stub(0x2a1380,f_native_context);
 wr32(m+0x229f15c,2);wr32(m+0x229f2ac,0);m[0x229f06a]=1;putptr(m+0x6ba2f0,clockfn);
 stub(0x2a13a0,f_ctx_init);stub(0x2a1120,f_ctx_handle);stub(0x2a1150,f_ctx_u32);
 stub(0x2a0aa0,f_invoke);stub(0x2a16a0,f_result);
 void(W*clean_tick)(void)=(void*)(extra+ADD_stay_clean_tick);
 clean_tick();assert(!f_clean_calls);settings[clean]=1;now=100;clean_tick();assert(f_clean_calls==2);now=200;clean_tick();assert(f_clean_calls==2);
 now=900;clean_tick();assert(f_clean_blood==2&&f_clean_dirt==2);wr32(m+0x229f2ac,1);now=2000;clean_tick();assert(f_clean_calls==4);
 wr32(m+0x229f2ac,0);settings[clean]=0;clean_tick();
 puts("PASS Stay Clean: off by default, blood/dirt only, 750 ms tick, loading gate.");
 stub(0x19d000,f_pool);stub(0x19cf70,f_pool_valid);stub(0x19cf20,f_pool_at);stub(0x19dcb0,f_position);stub(0x19bbc0,f_kind);stub(0x594140,f_valid);
 Q(W*nearest)(void)=(void*)(extra+ADD_feature_nearest);
 assert(nearest()==f_peers[1]);f_unreadable=1;assert(!nearest());f_unreadable=0;
 stub(0x2cc410,f_consume);stub(0x1ad480,f_saved);stub(0x2cd3e0,f_slot);stub(0x1b9530,f_notice);stub(0x1adf10,f_spawn);
 wr32(m+0x1983d40,0);wr32(m+0x1983b58,1);wr32(m+0x1983b5c,0);wr32(m+0x1983a40,0);wr32(m+0x1983a44,0);wr32(m+0x1983a48,0);
 void(W*garage_actions)(void*)=(void*)(extra+ADD_feature_garage_tick);
 void(W*spawn)(int,void*)=(void*)(extra+ADD_garage_spawn_hook);
 /* Real launcher can leave unrelated readiness flags at zero while
    the native vehicle worker is active; this must not reject. */
 wr32(m+0x229f15c,0);m[0x229f06a]=0;m[0x229f06c]=0;
 f_action=f_save_id;garage_actions((void*)123456);assert(f_saved_slot==27&&f_save_target==f_peers[1]);
 unsigned char *saved=extra+0x52000,*scratch=saved+100*0x498;unsigned char snapshot[0x498];memcpy(snapshot,saved+27*0x498,sizeof snapshot);
 f_action=f_clone_id;garage_actions((void*)f_player);
 assert(f_saved_slot==100&&f_save_target==f_peers[1]&&scratch[0]==1&&scratch[1]==0x5a&&rd32(m+0x1983a44)==1);
 assert(!memcmp(snapshot,saved+27*0x498,sizeof snapshot));spawn(27,(void*)f_player);assert(f_spawned_slot==100);
 puts("PASS nearest garage actions: closest valid candidate, selected slot save, transient clone capture and spawn, saved records untouched.");
 /* Execute the relocated metadata-only action with native context off.
    Confirm all bytes except for name stay unchanged and no capture occurs. */
 wr32(m+0x1983b5c,0);wr32(m+0x1983a44,0);f_native_ready=0;
 stub(0x1ad1a0,f_rename_write);
 putptr(m+0x6ba218,lock_store);putptr(m+0x6ba208,unlock_store);
 unsigned char *record=saved+99*0x498;
 memset(record,0x6b,0x498);record[0]=1;memset(record+1,0,48);memcpy(record+1,"Original",8);
 unsigned char before_rename[0x498];memcpy(before_rename,record,sizeof before_rename);
 f_slot_value=99;char*name=(char*)m+0x1983b00;memset(name,0,48);memcpy(name,"New name",8);
 unsigned prevgen=rd32(m+0x1983b30);wr32(m+0x1983b50,0);
 f_action=f_rename_id;garage_actions(0);
 assert(!strcmp((char*)record+1,"New name")&&record[0]==1&&!memcmp(record+49,before_rename+49,0x498-49));
 assert(rd32(m+0x1983b30)==prevgen+1&&rd32(m+0x1983b50)==1&&f_rename_writes==1&&f_notice_kind==0&&f_saved_slot==100);
 assert(!memcmp(snapshot,saved+27*0x498,sizeof snapshot));
 f_action=f_rename_id;garage_actions(0);assert(f_rename_writes==1&&rd32(m+0x1983b30)==prevgen+1);
 memset(name,0,48);memcpy(name,"   ",3);f_action=f_rename_id;garage_actions(0);assert(f_notice_kind==2&&f_rename_writes==1);
 memset(name,0,48);memcpy(name,"Other",5);f_slot_value=98;saved[98*0x498]=0;
 f_action=f_rename_id;garage_actions(0);assert(f_notice_kind==2&&!saved[98*0x498]&&f_rename_writes==1);
 f_slot_value=100;f_action=f_rename_id;garage_actions(0);assert(f_notice_kind==2&&f_rename_writes==1);
 f_slot_value=99;wr32(m+0x1983b5c,1);f_action=f_rename_id;garage_actions(0);assert(f_notice_kind==2&&f_rename_writes==1&&!strcmp((char*)record+1,"New name"));wr32(m+0x1983b5c,0);
 memset(name,'X',47);name[47]=0;f_action=f_rename_id;garage_actions(0);
 assert(strlen((char*)record+1)==47&&!record[48]&&!memcmp(record+49,before_rename+49,0x498-49)&&f_rename_writes==2);
 puts("PASS Rename Vehicle: selected slot 100, 47-byte name, unchanged all other bytes, independent of live vehicle context, empty/invalid/busy/refused, no-op unchanged, native persistence queued.");
 int(W*emblem)(const char*)=(void*)(extra+ADD_plus_emblem_key);
 assert(!emblem("veh.ejectnear")&&emblem("plus.garage.rename"));
 stub(0x2d9bb0,f_original_translate);
 const char*(W*translate_row)(const char*)=(void*)(extra+ADD_row_label_translate);
 assert(!strcmp(translate_row("Everybody nearby gets out"),"Force Everyone Out"));
 puts("PASS Force Everyone Out native translation and no Plus emblem; Rename Vehicle carries Plus emblem.");
 int(W*dest)(int,const char*)=(void*)(extra+ADD_category_for_group);
 assert(dest(8,"Saved cars")==dest(8,"Saved vehicle garage")&&dest(8,"Saved cars")!=dest(8,"Vehicle weapons"));
 puts("PASS Saved cars group routed away from Vehicles.");
}
