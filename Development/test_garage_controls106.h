static int seat_enabled,seat_busy,seat_result_calls,seat_warps,look_calls,garage_stock_ticks,capture_enabled,input_ready=1,capture_test_id,inventory_stock_ticks;
static uint64_t player_ptr=0x123400,vehicle_ptr=0x456800;
static uint64_t inside_ped[2]={0x111,0x222},inside_vehicle[2]={0x333,0x444};
static int W inside_lookup(const char*s){return !strcmp(s,"plus.garage.inside")?0:-1;}
static int W inside_get(int id){return id==capture_test_id?capture_enabled:id==0?seat_enabled:0;}
static unsigned char W capture_ready(void){return input_ready;}
static void W capture_inventory_stock(void){inventory_stock_ticks++;}
static void W inside_avail(int id,int a,const char*p){assert(id==0&&a==1&&!p);}
static void* W inside_playerfn(void){return (void*)player_ptr;}
static void W inside_spawn(int slot,void*p){assert(slot==99);wr32(m+0x1983b5c,3);}
static void W inside_tick(void*p){garage_stock_ticks++;}
static unsigned char W inside_vhandle(uint64_t v,uint64_t*h){assert(v==vehicle_ptr);memcpy(h,inside_vehicle,16);return 1;}
static void W inside_init(uint64_t*c){memset(c,0,320);}
static void W inside_handle(uint64_t*c,const uint64_t*h){unsigned i=c[39];assert(i<=3);c[i]=h[0];c[i+1]=h[1];c[39]+=2;}
static void W inside_u32(uint64_t*c,uint32_t x){unsigned i=c[39];assert(i<5);c[i]=x;c[39]++;}
static uint64_t* W inside_result(uint64_t*c,uint64_t*h){memcpy(h,c+36,16);seat_result_calls++;return h;}
static unsigned W joaat_test(const char*s){unsigned h=0;while(*s){unsigned c=*s++;if(c>='A'&&c<='Z')c+=32;h+=c;h+=h<<10;h^=h>>6;}h+=h<<3;h^=h>>11;h+=h<<15;return h;}
static unsigned char W inside_invoke(uint64_t*c,uint64_t h){
 if(h==0x6471f11ff69d8a77ULL){assert(c[39]==0);memcpy(c+36,inside_ped,16);return 1;}
 if(h==0x8f49ac9944bf22ddULL){assert(c[39]==3&&c[0]==inside_vehicle[0]&&c[1]==inside_vehicle[1]&&c[2]==0xffffffffu);if(seat_busy)memcpy(c+36,inside_ped,16);return 1;}
 if(h==0xee3a097b6582f6ebULL){assert(c[39]==5&&c[0]==inside_ped[0]&&c[1]==inside_ped[1]&&c[2]==inside_vehicle[0]&&c[3]==inside_vehicle[1]&&c[4]==0xffffffffu);seat_warps++;return 1;}
 assert(h==0xf863094301664992ULL&&c[39]==3&&c[0]==(look_calls%6>=3?2:0)&&c[2]==1);
 const char*axes[]={"INPUT_LOOK_LR","INPUT_LOOK_UD","INPUT_LOOK_BEHIND"};
 assert(c[1]==joaat_test(axes[look_calls%3]));look_calls++;return 1;
}
static int extended_registration;
static void W garage_register_mock(void*r,int n){
 assert(n==26&&rd32(r+32)==4&&*(float*)(r+44)==99.0f&&rd32(r+72)==100);
 const char **names=*(const char***)(r+64);
 assert(!strcmp(names[0],"001")&&!strcmp(names[99],"100"));
 extended_registration++;
}
static void garage_controls_test(void){
 // Exercise the original stock registration hook without changing the Plus row harness.
 unsigned char stock_rows[26*80]={0};
 wr32(stock_rows+32,4);*(float*)(stock_rows+44)=15.f;wr32(stock_rows+72,16);
 stub(0x263760,garage_register_mock);
 ((void(W*)(void*,int))(extra+ADD_garage_register_rows))(stock_rows,26);
 assert(extended_registration==1);
 puts("PASS original garage slot registration widened to 100 named choices and maximum 99.");
 capture_test_id=lookup("plus.input.capture");assert(capture_test_id>0);
 stub(0x2cc290,inside_lookup);stub(0x2d09d0,inside_get);stub(0x2d86d0,inside_avail);
 stub(0x19c9b0,inside_playerfn);stub(0x20b070,readyfn);stub(0x1adf10,inside_spawn);stub(0x1b7d30,inside_tick);
 stub(0x57add0,inside_vhandle);stub(0x2a13a0,inside_init);stub(0x2a1120,inside_handle);stub(0x2a1150,inside_u32);stub(0x2a16a0,inside_result);stub(0x2a0aa0,inside_invoke);
 void(W*bind)(void)=(void*)(extra+ADD_garage_bind_inside);
 void(W*spawn)(int,void*)=(void*)(extra+ADD_garage_spawn_hook);
 void(W*seat)(uint64_t)=(void*)(extra+ADD_garage_seat);
 void(W*tick)(void*)=(void*)(extra+ADD_garage_tick_hook);
 bind();wr32(m+0x229f2ac,0);wr32(m+0x1983b5c,0);
 seat_enabled=0;spawn(99,0);seat(vehicle_ptr);assert(!seat_result_calls&&!seat_warps);
 wr32(m+0x1983b5c,0);seat_enabled=1;spawn(99,0);seat(vehicle_ptr);seat(vehicle_ptr);assert(seat_result_calls==2&&seat_warps==1);
 wr32(m+0x1983b5c,0);spawn(99,0);seat_busy=1;seat(vehicle_ptr);seat_busy=0;assert(seat_result_calls==4&&seat_warps==1);
 wr32(m+0x1983b5c,0);spawn(99,0);player_ptr+=16;seat(vehicle_ptr);assert(seat_result_calls==4&&seat_warps==1);
 // Prove suppression executes via independent inventory drain while garage is idle.
 stub(0x224540,capture_inventory_stock);stub(0x2a1380,capture_ready);
 void(W*inputtick)(void)=(void*)(extra+ADD_inventory_tick_hook);
 seat_enabled=0;capture_enabled=1;
 wr32(m+0x1983b5c,0);m[0x1997ad0]=1;
 tick(0);assert(!look_calls&&garage_stock_ticks==1);
 inputtick();assert(look_calls==6&&inventory_stock_ticks==1);
 capture_enabled=0;inputtick();assert(look_calls==6);
 capture_enabled=1;m[0x1997ad0]=0;inputtick();assert(look_calls==6);
 m[0x1997ad0]=1;wr32(m+0x229f2ac,1);inputtick();assert(look_calls==6);
 wr32(m+0x229f2ac,0);input_ready=0;inputtick();assert(look_calls==6);
 input_ready=1;inputtick();assert(look_calls==12&&inventory_stock_ticks==6);
 m[0x1997ad0]=0;
 puts("PASS Spawn Inside: driver seat -1, exact handles, once only, Off/occupied/changed protagonist refused.");
 puts("PASS independent input tick: idle garage, six PAD look actions (groups 0/2), toggle Off, closed menu, loading and unavailable native context all guarded; automatically resumes capture.");

}
