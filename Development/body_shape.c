/* Independent protagonist profiles while preserving native morph validation,
   application, cleanup, body-part selector and Reset controls. */
#define BODY_COUNT 44
#define BODY_FN __attribute__((section(".bodytext")))
extern void native_body_sync(void), native_set_value(int,float);
extern int native_body_ids[BODY_COUNT],native_body_values[BODY_COUNT];
extern float native_body_cache[BODY_COUNT];
extern int native_body_status,native_body_character,native_body_tracked;
extern u8 native_body_ready,native_body_busy;
extern int (*body_read)(void*,u32),(*body_write)(const void*,u32);
typedef struct { u32 magic,version; int value[2][BODY_COUNT]; } BodyProfiles;
BodyProfiles body_profiles;
volatile int body_profiles_ready;
static int body_selector=-1,body_selected=-1,body_dirty;
static u32 body_last_write;
static const char *body_choices[2];
static BODY_FN void register_body(void){
 body_choices[0]="Jason";body_choices[1]="Lucia";
 Row r={"plus.body.character",6,"Body shape","Character",4,0,0,1,0,
 "Edit Jason or Lucia separately. Changes apply when that character is playable. Reset affects only the selected character.",body_choices,2,0x20};
 register_rows(&r,1);
}
static BODY_FN void bind_body(void){
 body_selector=lookup("plus.body.character");
 if(body_selector>=0)set_avail(body_selector,1,0);
 body_selected=-1;body_profiles_ready=0;body_dirty=0;
}
static BODY_FN int body_clamp(int v){return v<-100?-100:v>100?100:v;}
static BODY_FN int body_profile_load(void){
 if(!body_read||body_read(&body_profiles,sizeof body_profiles)!=(int)sizeof body_profiles||
    body_profiles.magic!=0x36504842u||body_profiles.version!=1)return 0;
 for(unsigned j=0;j<2;j++)for(unsigned i=0;i<BODY_COUNT;i++)
   if(body_profiles.value[j][i]!=body_clamp(body_profiles.value[j][i]))return 0;
 return 1;
}
static BODY_FN void body_save(int force){
 if(!body_dirty||!body_write)return;
 u32 now=tick_count();
 if(!force&&(u32)(now-body_last_write)<400)return;
 body_last_write=now;
 if(body_write(&body_profiles,sizeof body_profiles))body_dirty=0;
}
static BODY_FN void body_restore(int target){
 /* Native hidden rows can retain cache values, so update both the registry
    and its shadow cache. Native setter also preserves ordinary autosave. */
 for(unsigned i=0;i<BODY_COUNT;i++){
   int id=native_body_ids[i];float v=(float)body_profiles.value[target][i];
   if(id>=0)native_set_value(id,v);
   native_body_cache[i]=v;
 }
 body_selected=target;
}
BODY_FN void body_sync_hook(void){
 native_body_sync();
 if(body_selector<0||!native_body_ready||native_body_busy||native_body_status!=1){
   if(body_profiles_ready)body_save(0);
   return;
 }
 int requested=get_value(body_selector)>=0.5f;
 if(!body_profiles_ready){
   if(!body_profile_load()){
     /* Prior builds used shared settings. Seed both profiles from those
        existing values once, rather than discarding the user's edits. */
     body_profiles.magic=0x36504842u;body_profiles.version=1;
     for(unsigned i=0;i<BODY_COUNT;i++)
       body_profiles.value[0][i]=body_profiles.value[1][i]=body_clamp(native_body_values[i]);
     body_dirty=1;
   }
   body_restore(requested);
   body_profiles_ready=1;body_save(1);return;
 }
 /* Native sync has already collected slider edits and handled Reset. */
 for(unsigned i=0;i<BODY_COUNT;i++){
   int v=body_clamp(native_body_values[i]);
   if(body_profiles.value[body_selected][i]!=v){
     body_profiles.value[body_selected][i]=v;body_dirty=1;
   }
 }
 if(requested!=body_selected){
   body_save(1);body_restore(requested);
 }else body_save(0);
}
