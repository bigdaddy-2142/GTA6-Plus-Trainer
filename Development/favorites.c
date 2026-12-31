/* Stable native-registry option keys, independent of registry index or locale.
   Storage and I/O are supplied by the pinned Plus loader. */
#define FAVORITE_LIMIT 2048
typedef struct {u32 magic,version,count,reserved;u64 keys[FAVORITE_LIMIT];} FavoriteStore;
extern FavoriteStore favorite_store;
extern int (*favorites_read)(void*,u32),(*favorites_write)(const void*,u32);
extern void native_line(void*,const float*,const float*,u32,float);
extern void native_poly(void*,const float*,int,u32);
static u8 favorites_loaded,favorites_dirty;
static int favorite_id=-1;
static int favorite_inset;
static void favorites_load(void){
 if(favorites_loaded)return;
 favorites_loaded=1;
 int n=favorites_read?favorites_read(&favorite_store,sizeof favorite_store):-1;
 int valid=n==sizeof favorite_store&&favorite_store.magic==0x36564146u&&favorite_store.version==1&&favorite_store.count<=FAVORITE_LIMIT;
 if(valid)for(unsigned i=0;i<favorite_store.count;i++)if(!favorite_store.keys[i]||(i&&favorite_store.keys[i]<=favorite_store.keys[i-1])){valid=0;break;}
 if(!valid){favorite_store.magic=0x36564146u;favorite_store.version=1;favorite_store.count=0;favorite_store.reserved=0;for(unsigned i=0;i<FAVORITE_LIMIT;i++)favorite_store.keys[i]=0;}
}
static u64 favorite_key(const Registry*r,int id){
 if((unsigned)id>=r->count)return 0;
 const char*k=*(const char**)(r->start+id*0x120);
 if(!k||!*k)return 0;
 u64 h=0xcbf29ce484222325ULL;unsigned i=0;
 for(;k[i]&&i<240;i++)h=(h^(u8)k[i])*0x100000001b3ULL;
 return i<240&&h?h:0;
}
static unsigned favorite_index(u64 h){
 unsigned lo=0,hi=favorite_store.count;
 while(lo<hi){unsigned m=lo+(hi-lo)/2;if(favorite_store.keys[m]<h)lo=m+1;else hi=m;}
 return lo;
}
static int favorite_contains(u64 h){
 if(!h)return 0;
 favorites_load();unsigned i=favorite_index(h);
 return i<favorite_store.count&&favorite_store.keys[i]==h;
}
static int favorite_option(const Registry*r,int id){
 return record_usable(r,id)&&favorite_contains(favorite_key(r,id));
}
static void favorite_save(void){
 if(favorites_dirty&&favorites_write&&favorites_write(&favorite_store,sizeof favorite_store))favorites_dirty=0;
}
static int favorite_toggle(u64 h){
 if(!h)return 0;
 favorites_load();unsigned i=favorite_index(h),n=favorite_store.count;
 if(i<n&&favorite_store.keys[i]==h){
   for(unsigned j=i+1;j<n;j++)favorite_store.keys[j-1]=favorite_store.keys[j];
   favorite_store.keys[--favorite_store.count]=0;favorites_dirty=1;favorite_save();return 0;
 }
 if(n>=FAVORITE_LIMIT)return 0;
 for(unsigned j=n;j>i;j--)favorite_store.keys[j]=favorite_store.keys[j-1];
 favorite_store.keys[i]=h;favorite_store.count=n+1;favorites_dirty=1;favorite_save();return 1;
}
static void favorite_star(void*dl,float x,float y,int on,int hover){
 static const float shape[20]={0,-7,2.06f,-2.83f,6.66f,-2.16f,3.33f,1.08f,4.11f,5.66f,0,3.5f,-4.11f,5.66f,-3.33f,1.08f,-6.66f,-2.16f,-2.06f,-2.83f};
 u32 c=on?0xff39c9ffu:hover?0xfff2f2f2u:0xff989898u;
 for(int j=0;j<10;j++){
   int i=j*2,k=((j+1)%10)*2;
   float a[2]={x+shape[i],y+shape[i+1]},b[2]={x+shape[k],y+shape[k+1]};
   if(on){float tri[6]={x,y,a[0],a[1],b[0],b[1]};native_poly(dl,tri,3,c);}
   else native_line(dl,a,b,c,1.15f);
 }
}

static void favorite_draw_slot(void*dl,float*bb,u64 h){
 u8 hover=0,held=0;
 int gid=(int)(0x76aa91bdu^(u32)h^(u32)(h>>32));if(!gid)gid=0x76aa91bd;
 int on=favorite_contains(h);
 if(native_behavior(bb,gid,&hover,&held))on=favorite_toggle(h);
 favorite_star(dl,bb[0]+9,(bb[1]+bb[3])*0.5f,on,hover);
}
/* Only after native row visibility / registry checks. */
float favorite_width_hook(void){
 float width=native_width();
 if(favorite_id<0||favorite_inset||icon_scope.window)return width;
 Registry r=snapshot_registry();u64 h=favorite_key(&r,favorite_id);
 if(!h||!record_usable(&r,favorite_id))return width;
 const char*key=*(const char**)(r.start+favorite_id*0x120);
 /* Explicit garage branding exception: the three Travers actions are
    badged only inside the Plus Saved vehicle garage card. Other native
    rows (including Force Everyone Out) retain their original provenance. */
 int plus=plus_emblem_key(key)||(garage_emblem_scope&&
   (same(key,"gar.save.now")||same(key,"gar.save.spawn")||same(key,"gar.save.delete")));
 favorite_inset=row_icons_begin(width,h,plus);
 return favorite_inset?width-icon_scope.inset:width;
}
void favorite_row(int id){
 if(favorite_id!=-1){native_row(id);return;}
 favorite_id=id;favorite_inset=0;
 native_row(id);
 if(favorite_inset)row_icons_end();
 favorite_inset=0;favorite_id=-1;
}
