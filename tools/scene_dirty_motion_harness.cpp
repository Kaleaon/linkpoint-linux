/* scene_dirty_motion_harness — cycle 443 PR66.
 * Pure contract; no Qt/Filament/Vulkan/GLES verb. */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include "linkpoint_base.h"
static int failures=0,checks=0;
static void ck(const char*n,long long got,long long want){checks++;
 int ok=got==want;std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got %lld want %lld\n",got,want);failures++;}}
static void ckf(const char*n,double got,double want){checks++;
 int ok=std::fabs(got-want)<1e-6;std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got %f want %f\n",got,want);failures++;}}
static void cks(const char*n,const char*got,const char*want){checks++;
 int ok=got&&std::strcmp(got,want)==0;std::printf("  [%s] %s\n",ok?"ok":"FAIL",n);
 if(!ok){std::printf("      got [%s] want [%s]\n",got?got:"(null)",want);failures++;}}
static LpSceneDirtyObject obj(int64_t id,const char*full,int64_t parent=0,
    const char*text=nullptr,const char*media=nullptr,int32_t attach=0,int32_t avatar=0){
 LpSceneDirtyObject o{};o.local_id=id;o.full_id=full;o.parent_id=parent;
 o.text=text;o.media_version=media;o.attachment_point=attach;o.is_avatar=avatar;return o;}
static bool has_id(const int64_t*ids,int32_t n,int64_t want){
 for(int32_t i=0;i<n;i++)if(ids[i]==want)return true;
 return false;}
int main(){
 /* constants + strings */
 {const int64_t want[]={15,835,57,2048,8,8,30000,200000000LL,8,255,200,10000,1,120000000LL,500000000LL};
  for(int i=0;i<15;i++){int64_t v=-1;ck("const rc",lp_scene_dirty_constant(i,&v),LP_OK);ck("const val",v,want[i]);}
  int64_t v;ck("const bad",lp_scene_dirty_constant(15,&v),LP_INVALID_ARGUMENT);
  ck("const null",lp_scene_dirty_constant(0,nullptr),LP_INVALID_ARGUMENT);
  const char*s=nullptr;ck("str rc",lp_scene_dirty_string(9,&s),LP_OK);cks("str structural",s,"structuralVersion");
  ck("str bad",lp_scene_dirty_string(15,&s),LP_INVALID_ARGUMENT);}
 LpSceneDirtyStore*st=nullptr;
 ck("create null",lp_scene_dirty_create(nullptr),LP_INVALID_ARGUMENT);
 ck("create",lp_scene_dirty_create(&st),LP_OK);
 int64_t ver=-1,str=-1;
 ck("versions rc",lp_scene_dirty_versions(st,&ver,&str),LP_OK);
 ck("version 0",ver,0);ck("structural 0",str,0);
 ck("versions null",lp_scene_dirty_versions(nullptr,&ver,&str),LP_INVALID_ARGUMENT);
 /* chain 1..10, pure motion enqueues root+8 descendants */
 for(int64_t id=1;id<=10;id++){std::string f="full-"+std::to_string(id);
  auto o=obj(id,f.c_str(),id-1);ck("put chain",lp_scene_dirty_put(st,&o),LP_OK);}
 lp_scene_dirty_versions(st,&ver,&str);ck("put version",ver,10);ck("put structural",str,10);
 int32_t need=-1;ck("motion rc",lp_scene_dirty_motion(st,1,0,&need),LP_OK);ck("motion known",need,0);
 lp_scene_dirty_versions(st,&ver,&str);ck("motion version+1",ver,11);ck("motion structural same",str,10);
 for(int consumer=0;consumer<2;consumer++){int64_t ids[16];int32_t n=-1,ov=-1;
  ck("drain motion rc",lp_scene_dirty_drain_motion(st,consumer,ids,16,&n,&ov),LP_OK);
  ck("drain motion count 9",n,9);ck("drain motion no overflow",ov,0);
  for(int64_t id=1;id<=9;id++)ck("motion id present",has_id(ids,n,id)?1:0,1);
  ck("motion id 10 absent",has_id(ids,n,10)?1:0,0);
  ck("drain empty rc",lp_scene_dirty_drain_motion(st,consumer,ids,16,&n,&ov),LP_OK);
  ck("drain empty",n,0);}
 /* 200 pure motions: structural constant, version +200 */
 for(int i=0;i<200;i++){lp_scene_dirty_motion(st,1,0,&need);
  int64_t ids[16];int32_t n,ov;lp_scene_dirty_drain_motion(st,0,ids,16,&n,&ov);
  lp_scene_dirty_clear_motion(st,1);}
 lp_scene_dirty_versions(st,&ver,&str);ck("200 motion version",ver,211);ck("200 motion structural",str,10);
 /* texture-bearing motion bumps structural, even unknown */
 ck("tex motion",lp_scene_dirty_motion(st,1,1,&need),LP_OK);
 lp_scene_dirty_versions(st,&ver,&str);ck("tex motion structural+1",str,11);
 ck("tex motion unknown",lp_scene_dirty_motion(st,999,1,&need),LP_OK);ck("unknown need full",need,1);
 lp_scene_dirty_versions(st,&ver,&str);ck("unknown tex structural+1",str,12);
 ck("plain motion unknown",lp_scene_dirty_motion(st,999,0,&need),LP_OK);ck("unknown need full 2",need,1);
 lp_scene_dirty_versions(st,&ver,&str);ck("unknown plain structural same",str,12);
 lp_scene_dirty_clear_motion(st,0);lp_scene_dirty_clear_motion(st,1);
 /* batch: structural at most once, version once */
 ck("batch begin",lp_scene_dirty_process_begin(st),LP_OK);
 ck("batch nested invalid",lp_scene_dirty_process_begin(st),LP_INVALID_ARGUMENT);
 {auto o=obj(20,"full-20");lp_scene_dirty_put(st,&o);
  auto o2=obj(21,"full-21");lp_scene_dirty_put(st,&o2);
  int32_t rem;lp_scene_dirty_kill(st,21,&rem);ck("batch kill removed",rem,1);
  lp_scene_dirty_motion(st,1,0,&need);lp_scene_dirty_needs_full(st);}
 lp_scene_dirty_versions(st,&ver,&str);int64_t ver_b=ver,str_b=str;
 ck("batch end",lp_scene_dirty_process_end(st),LP_OK);
 ck("batch end again invalid",lp_scene_dirty_process_end(st),LP_INVALID_ARGUMENT);
 lp_scene_dirty_versions(st,&ver,&str);
 ck("batch version once",ver,ver_b+1);ck("batch structural once",str,str_b+1);
 /* batch pure motion only: version+1 structural same */
 lp_scene_dirty_process_begin(st);lp_scene_dirty_motion(st,1,0,&need);
 lp_scene_dirty_motion(st,2,0,&need);lp_scene_dirty_process_end(st);
 lp_scene_dirty_versions(st,&ver,&str);ck("batch motion structural same",str,str_b+1);
 lp_scene_dirty_clear_motion(st,0);lp_scene_dirty_clear_motion(st,1);
 /* killed from batch kill */
 {char killed[4][64];int32_t n;ck("drain killed rc",lp_scene_dirty_drain_killed(st,killed,4,&n),LP_OK);
  ck("killed count",n,1);cks("killed id",killed[0],"full-21");
  ck("drain killed empty",lp_scene_dirty_drain_killed(st,killed,4,&n),LP_OK);ck("killed empty",n,0);}
 /* mutators */
 for(int kind=0;kind<5;kind++)for(int pc=0;pc<2;pc++){
  lp_scene_dirty_versions(st,&ver,&str);int32_t bumped=-1;
  ck("mutator rc",lp_scene_dirty_mutator(st,kind,pc,&bumped),LP_OK);
  int want=(kind==0||kind==1||kind==4)?1:pc;
  ck("mutator bumped",bumped,want);
  int64_t v2,s2;lp_scene_dirty_versions(st,&v2,&s2);
  ck("mutator version delta",v2-ver,want);ck("mutator structural delta",s2-str,want);}
 {int32_t b;ck("mutator bad kind",lp_scene_dirty_mutator(st,5,1,&b),LP_INVALID_ARGUMENT);}
 /* owner */
 {int32_t changed=-1;lp_scene_dirty_versions(st,&ver,&str);
  ck("owner absent rc",lp_scene_dirty_owner(st,"nope","own-1",&changed),LP_OK);ck("owner absent",changed,0);
  ck("owner set rc",lp_scene_dirty_owner(st,"full-1","own-1",&changed),LP_OK);ck("owner set",changed,1);
  ck("owner same rc",lp_scene_dirty_owner(st,"full-1","own-1",&changed),LP_OK);ck("owner same",changed,0);
  int64_t v2,s2;lp_scene_dirty_versions(st,&v2,&s2);
  ck("owner version delta",v2-ver,1);ck("owner structural delta",s2-str,1);}
 ck("destroy",lp_scene_dirty_destroy(st),LP_OK);
 ck("destroy null",lp_scene_dirty_destroy(nullptr),LP_INVALID_ARGUMENT);
 /* dirty media lifecycle */
 LpSceneDirtyStore*m=nullptr;lp_scene_dirty_create(&m);
 {auto o=obj(77,"m-77",0,nullptr,"v1");lp_scene_dirty_put(m,&o);
  int64_t ids[8];int32_t n;lp_scene_dirty_drain_media(m,ids,8,&n);
  ck("media first drain",n,1);ck("media first id",ids[0],77);
  lp_scene_dirty_drain_media(m,ids,8,&n);ck("media drained empty",n,0);
  lp_scene_dirty_put(m,&o);lp_scene_dirty_drain_media(m,ids,8,&n);
  ck("media identical no redirty",n,0);
  lp_scene_dirty_motion(m,77,0,&need);lp_scene_dirty_drain_media(m,ids,8,&n);
  ck("media motion no dirty",n,0);
  auto o2=obj(77,"m-77",0,nullptr,"v2");lp_scene_dirty_put(m,&o2);
  lp_scene_dirty_drain_media(m,ids,8,&n);ck("media v2 dirty",n,1);
  /* markAll + requeue */
  auto a=obj(10,"m-10",0,nullptr,"v1");lp_scene_dirty_put(m,&a);
  auto b=obj(11,"m-11",0,nullptr,nullptr);lp_scene_dirty_put(m,&b);
  auto c=obj(12,"m-12",0,nullptr,"v2");lp_scene_dirty_put(m,&c);
  lp_scene_dirty_drain_media(m,ids,8,&n);ck("media pre-cap drain",n,2);
  int32_t marked;lp_scene_dirty_mark_all_media(m,&marked);ck("markAll marked",marked,3);
  lp_scene_dirty_drain_media(m,ids,8,&n);ck("markAll drain",n,3);
  ck("markAll has 10",has_id(ids,n,10)?1:0,1);ck("markAll has 77",has_id(ids,n,77)?1:0,1);
  ck("markAll lacks 11",has_id(ids,n,11)?1:0,0);
  int32_t q;lp_scene_dirty_requeue_media(m,12,&q);ck("requeue media",q,1);
  lp_scene_dirty_requeue_media(m,999,&q);ck("requeue absent",q,0);
  lp_scene_dirty_drain_media(m,ids,8,&n);ck("requeue drain",n,1);ck("requeue id",ids[0],12);
  /* kill removes dirty + emits killed */
  auto k=obj(78,"m-78",0,nullptr,"v1");lp_scene_dirty_put(m,&k);
  int32_t rem;lp_scene_dirty_kill(m,78,&rem);ck("kill media removed",rem,1);
  lp_scene_dirty_drain_media(m,ids,8,&n);ck("kill media dirty gone",n,0);
  char killed[4][64];int32_t kn;lp_scene_dirty_drain_killed(m,killed,4,&kn);
  ck("kill media killed count",kn,1);cks("kill media killed id",killed[0],"m-78");
  /* fullId replacement emits killed + media dirty */
  auto r=obj(77,"m-77b",0,nullptr,"v2");lp_scene_dirty_put(m,&r);
  lp_scene_dirty_drain_killed(m,killed,4,&kn);ck("replace killed count",kn,1);
  cks("replace killed id",killed[0],"m-77");
  lp_scene_dirty_drain_media(m,ids,8,&n);ck("replace media dirty",n,1);
  /* media removed (v2 -> null) is a change */
  auto r2=obj(77,"m-77b",0,nullptr,nullptr);lp_scene_dirty_put(m,&r2);
  lp_scene_dirty_drain_media(m,ids,8,&n);ck("media cleared dirty",n,1);}
 lp_scene_dirty_destroy(m);
 /* dirty water lifecycle */
 LpSceneDirtyStore*w=nullptr;lp_scene_dirty_create(&w);
 {int64_t ids[8];int32_t n;
  auto o=obj(10,"w-10",0,nullptr);lp_scene_dirty_put(w,&o);
  lp_scene_dirty_drain_water(w,ids,8,&n);ck("water no text empty",n,0);
  auto o2=obj(10,"w-10",0,"marker");lp_scene_dirty_put(w,&o2);
  lp_scene_dirty_drain_water(w,ids,8,&n);ck("water marker dirty",n,1);
  lp_scene_dirty_motion(w,10,0,&need);lp_scene_dirty_drain_water(w,ids,8,&n);
  ck("water motion no dirty",n,0);
  int32_t q;lp_scene_dirty_requeue_water(w,10,&q);ck("requeue water",q,1);
  lp_scene_dirty_drain_water(w,ids,8,&n);ck("requeue water drain",n,1);
  auto o3=obj(10,"w-10",0,nullptr);lp_scene_dirty_put(w,&o3);
  lp_scene_dirty_drain_water(w,ids,8,&n);ck("water marker cleared dirty",n,1);
  auto k=obj(11,"w-11",0,"marker");lp_scene_dirty_put(w,&k);
  int32_t rem;lp_scene_dirty_kill(w,11,&rem);
  lp_scene_dirty_drain_water(w,ids,8,&n);ck("water kill dirty gone",n,0);
  char killed[4][64];int32_t kn;lp_scene_dirty_drain_killed(w,killed,4,&kn);
  ck("water killed count",kn,1);cks("water killed id",killed[0],"w-11");
  /* empty text is present at store layer (D-C443-3) */
  auto e=obj(12,"w-12",0,"");lp_scene_dirty_put(w,&e);
  lp_scene_dirty_drain_water(w,ids,8,&n);ck("water empty text present",n,1);
  /* attachment link change dirties text descendants depth<=8 */
  LpSceneDirtyStore*w2=nullptr;lp_scene_dirty_create(&w2);
  for(int64_t id=1;id<=10;id++){std::string f="wl-"+std::to_string(id);
   auto oo=obj(id,f.c_str(),id-1,"t");lp_scene_dirty_put(w2,&oo);}
  lp_scene_dirty_drain_water(w2,ids,16,&n);ck("water chain initial",n,10);
  auto root=obj(1,"wl-1",0,"t",nullptr,5);lp_scene_dirty_put(w2,&root);
  int64_t ids2[16];lp_scene_dirty_drain_water(w2,ids2,16,&n);
  ck("water link dirty count",n,9);
  for(int64_t id=1;id<=9;id++)ck("water link id",has_id(ids2,n,id)?1:0,1);
  ck("water link id10 absent",has_id(ids2,n,10)?1:0,0);
  lp_scene_dirty_destroy(w2);}
 lp_scene_dirty_destroy(w);
 /* overflow at 2048 */
 LpSceneDirtyStore*big=nullptr;lp_scene_dirty_create(&big);
 for(int64_t id=1;id<=2068;id++){std::string f="b-"+std::to_string(id);
  auto o=obj(id,f.c_str());lp_scene_dirty_put(big,&o);}
 lp_scene_dirty_versions(big,&ver,&str);
 for(int64_t id=1;id<=2068;id++)lp_scene_dirty_motion(big,id,0,&need);
 int64_t v2,s2;lp_scene_dirty_versions(big,&v2,&s2);
 ck("overflow structural same",s2,str);ck("overflow version +2068",v2-ver,2068);
 {int64_t ids[4];int32_t n,ov;
  ck("overflow drain rc",lp_scene_dirty_drain_motion(big,0,ids,4,&n,&ov),LP_OK);
  ck("overflow flag",ov,1);ck("overflow empty",n,0);
  lp_scene_dirty_drain_motion(big,0,ids,4,&n,&ov);
  ck("overflow reset flag",ov,0);ck("overflow reset empty",n,0);
  /* exactly 2048 does not overflow; dedupe */
  for(int64_t id=1;id<=2048;id++)lp_scene_dirty_motion(big,id,0,&need);
  for(int64_t id=1;id<=100;id++)lp_scene_dirty_motion(big,id,0,&need);
  int32_t dm,dw,dk,m0,m1;lp_scene_dirty_counts(big,&dm,&dw,&dk,&m0,&m1);
  ck("2048 queued",m0,2048);
  static int64_t many[2048];lp_scene_dirty_drain_motion(big,0,many,2048,&n,&ov);
  ck("2048 drain count",n,2048);ck("2048 no overflow",ov,0);
  /* 2049th distinct overflows; adds while overflowed ignored */
  for(int64_t id=1;id<=2049;id++)lp_scene_dirty_motion(big,id,0,&need);
  lp_scene_dirty_counts(big,&dm,&dw,&dk,&m0,&m1);ck("overflow cleared queue",m0,0);
  lp_scene_dirty_motion(big,1,0,&need);
  lp_scene_dirty_counts(big,&dm,&dw,&dk,&m0,&m1);ck("overflow ignores adds",m0,0);
  lp_scene_dirty_drain_motion(big,0,ids,4,&n,&ov);ck("overflow again flag",ov,1);
  ck("bad consumer",lp_scene_dirty_drain_motion(big,2,ids,4,&n,&ov),LP_INVALID_ARGUMENT);
  /* clear resets overflow */
  for(int64_t id=1;id<=2050;id++)lp_scene_dirty_motion(big,id,0,&need);
  lp_scene_dirty_clear_motion(big,0);
  lp_scene_dirty_drain_motion(big,0,ids,4,&n,&ov);ck("clear overflow reset",ov,0);}
 /* clear() bumps both, empties everything */
 lp_scene_dirty_versions(big,&ver,&str);lp_scene_dirty_clear(big);
 lp_scene_dirty_versions(big,&v2,&s2);
 ck("clear version+1",v2-ver,1);ck("clear structural+1",s2-str,1);
 {int32_t dm,dw,dk,m0,m1;lp_scene_dirty_counts(big,&dm,&dw,&dk,&m0,&m1);
  ck("clear media",dm,0);ck("clear water",dw,0);ck("clear killed",dk,0);
  ck("clear motion0",m0,0);ck("clear motion1",m1,0);}
 lp_scene_dirty_destroy(big);
 /* update_local */
 LpSceneDirtyStore*u=nullptr;lp_scene_dirty_create(&u);
 {auto o=obj(5,"u-5",0,nullptr,"v1");lp_scene_dirty_put(u,&o);
  int64_t ids[4];int32_t n;lp_scene_dirty_drain_media(u,ids,4,&n);
  int32_t applied;auto o2=obj(5,"u-5",0,"txt","v2");
  ck("update local rc",lp_scene_dirty_update_local(u,&o2,&applied),LP_OK);ck("update local applied",applied,1);
  lp_scene_dirty_drain_media(u,ids,4,&n);ck("update local media dirty",n,1);
  lp_scene_dirty_drain_water(u,ids,4,&n);ck("update local water dirty",n,1);
  auto o3=obj(6,"u-6");lp_scene_dirty_update_local(u,&o3,&applied);ck("update absent",applied,0);}
 lp_scene_dirty_destroy(u);
 /* media check plan matrix */
 for(int has_cap=0;has_cap<2;has_cap++)for(int killed=0;killed<2;killed++){
  LpSceneDirtyMediaItem items[3]={{1,1,1,0,0},{1,1,1,0,0},{1,1,1,0,0}};
  int32_t actions[3];LpSceneDirtyCheckPlan p{};
  ck("media check rc",lp_scene_dirty_media_check(killed,has_cap,items,3,actions,&p),LP_OK);
  ck("media prune killed first",p.prune_killed,killed);
  ck("media drained iff cap",p.drained,has_cap);
  ck("media launched",p.launched,has_cap?3:0);}
 { /* cap 8: 10 valid -> 8 launch, 2 requeue; invalid after cap also requeues */
  LpSceneDirtyMediaItem items[11];for(int i=0;i<11;i++)items[i]={1,1,1,0,0};
  items[10]={0,0,0,0,0};
  int32_t actions[11];LpSceneDirtyCheckPlan p{};
  lp_scene_dirty_media_check(0,1,items,11,actions,&p);
  ck("media cap launched",p.launched,8);ck("media cap requeued",p.requeued,3);
  ck("media cap action8",actions[8],2);ck("media cap action10 requeue",actions[10],2);}
 {LpSceneDirtyMediaItem items[6]={{0,1,1,0,0},{1,0,1,0,0},{1,1,0,0,0},{1,1,1,1,0},{1,1,1,0,1},{1,1,1,0,0}};
  int32_t actions[6];LpSceneDirtyCheckPlan p{};
  lp_scene_dirty_media_check(0,1,items,6,actions,&p);
  const int want[6]={0,0,0,2,2,1};
  for(int i=0;i<6;i++)ck("media item action",actions[i],want[i]);
  ck("media launched 1",p.launched,1);ck("media requeued 2",p.requeued,2);ck("media skipped 3",p.skipped,3);}
 /* water check plan */
 for(int killed=0;killed<2;killed++)for(int nonempty=0;nonempty<2;nonempty++)
 for(int any=0;any<2;any++){
  LpSceneDirtyWaterItem items[1]={{1,1,0,0,0,0,1}};int32_t actions[1];LpSceneDirtyCheckPlan p{};
  ck("water check rc",lp_scene_dirty_water_check(killed,nonempty,any,1,items,1,actions,&p),LP_OK);
  ck("water prims prune",p.prune_killed,(killed&&nonempty&&any)?1:0);
  ck("water tracker removeAll",p.tracker_remove_all,killed);
  ck("water always drained",p.drained,1);ck("water launch",actions[0],1);}
 {LpSceneDirtyWaterItem items[6]={{0,1,0,0,0,0,1},{1,0,0,0,0,0,1},{1,0,1,0,0,0,2},
   {1,1,0,0,0,0,0},{1,1,0,0,0,0,1},{1,1,0,0,0,0,1}};
  int32_t actions[6];LpSceneDirtyCheckPlan p{};
  lp_scene_dirty_water_check(0,0,0,0,items,6,actions,&p);
  const int want[6]={0,0,3,0,2,2};
  for(int i=0;i<6;i++)ck("water item action no circuit",actions[i],want[i]);
  ck("water cleared",p.cleared,1);ck("water requeued",p.requeued,2);}
 {LpSceneDirtyWaterItem items[10];for(int i=0;i<10;i++)items[i]={1,1,0,0,0,0,1};
  int32_t actions[10];LpSceneDirtyCheckPlan p{};
  lp_scene_dirty_water_check(0,0,0,1,items,10,actions,&p);
  ck("water cap launched",p.launched,8);ck("water cap requeued",p.requeued,2);}
 {LpSceneDirtyWaterItem items[1]={{1,1,0,0,0,0,9}};int32_t actions[1];LpSceneDirtyCheckPlan p{};
  ck("water bad event",lp_scene_dirty_water_check(0,0,0,1,items,1,actions,&p),LP_INVALID_ARGUMENT);}
 /* caps arrival + dispatch + prune guards */
 for(int has=0;has<2;has++){int32_t ma,ch;lp_scene_dirty_caps_arrival(has,&ma,&ch);
  ck("caps markAll",ma,has);ck("caps check",ch,has);}
 {const int64_t needs[]={0,1,255,256,510,511};const int64_t want[]={0,1,1,2,2,3};
  for(int i=0;i<6;i++){int64_t chunks;int32_t dk,cm,cw;
   ck("dispatch rc",lp_scene_dirty_object_dispatch(needs[i],&chunks,&dk,&cm,&cw),LP_OK);
   ck("dispatch chunks",chunks,want[i]);ck("dispatch killed",dk,1);
   ck("dispatch media",cm,1);ck("dispatch water",cw,1);}
  int64_t chunks;int32_t dk,cm,cw;
  ck("dispatch negative",lp_scene_dirty_object_dispatch(-1,&chunks,&dk,&cm,&cw),LP_INVALID_ARGUMENT);}
 for(int ce=0;ce<2;ce++)for(int ke=0;ke<2;ke++){int32_t prune;
  lp_scene_dirty_prune_plan(ce,ke,&prune);ck("prune guard",prune,(!ce&&!ke)?1:0);}
 /* filament frame plan */
 {LpSceneDirtyFramePlan p{};
  /* structural changed, long ago: sync, poses in sync */
  ck("frame rc",lp_scene_dirty_filament_frame(5,4,0,3,0,0,10000000000LL,0,0,0,&p),LP_OK);
  ck("frame sync",p.should_sync,1);ck("frame no patch on sync",p.patch_motion,0);
  ck("frame poses already",p.poses_already_updated,1);ck("frame no double poses",p.every_frame_update_poses,0);
  ck("frame last structural",p.last_structural_after,5);ck("frame force cleared",p.force_after,0);
  /* pure motion, recently synced: patch only */
  lp_scene_dirty_filament_frame(5,5,0,3,0,0,1000000000LL,990000000LL,0,0,&p);
  ck("frame motion no sync",p.should_sync,0);ck("frame motion patch",p.patch_motion,1);
  ck("frame motion poses every frame",p.every_frame_update_poses,1);
  ck("frame motion last structural kept",p.last_structural_after,5);
  /* overflow forces sync */
  lp_scene_dirty_filament_frame(5,5,1,0,0,0,1000000000LL,990000000LL,0,0,&p);
  ck("frame overflow force",p.force_after_overflow,1);ck("frame overflow sync",p.should_sync,1);
  /* no motion no change recent: neither */
  lp_scene_dirty_filament_frame(5,5,0,0,0,0,1000000000LL,990000000LL,0,0,&p);
  ck("frame idle no sync",p.should_sync,0);ck("frame idle no patch",p.patch_motion,0);
  /* pending streams past 120ms interval forces */
  lp_scene_dirty_filament_frame(5,5,0,0,0,1,1000000000LL,800000000LL,0,0,&p);
  ck("frame pending sync",p.should_sync,1);
  ck("frame bad motion count",lp_scene_dirty_filament_frame(5,5,0,-1,0,0,0,0,0,0,&p),LP_INVALID_ARGUMENT);}
 /* gles frame plan */
 {LpSceneDirtyGlesFramePlan p{};
  lp_scene_dirty_gles_frame(5,5,0,2,0,1000000000LL,900000000LL,&p);
  ck("gles motion no sync",p.should_sync,0);ck("gles motion patch",p.patch_motion,1);
  ck("gles no side effects",p.sync_side_effects,0);
  lp_scene_dirty_gles_frame(5,5,0,2,0,1100000001LL,900000000LL,&p);
  ck("gles 200ms sync",p.should_sync,1);ck("gles side effects",p.sync_side_effects,1);
  lp_scene_dirty_gles_frame(5,5,0,0,0,1100000000LL,900000000LL,&p);
  ck("gles exactly 200ms no sync",p.should_sync,0);
  lp_scene_dirty_gles_frame(6,5,0,0,0,1000000000LL,999000000LL,&p);
  ck("gles structural sync",p.should_sync,1);
  lp_scene_dirty_gles_frame(5,5,1,0,0,1000000000LL,999000000LL,&p);
  ck("gles overflow sync",p.should_sync,1);ck("gles force cleared",p.force_after,0);}
 /* filament patch items */
 {LpSceneDirtyPatchPlan p{};LpSceneDirtyPatchItem it{};
  lp_scene_dirty_filament_patch_item(&it,&p);ck("patch absent skip",p.action,0);
  it.drawn_present=1;it.object_present=1;it.world_transform_present=1;
  lp_scene_dirty_filament_patch_item(&it,&p);ck("patch plain",p.action,3);ck("patch plain no force",p.force_sync,0);
  it.sculpt_mesh=1;it.mesh_lod_present=1;it.desired_lod_differs=1;
  lp_scene_dirty_filament_patch_item(&it,&p);ck("patch lod force",p.force_sync,1);
  it.desired_lod_differs=0;it.is_avatar=1;
  lp_scene_dirty_filament_patch_item(&it,&p);ck("patch avatar",p.action,1);ck("patch avatar no lod force",p.force_sync,0);
  it.is_avatar=0;it.is_animesh=1;it.rigged_decoded=1;
  lp_scene_dirty_filament_patch_item(&it,&p);ck("patch animesh rigged",p.action,1);
  it.rigged_decoded=0;it.owner_present=1;it.owner_is_avatar=1;it.attach_root_present=1;
  it.attachment_transform_present=1;
  lp_scene_dirty_filament_patch_item(&it,&p);ck("patch attachment",p.action,2);
  it.in_animated=1;lp_scene_dirty_filament_patch_item(&it,&p);ck("patch animated skip",p.action,0);
  it.in_animated=0;it.owner_is_avatar=0;
  lp_scene_dirty_filament_patch_item(&it,&p);ck("patch owner not avatar skip",p.action,0);
  it.owner_present=0;it.world_transform_present=0;
  lp_scene_dirty_filament_patch_item(&it,&p);ck("patch no wt skip",p.action,0);}
 /* gles patch items */
 for(int transp=0;transp<2;transp++)for(int lod=0;lod<2;lod++){
  LpSceneDirtyPatchPlan p{};
  lp_scene_dirty_gles_patch_item(1,1,1,transp,1,1,lod,&p);
  ck("gles patch action",p.action,1);
  ck("gles patch invalidate",p.invalidate_cache,(transp||lod)?1:0);
  ck("gles patch force",p.force_sync,lod);}
 {LpSceneDirtyPatchPlan p{};
  lp_scene_dirty_gles_patch_item(0,1,1,1,1,1,1,&p);ck("gles patch absent",p.action,0);
  lp_scene_dirty_gles_patch_item(1,1,0,1,1,1,1,&p);ck("gles patch no wt",p.action,0);
  ck("gles patch invalidate absent",p.invalidate_cache,0);}
 /* lod inputs */
 {float eff,fr,gr;float scale[3]={3.f,4.f,0.f};
  lp_scene_dirty_lod_inputs(1.f,1.f,scale,0,&eff,&fr,&gr);
  ckf("lod effective",eff,1.0);ckf("lod filament radius",fr,2.5);ckf("lod gles radius",gr,4.0);
  lp_scene_dirty_lod_inputs(0.1f,1.f,scale,0,&eff,&fr,&gr);ckf("lod effective floor",eff,0.25);
  float small[3]={0.1f,-0.2f,0.3f};
  lp_scene_dirty_lod_inputs(2.f,0.5f,small,0,&eff,&fr,&gr);
  ckf("lod gles min 0.5",gr,0.5);
  lp_scene_dirty_lod_inputs(2.f,0.5f,small,1,&eff,&fr,&gr);
  ckf("lod gles owner min 0.85",gr,0.85);ckf("lod effective product",eff,1.0);}
 /* transparent face */
 {int32_t reset,transp;float cutoff;
  lp_scene_dirty_transparent_face(1,1.f,0,0,0,0,&reset,&transp,&cutoff);
  ck("transp reset",reset,1);ck("transp opaque",transp,0);ckf("transp cutoff 0",cutoff,0.0);
  lp_scene_dirty_transparent_face(1,0.5f,0,0,0,0,&reset,&transp,&cutoff);
  ck("transp alpha",transp,1);
  lp_scene_dirty_transparent_face(1,0.98f,0,0,0,0,&reset,&transp,&cutoff);
  ck("transp alpha 0.98 opaque",transp,0);
  lp_scene_dirty_transparent_face(1,1.f,0,1,0,1,&reset,&transp,&cutoff);
  ck("transp tex alpha",transp,1);
  lp_scene_dirty_transparent_face(1,1.f,1,1,0,1,&reset,&transp,&cutoff);
  ck("transp bom mask",transp,0);ckf("transp bom cutoff",cutoff,0.5);
  lp_scene_dirty_transparent_face(1,1.f,1,1,1,1,&reset,&transp,&cutoff);
  ck("transp bom clear skin",transp,0);
  lp_scene_dirty_transparent_face(0,0.5f,0,0,0,0,&reset,&transp,&cutoff);
  ck("transp absent no reset",reset,0);}
 /* guard audit */
 {int32_t f;
  lp_scene_dirty_guard_audit("session.scene.structuralVersion drainMotionDirty(SceneStore.MotionConsumer.FILAMENT) patchMovedDrawnTransforms( posesAlreadyUpdated",0,&f);
  ck("guard filament flags",f,LP_SCENE_DIRTY_G_STRUCTURAL|LP_SCENE_DIRTY_G_DRAIN_FILAMENT|LP_SCENE_DIRTY_G_PATCH|LP_SCENE_DIRTY_G_POSES|LP_SCENE_DIRTY_G_NO_SCENE_VERSION);
  lp_scene_dirty_guard_audit("session.scene.structuralVersion drainMotionDirty(SceneStore.MotionConsumer.GLES) patchMovedDrawnTransforms(",1,&f);
  ck("guard gles flags",f,LP_SCENE_DIRTY_G_STRUCTURAL|LP_SCENE_DIRTY_G_DRAIN_GLES|LP_SCENE_DIRTY_G_PATCH|LP_SCENE_DIRTY_G_NO_SCENE_VERSION);
  lp_scene_dirty_guard_audit("drainDirtyMediaObjects drainDirtyWaterObjects drainKilledFullIds markAllMediaDirty",2,&f);
  ck("guard session flags",f,LP_SCENE_DIRTY_G_NO_SCENE_VERSION|LP_SCENE_DIRTY_G_DIRTY_MEDIA|LP_SCENE_DIRTY_G_DIRTY_WATER|LP_SCENE_DIRTY_G_KILLED);
  lp_scene_dirty_guard_audit("scene.version structuralVersion",4,&f);
  ck("guard scene.version detected",f&LP_SCENE_DIRTY_G_NO_SCENE_VERSION,0);
  ck("guard bad kind",lp_scene_dirty_guard_audit("x",5,&f),LP_INVALID_ARGUMENT);}
 std::printf("scene_dirty_motion_harness: %d checks, %d failures\n",checks,failures);
 return failures?1:0;
}
