/* Preview 3: Native-ID-preserving navigation and live Activated view.
   Included by plus_ui.c. All external addresses are version-guarded. */
extern u8 page_available(int);
extern const char *category_title(int),*translate(const char*);
extern const char *page_overrides[20];
extern const u8 page_meta[];
extern int current_page,search_index,search_length;
extern u8 search_active,search_previous,search_reset;
extern float nav_height;
extern float native_width(void);
extern float *native_cursor(float*);
extern float *measure_text(void*,float*,const char*,const char*);
extern void push_id(int),push_string_id(const char*),pop_id(void),spacing(void);
extern void native_heading(const char*,const char*,const char*);
extern void native_page(int),native_keybinds(void),native_row(int);
extern void build_cards(void),build_groups(void),end_group(void);
extern u8 begin_group(int,const char*,const char*);
extern u8 *registry_begin,*registry_end,*registry_values;
extern u32 registry_generation;
typedef struct {void *begin,*end,*cap;} Vector;
typedef struct {const char*name;Vector rows,cards;} NativeGroup;
_Static_assert(sizeof(NativeGroup)==0x38,"native group ABI");
extern Vector native_groups[20];

const float preferred_menu_height=1200.0f;
enum {NAV_FAVORITES,NAV_PLAYER,NAV_MONEY,NAV_MOVE,NAV_POLICE,NAV_MISSIONS,NAV_NPCS,NAV_VEHICLES,NAV_COMBAT,NAV_WARDROBE,NAV_ESP,NAV_MAP,NAV_GRAPHICS,NAV_WORLD,NAV_DISCOVERY,NAV_AUDIO,NAV_STYLE,NAV_SPAWNER,NAV_SAVED,NAV_INVENTORY,NAV_CHEATS,NAV_CUT,NAV_ACTIVE,NAV_CONFIG,NAV_DEV,NAV_SEARCH,NAV_COUNT};
static u8 nav_available[20],activated_mode,was_search; /* 1=Activated, 2=Favorites */
static u32 page_categories[20];
static int activated_base=-1,virtual_group=-1,anchor_page=-1,filter_page=-1,filter_group=-1,filter_sub=-1;
static int remembered[NAV_COUNT],subpage[NAV_COUNT];
extern int search_focus;
extern u8 native_group_visible(NativeGroup*);
extern void native_garage_card(void);
extern void garage_card100(void),garage_list_draw(void),garage_list_cancel(void);
extern u8 native_record_visible(const char*);
extern int native_garage_ids[26];
static u8 saved_card_scope,garage_emblem_scope;
static const char *saved_key(int i){
 if(i==0)return "gar.save.slot";
 if(i==1)return "gar.save.now";
 if(i==2)return "gar.save.spawn";
 return "gar.save.delete";
}
/* Keep the stock card's normal visibility outside our dedicated garage page.
   The card itself reads the garage, selects a slot and edits the name.
   Save/spawn/delete remain independently guarded by stock action rows. */
u8 saved_card_gate(const char*key){
 if(saved_card_scope)return 1;
 return native_record_visible(key);
}
extern u8 *native_cards_begin,*native_cards_end;
extern u8 native_card_hidden(void*);
extern void native_columns(int,float,float),native_columns_end(void);
extern u8 *native_style(void);
extern void native_disabled(u8),native_disabled_end(void);
static unsigned vector_count(const void*,const void*,unsigned,unsigned);
static const char *page_label(int p) {
 if((unsigned)p>=20)return "Trainer";
 const char *s=page_overrides[p];
 if(!s)s=*(const char*const*)(page_meta+p*0x50);
 return s&&*s?s:"Trainer";
}
static const char *localize(const char*s) {
 if(!s||!*s)return "Trainer";
 const char *out=translate(s);return out&&*out?out:s;
}
static const char *group_label(int g) {
 switch(g){
 case NAV_FAVORITES:return "Favorites";case NAV_MONEY:return "Money";case NAV_PLAYER:return "Player";case NAV_MOVE:return "Movement & Travel";case NAV_POLICE:return "Police & Wanted";
 case NAV_MISSIONS:return "Missions";case NAV_NPCS:return "NPCs & Companions";case NAV_VEHICLES:return "Vehicles";
 case NAV_COMBAT:return "Combat";case NAV_WARDROBE:return "Wardrobe";case NAV_ESP:return "ESP";
 case NAV_MAP:return "Overlay & Map";case NAV_GRAPHICS:return "Camera & Graphics";case NAV_WORLD:return "World";
 case NAV_DISCOVERY:return "Discovery";case NAV_AUDIO:return "Audio & Media";case NAV_STYLE:return "Style & Progress";
 case NAV_SPAWNER:return "Spawner";case NAV_SAVED:return "Saved Vehicles";case NAV_INVENTORY:return "Inventory";case NAV_CHEATS:return "Cheats";
 case NAV_CUT:return "Cut Content";case NAV_ACTIVE:return "Activated";case NAV_CONFIG:return "Config";
 case NAV_DEV:return "Developer";case NAV_SEARCH:return "Search";default:return "Trainer";
 }
}
static int lower(int c){return c>='A'&&c<='Z'?c+32:c;}
static int same(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*b&&lower(*a)==lower(*b)){a++;b++;}return !*a&&!*b;}
static int includes(const char*s,const char*term){
 if(!s||!term||!*term)return 0;
 for(;*s;s++){const char*a=s,*b=term;while(*a&&*b&&lower(*a)==lower(*b)){a++;b++;}if(!*b)return 1;}
 return 0;
}
/* No registry is rewritten. All groups/cards stay in their original native page.
   These display-only categories are shared by the toolbar, search navigation and native group filter. */
static int classify_name(const char*s){
 if(includes(s,"cut content")||includes(s,"prone")||includes(s,"unused"))return NAV_CUT;
 if(includes(s,"cheat"))return NAV_CHEATS;
 if(includes(s,"police")||includes(s,"wanted")||includes(s,"law enforcement"))return NAV_POLICE;
 if(includes(s,"mission")||includes(s,"cutscene"))return NAV_MISSIONS;
 if(includes(s,"squad")||includes(s,"puppeteer")||includes(s,"companion")||includes(s,"bodyguard")||includes(s,"npc"))return NAV_NPCS;
 if(includes(s,"wardrobe")||includes(s,"clothing")||includes(s,"grooming")||includes(s,"tattoo")||includes(s,"character swap"))return NAV_WARDROBE;
 if(includes(s,"spawner")||includes(s,"spawn vehicle")||includes(s,"spawn people")||same(s,"People")||includes(s,"spawning")||includes(s,"spawn object"))return NAV_SPAWNER;
 if(includes(s,"inventory")||includes(s,"item editor")||includes(s,"wallet")||includes(s,"stash editor"))return NAV_INVENTORY;
 if(includes(s,"audio")||includes(s,"media")||includes(s,"radio")||includes(s,"music")||includes(s,"sound"))return NAV_AUDIO;
 if(includes(s,"air-strike")||includes(s,"pyro")||includes(s,"combat"))return NAV_COMBAT;
 if(includes(s,"skybox")||includes(s,"lighting")||includes(s,"graphics")||includes(s,"camera")||includes(s,"performance graphics"))return NAV_GRAPHICS;
 if(includes(s,"minimap")||includes(s,"radar")||includes(s,"map blip")||includes(s,"gps")||includes(s,"overlay"))return NAV_MAP;
 if(includes(s,"teleport")||includes(s,"travel")||includes(s,"movement"))return NAV_MOVE;
 if(includes(s,"style")||includes(s,"progress")||includes(s,"achievement")||includes(s,"statistic")||includes(s,"reputation"))return NAV_STYLE;
 if(includes(s,"discovery")||includes(s,"collect")||includes(s,"exploration")||includes(s,"activities")||includes(s,"point of interest"))return NAV_DISCOVERY;
 if(includes(s,"vehicle")||includes(s,"mod shop")||includes(s,"hydraulics")||same(s,"Wheels"))return NAV_VEHICLES;
 if(same(s,"Player"))return NAV_PLAYER;
 if(same(s,"World"))return NAV_WORLD;
 return -1;
}
int group_for_page(int p) {
 if((unsigned)p>=20)return -1;
 static const signed char defaults[20]={NAV_COMBAT,NAV_COMBAT,NAV_ESP,NAV_ESP,NAV_MAP,NAV_GRAPHICS,NAV_PLAYER,NAV_MOVE,NAV_VEHICLES,NAV_WORLD,NAV_MISSIONS,NAV_NPCS,NAV_WARDROBE,NAV_CHEATS,NAV_SPAWNER,NAV_CONFIG,NAV_CONFIG,NAV_CONFIG,NAV_DEV,NAV_DEV};
 if(p>=10&&p<=14&&p!=13){int c=classify_name(page_label(p));if(c>=0)return c;}
 return defaults[p];
}
static int explicit_destination(const char*s){
 if(same(s,"Saved vehicle garage")||same(s,"Saved cars"))return NAV_SAVED;
 if(same(s,"Partner")||same(s,"Clothes and other people")||
    same(s,"Take over somebody")||same(s,"Become somebody else")||
    same(s,"Profile and relationship")||same(s,"Profile & relationship")||
    same(s,"People around you")||same(s,"Enemies")||
    same(s,"Enemies and civilians")||same(s,"Crowd")||same(s,"Crowd mood & AI sim")||
    same(s,"Gang")||same(s,"Gangs")||same(s,"Gangs & raids")||
    same(s,"Ragdoll")||same(s,"Possession & cloning"))return NAV_NPCS;
 if(same(s,"Garage and special models")||same(s,"Garage & special models"))return NAV_SPAWNER;
 if(includes(s,"vehicle appearance")||includes(s,"people appearance"))return NAV_MAP;
 /* Recovered from the actual 1.0.5 Plus Discovery table. The finder
    may live on native ESP page 2 or 3, so run this before the ESP rule. */
 if(same(s,"Things to find")||same(s,"Key & Valuable Finder")||
    same(s,"Key and valuables finder")||same(s,"Key & Valuables Finder")||
    same(s,"Keypad codes")||same(s,"Fishing")||same(s,"Fishing and hunting"))return NAV_DISCOVERY;
 return -1;
}
int category_for_group(int p,const char*s){
 if((unsigned)p>=20)return -1;
 /* All 31 native cheat rows and their cards are registered on page 13.
    Classify the source page before the generic group names. */
 if(p==13)return NAV_CHEATS;
 if(p>=15)return group_for_page(p);
 int c=explicit_destination(s);
 if(c<0&&s&&*s)c=explicit_destination(localize(s));
 if(c>=0)return c;
 if(p==2||p==3)return group_for_page(p);
 const char*name=localize(s);
 if(includes(s,"money")||includes(name,"money")||includes(s,"banking")||includes(name,"banking")||
    includes(s,"loot")||includes(name,"loot")||includes(s,"robber")||includes(name,"robber")||
    includes(s,"econom")||includes(name,"econom")||includes(s,"criminal empire")||includes(name,"criminal empire")||
    same(s,"Businesses")||same(name,"Businesses")||same(s,"Shops")||same(name,"Shops")||
    same(s,"Cash")||same(name,"Cash"))return NAV_MONEY;
 if(same(s,"Engine sound"))return NAV_VEHICLES;
 if(same(s,"Voices and conversations")||same(s,"Volumes")||same(s,"TV")||
    same(s,"TV & cinema")||same(s,"Audio & music studio"))return NAV_AUDIO;
 c=classify_name(s);
 if(c>=0)return c;
 return group_for_page(p);
}
static int vehicle_tuning_group(const char*s){
 return same(s,"Performance")||same(s,"Paint and livery")||same(s,"Paint & livery")||same(s,"Body")||same(s,"Interior")||same(s,"Wheels")||same(s,"Lights")||includes(s,"mod shop")||includes(s,"vehicle tuning");
}
static int group_sub(int g,int p,const char*s){
 if(g==NAV_ESP)return p==3;
 if(g==NAV_CONFIG)return p-15;
 if(g==NAV_COMBAT)return p==0?0:1;
 if(g==NAV_VEHICLES)return vehicle_tuning_group(s);
 if(g==NAV_MAP)return explicit_destination(s)==NAV_MAP||(s&&explicit_destination(localize(s))==NAV_MAP)||includes(s,"radar")||includes(s,"minimap")||includes(s,"GPS")||includes(s,"blip");
 return 0;
}
static int matches_group(int p,const char*s,int g,int sub){
 return category_for_group(p,s)==g&&(sub<0||group_sub(g,p,s)==sub);
}
u8 group_visible_hook(NativeGroup*g){
 if(filter_group>=0&&(!g||!matches_group(filter_page,g->name,filter_group,filter_sub)))return 0;
 return native_group_visible(g);
}
static int group_destination(int p,NativeGroup*grp,int g,int sub);
static int record_destination(int p,const char*group,const char*key);
static u32 group_destinations(int p,NativeGroup*grp);
static int page_matches(int p,int g,int sub){
 /* A Plus-owned virtual page must never disappear because the native
    vehicle page or its cached garage group currently has no visible rows. */
 if(g==NAV_SAVED)return p==8&&(sub==0||sub<0);
 if((unsigned)p>=20||!nav_available[p]||!(page_categories[p]&(1u<<g)))return 0;
 NativeGroup*groups=native_groups[p].begin;
 unsigned n=vector_count(groups,native_groups[p].end,sizeof(NativeGroup),512);
 if(!n||p==16)return matches_group(p,0,g,sub);
 for(unsigned i=0;i<n;i++)if(group_destination(p,groups+i,g,sub))return 1;
 return 0;
}
static int available_group(int g){
 if(g==NAV_SAVED||g==NAV_ACTIVE||g==NAV_FAVORITES||g==NAV_SEARCH)return 1;
 for(int p=0;p<20;p++)if(page_matches(p,g,-1))return 1;
 return 0;
}
static int available_sub(int g,int sub){
 for(int p=0;p<20;p++)if(page_matches(p,g,sub))return 1;
 return 0;
}
static int active_group(void){
 if(search_active)return NAV_SEARCH;
 if(activated_mode)return activated_mode==2?NAV_FAVORITES:NAV_ACTIVE;
 return virtual_group>=0?virtual_group:group_for_page(current_page);
}
static void set_virtual(int g,int preferred,int sub){
 int p=preferred;
 if(!page_matches(p,g,sub)){
  p=-1;for(int i=0;i<20;i++)if(page_matches(i,g,sub)){p=i;break;}
 }
 if(p<0)return;
 virtual_group=g;anchor_page=p;current_page=p;remembered[g]=p;subpage[g]=sub;
}
static void select_group(int g){
 if(g==NAV_SEARCH){activated_mode=0;if(!search_active){search_reset=0;search_length=0;search_index=-1;search_active=1;search_previous=0;}return;}
 search_active=0;search_reset=0;was_search=0;
 if(g==NAV_ACTIVE||g==NAV_FAVORITES){activated_base=current_page;activated_mode=g==NAV_FAVORITES?2:1;return;}
 activated_mode=0;
 int sub=subpage[g];if(!available_sub(g,sub)){for(sub=0;sub<3;sub++)if(available_sub(g,sub))break;}
 if(sub<3)set_virtual(g,remembered[g],sub);
}
static void refresh_categories(void){
 build_cards();build_groups();
 for(int p=0;p<20;p++){
  nav_available[p]=page_available(p)!=0;page_categories[p]=0;
  if(!nav_available[p])continue;
  NativeGroup*groups=native_groups[p].begin;
  unsigned n=vector_count(groups,native_groups[p].end,sizeof(NativeGroup),512);
  if(!n||p==16)page_categories[p]=1u<<group_for_page(p);
  else for(unsigned i=0;i<n;i++)page_categories[p]|=group_destinations(p,groups+i);
 }
}
static void follow_native_page(void){
 int p=current_page,g=group_for_page(p),sub=group_sub(g,p,0);
 if(was_search&&search_focus>=0&&registry_begin&&registry_end){
  unsigned n=vector_count(registry_begin,registry_end,0x120,16384);
  if((unsigned)search_focus<n){u8*r=registry_begin+search_focus*0x120;int rowpage=*(int*)(r+8);
    if(rowpage==p){const char*name=*(const char**)(r+16);g=record_destination(p,name,*(const char**)r);sub=group_sub(g,p,name);}
  }
 }
 if(g>=0&&page_matches(p,g,sub)){set_virtual(g,p,sub);return;}
 for(int i=0;i<NAV_COUNT;i++)for(int j=0;j<3;j++)if(page_matches(p,i,j)){set_virtual(i,p,j);return;}
 virtual_group=-1;anchor_page=p;
}
static float label_width(const char *s) {
 float sz[2]={0,0};
 measure_text(gui_context+0x2c0,sz,s,0);
 return sz[0]>=0&&sz[0]<4096?sz[0]+26.0f:120.0f;
}
/* Each call uses a stable scope and a bounded array. No new native page ID. */
static int tab_row(const char *tag,int scope,const char **labels,int *ids,int n,int selected) {
 int chosen=-1;
 for(int i=0;i<n;i++)if(ids[i]==selected)chosen=i;
 push_id(scope);
 int clicked=tabs_hook((void*)tag,&chosen,(void*)labels,0,n);
 pop_id();
 return clicked&&chosen>=0&&chosen<n?ids[chosen]:-1;
}
void toolbar_render(void) {
 if(!gui_context)return;
 if(activated_mode&&(current_page!=activated_base||search_active))activated_mode=0;
 refresh_categories();
 if(!search_active&&!activated_mode&&(current_page!=anchor_page||was_search||virtual_group<0))follow_native_page();
 float c[2],end[2],w=native_width();native_cursor(c);
 if(!(w>=100&&w<=32768))w=480;
 const char *labels[8];int ids[8],n=0,row=0;float used=0;
 for(int g=0;g<NAV_COUNT;g++){
   if(!available_group(g))continue;
   const char*s=localize(group_label(g));float part=label_width(s);
   if(n&&(n==8||used+part>w)){
     int click=tab_row("##plus_toolbar",0x7100+row++,labels,ids,n,active_group());
     if(click>=0)select_group(click);
     n=0;used=0;
   }
   labels[n]=s;ids[n++]=g;used+=part;
 }
 if(n){int click=tab_row("##plus_toolbar",0x7100+row,labels,ids,n,active_group());if(click>=0)select_group(click);}
 spacing();native_cursor(end);nav_height=end[1]-c[1];was_search=search_active;
}
void render_header(void) {
 int g=active_group();
 if(g<0)return;
 native_heading(localize(group_label(g)),0,0);
 if(g==NAV_ACTIVE||g==NAV_FAVORITES||g==NAV_SEARCH)return;
 const char *labels[3];int ids[3],n=0;
 for(int k=0;k<3;k++){
  if(!available_sub(g,k))continue;
  const char*label=0;
  if(g==NAV_ESP)label=k?"World ESP":"ESP";
  else if(g==NAV_CONFIG)label=page_label(15+k);
  else if(g==NAV_COMBAT)label=k?"Weapons & Combat":"Aimbot";
  else if(g==NAV_VEHICLES)label=k?"Vehicle tuning":"Vehicles";
  else if(g==NAV_MAP)label=k?"Map & Radar":"Overlay";
  if(label){ids[n]=k;labels[n++]=localize(label);}
 }
 if(n>1){
   int click=tab_row("##plus_subpages",0x7200+g,labels,ids,n,subpage[g]);
   if(click>=0)set_virtual(g,current_page,click);
   spacing();
 }
}

typedef struct {u8 *start,*end,*values;u32 generation;unsigned count;} Registry;
static unsigned vector_count(const void*a,const void*b,unsigned stride,unsigned limit) {
 uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
 if(!x||y<x||(y-x)%stride||(y-x)/stride>limit)return 0;
 return (unsigned)((y-x)/stride);
}
static Registry snapshot_registry(void) {
 Registry r;r.start=registry_begin;r.end=registry_end;r.values=registry_values;r.generation=registry_generation;
 r.count=r.values?vector_count(r.start,r.end,0x120,16384):0;return r;
}
static int registry_unchanged(const Registry*r) {
 return r->generation==registry_generation&&r->start==registry_begin&&r->end==registry_end&&r->values==registry_values;
}
static int record_usable(const Registry*r,int id) {
 if((unsigned)id>=r->count)return 0;
 const u8*p=r->start+id*0x120;
 u32 stat=*(const u32*)(p+0x50);
 return (stat==1||stat==2)&&!(p[0x4c]&2);
}
static int starts(const char*s,const char*p){
 if(!s)return 0;while(*p&&*s==*p){s++;p++;}return !*p;
}
static int record_destination(int p,const char*group,const char*key){
 if(p==8&&(starts(key,"gar.save.")||starts(key,"plus.garage.")))return NAV_SAVED;
 if(p<15&&p!=2&&p!=3&&p!=13&&
   ((same(key,"pl.money")||starts(key,"pl.money."))||same(key,"inv.cashcap")||same(key,"stat.money")||same(key,"stat.bank")||starts(key,"econ.")||starts(key,"loot.")||starts(key,"rob.")||starts(key,"shop.")))return NAV_MONEY;
 return category_for_group(p,group);
}
static u32 group_destinations(int p,NativeGroup*grp){
 Registry r=snapshot_registry();int base=category_for_group(p,grp->name);
 unsigned n=vector_count(grp->rows.begin,grp->rows.end,4,r.count);
 const int*ids=grp->rows.begin;u32 mask=0;
 if(!n||grp->cards.begin!=grp->cards.end)mask|=1u<<base;
 for(unsigned i=0;i<n;i++)if((unsigned)ids[i]<r.count){
   const char*k=*(const char**)(r.start+ids[i]*0x120);
   int to=record_destination(p,grp->name,k);if(to>=0)mask|=1u<<to;
 }
 return mask;
}
static int group_destination(int p,NativeGroup*grp,int g,int sub){
 return (group_destinations(p,grp)&(1u<<g))&&(sub<0||group_sub(g,p,grp->name)==sub);
}
#include "plus_emblem.c"
#include "favorites.c"
static int associated_bool(const Registry*r,int id) {
 const char*k=*(const char*const*)(r->start+id*0x120);
 if(!k)return -1;
 char key[240];unsigned n=0,dot=0;
 while(n<220&&k[n]){if(k[n]=='.')dot=n;key[n]=k[n];n++;}
 if(n==220||!dot)return -1;
 key[dot]=0;
 for(int i=0;i<3;i++){
   if(i==1){key[dot]='.';key[dot+1]='e';key[dot+2]='n';key[dot+3]='a';key[dot+4]='b';key[dot+5]='l';key[dot+6]='e';key[dot+7]='d';key[dot+8]=0;}
   if(i==2){key[dot]='.';key[dot+1]='o';key[dot+2]='n';key[dot+3]=0;}
   int b=lookup(key);
   if(b!=id&&(unsigned)b<r->count&&*(u32*)(r->start+b*0x120+0x20)<=1)return b;
 }
 return -1;
}
static int active_option(const Registry*r,int id) {
 if(!record_usable(r,id))return 0;
 u8*p=r->start+id*0x120,*v=r->values+id*0x24;
 u32 kind=*(u32*)(p+0x20);
 if(kind<=1)return v[0]!=0;
 if(kind>6)return 0;
 int b=associated_bool(r,id);
 if(b>=0)return record_usable(r,b)&&r->values[b*0x24]!=0;
 if(kind>4)return 0;
 float curr=*(float*)(v+4),def=*(float*)(p+0x2c);
 if(!(curr>=-3.402823e38f&&curr<=3.402823e38f&&def>=-3.402823e38f&&def<=3.402823e38f))return 0;
 float diff=curr-def;return diff>0.00001f||diff< -0.00001f;
}
static int group_has_active(const Registry*r,const NativeGroup*g,int mode) {
 unsigned n=vector_count(g->rows.begin,g->rows.end,4,r->count);
 const int *ids=g->rows.begin;
 for(unsigned i=0;i<n;i++)if(mode==2?favorite_option(r,ids[i]):active_option(r,ids[i]))return 1;
 return 0;
}
/* Native group columns share a single layout stack for the entire virtual
   tab. Full-width cards keep their original width, after the regular columns.
   No native registry or group vector is mutated. */
static int start_columns(void){
 int n=native_width()>=650.0f?2:1;
 u8*style=native_style();
 native_columns(n,style?*(float*)(style+0x208):12.0f,96.0f);
 return n;
}
static u8* card_at(int id){
 unsigned n=vector_count(native_cards_begin,native_cards_end,0x48,4096);
 return (unsigned)id<n?native_cards_begin+id*0x48:0;
}
static int full_width_group(const NativeGroup*g){
 const int*ids=g->cards.begin;
 unsigned n=vector_count(ids,g->cards.end,4,4096);
 for(unsigned i=0;i<n;i++){u8*c=card_at(ids[i]);if(c&&(c[0x18]&2)&&!native_card_hidden(c))return 1;}
 return 0;
}
static void draw_cards(const Registry*r,const NativeGroup*g,int after){
 unsigned n=vector_count(g->cards.begin,g->cards.end,4,4096);
 const int*ids=g->cards.begin;
 for(unsigned i=0;i<n&&registry_unchanged(r);i++){
   u8*c=card_at(ids[i]);if(!c||native_card_hidden(c)||(c[0x18]&1)!=after)continue;
   void(*callback)(void)=*(void(**)(void))(c+0x10);
   if(!callback)continue;
   int disabled=0;
   if(*(u64*)(c+0x30)){
     const char*key=*(u64*)(c+0x38)>15?*(const char**)(c+0x20):(const char*)(c+0x20);
     if(same(key,"gar.save.now"))continue;
     int id=key?lookup(key):-1;
     disabled=(unsigned)id>=r->count;
     if(!disabled){unsigned status=*(u32*)(r->start+id*0x120+0x50);disabled=status!=1&&status!=2;}
   }
   if(disabled)native_disabled(1);
   callback();
   if(disabled)native_disabled_end();
 }
}
static void draw_section(const Registry*r,int p,NativeGroup*g,int active,int destination){
 const char*name=g->name;
 push_id(0x7500+p);push_string_id(name);
 if(begin_group(p,name,name)&&registry_unchanged(r)){
   int showcards=!active&&category_for_group(p,name)==destination;
   if(showcards)draw_cards(r,g,0);
   unsigned n=vector_count(g->rows.begin,g->rows.end,4,r->count);
   const int *ids=g->rows.begin;
   /* Put the profile selector before the existing body sliders. */
   int body_first=!active&&p==6&&same(name,"Body shape")&&body_selector>=0&&(unsigned)body_selector<r->count;
   if(body_first)favorite_row(body_selector);
   int clean_first=!active&&p==6&&same(name,"Clean and dirty")&&stay_clean_id>=0&&(unsigned)stay_clean_id<r->count;
   int clean_drawn=0;
   for(unsigned i=0;i<n&&registry_unchanged(r);i++){
      if(clean_first&&ids[i]==stay_clean_id)continue;
      if((!body_first||ids[i]!=body_selector)&&(unsigned)ids[i]<r->count&&
         (active==2?favorite_option(r,ids[i]):active==1?active_option(r,ids[i]):
          record_destination(p,name,*(const char**)(r->start+ids[i]*0x120))==destination)){
         favorite_row(ids[i]);
         if(clean_first&&same(*(const char**)(r->start+ids[i]*0x120),"pl.cleanblood")){favorite_row(stay_clean_id);clean_drawn=1;}
      }
   }
   if(clean_first&&!clean_drawn&&registry_unchanged(r))favorite_row(stay_clean_id);
   if(showcards&&registry_unchanged(r))draw_cards(r,g,1);
 }
 end_group();pop_id();pop_id();
}
static void render_activated(int mode) {
 Registry r=snapshot_registry();unsigned shown=0;
 if(r.count){
   start_columns();
   for(int p=0;p<20&&registry_unchanged(&r);p++){
     NativeGroup *groups=native_groups[p].begin;
     unsigned count=vector_count(groups,native_groups[p].end,sizeof(NativeGroup),512);
     for(unsigned j=0;j<count&&registry_unchanged(&r);j++){
       NativeGroup*g=groups+j;
       if(!g->name||!group_has_active(&r,g,mode))continue;
       shown++;draw_section(&r,p,g,mode,-1);
     }
   }
   native_columns_end();
 }
 if(!shown)native_heading(localize(mode==2?"Star options to add them here":"No active or modified settings"),0,0);
 if(mode==2&&favorites_dirty)native_heading("Favorites could not be saved to disk",0,0);
}
/* Private layout scope inside ONE already open native card. The native
   AllocateWidget reads base + indentation, width - indentation and a
   vertical cursor. Do not put the outer group itself in the native
   automatic column balancer (that would split the card into two boxes).
   These five window offsets are the same as AllocateWidget, BeginGroup
   and EndColumns in the exact supported original binary. */
typedef struct {
 u8 *ctx,*window;
 float base,width,cursor,top,left_end,step,half_width,next_width;
} GarageColumns;
static int garage_columns_begin(GarageColumns*c){
 c->window=0;
 u8*ctx=gui_context;
 if(!ctx||rd(ctx,0x20c50))return 0;
 u8*w=ptr(ctx,0x1fa90);
 if(!w)return 0;
 float base=*(float*)(w+0x2c8),width=*(float*)(w+0x2cc);
 float cursor=*(float*)(w+0x2d4),top=*(float*)(w+0x2d8);
 float indent=*(float*)(ctx+0x20c4c),next=*(float*)(ctx+0x20c48);
 float avail=width-indent;
 if(!(avail>=650.f&&avail<=32768.f&&indent>=0.f&&indent<128.f&&
      base>-32768.f&&base<32768.f&&cursor>-32768.f&&cursor<32768.f&&
      top>-32768.f&&top<32768.f))return 0;
 u8*style=native_style();float gap=style?*(float*)(style+0x208):12.f;
 if(!(gap>=6.f&&gap<=32.f))gap=12.f;
 float content=(avail-gap)*.5f;
 *c=(GarageColumns){ctx,w,base,width,cursor,top,top,content+gap,content+indent,next};
 *(float*)(w+0x2cc)=c->half_width;
 *(float*)(w+0x2d4)=base;
 *(float*)(ctx+0x20c48)=0.f;
 w[0x2ec]=0;
 return 1;
}
static int garage_columns_current(const GarageColumns*c){
 return c->window&&gui_context==c->ctx&&ptr(c->ctx,0x1fa90)==c->window;
}
static int garage_columns_right(GarageColumns*c){
 if(!garage_columns_current(c))return 0;
 u8*w=c->window;
 float y=*(float*)(w+0x2d8);
 c->left_end=y>=c->top?y:c->top;
 *(float*)(w+0x2c8)=*(float*)(w+0x2d4)=c->base+c->step;
 *(float*)(w+0x2cc)=c->half_width;
 *(float*)(w+0x2d8)=c->top;
 *(float*)(c->ctx+0x20c48)=0.f;
 w[0x2ec]=0;
 return 1;
}
static void garage_columns_end(GarageColumns*c){
 if(!garage_columns_current(c))return;
 u8*w=c->window;
 float right=*(float*)(w+0x2d8);
 *(float*)(w+0x2c8)=c->base;
 *(float*)(w+0x2cc)=c->width;
 *(float*)(w+0x2d4)=c->cursor;
 *(float*)(w+0x2d8)=right>c->left_end?right:c->left_end;
 *(float*)(c->ctx+0x20c48)=c->next_width;
 w[0x2ec]=0;
 c->window=0;
}
static void garage_option(const Registry*r,const char*key){
 if(!registry_unchanged(r))return;
 int id=lookup(key);
 if(registry_unchanged(r)&&(unsigned)id<r->count){
   const u8 *row=r->start+id*0x120;
   if(*(const int*)(row+8)==8&&same(*(const char*const*)row,key))favorite_row(id);
 }
}
/* Use the exact four stock registration keys and native bound IDs instead
   of finding a visible group by its translated name or cached category. */
extern void logmsg(const char*,...);
static int saved_last_ready=-1;
static void render_saved_page(void){
 Registry r=snapshot_registry();
 int ids[4],ready=r.count!=0;
 for(int i=0;i<4&&ready;i++){
   int id=lookup(saved_key(i));ids[i]=id;
   if(!registry_unchanged(&r)||(unsigned)id>=r.count||native_garage_ids[i]!=id){
     ready=0;break;
   }
   const u8 *row=r.start+id*0x120;
   if(*(const int*)(row+8)!=8||!same(*(const char*const*)row,saved_key(i))){
     ready=0;break;
   }
 }
 ready=ready&&registry_unchanged(&r);
 if(saved_last_ready!=ready){
   saved_last_ready=ready;
   logmsg("[PlusSavedVehicles] dedicated page opened; native bindings ready=%d",ready);
 }
 if(!ready){
   garage_list_cancel();
   native_heading("Saved vehicle garage not initialized yet. Enter the game and reopen this page.",0,0);
   return;
 }
 const char*name="Saved vehicle garage";
 /* The one full-width header and border remain native. Split its
    content only, then merge at the taller column before the border/list. */
 push_id(0x7500+8);push_string_id(name);
 if(begin_group(8,name,name)&&registry_unchanged(&r)){
   GarageColumns cols;
   int wide=garage_columns_begin(&cols);
   garage_emblem_scope=1;
   saved_card_scope=1;garage_card100();saved_card_scope=0;
   garage_option(&r,"plus.garage.clone.nearest");
   garage_option(&r,"plus.garage.save.nearest");
   if(!wide||garage_columns_right(&cols)){
     garage_option(&r,"plus.garage.rename");
     for(int i=1;i<4&&registry_unchanged(&r);i++)favorite_row(ids[i]);
   }
   garage_emblem_scope=0;
   if(wide)garage_columns_end(&cols);
 }
 end_group();pop_id();pop_id();
 if(registry_unchanged(&r))garage_list_draw();else garage_list_cancel();
}
void render_selected_page(int p) {
 if(active_group()!=NAV_SAVED||search_active)garage_list_cancel();
 if(activated_mode&&!search_active&&p==activated_base){render_activated(activated_mode);return;}
 if((unsigned)p>=20)return;
 int g=active_group();
 if(g==NAV_SAVED&&!search_active){render_saved_page();return;}
 if(g<0||g==NAV_SEARCH||g==NAV_ACTIVE||g==NAV_FAVORITES||!page_matches(p,g,subpage[g])){
  if(p==16)native_keybinds();else native_page(p);return;
 }
 if(p==16){native_keybinds();return;}
 int sub=subpage[g];Registry r=snapshot_registry();
 unsigned count=0;
 /* Keep source IDs for each group and only lay out actual matching groups.
    Draw normal-width cards first, then any native full-width cards. */
 for(int pass=0;pass<2&&registry_unchanged(&r);pass++){
   int columns=0;
   for(int q=0;q<20&&registry_unchanged(&r);q++){
     int source=q==0?p:q<=p?q-1:q;
     if(source==16||!page_matches(source,g,sub))continue;
     NativeGroup*groups=native_groups[source].begin;
     unsigned n=vector_count(groups,native_groups[source].end,sizeof(NativeGroup),512);
     for(unsigned i=0;i<n&&registry_unchanged(&r);i++){
       NativeGroup*grp=groups+i;
       if(!grp->name||!group_destination(source,grp,g,sub)||!native_group_visible(grp))continue;
       if((category_for_group(source,grp->name)==g?full_width_group(grp):0)!=pass)continue;
       if(!pass&&!columns&&g!=NAV_SAVED){start_columns();columns=1;}
       count++;draw_section(&r,source,grp,0,g);
     }
   }
   if(columns)native_columns_end();
 }
 if(!count){
   /* Empty/unavailable source may still have native explanatory cards. */
   filter_group=g;filter_sub=sub;filter_page=p;native_page(p);
   filter_group=-1;filter_page=-1;filter_sub=-1;
 }
}

/* Root-only bottom-edge resize. Native corner resize remains untouched on
   every other window. Reserve space for the grip in the scrolling child. */
extern u8 native_begin(const char*,u8*);
extern float native_avail_height(void);
extern void native_finish_layout(void);
extern u32 native_pack(const float*);
extern void native_fill(void*,const float*,const float*,u32,float,int);
u8 root_resize_scope,vertical_drag;
const float resize_minimum=280.0f,resize_content_minimum=180.0f,resize_margin=8.0f;
static u8*root_resize_window;
/* Replace only the visible root title; the original window name is still
   passed to Begin and hashed by the native UI, preserving its window ID.
   Keep native title hover timing and hitbox via the existing tooltip setter. */
extern const char native_title[];
extern void text_dispatch(void*,void*,const float*,u32,void*,void*);
const char enhanced_title[]="Plus Enhanced";
const char enhanced_credit[]="Made by Travers. Enhanced by Bigdaddy2142";
__attribute__((section(".bodytext")))
void root_title_draw(void*a,void*b,const float*xy,u32 rgba,void*c,void*d){
 if(root_resize_scope&&c==(const void*)native_title){
   float sz[2]={0,0},next[2];
   measure_text(b,sz,native_title,0);
   text_dispatch(a,b,xy,rgba,c,d);
   plus_emblem_draw(a,xy[0]+sz[0]+12.0f,xy[1]+sz[1]*0.5f);
   next[0]=xy[0]+sz[0]+24.0f;next[1]=xy[1];
   text_dispatch(a,b,next,rgba,(void*)enhanced_title,
                 (void*)(enhanced_title+sizeof(enhanced_title)-1));
   return;
 }
 text_dispatch(a,b,xy,rgba,c,d);
}
u8 root_begin_hook(const char*name,u8*open) {
 /* Reapply after the original shell has initialized native styles. */
 vice_theme_apply(gui_context);
 root_resize_scope=1;
 u8 result=native_begin(name,open);
 root_resize_scope=0;
 root_resize_window=result&&gui_context?ptr(gui_context,0x1fa90):0;
 return result;
}
float content_height_hook(void) {
 float h=native_avail_height()-18.0f;
 return h>1.0f?h:1.0f;
}
void draw_resize_grip(void) {
 u8*ctx=gui_context;
 if(!ctx||!root_resize_window||root_resize_window!=ptr(ctx,0x1fa90))return;
 u8*w=root_resize_window;
 float x=*(float*)(w+0x44),y=*(float*)(w+0x48),width=*(float*)(w+0x4c),height=*(float*)(w+0x50);
 if(!(width>=220&&height>=130&&width<32768&&height<32768))return;
 float mx=*(float*)ctx,my=*(float*)(ctx+4),bottom=y+height;
 float min[2]={x+width*.5f-34,bottom-13},max[2]={x+width*.5f+34,bottom-10};
 u32 color=native_pack((float*)(ctx+0xb4))&0x00ffffff;
 int hot=(mx>=x&&mx<x+width&&my>=bottom-16&&my<bottom)||rd(ctx,0x1fc3c)==rd(w,0);
 native_fill(w+0x58,min,max,color|(hot?0xe8000000:0x90000000),1.5f,15);
}
void finish_layout_hook(void) {
 native_finish_layout();
 draw_resize_grip();
 root_resize_window=0;
}
