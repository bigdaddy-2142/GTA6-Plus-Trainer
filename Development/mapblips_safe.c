/* New keys deliberately prevent legacy broad-tracking settings reactivating.
 * Existing appearance settings and unrelated trainer options are unchanged. */
static int all_people_id=-1;
static int blip_key_equal(const char*a,const char*b){
 while(*a&&*a==*b) {a++;b++;}
 return *a==*b;
}
void register_safe_blip_rows(Row*r,int count){
 for(int i=0;i<count;i++){
  Row *v=r+i;
  if(blip_key_equal(v->key,"addon.blip.on")){v->key="addon.blip.safe.on";v->label="Game Minimap Blips";v->description="Enable the stability-focused MapBlips backend. Enemies only by default.";v->initial=1;v->min=0;v->max=1;continue;}
  if(blip_key_equal(v->key,"addon.blip.people")){v->key="addon.blip.safe.enemies";v->label="Enemies";v->description="Mark hostile NPCs. Recommended mode; limited to the selected range and cap.";v->initial=1;v->min=0;v->max=1;continue;}
  if(blip_key_equal(v->key,"addon.blip.vehicles")){v->key="addon.blip.safe.vehicles";v->label="All vehicles (stability risk)";v->description="WARNING: Tracking nearby vehicles increases native calls and may cause stutter or crashes. Off by default. Includes hostile and civilian vehicles.";v->initial=0;v->min=0;v->max=1;continue;}
  if(blip_key_equal(v->key,"addon.blip.hostile")){v->key="addon.blip.safe.people";v->label="All people (stability risk)";v->description="WARNING: Tracking all nearby NPCs increases native calls and may cause stutter or crashes. Off by default. Includes enemies even if Enemies is off.";v->initial=0;v->min=0;v->max=1;continue;}
  if(blip_key_equal(v->key,"addon.blip.dead")){v->key="addon.blip.safe.dead";v->label="Dead peds (stability risk)";v->description="WARNING: Extra tracking may reduce stability. Requires All people to include non-hostile peds. Off by default.";v->initial=0;v->min=0;v->max=1;continue;}
  if(blip_key_equal(v->key,"addon.blip.wreck")){v->key="addon.blip.safe.wreck";v->label="Wrecks (stability risk)";v->description="WARNING: Extra tracking may reduce stability. Requires All vehicles. Off by default.";v->initial=0;v->min=0;v->max=1;continue;}
  if(blip_key_equal(v->key,"addon.blip.range")){v->key="addon.blip.safe.range";v->label="Range Preset";v->description="0 = 50 m; 1 = 100 m; 2 = 200 m. Longer ranges increase scanning load.";v->initial=1;v->min=0;v->max=2;continue;}
  if(blip_key_equal(v->key,"addon.blip.maxped")){v->key="addon.blip.safe.maxped";v->label="Max People";v->description="Maximum tracked NPC markers. Lower limits reduce stutter and risk.";v->initial=12;v->min=1;v->max=24;continue;}
  if(blip_key_equal(v->key,"addon.blip.maxveh")){v->key="addon.blip.safe.maxveh";v->label="Max Vehicles";v->description="Maximum tracked vehicle markers. Lower limits reduce stutter and risk.";v->initial=8;v->min=1;v->max=12;continue;}
 }
 register_rows(r,count);
}
int lookup_safe_blip(const char*k){
 if(blip_key_equal(k,"addon.blip.on"))return lookup("addon.blip.safe.on");
 if(blip_key_equal(k,"addon.blip.people"))return lookup("addon.blip.safe.enemies");
 if(blip_key_equal(k,"addon.blip.vehicles"))return lookup("addon.blip.safe.vehicles");
 if(blip_key_equal(k,"addon.blip.hostile")){all_people_id=lookup("addon.blip.safe.people");return all_people_id;}
 if(blip_key_equal(k,"addon.blip.dead"))return lookup("addon.blip.safe.dead");
 if(blip_key_equal(k,"addon.blip.wreck"))return lookup("addon.blip.safe.wreck");
 if(blip_key_equal(k,"addon.blip.range"))return lookup("addon.blip.safe.range");
 if(blip_key_equal(k,"addon.blip.maxped"))return lookup("addon.blip.safe.maxped");
 if(blip_key_equal(k,"addon.blip.maxveh"))return lookup("addon.blip.safe.maxveh");
 return lookup(k);
}
u8 safe_blip_people_enabled(int enemies_id){
 return (enemies_id>=0&&get_bool(enemies_id))||(all_people_id>=0&&get_bool(all_people_id));
}
