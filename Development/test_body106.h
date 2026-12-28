/* Test the real relocated profile code and the native-loop read trampoline.
   The game's morph engine is not available in this offline harness. */
static float shapes[44];
static unsigned char profile_file[360];
static int profile_file_size,profile_writes,shape_resets;
static int W shape_read_mock(void*p,unsigned n){
 assert(n==sizeof profile_file);
 if(!profile_file_size)return -1;
 memcpy(p,profile_file,n);return n;
}
static int W shape_write_mock(const void*p,unsigned n){
 assert(n==sizeof profile_file);memcpy(profile_file,p,n);profile_file_size=n;profile_writes++;return 1;
}
static void W mock_shape_set(int id,float v){
 assert(id>=1000&&id<1044);shapes[id-1000]=v;
}
static void W mock_shape_sync(void){
 if(!m[0x15fd65a]||m[0x15fd659]||rd32(m+0x1459210)!=1)return;
 for(int i=0;i<44;i++){
   if(shape_resets)shapes[i]=0;
   *(float*)(m+0x15feac0+i*4)=shapes[i];
   wr32(m+0x15fd5a0+i*4,(int)shapes[i]);
 }
 shape_resets=0;
}
static void bodytest(void){
 int selector=lookup("plus.body.character");
 assert(selector>=0&&pages[selector]==6&&!strcmp(rowgroups[selector],"Body shape")&&available[selector]==1);
 void(W*sync)(void)=(void*)(extra+ADD_body_sync_hook);
 int(W*desired)(int)=(void*)(extra+ADD_body_desired_read);
 /* Replace only the resume location in the test map, returning EDX to
    the test caller instead of executing the rest of the native morph loop. */
 unsigned char resume[4];memcpy(resume,m+0x62267,sizeof resume);
 memcpy(m+0x62267,"\x89\xd0\xc3\x90",4);
 stub(0x61070,mock_shape_sync);stub(0x2d8a40,mock_shape_set);
 putptr(extra+0x20010,shape_read_mock);putptr(extra+0x20018,shape_write_mock);
 for(int i=0;i<44;i++)wr32(m+0x15fea00+i*4,1000+i);
 m[0x15fd65a]=1;wr32(m+0x1459210,1);wr32(m+0x1457fd8,0);wr32(m+0x14576cc,0);
 settings[selector]=0;shapes[0]=12;shapes[1]=-18;shapes[43]=7;
 sync();assert(profile_writes==1&&desired(0)==12&&desired(4)==-18);
 shapes[0]=44;shapes[43]=-24;now+=500;sync();
 assert(desired(0)==44&&desired(43*4)==-24);
 settings[selector]=1;sync();assert(shapes[0]==12&&shapes[43]==7&&desired(0)==44);
 shapes[0]=-33;shapes[43]=81;now+=500;sync();
 /* Editing Lucia while playing Jason must not touch Jason's values. */
 assert(desired(0)==44&&desired(43*4)==-24);
 wr32(m+0x14576cc,1);wr32(m+0x1457fd8,1);
 assert(desired(0)==-33&&desired(43*4)==81);
 settings[selector]=0;sync();
 assert(shapes[0]==44&&shapes[43]==-24&&desired(0)==-33);
 shape_resets=1;now+=500;sync();
 assert(shapes[0]==0&&desired(0)==-33);
 wr32(m+0x14576cc,0);wr32(m+0x1457fd8,0);assert(desired(0)==0);
 /* On unavailable/unsupported native character, never apply a profile. */
 wr32(m+0x1457fd8,-1);assert(desired(0)==0);
 wr32(m+0x1457fd8,1);wr32(m+0x14576cc,1);wr32(m+0x1459210,4);
 assert(desired(0)==0);sync();
 wr32(m+0x1459210,1);assert(desired(0)==-33);
 /* Simulate a restart: persisted banks survive even if the stock UI
    settings are stale or from the other profile. */
 *(int*)(extra+ADD_body_profiles_ready)=0;memset(extra+ADD_body_profiles,0,360);
 settings[selector]=1;shapes[0]=99;sync();
 assert(shapes[0]==-33&&shapes[43]==81&&desired(0)==-33);
 wr32(m+0x14576cc,0);wr32(m+0x1457fd8,0);assert(desired(0)==0);
 memcpy(m+0x62267,resume,sizeof resume);
 puts("PASS Body Shape: selector registered in Player / Body shape, native validation gated; both 44-slider profiles isolated, reset selected only, migration and persistence verified.");
}
