// V10.6 native statmod fitting experiment. Windows x64 ABI (gcc -mabi=ms).
#include <stdint.h>
#include <stdbool.h>
#define N 96
typedef uint32_t U;
typedef uint64_t Q;
typedef struct { U h; uint8_t family, axle; int8_t level; } Part;
#include "parts.h"
typedef struct { U n,h[N]; } Parts;
typedef struct { int v[11]; } Values; // Size F/R, tire look, height F/R, width F/R, offset F/R, camber F/R
enum { SIZE, SIZE_R, LOOK, HEIGHT, HEIGHT_R, WIDTH, WIDTH_R, OFFSET, OFFSET_R, CAMBER, CAMBER_R, KIT, RESTORE, BOTH_SIZE, BOTH_HEIGHT };
enum { NONE, READY, QUEUED, APPLYING, OK, REJECTED, TIMEOUT, INVALID, CHANGED, UNKNOWN, BUSY };
extern volatile U catalog_generation,catalog_snapshot,catalog_state,has_vehicle,worker_busy,misc_pending;
extern volatile int manual_pending;
extern volatile Q catalog_target;
extern void native_category(int);
extern void native_worker(Q,Q);
extern bool native_combo(const char*,int*,const char* const*,int,const char*);
static bool plus_combo(const char*label,int*id,const char*const*choices,int count,const char*help){
 int l=emblem_begin();
 bool result=native_combo(label,id,choices,count,help);
 emblem_end(l);
 return result;
}
extern bool readmem(Q,void*,Q);
extern bool valid_vehicle(Q,U*);
extern Q component(Q,int);
extern bool owner(Q,Q);
extern bool game_pending(Q,U*,U*);
extern Q definition(U);
extern bool fit(Q,U,bool,U,bool*,bool*);
extern bool remove_part(Q,U,bool,U,bool*,bool*);
extern void logmsg(const char*,...);

static volatile U lock;
static Q target, last_sample, start, sent_at;
static U gen, mask, state, candidate, remaining;
static int request, request_value, operation, last_look;
static bool valid, active, baseline_valid;
static Parts current, baseline, wanted, fitted_once, removed_once;
static Values displayed;
static const U kit[] = {0xc098317d,0x51f996f6,0x4e3e1521,0xfc452fa8,0x5c912476,0x36e8dc99,0x2ef83c29,0x30f7ca29};
#define LEN(a) (sizeof(a)/sizeof((a)[0]))
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static int absint(int a){return a<0?-a:a;}
static int clamp(int a,int lo,int hi){return max(lo,min(hi,a));}
static const Part* identify(U h){
 U lo=0,hi=LEN(parts);
 while(lo<hi){U m=(lo+hi)/2;if(parts[m].h<h)lo=m+1;else hi=m;}
 return lo<LEN(parts)&&parts[lo].h==h?&parts[lo]:0;
}
static U bylevel(int f,int a,int n){
 if(!n && !(f==0&&a==0))return 0;
 for(U i=0;i<LEN(parts);++i)if(parts[i].family==f&&parts[i].axle==a&&parts[i].level==n)return parts[i].h;
 return 0;
}
static bool contains(const Parts*p,U h){
 for(U i=0;i<p->n;++i)if(p->h[i]==h)return true;
 return false;
}
static bool append(Parts*p,U h){
 if(!h||contains(p,h))return true;
 if(p->n>=N)return false;
 p->h[p->n++]=h;return true;
}
static void copy(Parts*d,const Parts*s){d->n=s->n;for(U i=0;i<s->n;++i)d->h[i]=s->h[i];}
static bool valid_ptr(Q p){return p>=0x10000 && p<0x7fffffffffffULL && !(p&3);}
static bool ready(Q v){
 return v&&catalog_target==v&&catalog_state==5&&catalog_generation==catalog_snapshot&&has_vehicle!=0;
}
static bool quiet(void){return !worker_busy&&manual_pending<0&&!misc_pending;}
static bool tuning_snapshot(Q v,Parts*p){
 U id=0,n=0; Q c=0,list=0,r=0; U h;
 p->n=0;
 if(!valid_vehicle(v,&id))return false;
 c=component(v,0x1e);
 if(!valid_ptr(c)||!owner(c,v)||!readmem(c+0x304,&n,4)||n>512||!readmem(c+0x308,&list,8)||(n&&!valid_ptr(list)))return false;
 for(U i=0;i<n;++i){
  if(!readmem(list+8*i,&r,8))return false;
  if(!r)continue;
  if(!valid_ptr(r)||!readmem(r+0x20,&h,4))return false;
  if(identify(h)&&!append(p,h))return false;
 }
 U n2; Q list2;
 return readmem(c+0x304,&n2,4)&&readmem(c+0x308,&list2,8)&&n2==n&&list2==list&&owner(c,v);
}
static void split(int size,int look,int*r,int*w){
 size=clamp(size,1,42);
 if(look==2)*r=size<=22?7:size-15;
 else if(look==1)*r=size<=17?size:size<=32?17:size-15;
 else *r=min(size,27);
 *w=size-*r;
}
#define UNKNOWN_LEVEL (-10000)
#define MIXED_LEVEL (-10001)
static int combined(int a,int b,int lo,int hi){return a<lo||a>hi||b<lo||b>hi?UNKNOWN_LEVEL:a==b?a:MIXED_LEVEL;}
static void decode(const Parts*p,Values*v){
 int levels[6][3]={0};int rim=7, rim_parts=0;
 for(U i=0;i<p->n;++i){
  const Part*a=identify(p->h[i]);if(!a||a->family>=6)continue;
  if(!a->family&&!a->axle){rim=a->level==127?27:7+a->level;rim_parts++;}
  else levels[a->family][a->axle]+=a->level;
 }
 int rf=rim+levels[0][1], rr=rim+levels[0][2];
 int wf=levels[1][0]+levels[1][1], wr=levels[1][0]+levels[1][2];
 v->v[0]=(rim_parts>1||rf<1||rf>27||wf<0||wf>15)?UNKNOWN_LEVEL:rf+wf;v->v[1]=(rim_parts>1||rr<1||rr>27||wr<0||wr>15)?UNKNOWN_LEVEL:rr+wr;v->v[2]=last_look;
 int r1,w1,r2,w2;
 split(v->v[0],last_look,&r1,&w1);split(v->v[1],last_look,&r2,&w2);
 if(v->v[0]==UNKNOWN_LEVEL||v->v[1]==UNKNOWN_LEVEL){v->v[2]=3;}
 else if(r1!=rf||w1!=wf||r2!=rr||w2!=wr){
  v->v[2]=3;
  for(int i=0;i<3;i++){split(v->v[0],i,&r1,&w1);split(v->v[1],i,&r2,&w2);if(r1==rf&&w1==wf&&r2==rr&&w2==wr){v->v[2]=i;break;}}
 }
 for(int f=2;f<6;++f){v->v[2*f-1]=levels[f][0]+levels[f][1];v->v[2*f]=levels[f][0]+levels[f][2];}
}
static bool addlevel(Parts*p,int f,int a,int n){
 if(!n && (f||a))return true;
 U h=bylevel(f,a,n);return h&&append(p,h);
}
static bool pair(Parts*p,int f,int a,int b,int cap){
 if(a==b&&absint(a)<=cap)return addlevel(p,f,0,a);
 int whole=(a&&b&&((a>0)==(b>0)))?(a>0?1:-1)*min(cap,min(absint(a),absint(b))):0;
 return addlevel(p,f,0,whole)&&addlevel(p,f,1,clamp(a-whole,-cap,cap))&&addlevel(p,f,2,clamp(b-whole,-cap,cap));
}
static bool exact(const Parts*p,const Parts*w,U m){
 for(U i=0;i<w->n;++i)if(!contains(p,w->h[i]))return false;
 for(U i=0;i<p->n;++i){const Part*a=identify(p->h[i]);if(a&&(m&(1u<<a->family))&&!contains(w,p->h[i]))return false;}
 return true;
}
static bool plan(int req,int value,const Values*live,const Parts*original,Parts*out,U*m){
 Values v=*live;out->n=0;*m=0;
 if(req==RESTORE){*m=127;
  for(U i=0;i<original->n;i++){const Part*a=identify(original->h[i]);if(a&&a->family<7&&!append(out,a->h))return false;}
  return true;
 }
 if(req==KIT){
  *m=0x5f; // rim, wheel, height, width, spacing, kit-exclusive; leave camber.
  for(U i=0;i<LEN(kit);++i)if(!append(out,kit[i]))return false;
  return true;
 }
 if(req==BOTH_SIZE){v.v[SIZE_R]=value;req=SIZE;}
 if(req==BOTH_HEIGHT){v.v[HEIGHT_R]=value;req=HEIGHT;}
 if(req<0||req>CAMBER_R)return false;
 v.v[req]=value;
 if(req<=LOOK){
  *m=3;
  int rf,wf,rr,wr;int look=v.v[2]>2?0:v.v[2];
  if(v.v[0]<1||v.v[0]>42||v.v[1]<1||v.v[1]>42)return false;
  split(v.v[0],look,&rf,&wf);split(v.v[1],look,&rr,&wr);
  int lo=min(rf,rr);
  return addlevel(out,0,0,lo-7)&&addlevel(out,0,1,rf-lo)&&addlevel(out,0,2,rr-lo)&&pair(out,1,wf,wr,15);
 }
 int f=(req+1)/2;
 int a=v.v[2*f-1],b=v.v[2*f];
 *m=1u<<f;
 if(f==2){
  if(a<-30||a>50||b<-30||b>50)return false;
  // Keep the full kit's +20 base if present and both axles fit its extra range.
  if(contains(&current,0x5c912476)&&a>=-10&&b>=-10)
   return addlevel(out,2,0,20)&&addlevel(out,2,1,a-20)&&addlevel(out,2,2,b-20);
  if(absint(a-b)>60)return false;
  // Pick a common offset so both axle contributions fit within the native ±30 limits.
  int low=max(-30,max(a-30,b-30)),high=min(30,min(a+30,b+30));
  if(low>high)return false;
  int preferred=(a&&b&&((a>0)==(b>0)))?(a>0?1:-1)*min(30,min(absint(a),absint(b))):0;
  int base=clamp(preferred,low,high);
  return addlevel(out,2,0,base)&&addlevel(out,2,1,a-base)&&addlevel(out,2,2,b-base);
 }
 if(f==3){if(a<-3||a>10||b<-3||b>10)return false;return pair(out,f,a,b,15);}
 if(f==4){if(a<-30||a>30||b<-30||b>30)return false;}
 if(f==5){if(a<-10||a>15||b<-10||b>15)return false;}
 return a==b?addlevel(out,f,0,a):(addlevel(out,f,1,a)&&addlevel(out,f,2,b));
}
static void stop(U s,U h){
 active=false;request=-1;candidate=0;operation=0;state=s;
 logmsg("[NativeTuning] result=%u part=%08X verified=%u",s,h,s==OK);
}
static void work(Q vehicle,Q now){
 if(!ready(vehicle)){
  if(active||state==QUEUED)stop(CHANGED,0);
  target=0;valid=false;baseline_valid=false;return;
 }
 U g=catalog_generation;
 if(target!=vehicle||gen!=g){
  if(active||state==QUEUED)stop(CHANGED,0);
  target=vehicle;gen=g;valid=false;baseline_valid=false;request=-1;active=false;
  state=NONE;last_sample=0;last_look=0;
 }
 if(state==QUEUED&&!start)start=now;
 if((active||state==QUEUED)&&now-start>30000){stop(TIMEOUT,candidate);return;}
 if(!quiet())return;
 if(!active&&state!=QUEUED&&valid&&now-last_sample<350)return;
 if(active&&candidate&&now-sent_at<200)return;
 if(game_pending(vehicle,0,0)){
  if(active&&candidate&&now-sent_at>6000)stop(TIMEOUT,candidate);
  return;
 }
 if(!tuning_snapshot(vehicle,&current)){valid=false;if(active||state==QUEUED)stop(INVALID,candidate);return;}
 if(!ready(vehicle)||catalog_generation!=gen){valid=false;stop(CHANGED,0);return;}
 valid=true;last_sample=now;decode(&current,&displayed);
 if(state==NONE)state=READY;
 if(state==QUEUED&&!active){
  if(!baseline_valid){copy(&baseline,&current);baseline_valid=true;}
  if(!plan(request,request_value,&displayed,&baseline,&wanted,&mask)){stop(UNKNOWN,0);return;}
  if(request==LOOK&&request_value<=2)last_look=request_value;
  logmsg("[NativeTuning] begin option=%d value=%d wanted=%u mask=%u",request,request_value,wanted.n,mask);
  // Validate every missing definition before sending anything.
  for(U i=0;i<wanted.n;++i){
   U h=wanted.h[i];if(contains(&current,h))continue;
   Q d=definition(h);uint8_t type=0;
   if(!d||!readmem(d+0x19,&type,1)||type!=1){stop(REJECTED,h);return;}
  }
  candidate=0;remaining=0;fitted_once.n=removed_once.n=0;active=true;state=APPLYING;request=-1;
 }
 if(!active)return;
 if(candidate){
  bool actual=contains(&current,candidate);
  if(actual==(operation==1)){append(operation==1?&fitted_once:&removed_once,candidate);logmsg("[NativeTuning] confirmed %08X operation=%d",candidate,operation);candidate=0;}
  else{if(now-sent_at>6000)stop(TIMEOUT,candidate);return;}
 }
 if(exact(&current,&wanted,mask)){stop(OK,0);return;}
 if(++remaining>2*N){stop(TIMEOUT,0);return;}
 U h=0;int op=0;
 for(U i=0;i<wanted.n;++i)if(!contains(&current,wanted.h[i])){h=wanted.h[i];op=1;break;}
 if(!h)for(U i=0;i<current.n;++i){
  const Part*a=identify(current.h[i]);
  if(a&&(mask&(1u<<a->family))&&!contains(&wanted,a->h)){h=a->h;op=2;break;}
 }
 if(!h){stop(INVALID,0);return;}
 if(contains(op==1?&fitted_once:&removed_once,h)){stop(REJECTED,h);return;}
 if(!ready(vehicle)||catalog_generation!=gen||!quiet()){stop(CHANGED,h);return;}
 bool sent=false,wait=false,ok;
 if(op==1)ok=fit(vehicle,h,true,16,&sent,&wait);
 else ok=remove_part(vehicle,h,true,16,&sent,&wait);
 if(ok||sent){candidate=h;operation=op;sent_at=now;logmsg("[NativeTuning] requested %08X operation=%d",h,op);}
 else if(!wait)stop(REJECTED,h);
 else if(remaining>N)stop(BUSY,h);
}
void tuning_tick(Q vehicle,Q now){
 native_worker(vehicle,now);
 if(__atomic_exchange_n(&lock,1,__ATOMIC_ACQUIRE))return;
 work(vehicle,now);
 __atomic_store_n(&lock,0,__ATOMIC_RELEASE);
}
static void numlabel(char*s,int v){
 if(v<0){*s++='-';v=-v;}
 if(v>=100){*s++='0'+v/100;v%=100;*s++='0'+v/10;}else if(v>=10)*s++='0'+v/10;
 *s++='0'+v%10;*s=0;
}
static int choose(const char*label,int current_val,int lo,int hi,int step,const char*help,int*value){
 char labels[64][16];const char*list[64];int values[64];
 int n=0,idx=-1;
 for(int x=lo;x<=hi&&n<62;x+=step){if(x==current_val)idx=n;numlabel(labels[n],x);list[n]=labels[n];values[n]=x;n++;}
 // The standard combo is capped at 64 choices. For the 81-level height range,
 // also expose the neighboring odd steps so every integer is reachable.
 if(step==2&&current_val>=lo&&current_val<=hi){
  for(int x=current_val-1;x<=current_val+1;x++){
   if(x<lo||x>hi||!((x-lo)%2))continue;
   if(x==current_val)idx=n;
   numlabel(labels[n],x);list[n]=labels[n];values[n]=x;n++;
  }
 }
 if(idx<0){idx=n;if(current_val==MIXED_LEVEL)list[n]="Mixed";else list[n]="Unknown / custom";values[n]=current_val;n++;}
 int original=idx;
 if(plus_combo(label,&idx,list,n,help)&&idx>=0&&idx<n&&idx!=original&&values[idx]>=lo&&values[idx]<=hi){*value=values[idx];return 1;}
 return 0;
}
static void status(U s){
 const char*label="Waiting for native catalog";
 switch(s){
 case READY:label="Ready - auto apply";break;
 case QUEUED:label="Queued";break;
 case APPLYING:label="Fitting and verifying";break;
 case OK:label="Installed parts verified";break;
 case REJECTED:label="Part rejected - see log";break;
 case TIMEOUT:label="Timed out - see log";break;
 case INVALID:label="Vehicle read failed";break;
 case CHANGED:label="Vehicle changed - cancelled";break;
 case UNKNOWN:label="Combination unavailable";break;
 case BUSY:label="Native queue busy";break;
 }
 int idx=0;plus_combo("Extended native tuning status",&idx,&label,1,"Uses actual vehicle parts. Unsupported parts are refused. See NativeTuning log messages.");
}
extern u8 category_vectors[];
/* The static description dictionary is NOT a valid list of native mod
   definitions. Resolve each paint slot from the CURRENT vehicle's accepted
   catalog, using the stock UI's parallel hash/name vectors and queue. */
extern volatile U auto_generation,auto_mask;
static U paint_diag_gen;
static Q paint_diag_vehicle;
static int paint_alias(const char*name,int i){
 switch(i){
 case 0:return same(name,"Front bumper paint")||same(name,"Front bumper colour");
 case 1:return same(name,"Rear bumper paint")||same(name,"Rear bumper colour");
 case 2:return same(name,"Mirrors paint")||same(name,"Mirror paint");
 case 3:return same(name,"Bonnet paint")||same(name,"Hood paint");
 case 4:return same(name,"Spoiler body paint")||same(name,"Spoiler paint");
 case 5:return same(name,"Bedliner paint")||same(name,"Bed liner paint");
 case 6:return same(name,"Chassis frame paint");
 case 7:return same(name,"Engine exhaust tips paint")||same(name,"Exhaust tips paint");
 case 8:return same(name,"Roof paint")||same(name,"Roof hard top paint");
 case 9:return same(name,"Trim 1 paint");
 }
 return 0;
}
static const char*paint_label(int i){
 switch(i){
 case 0:return "Front bumper paint channel";
 case 1:return "Rear bumper paint channel";
 case 2:return "Mirrors paint channel";
 case 3:return "Bonnet paint channel";
 case 4:return "Spoiler body paint channel";
 case 5:return "Bedliner paint channel";
 case 6:return "Chassis frame paint channel";
 case 7:return "Exhaust tips paint channel";
 case 8:return "Roof hard top paint channel";
 default:return "Trim 1 paint channel";
 }
}
/* Exact slot IDs are from the stock slot-name table, not part-name
   aliases. Some native accepted slots are classified outside paint (or
   not classified at all). Route only these real paint slots into Paint
   & Livery before the stock UI rebuild; never invent/force a mod hash. */
static U paint_slot_id(int i){
 switch(i){
 case 0:return 0x0c11ae5a;
 case 1:return 0x18ec47fb;
 case 2:return 0x0d18aab9;
 case 3:return 0xad04b881;
 case 4:return 0x1b5879f1;
 case 5:return 0x315ddfc7;
 case 6:return 0x58ebcb76;
 case 7:return 0xa4148d12;
 case 8:return 0x138dff3f;
 default:return 0x2d2757fb;
 }
}
extern u8 *paint_raw_begin,*paint_raw_end;
extern u8 paint_catalog_guard[];
extern void (*paint_lock_exclusive)(void*),(*paint_unlock_exclusive)(void*);
extern void native_catalog_rebuild(int,u8);
void paint_catalog_rebuild(int category,u8 preserve){
 unsigned moved=0;
 if(category==0&&ready(catalog_target)){
   paint_lock_exclusive(paint_catalog_guard);
   if(ready(catalog_target)){
     u8*first=paint_raw_begin;unsigned n=vector_count(first,paint_raw_end,0x58,4096);
     for(unsigned j=0;j<n;j++){
       u8*slot=first+j*0x58;
       U hash=*(U*)slot;int *classification=(int*)(slot+0x50);
       if(*classification==0)continue;
       if(!vector_count(*(void**)(slot+0x38),*(void**)(slot+0x40),0x5c,32768))continue;
       for(int i=0;i<10;i++)if(hash==paint_slot_id(i)){*classification=0;moved++;break;}
     }
   }
   paint_unlock_exclusive(paint_catalog_guard);
 }
 if(moved)logmsg("[PlusPaint] moved %u real accepted paint slots into native Paint & Livery",moved);
 native_catalog_rebuild(category,preserve);
}
static u8*find_paint_slot(int i,int*category){
 for(int c=0;c<6;c++){
   u8*v=category_vectors+c*0xa0,*first=*(u8**)v,*last=*(u8**)(v+8);
   unsigned n=vector_count(first,last,0xa8,4096);
   for(unsigned j=0;j<n;j++){
     u8*slot=first+j*0xa8;
     const char*name=(const char*)(slot+4);
     unsigned len=0;while(len<0x30&&name[len])len++;
     if(*(U*)slot!=paint_slot_id(i)&&(len==0x30||!paint_alias(name,i)))continue;
     unsigned hn=vector_count(*(void**)(slot+0x40),*(void**)(slot+0x48),4,4096);
     unsigned nn=vector_count(*(void**)(slot+0x88),*(void**)(slot+0x90),8,4096);
     if(!hn||hn!=nn)continue;
     *category=c;return slot;
   }
 }
 return 0;
}
static void extra_paint_draw(void){
 Q v=catalog_target;
 U g=catalog_generation;
 if(!ready(v))return;
 int diagnostic=paint_diag_gen!=g||paint_diag_vehicle!=v;
 if(diagnostic){paint_diag_gen=g;paint_diag_vehicle=v;}
 for(int i=0;i<10;i++){
   if(!ready(v)||g!=catalog_generation)return;
   const char*label=paint_label(i);
   int cat=-1;u8*slot=find_paint_slot(i,&cat);
   if(diagnostic)logmsg("[PlusPaint] %s: native category=%d (negative means unavailable)",label,cat);
   /* Normal Paint & Livery rows already contain these live options. */
   if(cat==0)continue;
   if(!slot){
     const char*unavailable="Not available on this vehicle";int idx=0;
     native_disabled(1);
     plus_combo(label,&idx,&unavailable,1,"No matching paint slot exists in this vehicle's native catalog. No unsupported changes are sent.");
     native_disabled_end();
     continue;
   }
   U*hashes=*(U**)(slot+0x40);
   const char*const*names=*(const char*const**)(slot+0x88);
   unsigned n=vector_count(hashes,*(void**)(slot+0x48),4,4096);
   unsigned nn=vector_count(names,*(void**)(slot+0x90),8,4096);
   if(!n||n!=nn)continue;
   int idx=*(int*)(slot+0xa0),old=idx;
   if((unsigned)idx>=n)continue;
   /* Keep even a busy control visible; don't disappear while the worker
      installs a part. The original mod shop carries out the real fitting. */
   int enabled=quiet()&&!active&&state!=QUEUED&&!(auto_mask&(1u<<cat));
   if(!enabled)native_disabled(1);
   int changed=plus_combo(label,&idx,names,n,"Actual paint choices supported by the current vehicle. Applied by the native mod shop.");
   if(!enabled)native_disabled_end();
   if(!enabled||!changed||idx==old||(unsigned)idx>=n)continue;
   if(!ready(v)||g!=catalog_generation||!quiet()||active||state==QUEUED)continue;
   int checkcat=-1;u8*check=find_paint_slot(i,&checkcat);
   if(check!=slot||checkcat!=cat||hashes!=*(U**)(slot+0x40)||
      names!=*(const char*const**)(slot+0x88)||
      n!=vector_count(hashes,*(void**)(slot+0x48),4,4096))continue;
   U hash=hashes[idx];
   if(hash==(U)-2)continue;
   *(int*)(slot+0xa0)=idx;*(U*)(slot+0x38)=hash;
   if(auto_generation!=g){auto_generation=g;auto_mask=0;}
   __atomic_fetch_or(&auto_mask,1u<<cat,__ATOMIC_RELEASE);
   logmsg("[PlusPaint] queued %s native category=%d hash=%08X",label,cat,hash);
 }
}
void tuning_draw(int category){
 native_category(category);
 if(category==0){extra_paint_draw();return;}
 if(category!=1)return;
 Q v=0;U g=0,s=NONE;bool enabled=false,restore=false;Values u;
 if(!__atomic_exchange_n(&lock,1,__ATOMIC_ACQUIRE)){
  v=target;g=gen;s=state;enabled=valid&&ready(v)&&g==catalog_generation&&!active&&s!=QUEUED;restore=baseline_valid;
  for(int i=0;i<11;i++)u.v[i]=displayed.v[i];
  __atomic_store_n(&lock,0,__ATOMIC_RELEASE);
 }
 if(!has_vehicle||catalog_state!=5||catalog_generation!=catalog_snapshot)return;
 status(s);
 if(!enabled)return;
 int req=-1,val=0,x=0;
 if(choose("Wheel size - both",combined(u.v[0],u.v[1],1,42),1,42,1,"Set both axles together.",&x)){req=BOTH_SIZE;val=x;}
 if(choose("Wheel size - front (1-42)",u.v[0],1,42,1,"27 rim + 15 wheel; native mod compatibility still applies.",&x)){req=SIZE;val=x;}
 if(choose("Wheel size - rear (1-42)",u.v[1],1,42,1,"Separate axle sizing.",&x)){req=SIZE_R;val=x;}
 const char*looks[4]={"Thin","Normal","Meaty","Custom (existing)"};int l=u.v[2];
 if(plus_combo("Tire profile",&l,looks,4,"Changes the split between rim size and tire/wheel size.")&&l>=0&&l<3&&l!=u.v[2]){req=LOOK;val=l;}
 if(choose("Ride height - both",combined(u.v[3],u.v[4],-30,50),-30,50,2,"Set both axles together.",&x)){req=BOTH_HEIGHT;val=x;}
 if(choose("Ride height - front",u.v[3],-30,50,2,"Above +20 can cause floating tires; some combinations are unavailable.",&x)){req=HEIGHT;val=x;}
 if(choose("Ride height - rear",u.v[4],-30,50,2,"Every integer is reachable: neighboring odd steps appear after the even presets.",&x)){req=HEIGHT_R;val=x;}
 if(choose("Tire width - front",u.v[5],-3,10,1,0,&x)){req=WIDTH;val=x;}
 if(choose("Tire width - rear",u.v[6],-3,10,1,0,&x)){req=WIDTH_R;val=x;}
 if(choose("Wheel offset - front",u.v[7],-30,30,1,0,&x)){req=OFFSET;val=x;}
 if(choose("Wheel offset - rear",u.v[8],-30,30,1,0,&x)){req=OFFSET_R;val=x;}
 if(choose("Camber - front",u.v[9],-10,15,1,0,&x)){req=CAMBER;val=x;}
 if(choose("Camber - rear",u.v[10],-10,15,1,0,&x)){req=CAMBER_R;val=x;}
 const char*actions[2]={"Select action...","Install full off-road lift kit"};int z=0;
 if(plus_combo("Lift kit",&z,actions,2,"Installs the editor's eight native parts if supported.")&&z==1){req=KIT;val=1;}
 if(restore){const char*reset[2]={"Select action...","Restore captured original tuning"};z=0;
 if(plus_combo("Restore tuning",&z,reset,2,"Restores recognized tuning from before the first extended edit on this car.")&&z==1){req=RESTORE;val=1;}}
 if(req<0)return;
 if(!__atomic_exchange_n(&lock,1,__ATOMIC_ACQUIRE)){
  if(valid&&target==v&&gen==g&&ready(v)&&!active&&state!=QUEUED){request=req;request_value=val;start=0;state=QUEUED;}
  __atomic_store_n(&lock,0,__ATOMIC_RELEASE);
 }
}

/* Native Mod Shop selection auto-apply. The native button consumer still
   handles explicit Apply, while synthetic clicks wait for the actual queue. */
volatile U auto_generation,auto_mask;
int auto_consume_cat;
u8 auto_consume_busy;
extern u8 native_consume(int);
extern u8 category_vectors[];
u8 auto_consume(int id){
 u8 manual=native_consume(id);
 int category=auto_consume_cat;
 U g=catalog_generation;
 if(auto_generation!=g){auto_generation=g;auto_mask=0;}
 if((unsigned)category>=6)return manual;
 U bit=1u<<category;
 if(manual){__atomic_fetch_and(&auto_mask,~bit,__ATOMIC_RELEASE);return manual;}
 if(!has_vehicle){auto_mask=0;return 0;}
 if(catalog_state!=5||g!=catalog_snapshot||!(auto_mask&bit)||auto_consume_busy||!quiet()||active||state==QUEUED)return 0;
 u8*v=category_vectors+category*0xa0;
 u8*first=*(u8**)v,*last=*(u8**)(v+8);
 unsigned n=vector_count(first,last,0xa8,4096);
 for(unsigned i=0;i<n;i++){
  u8*slot=first+i*0xa8;
  int selected=*(int*)(slot+0x38),fitted=*(int*)(slot+0x34);
  if(selected!=-2&&selected!=fitted){
   if(g!=catalog_generation||g!=catalog_snapshot||!quiet()||catalog_state!=5)return 0;
   __atomic_fetch_and(&auto_mask,~bit,__ATOMIC_RELEASE);return 1;
  }
 }
 __atomic_fetch_and(&auto_mask,~bit,__ATOMIC_RELEASE);return 0;
}
