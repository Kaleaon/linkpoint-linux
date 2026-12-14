#include "linkpoint_linux/InstancedBatchBounds.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void ckf(const char*n,float got,float want){
 ck(n,std::fabs(got-want)<1e-4f,1);}
int main(){
 using namespace linkpoint::instancedbatch;
 const float nan=std::numeric_limits<float>::quiet_NaN();
 const float inf=std::numeric_limits<float>::infinity();
 ck("pr",694,694); ck("cycle",589,589);
 ck("files",kChangedFiles,2); ck("additions",kAdditions,205);
 ck("deletions",kDeletions,49);
 ckf("minimum bound",kMinimumBound,0.05f);
 /* D-C589-1 eligibility */
 Candidate base;
 ck("static prim eligible",eligibleForStaticInstancing(base),1);
 ck("no kinematics",hasNonZeroKinematics(base),0);
 {Candidate c=base;c.velocity={1.5f,0,0};
  ck("velocity excluded",eligibleForStaticInstancing(c),0);
  ck("velocity kinematic",hasNonZeroKinematics(c),1);}
 {Candidate c=base;c.acceleration={0,-9.8f,0};
  ck("acceleration excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.angularVelocity={0,0,0.5f};
  ck("angular excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.velocity={0,0,-0.001f};
  ck("tiny velocity excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.velocity={nan,0,0};
  ck("nan velocity excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.acceleration={0,inf,0};
  ck("inf accel excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.isAvatar=true;
  ck("avatar excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.isPrim=false;
  ck("non-prim excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.hasOwnerAvatar=true;
  ck("owner avatar excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.hasAttachRoot=true;
  ck("attach root excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.isFlexible=true;
  ck("flexible excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.isAnimesh=true;
  ck("animesh excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.isWaterHidden=true;
  ck("water hidden excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.textureAnimEnabled=true;
  ck("texanim excluded",eligibleForStaticInstancing(c),0);}
 {Candidate c=base;c.hasMediaTexture=true;
  ck("media excluded",eligibleForStaticInstancing(c),0);}
 /* D-C589-2 bound radius: Android vectors r0,r1 */
 auto r0=boundRadius({1,1,1},{0.5f,0.5f,0.5f});
 auto r1=boundRadius({2,2,2},{0.5f,0.5f,0.5f});
 ck("r0 present",r0.has_value(),1); ck("r1 present",r1.has_value(),1);
 ckf("r0 value",*r0,std::sqrt(0.75f));
 ckf("r1 value",*r1,std::sqrt(3.0f));
 ckf("negative scale abs",*boundRadius({-2,2,-2},{0.5f,0.5f,0.5f}),*r1);
 ckf("zero scale floor",*boundRadius({0,0,0},{0.5f,0.5f,0.5f}),0.05f);
 ckf("tiny floor",*boundRadius({0.01f,0,0},{0.5f,0.5f,0.5f}),0.05f);
 ckf("anisotropic",*boundRadius({4,0,0},{0.5f,0.5f,0.5f}),2.0f);
 ck("nan scale no radius",boundRadius({nan,1,1},{0.5f,0.5f,0.5f}).has_value(),0);
 ck("inf half no radius",boundRadius({1,1,1},{inf,0.5f,0.5f}).has_value(),0);
 ck("overflow no radius",boundRadius({3e38f,3e38f,0},{1,1,1}).has_value(),0);
 /* D-C589-3 union bounds: Android vector */
 std::vector<Vec> pos{{10,20,30},{14,20,30}};
 std::vector<float> radii{*r0,*r1};
 auto u=unionBounds(pos,radii);
 ck("union present",u.has_value(),1);
 float minX=std::fmin(10-*r0,14-*r1),maxX=std::fmax(10+*r0,14+*r1);
 ckf("union centre x",u->center.x,(minX+maxX)*0.5f);
 ckf("union half x",u->halfExtents.x,(maxX-minX)*0.5f);
 ckf("union centre y",u->center.y,20);
 ckf("union half y",u->halfExtents.y,*r1);
 ckf("union centre z",u->center.z,30);
 pos[1]={110,20,30};
 auto moved=unionBounds(pos,radii);
 float mMin=std::fmin(10-*r0,110-*r1),mMax=std::fmax(10+*r0,110+*r1);
 ckf("moved centre x",moved->center.x,(mMin+mMax)*0.5f);
 ckf("moved half x",moved->halfExtents.x,(mMax-mMin)*0.5f);
 ck("moved encloses",moved->center.x+moved->halfExtents.x>=110+*r1-1e-4f,1);
 /* single member, floor, rejection */
 auto single=unionBounds({{5,6,7}},{0.0f});
 ckf("single centre",single->center.x,5);
 ckf("single half floor",single->halfExtents.x,0.05f);
 ck("empty rejected",unionBounds({},{ }).has_value(),0);
 ck("mismatch rejected",unionBounds(pos,{1.0f}).has_value(),0);
 ck("nan pos rejected",unionBounds({{nan,0,0}},{1}).has_value(),0);
 ck("inf radius rejected",unionBounds({{0,0,0}},{inf}).has_value(),0);
 ck("negative radius rejected",unionBounds({{0,0,0}},{-1}).has_value(),0);
 ck("nan radius rejected",unionBounds({{0,0,0}},{nan}).has_value(),0);
 /* Batch creation */
 Batch b;
 ck("create ok",b.create({{10,20,30},{14,20,30}},
    {{1,1,1},{2,2,2}},{0.5f,0.5f,0.5f}),1);
 ck("radii stored",(long long)b.memberBoundRadii.size(),2);
 ckf("radius0 stored",b.memberBoundRadii[0],*r0);
 ckf("radius1 stored",b.memberBoundRadii[1],*r1);
 ck("box applied",b.appliedBox.has_value(),1);
 ck("not dirty",b.boundsDirty,0); ck("no shadow dirty",b.shadowMotionDirty,0);
 ck("apply count",b.boundsApplyCount,1);
 Batch bad1; ck("create empty no",bad1.create({},{},{0.5f,0.5f,0.5f}),0);
 Batch bad2; ck("create mismatch no",
   bad2.create({{0,0,0}},{{1,1,1},{1,1,1}},{0.5f,0.5f,0.5f}),0);
 Batch bad3; ck("create nan no",
   bad3.create({{nan,0,0}},{{1,1,1}},{0.5f,0.5f,0.5f}),0);
 /* D-C589-5 unchanged no-op */
 ck("unchanged",(long long)b.updateMember(1,{14,20,30},{2,2,2},false,true),
    (long long)MemberUpdate::Unchanged);
 ck("unchanged no upload",b.transformUploadCount,0);
 ck("unchanged no dirty",b.boundsDirty,0);
 ck("unchanged no shadow",b.shadowMotionDirty,0);
 ck("unchanged no apply",b.boundsApplyCount,1);
 /* changed, renderable ready: refresh now */
 ck("moved refreshed",(long long)b.updateMember(1,{110,20,30},{2,2,2},false,true),
    (long long)MemberUpdate::Refreshed);
 ck("moved upload",b.transformUploadCount,1);
 ck("moved dirty cleared",b.boundsDirty,0);
 ck("moved shadow dirty",b.shadowMotionDirty,1);
 ck("moved apply count",b.boundsApplyCount,2);
 ckf("moved box centre",b.appliedBox->center.x,moved->center.x);
 ckf("moved box half",b.appliedBox->halfExtents.x,moved->halfExtents.x);
 /* scale-only change rewrites radius */
 b.shadowMotionDirty=false;
 ck("scale refreshed",(long long)b.updateMember(0,{10,20,30},{4,4,4},false,true),
    (long long)MemberUpdate::Refreshed);
 ckf("radius rewritten",b.memberBoundRadii[0],
     *boundRadius({4,4,4},{0.5f,0.5f,0.5f}));
 ck("scale shadow dirty",b.shadowMotionDirty,1);
 /* D-C589-4 deferred while ri==0, flushed by sync */
 Batch d; d.create({{0,0,0},{4,0,0}},{{1,1,1},{1,1,1}},{0.5f,0.5f,0.5f});
 ck("deferred update",(long long)d.updateMember(1,{40,0,0},{1,1,1},false,false),
    (long long)MemberUpdate::Deferred);
 ck("deferred dirty kept",d.boundsDirty,1);
 ck("deferred shadow dirty",d.shadowMotionDirty,1);
 ck("deferred box stale",d.appliedBox->center.x<10,1);
 ck("sync still deferred",(long long)d.sync(false,false),
    (long long)SyncResult::Deferred);
 ck("sync deferred dirty kept",d.boundsDirty,1);
 d.shadowMotionDirty=false;
 ck("sync flush on dirty alone",(long long)d.sync(false,true),
    (long long)SyncResult::Refreshed);
 ck("flush clears dirty",d.boundsDirty,0);
 ck("flush alone no new shadow",d.shadowMotionDirty,0);
 ckf("flushed centre",d.appliedBox->center.x,20);
 /* sync: none / changed / changed-deferred */
 ck("sync none",(long long)d.sync(false,true),(long long)SyncResult::None);
 d.positions[1]={80,0,0};
 ck("sync changed deferred",(long long)d.sync(true,false),
    (long long)SyncResult::Deferred);
 ck("sync changed shadow",d.shadowMotionDirty,1);
 ck("sync changed dirty",d.boundsDirty,1);
 ck("sync changed flush",(long long)d.sync(false,true),
    (long long)SyncResult::Refreshed);
 ckf("sync flushed centre",d.appliedBox->center.x,40);
 /* D-C589-8 eviction + invalid */
 ck("kinematic evicts",(long long)d.updateMember(0,{0,0,0},{1,1,1},true,true),
    (long long)MemberUpdate::EvictToSingleton);
 ck("bad index",(long long)d.updateMember(9,{0,0,0},{1,1,1},false,true),
    (long long)MemberUpdate::Invalid);
 ck("nan move invalid",(long long)d.updateMember(0,{nan,0,0},{1,1,1},false,true),
    (long long)MemberUpdate::Invalid);
 ck("nan scale invalid",(long long)d.updateMember(0,{1,0,0},{nan,1,1},false,true),
    (long long)MemberUpdate::Invalid);
 Batch empty; ck("sync empty invalid",(long long)empty.sync(true,true),
    (long long)SyncResult::Invalid);
 /* D-C589-7 Linux parameters */
 ck("resize keeps bounds",kResizeInvalidatesBounds,0);
 ck("pool per window",kPoolSharedAcrossWindows,0);
 ck("nothing persisted",kPersistedToXdg,0);
 /* ABI */
 {int64_t v=0; const char*s=nullptr; int32_t dd=0;
  ck("abi const pr",lp_c589_instancedbatch_constant(0,&v)==LP_OK&&v==694,1);
  ck("abi const cycle",lp_c589_instancedbatch_constant(1,&v)==LP_OK&&v==589,1);
  ck("abi const files",lp_c589_instancedbatch_constant(2,&v)==LP_OK&&v==2,1);
  ck("abi const bad",lp_c589_instancedbatch_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c589_instancedbatch_constant(0,nullptr)!=LP_OK,1);
  ck("abi string 0",lp_c589_instancedbatch_string(0,&s)==LP_OK&&
     std::string(s)=="include/linkpoint_linux/InstancedBatchBounds.h",1);
  ck("abi string 1",lp_c589_instancedbatch_string(1,&s)==LP_OK&&
     std::string(s)=="instanced_batch_bounds_harness",1);
  ck("abi string 3",lp_c589_instancedbatch_string(3,&s)==LP_OK&&
     std::string(s)=="setAxisAlignedBoundingBox",1);
  ck("abi string bad",lp_c589_instancedbatch_string(9,&s)!=LP_OK,1);
  for(int k=0;k<4;++k)
   ck("abi decision",lp_c589_instancedbatch_decision(k,&dd)==LP_OK&&dd==1,1);
  ck("abi decision bad",lp_c589_instancedbatch_decision(9,&dd)!=LP_OK,1);
  ck("abi plan all",lp_c589_instancedbatch_plan(1,1,1,1,1,1,1,1,1,1,&dd)==LP_OK&&dd==1,1);
  ck("abi plan one off",lp_c589_instancedbatch_plan(1,1,1,1,1,1,1,1,1,0,&dd)==LP_OK&&dd==0,1);}
 ck("defects",defectsNotCopied(),1);
 std::printf("%d [ok] %d fail\n",ok,bad);
 return bad?1:0;
}
