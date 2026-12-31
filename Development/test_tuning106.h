typedef uint32_t U;typedef uint64_t Q;

#define U32(r) (*(U*)(m+(r)))
#define U64(r) (*(Q*)(m+(r)))
static unsigned char t_car[8],t_comp[0x310], t_rec[128][0x28],t_def[0x20], t_car2[8];
static Q t_items[128];static U t_n,t_fit_n,t_remove_n,t_block_hash,t_refuse_hash,t_ignore_hash;
static int t_worker_calls,t_draw_calls,t_pending,t_read_fail;static const char*t_pick_label,*t_pick_value;static char t_status_text[100],t_size[3][100],t_paint_front[100],t_paint_rear[100];
static Q t_vehicle;
static void t_set_n(void){*(U*)(t_comp+0x304)=t_n;*(Q*)(t_comp+0x308)=(Q)t_items;}
static U t_get(int i){return *(U*)(t_items[i]+0x20);}
static bool t_has(U h){for(int i=0;i<t_n;i++)if(t_get(i)==h)return true;return false;}
static void t_add(U h){if(t_has(h))return;assert(t_n<128);unsigned int slot=0;
 for(;slot<128;slot++){bool used=false;for(int i=0;i<t_n;i++)if(t_items[i]==(Q)t_rec[slot])used=true;if(!used)break;}assert(slot<128);
 *(U*)(t_rec[slot]+0x20)=h;t_items[t_n++]=(Q)t_rec[slot];t_set_n();}
static void t_rm(U h){for(int i=0;i<t_n;i++)if(t_get(i)==h){t_items[i]=t_items[--t_n];t_set_n();return;}}
static void W t_native_category(int x){assert(x==0||x==1);t_draw_calls++;}
static void W t_worker(Q v,Q t){assert(v==t_vehicle||!v);t_worker_calls++;}
static bool W t_combo(const char*l,int*idx,const char*const*a,int count,const char*h){
 assert(count>=1&&count<=64&&*idx>=0&&*idx<count);
 assert(*(float*)(window+0x2d4)==59&&*(float*)(window+0x2cc)==981&&*(float*)(window+0x2c8)==54);
 icon_geometry(19,38);
 for(int i=0;i<count;i++)assert(a[i]&&strlen(a[i])<100);
 if(!strncmp(l,"Wheel size - ",13)){int j=strstr(l,"both")?0:strstr(l,"front")?1:2;snprintf(t_size[j],100,"%s",a[*idx]);}
 if(!strcmp(l,"Front bumper paint channel"))snprintf(t_paint_front,sizeof t_paint_front,"%s",a[*idx]);
 if(!strcmp(l,"Rear bumper paint channel"))snprintf(t_paint_rear,sizeof t_paint_rear,"%s",a[*idx]);
 if(strstr(l,"status"))snprintf(t_status_text,sizeof t_status_text,"%s",a[0]);
 if(t_pick_label&&!strcmp(l,t_pick_label)){for(int i=0;i<count;i++)if(!strcmp(a[i],t_pick_value)){*idx=i;t_pick_label=NULL;return true;}fprintf(stderr,"missing choice %s %s\t_n",l,t_pick_value);abort();}
 return false;
}
static bool W t_readmem(Q p,void*d,Q sz){
 if(t_read_fail)return false;
 memcpy(d,(void*)p,sz);return true;
}
static bool W t_valid(Q v,U*id){if(v!=t_vehicle)return false;*id=1;return true;}
static Q W t_cmp(Q v,int id){assert(v==t_vehicle&&id==0x1e);return (Q)t_comp;}
static bool W t_owner(Q c,Q v){return c==(Q)t_comp&&v==t_vehicle;}
static bool W t_busy(Q v,U*a,U*d){assert(v==t_vehicle);return t_pending;}
static Q W t_definition(U h){return h==t_block_hash?0:(Q)t_def;}
static bool W t_fit(Q v,U h,bool send,U cap,bool*s,bool*w){
 assert(v==t_vehicle&&send&&cap==16);
 *w=false;*s=false;t_fit_n++;
 if(h==t_refuse_hash)return false;
 if(h!=t_ignore_hash)t_add(h);
 *s=true;return true;
}
static bool W t_rem(Q v,U h,bool send,U cap,bool*s,bool*w){
 assert(v==t_vehicle&&send&&cap==16);*w=false;*s=true;t_remove_n++;t_rm(h);return true;
}
static void W t_logmsg(const char*s,...){(void)s;}
static void (W *t_tick)(Q,Q);static void (W*t_draw)(int);
static Q t_now=1000;
static void t_run(int ticks){for(int i=0;i<ticks;i++){t_now+=400;t_tick(t_vehicle,t_now);}}
static void t_show(void){t_draw(1);assert(*(float*)(window+0x2d4)==40&&*(float*)(window+0x2cc)==1000&&*(float*)(window+0x2c8)==35);}
static void t_choose(const char*l,const char*v){t_pick_label=l;t_pick_value=v;t_show();assert(!t_pick_label);}
static U t_hash(const char*s){U h=0;while(*s){h+=(unsigned char)*s++;h+=h<<10;h^=h>>6;}h+=h<<3;h^=h>>11;h+=h<<15;return h;}
static void t_ready(void){t_run(2);t_show();assert(strstr(t_status_text,"Ready")||strstr(t_status_text,"verified")||strstr(t_status_text,"rejected")||strstr(t_status_text,"out"));}

static int t_paint_guard_depth,t_paint_rebuild_calls;
static void W t_paint_lock(void*p){assert(p==m+0x23762e0&&!t_paint_guard_depth);t_paint_guard_depth=1;}
static void W t_paint_unlock(void*p){assert(p==m+0x23762e0&&t_paint_guard_depth);t_paint_guard_depth=0;}
static void W t_paint_rebuild(int c,unsigned char preserve){assert(c>=0&&c<6&&!t_paint_guard_depth&&preserve==1);t_paint_rebuild_calls++;}
static void tuning_test(void){
 *(float*)(window+0x2d4)=40;*(float*)(window+0x2d8)=30;*(float*)(window+0x2cc)=1000;menu_width=1000;
 t_tick=(void*)(extra+ADD_tuning_tick);t_draw=(void*)(extra+ADD_tuning_draw);
 stub(0x576880,t_native_category);stub(0x57c410,t_worker);stub(0x2bc210,t_combo);stub(0x16e50,t_readmem);stub(0x594140,t_valid);stub(0x19ac10,t_cmp);stub(0x49c710,t_owner);stub(0x57c900,t_busy);stub(0x58d7f0,t_definition);stub(0x56aee0,t_fit);stub(0x58fa40,t_rem);stub(0x2aa5c0,t_logmsg);
 t_vehicle=(Q)t_car;U64(0x23763b0)=t_vehicle;U32(0x23762e8)=U32(0x14ba4c0)=9;U32(0x23762d8)=5;U32(0x2374d14)=1;U32(0x14baa68)=~0u;t_def[0x19]=1;
 t_add(0x3459b82d);t_add(0x12345678);t_ready();
 assert(strcmp(t_size[1],"999")&&strcmp(t_size[2],"999"));
 assert(!strcmp(t_size[0],t_size[1])&&!strcmp(t_size[1],t_size[2]));
 t_add(0x30f7ca29);t_run(2);t_show();
 assert(!strcmp(t_size[0],"Unknown / custom")&&!strcmp(t_size[1],"Unknown / custom")&&!strcmp(t_size[2],"Unknown / custom"));
 t_rm(0x30f7ca29);t_run(2);t_show();
 t_choose("Wheel size - both","42");assert(t_fit_n==0);t_run(12);t_show();assert(!strcmp(t_status_text,"Installed parts verified"));
 assert(t_has(0x30f7ca29)&&t_has(t_hash("cmn_statmod_wheel_size_increase_15"))&&!t_has(0x3459b82d)&&t_has(0x12345678));
 assert(!strcmp(t_size[0],"42")&&!strcmp(t_size[1],"42")&&!strcmp(t_size[2],"42"));
 t_choose("Wheel size - rear (1-42)","39");t_run(12);t_show();
 assert(!strcmp(t_size[0],"Mixed")&&!strcmp(t_size[1],"42")&&!strcmp(t_size[2],"39"));
 t_choose("Ride height - both","50");t_run(15);t_show();assert(!strcmp(t_status_text,"Installed parts verified"));
 assert(t_has(t_hash("cmn_statmod_suspension_raise_30"))&&t_has(t_hash("cmn_statmod_suspension_front_raise_20"))&&t_has(t_hash("cmn_statmod_suspension_rear_raise_20")));
 t_choose("Ride height - rear","40");t_run(15);t_show();assert(!strcmp(t_status_text,"Installed parts verified"));
 assert(t_has(t_hash("cmn_statmod_suspension_rear_raise_10")));
 t_choose("Ride height - rear","41");t_run(15);t_show();assert(!strcmp(t_status_text,"Installed parts verified"));
 assert(t_has(t_hash("cmn_statmod_suspension_rear_raise_11")));
 // All missing definitions checked before sending any changes.
 U prev=t_fit_n,prev_rm=t_remove_n;t_block_hash=t_hash("cmn_statmod_wheel_width_front_increase_02");
 t_choose("Tire width - front","2");t_run(3);t_show();assert(strstr(t_status_text,"rejected"));assert(t_fit_n==prev&&t_remove_n==prev_rm);
 t_block_hash=0;t_refuse_hash=t_hash("cmn_statmod_wheel_width_front_increase_02");
 t_choose("Tire width - front","2");t_run(3);t_show();assert(strstr(t_status_text,"rejected"));assert(t_remove_n==prev_rm);
 t_refuse_hash=0;
 t_choose("Lift kit","Install full off-road lift kit");t_run(30);t_show();assert(!strcmp(t_status_text,"Installed parts verified"));assert(t_has(0xc098317d)&&t_has(0x5c912476)&&t_has(0x4e3e1521));
 t_choose("Restore tuning","Restore captured original tuning");t_run(45);t_show();assert(!strcmp(t_status_text,"Installed parts verified"));assert(t_n==2&&t_has(0x3459b82d)&&t_has(0x12345678));
 // Native t_worker t_busy blocks sends; changing vehicles cancels t_pending request.
 t_choose("Wheel size - both","42");prev=t_fit_n;U32(0x2376400)=1;t_run(3);assert(t_fit_n==prev);
 t_vehicle=(Q)t_car2;t_n=0;t_set_n();U64(0x23763b0)=t_vehicle;U32(0x23762e8)=U32(0x14ba4c0)=10;U32(0x2376400)=0;t_run(3);assert(t_fit_n==prev);
 t_ready();t_ignore_hash=0x30f7ca29;t_choose("Wheel size - both","42");t_run(25);t_show();assert(strstr(t_status_text,"Timed out"));assert(t_remove_n>=prev_rm);

 // The actual raw catalog has accepted paint slots that may be hidden
 // behind incorrect/unclassified categories. Only exact nonempty slots move.
 static unsigned char rawslots[4*0x58],rawoptions[2*0x5c];
 U rawids[]={0x0c11ae5a,0x18ec47fb,0x12345678,0x0d18aab9};
 for(int i=0;i<4;i++){
   unsigned char*r=rawslots+i*0x58;wr32(r,rawids[i]);wr32(r+0x50,i==0?0xffffffff:2);
   if(i<3){putptr(r+0x38,rawoptions);putptr(r+0x40,rawoptions+sizeof rawoptions);}
 }
 putptr(m+0x23727e0,rawslots);putptr(m+0x23727e8,rawslots+sizeof rawslots);
 putptr(m+0x6ba218,t_paint_lock);putptr(m+0x6ba208,t_paint_unlock);stub(0x56f330,t_paint_rebuild);
 void(W*rebuild)(int,unsigned char)=(void*)(extra+ADD_paint_catalog_rebuild);
 rebuild(0,1);rebuild(2,1);
 assert(t_paint_rebuild_calls==2&&!t_paint_guard_depth);
 assert(rd32(rawslots+0x50)==0&&rd32(rawslots+0x58+0x50)==0&&rd32(rawslots+2*0x58+0x50)==2&&rd32(rawslots+3*0x58+0x50)==2);
 puts("PASS paint catalog reclassifies only real nonempty accepted known paint slots before the native rebuild, with native lock.");
 // Use live catalog hashes, not the misleading global dictionary aliases.
 // This fixture intentionally uses different real option hashes from the prior log.
 static unsigned char slot[0xa8];static U colors[]={0xffffffff,0x8f6c99f0,0xc1227d5b};
 static const char*names[]={"Stock","Primary colour","Secondary colour"};
 wr32(slot,0x18ec47fb);memcpy(slot+4,"Rear bumper paint",18);
 *(U**)(slot+0x40)=colors;*(U**)(slot+0x48)=colors+3;
 *(const char***)(slot+0x88)=names;*(const char***)(slot+0x90)=names+3;
 *(U*)(slot+0x34)=*(U*)(slot+0x38)=0xffffffff;
 *(void**)(m+0x2374900+2*0xa0)=slot;*(void**)(m+0x2374908+2*0xa0)=slot+sizeof(slot);
 t_ignore_hash=0;t_run(2);prev=t_fit_n;t_draw(0);
 assert(!strcmp(t_paint_front,"Not available on this vehicle")&&!strcmp(t_paint_rear,"Stock"));
 t_pick_label="Rear bumper paint channel";t_pick_value="Secondary colour";t_draw(0);
 assert(!t_pick_label&&t_fit_n==prev&&*(U*)(slot+0x38)==0xc1227d5b&&*(U*)(slot+0xa0)==2);
 assert(rd32(extra+ADD_auto_mask)&4);
 t_draw(0);assert(!strcmp(t_paint_rear,"Secondary colour")&&t_fit_n==prev);
 // Native primary Paint & Livery slot already exists, do not duplicate.
 wr32(slot,0x0c11ae5a);memcpy(slot+4,"Front bumper paint",19);
 memset(m+0x2374900+2*0xa0,0,16);
 *(void**)(m+0x2374900)=slot;*(void**)(m+0x2374908)=slot+sizeof(slot);
 t_pick_label="Front bumper paint channel";t_pick_value="Primary colour";t_draw(0);assert(t_pick_label);
 t_pick_label=NULL;memset(m+0x2374900,0,16);wr32(extra+ADD_auto_mask,0);
 puts("PASS live paint: exact available slots and names, actual native option hash, native auto-apply queue, disabled unavailable controls and no native duplicates.");
 puts("PASS native tuning: emblem inset and cursor restoration on every custom combo, equal, mixed and out-of-range wheel readback, 42-level fitting, staggered height/size, kit and restore, refusal, cancellation, timeout.");
}
#undef U32
#undef U64
