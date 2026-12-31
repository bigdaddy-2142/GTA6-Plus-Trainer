static int seat_enabled,seat_busy,seat_result_calls,seat_warps,garage_stock_ticks,capture_enabled,input_ready=1,capture_test_id,inventory_stock_ticks;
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
static unsigned char W inside_invoke(uint64_t*c,uint64_t h){
 if(h==0x6471f11ff69d8a77ULL){assert(c[39]==0);memcpy(c+36,inside_ped,16);return 1;}
 if(h==0x8f49ac9944bf22ddULL){assert(c[39]==3&&c[0]==inside_vehicle[0]&&c[1]==inside_vehicle[1]&&c[2]==0xffffffffu);if(seat_busy)memcpy(c+36,inside_ped,16);return 1;}
 if(h==0xee3a097b6582f6ebULL){assert(c[39]==5&&c[0]==inside_ped[0]&&c[1]==inside_ped[1]&&c[2]==inside_vehicle[0]&&c[3]==inside_vehicle[1]&&c[4]==0xffffffffu);seat_warps++;return 1;}
 assert(!"Plus mouse capture must never invoke PAD or other player-control natives.");return 0;
}
/* Exercise the actual relocated Travers raw handlers, not just the PAD
   wrapper. Stock original API callbacks are replaced by deterministic input
   packets: mouse motion, wheel/buttons, keyboard and HID. */
static uint32_t raw_type,raw_error,window_stock_calls;
static void raw_packet(unsigned char*p,uint32_t type){
 memset(p,0,48);wr32(p,type);wr32(p+4,48);
 wr32(p+0x1c,0x00780001);wr32(p+0x24,123);wr32(p+0x28,456);
}
static uint32_t W raw_data_mock(void*h,uint32_t command,void*out,uint32_t*size,uint32_t hsize){
 assert(hsize==24&&size);
 if(raw_error)return 0xffffffffu;
 if(command==0x10000005u){assert(out&&*size>=24);memset(out,0,24);wr32(out,raw_type);return 24;}
 assert(command==0x10000003u);
 if(!out){*size=48;return 0;}
 assert(*size>=48);raw_packet(out,raw_type);return 48;
}
static uint32_t W raw_buffer_mock(void*out,uint32_t*size,uint32_t hsize){
 assert(hsize==24&&size);
 if(!out){*size=144;return 0;}
 assert(*size>=144);raw_packet(out,0);raw_packet((unsigned char*)out+48,1);raw_packet((unsigned char*)out+96,2);return 3;
}
static unsigned char W stock_window_filter(uint32_t msg,void*data){window_stock_calls++;return 0;}
static void capture_raw_regression(void){
 uint32_t(W*data)(void*,uint32_t,void*,uint32_t*,uint32_t)=(void*)(m+0x2023c0);
 uint32_t(W*buffer)(void*,uint32_t*,uint32_t)=(void*)(m+0x202300);
 assert(m[0x20be11]==0xe8);
 unsigned char(W*window)(uint32_t,void*)=(void*)(m+0x20be16+(int32_t)rd32(m+0x20be12));
 void(W*refresh)(void)=(void*)(extra+ADD_capture_refresh);
 *(void**)(m+0x1998328)=raw_data_mock;*(void**)(m+0x1998338)=raw_buffer_mock;
 *(void**)(m+0x6ba618)=raw_data_mock;stub(0x212be0,stock_window_filter);
 wr32(m+0x1997bbc,0);m[0x1997eeb]=0;
 unsigned char packet[144];uint32_t size;
 for(int enabled=0;enabled<=1;enabled++)for(int open=0;open<=1;open++){
   capture_enabled=enabled;refresh();assert(extra[ADD_capture_setting]==enabled);
   m[0x1997ad0]=open;int block=enabled&&open;
   for(unsigned type=0;type<3;type++){
     raw_type=type;size=48;assert(data(0,0x10000003u,packet,&size,24)==48);
     assert(rd32(packet)==type&&rd32(packet+4)==48);
     assert(rd32(packet+0x24)==(block&&type==0?0:123));
     assert(rd32(packet+0x28)==(block&&type==0?0:456));
     assert(rd32(packet+0x1c)==(block&&type==0?0:0x00780001));
     assert(window(0xff,0)==(block&&type==0));
   }
   size=144;assert(buffer(packet,&size,24)==3);
   assert(rd32(packet+0x24)==(block?0:123)&&rd32(packet+0x28)==(block?0:456));
   assert(rd32(packet+48+0x24)==123&&rd32(packet+96+0x24)==123);
   size=0;assert(data(0,0x10000003u,0,&size,24)==0&&size==48);
   for(uint32_t msg=0x200;msg<=0x20e;msg++)assert(window(msg,0)==block);
   assert(!window(0x100,0)&&!window(0x101,0)&&!window(0x102,0)); // keyboard/character
   assert(!window(0x0104,0)&&!window(0x0105,0)); // system/F-key route
 }
 assert(window_stock_calls>0);
 // Preserve Travers' independent input policy when Plus capture is Off.
 capture_enabled=0;refresh();m[0x1997eeb]=1;raw_type=0;size=48;
 assert(data(0,0x10000003u,packet,&size,24)==48&&!rd32(packet+0x24));
 m[0x1997eeb]=0;capture_enabled=1;refresh();m[0x1997ad0]=1;
 raw_error=1;size=48;assert(data(0,0x10000003u,packet,&size,24)==0xffffffffu&&!window(0xff,0));
 raw_error=0;wr32(m+0x1997bbc,1);size=48;assert(data(0,0x10000003u,packet,&size,24)==48&&rd32(packet+0x24)==123);
 wr32(m+0x1997bbc,0);m[0x1997ad0]=0;
 puts("PASS RELEASE GATE: actual relocated RawInputData and RawInputBuffer zero mouse motion/wheel/buttons only with capture ON and menu open; keyboard/HID, queries, errors and shutdown pass through; WndProc mouse-only route covers the independent message path.");
}

static void dedicated_sink_regression(void){
 void(W*refresh)(void)=(void*)(extra+ADD_capture_refresh);
 assert(*(void**)(extra+0x20038)); // Primary loader owns the callback.
 m[0x1997ad0]=0;capture_enabled=1;refresh();
 // Unrecognized class, foreign process, and visible (non-message-only) HWND must be ignored.
 for(sink_case=1;sink_case<=3;sink_case++){
   m[0x1997ad0]=1;refresh();assert(!sink_installed&&!sink_install_calls);
   m[0x1997ad0]=0;refresh();
 }
 sink_case=4;m[0x1997ad0]=1;refresh();assert(sink_installed&&sink_install_calls==1);
 sink_raw_type=0;assert(sink_installed(sink_window,0xff,0,1)==0x4321);
 assert(sink_default_calls==1&&!sink_forward_calls);
 // Keyboard and HID raw packets, keyboard messages and other events pass unchanged.
 sink_raw_type=1;assert(sink_installed(sink_window,0xff,0,1)==0x1234);
 sink_raw_type=2;assert(sink_installed(sink_window,0xff,0,1)==0x1234);
 assert(sink_installed(sink_window,0x100,0,1)==0x1234);
 assert(sink_installed(sink_window,0x102,0,1)==0x1234);
 sink_raw_type=0;sink_raw_error=1;assert(sink_installed(sink_window,0xff,0,1)==0x1234);
 sink_raw_error=0;
 // No render tick needed for close/teardown: the actual menu flag is read in the sink callback.
 m[0x1997ad0]=0;assert(sink_installed(sink_window,0xff,0,1)==0x1234);
 refresh();m[0x1997ad0]=1;capture_enabled=0;refresh();
 assert(sink_installed(sink_window,0xff,0,1)==0x1234);
 capture_enabled=1;refresh();assert(sink_install_calls==1);
 assert(sink_installed(sink_window,0xff,0,1)==0x4321);
 wr32(m+0x1997bbc,1);assert(sink_installed(sink_window,0xff,0,1)==0x1234);wr32(m+0x1997bbc,0);
 // Destroy/Recreate dedicated sink: old callback forwards destruction and releases slot.
 assert(sink_installed(sink_window,0x82,0,0)==0x1234);
 sink_installed=0;m[0x1997ad0]=0;refresh();
 sink_window=(H)0x221;sink_case=5;m[0x1997ad0]=1;refresh();
 assert(sink_installed&&sink_install_calls==2);
 assert(sink_installed(sink_window,0xff,0,1)==0x4321);
 m[0x1997ad0]=0;refresh();
 assert(sink_installed(sink_window,0xff,0,1)==0x1234);
 // Primary WH_GETMESSAGE route catches raw mouse even when Vodka handles it
 // directly in the message pump instead of dispatching it to the WndProc.
 assert(sink_installed(sink_window,0x82,0,0)==0x1234);sink_installed=0;
 sink_window=(H)0x222;sink_case=6;m[0x1997ad0]=1;refresh();
 assert(sink_thread_proc&&sink_hook_installs==1&&!sink_installed);
 MockMouseMsg msg={.hwnd=sink_window,.msg=0xff,.lp=1};
 int before=sink_default_calls;
 assert(sink_thread_proc(0,0,(intptr_t)&msg)==0x9876&&msg.msg==0xff); // PM_NOREMOVE
 assert(sink_thread_proc(-1,1,(intptr_t)&msg)==0x9876&&msg.msg==0xff);
 sink_raw_type=1;assert(sink_thread_proc(0,1,(intptr_t)&msg)==0x9876&&msg.msg==0xff);
 sink_raw_type=2;assert(sink_thread_proc(0,1,(intptr_t)&msg)==0x9876&&msg.msg==0xff);
 sink_raw_type=0;msg.hwnd=(H)0x101;assert(sink_thread_proc(0,1,(intptr_t)&msg)==0x9876&&msg.msg==0xff);
 msg.hwnd=sink_window;assert(sink_thread_proc(0,1,(intptr_t)&msg)==0x9876&&msg.msg==0&&msg.lp==0&&msg.wp==0&&sink_default_calls==before+1);
 msg.msg=0xff;msg.lp=1;m[0x1997ad0]=0;
 assert(sink_thread_proc(0,1,(intptr_t)&msg)==0x9876&&msg.msg==0xff);
 refresh();m[0x1997ad0]=1;capture_enabled=0;refresh();
 assert(sink_thread_proc(0,1,(intptr_t)&msg)==0x9876&&msg.msg==0xff);
 capture_enabled=1;refresh();
 assert(sink_thread_proc(0,1,(intptr_t)&msg)==0x9876&&msg.msg==0&&sink_hook_installs==1);
 m[0x1997ad0]=0;refresh();
 assert(sink_hook_chain==9&&!sink_hook_uninstalls);
 puts("PASS RELEASE GATE: relocated dedicated raw mouse sink callback, same-process message-only registration guard, thread-specific WH_GETMESSAGE and WndProc fallback, mouse-only interception, keyboard/HID forwarding, immediate close/Off/teardown, recreation; no controller/PAD suppression.");
}

static int extended_registration;
static unsigned char stock_eject_before[80];
static void W garage_register_mock(void*r,int n){
 assert(n==26&&rd32(r+32)==4&&*(float*)(r+44)==99.0f&&rd32(r+72)==100);
 const char **names=*(const char***)(r+64);
 assert(!strcmp(names[0],"001")&&!strcmp(names[99],"100"));
 assert(!memcmp((unsigned char*)r+80,stock_eject_before,80));
 extended_registration++;
}
static void garage_controls_test(void){
 // Exercise the original stock registration hook without changing the Plus row harness.
 unsigned char stock_rows[26*80]={0};
 wr32(stock_rows+32,4);*(float*)(stock_rows+44)=15.f;wr32(stock_rows+72,16);
 putptr(stock_rows+80,"veh.ejectnear");putptr(stock_rows+80+16,"Vehicle weapons");putptr(stock_rows+80+24,"Everybody nearby gets out");wr32(stock_rows+80+32,7);putptr(stock_rows+80+48,"Get out");putptr(stock_rows+80+56,"Stock action hint");
 memcpy(stock_eject_before,stock_rows+80,80);
 stub(0x263760,garage_register_mock);
 ((void(W*)(void*,int))(extra+ADD_garage_register_rows))(stock_rows,26);
 assert(extended_registration==1);
 puts("PASS original garage slot registration widened to 100 named choices and maximum 99.");
 puts("PASS Force Everyone Out stock registration unchanged (label, hint, group, button).");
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
 // Inventory processing stays independent; no PAD/controller calls from capture.
 stub(0x224540,capture_inventory_stock);stub(0x2a1380,capture_ready);
 void(W*inputtick)(void)=(void*)(extra+ADD_inventory_tick_hook);
 seat_enabled=0;capture_enabled=1;
 wr32(m+0x1983b5c,0);m[0x1997ad0]=1;
 tick(0);assert(garage_stock_ticks==1);
 inputtick();assert(inventory_stock_ticks==1);
 capture_enabled=0;inputtick();assert(inventory_stock_ticks==2);
 capture_enabled=1;m[0x1997ad0]=0;inputtick();assert(inventory_stock_ticks==3);
 m[0x1997ad0]=1;inputtick();assert(inventory_stock_ticks==4);
 m[0x1997ad0]=0;
 puts("PASS Spawn Inside: driver seat -1, exact handles, once only, Off/occupied/changed protagonist refused.");
 capture_raw_regression();
 dedicated_sink_regression();
 puts("PASS controller isolation: inventory ticks never request PAD look or global player-control suppression, with mouse capture On/Off and menu open/closed.");

}
