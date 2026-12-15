#include "linkpoint_linux/ScaledSceneTarget.h"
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
 ck(n,std::fabs(got-want)<0.0001f?1:0,1);}
int main(){
 using namespace linkpoint::scaledscene;
 const float nan=std::numeric_limits<float>::quiet_NaN();
 const float inf=std::numeric_limits<float>::infinity();
 ck("pr",kPr,662);ck("cycle",kCycle,594);
 ck("files",kChangedFiles,6);ck("additions",kAdditions,940);
 ck("deletions",kDeletions,90);ck("steps",kSteps.size(),6);
 ckf("step0",kSteps[0],0.50f);ckf("step5",kSteps[5],1.00f);
 ckf("hysteresis",kHysteresis,0.03f);
 ck("cooldown",kCooldownNanos,500000000LL);
 /* D-C594-1 quantize (Android vectors) */
 ckf("q 0.42",*quantizeScale(0.42f),0.50f);
 ckf("q 0.65",*quantizeScale(0.65f),0.65f);
 ckf("q 0.72",*quantizeScale(0.72f),0.72f);
 ckf("q 0.81",*quantizeScale(0.81f),0.80f);
 ckf("q 0.90",*quantizeScale(0.90f),0.90f);
 ckf("q 0.98",*quantizeScale(0.98f),1.00f);
 ckf("q over",*quantizeScale(2.0f),1.00f);
 ckf("q under",*quantizeScale(0.1f),0.50f);
 ck("q nan rejected",quantizeScale(nan).has_value(),0);
 ck("q inf rejected",quantizeScale(inf).has_value(),0);
 /* D-C594-2 target resolution */
 Profile bal{true,0.60f,0.90f},con{true,0.50f,0.72f};
 Profile full{true,0.70f,1.00f},off{false,0.50f,0.65f};
 ckf("target balanced",*resolveTargetScale(bal,1,0,16,16.67f),0.90f);
 ckf("target conserve",*resolveTargetScale(con,1,0,16,16.67f),0.72f);
 ckf("target disabled",*resolveTargetScale(off,1,0,16,16.67f),1.00f);
 ckf("target incapable",*resolveTargetScale(bal,0,0,16,16.67f),1.00f);
 ckf("target broken",*resolveTargetScale(bal,1,1,16,16.67f),1.00f);
 float load=*resolveTargetScale(full,1,0,33.34f,16.67f);
 ck("target load sqrt",load>0.70f&&load<0.72f,1);
 ckf("target load floor min",*resolveTargetScale(con,1,0,1000,16.67f),0.50f);
 ck("target nan profile",resolveTargetScale({true,nan,0.9f},1,0,16,16).has_value(),0);
 ckf("target nan ema keeps max",*resolveTargetScale(bal,1,0,nan,16.67f),0.90f);
 ckf("target zero ema",*resolveTargetScale(bal,1,0,0,16.67f),0.90f);
 /* D-C594-3 controller (Android sequence) */
 Controller c;const int64_t t0=1000000000LL;
 ckf("first immediate",c.update(bal,1,0,16,16.67f,t0),0.90f);
 ckf("cooldown holds",c.update(con,1,0,24,16.67f,t0+100000000LL),0.90f);
 ckf("cooldown expiry",c.update(con,1,0,16,16.67f,t0+kCooldownNanos),0.72f);
 /* PiP profile in Android is enabled=false yet scale .65 via
  * profile max; here disabled => native, forced path uses
  * an enabled capped profile instead. */
 Profile pipCap{true,0.65f,0.65f};
 ckf("forced bypass",c.update(pipCap,1,0,16,16.67f,
   t0+kCooldownNanos+16000000LL,true),0.65f);
 ckf("back to full",c.update(full,1,0,14,16.67f,
   t0+2*kCooldownNanos+16000000LL),1.00f);
 ckf("incapable snaps native",c.update(bal,0,0,16,16,t0),1.00f);
 Controller c2;c2.update(bal,1,0,16,16.67f,t0);
 ckf("broken snaps native",c2.update(bal,1,1,16,16,t0+1),1.00f);
 Controller c3;c3.update(con,1,0,16,16.67f,t0);
 ckf("backwards clock holds",c3.update(full,1,0,14,16.67f,t0-1),0.72f);
 Controller c4;c4.update(bal,1,0,16,16.67f,t0);
 Profile near{true,0.60f,0.92f};
 ckf("hysteresis holds",c4.update(near,1,0,16,16.67f,
   t0+kCooldownNanos),0.90f);
 Controller c5;c5.update(full,1,0,14,16.67f,t0);
 ckf("over ceiling immediate",c5.update(con,1,0,16,16.67f,t0+1),0.72f);
 Controller c6;
 ckf("nan profile keeps",c6.update({true,nan,nan},1,0,16,16,t0),1.00f);
 c6.reset();ckf("reset native",c6.current,1.00f);
 /* D-C594-4 dimensions */
 auto d1=scaledDimensions(1920,1080,0.5f);
 ck("dims half w",d1.w,960);ck("dims half h",d1.h,540);
 auto d2=scaledDimensions(1920,1080,1.0f);
 ck("dims native w",d2.w,1920);ck("dims native h",d2.h,1080);
 auto d3=scaledDimensions(1365,767,0.8f);
 ck("dims even w",d3.w%2,0);ck("dims even h",d3.h%2,0);
 auto d4=scaledDimensions(17,17,0.5f);
 ck("tiny axis undistorted w",d4.w,17);
 ck("tiny axis undistorted h",d4.h,17);
 ck("dims invalid zero",scaledDimensions(0,100,0.5f).valid,0);
 ck("dims nan invalid",scaledDimensions(100,100,nan).valid,0);
 auto d5=scaledDimensions(100,100,0.5f);
 ck("dims 100 half",d5.w,50);
 ck("bytes ok",targetBytes(960,540,4).value(),960ULL*540*4);
 ck("bytes bad bpp",targetBytes(10,10,0).has_value(),0);
 ck("bytes bad dim",targetBytes(-1,10,4).has_value(),0);
 /* D-C594-5 allocation plan */
 PlanInput in;in.capable=true;in.wantOffscreen=true;
 in.sceneW=960;in.sceneH=540;
 in.fmt={true,true,true,true,4};in.byteBudget=1ULL<<30;
 auto p0=resolveAllocationPlan(in);
 ck("plan scene only",p0.scene&&!p0.bloom&&!p0.dof,1);
 ck("plan not direct",p0.directNative,0);
 ck("plan half w",p0.halfW,480);ck("plan half h",p0.halfH,270);
 PlanInput pb=in;pb.wantBloom=true;
 ck("plan bloom",resolveAllocationPlan(pb).bloom,1);
 PlanInput pd=in;pd.wantDof=true;
 auto ppd=resolveAllocationPlan(pd);
 ck("plan dof+depth",ppd.dof&&ppd.depthTexture,1);
 PlanInput pnd=in;pnd.wantDof=true;pnd.fmt.depthSampled=false;
 auto ppnd=resolveAllocationPlan(pnd);
 ck("plan dof no depth fmt",!ppnd.dof&&ppnd.scene,1);
 PlanInput px=in;px.capable=false;
 ck("plan incapable direct",resolveAllocationPlan(px).directNative,1);
 PlanInput pk=in;pk.broken=true;
 ck("plan broken direct",resolveAllocationPlan(pk).directNative,1);
 PlanInput ps=in;ps.sceneW=8;
 ck("plan tiny direct",resolveAllocationPlan(ps).directNative,1);
 PlanInput pf=in;pf.fmt.linearFilter=false;
 ck("plan no linear direct",resolveAllocationPlan(pf).directNative,1);
 PlanInput pbud=in;pbud.byteBudget=1024;
 ck("plan over budget direct",resolveAllocationPlan(pbud).directNative,1);
 PlanInput pw=in;pw.wantOffscreen=false;
 ck("plan unwanted direct",resolveAllocationPlan(pw).directNative,1);
 auto pf2=applyEffectFailure(resolveAllocationPlan(pb),true,false);
 ck("bloom failure keeps scene",pf2.scene&&!pf2.bloom,1);
 /* D-C594-6 lifetime */
 TargetSet ts{7,3,960,540,44,true,false,false,true};
 ck("target matches",ts.matches(7,3,960,540,44,true,false),1);
 ck("resize realloc",ts.needsRealloc(7,3,1280,540,44,true,false),1);
 ck("gen realloc",ts.needsRealloc(7,4,960,540,44,true,false),1);
 ck("other window realloc",ts.needsRealloc(8,3,960,540,44,true,false),1);
 ck("composite ok",ts.canComposite(7,3),1);
 ck("stale gen refused",ts.canComposite(7,4),0);
 TargetSet broken=ts;broken.broken=true;
 ck("broken no composite",broken.canComposite(7,3),0);
 ck("broken realloc retries",broken.needsRealloc(7,3,960,540,44,true,false),1);
 /* D-C594-7 draw distance / telemetry / passes */
 ckf("dd full",effectiveDrawDistance(160,1.0f),160);
 ckf("dd 0.8",effectiveDrawDistance(160,0.8f),128);
 ckf("dd 0.6",effectiveDrawDistance(160,0.6f),96);
 ckf("dd floor 64",effectiveDrawDistance(80,0.6f),64);
 ckf("dd floor at 64",effectiveDrawDistance(64,0.6f),64);
 ckf("dd user lower floor",effectiveDrawDistance(48,0.6f),48);
 ckf("dd nan scale keeps",effectiveDrawDistance(160,nan),160);
 ckf("dd over scale clamps",effectiveDrawDistance(160,2.0f),160);
 ck("telemetry 72",appliedScalePercent(0.72f),72);
 ck("telemetry 100",appliedScalePercent(1.0f),100);
 ck("telemetry nan 100",appliedScalePercent(nan),100);
 ck("main scaled",passUsesScaledTarget(Pass::MainScene),1);
 ck("hud not scaled",passUsesScaledTarget(Pass::Hud),0);
 ck("cubemap not scaled",passUsesScaledTarget(Pass::CubemapCapture),0);
 ck("stereo not scaled",passUsesScaledTarget(Pass::StereoPreview),0);
 ck("hud native",hudAtNative(Pass::Hud),1);
 /* D-C594-8 Qt/Vulkan params */
 auto phys=physicalSize(1280,720,1.5);
 ck("physical w",phys.w,1920);ck("physical h",phys.h,1080);
 ck("physical bad dpr",physicalSize(1280,720,0).valid,0);
 ck("physical nan",physicalSize(nan,720,1).valid,0);
 ck("physical oversize",physicalSize(20000,720,1).valid,0);
 ck("capability ok",capabilityGate({1,1,1,0,4},true),1);
 ck("capability no blit",capabilityGate({1,1,1,0,4},false),0);
 /* ABI */
 int64_t v=0;const char*s=nullptr;int32_t dd=0;
 ck("abi const pr",lp_c594_scaledscene_constant(0,&v)==LP_OK&&v==662,1);
 ck("abi const cycle",lp_c594_scaledscene_constant(1,&v)==LP_OK&&v==594,1);
 ck("abi const files",lp_c594_scaledscene_constant(2,&v)==LP_OK&&v==6,1);
 ck("abi const bad",lp_c594_scaledscene_constant(99,&v)!=LP_OK,1);
 ck("abi const null",lp_c594_scaledscene_constant(0,nullptr)!=LP_OK,1);
 ck("abi string hdr",lp_c594_scaledscene_string(0,&s)==LP_OK&&
    std::string(s).find("ScaledSceneTarget.h")!=std::string::npos,1);
 ck("abi string bad",lp_c594_scaledscene_string(99,&s)!=LP_OK,1);
 for(int kind=0;kind<4;++kind){
   char nm[32];std::snprintf(nm,sizeof nm,"abi decision %d",kind);
   ck(nm,lp_c594_scaledscene_decision(kind,&dd)==LP_OK&&dd==1,1);}
 ck("abi decision bad",lp_c594_scaledscene_decision(9,&dd)!=LP_OK,1);
 ck("abi plan all",lp_c594_scaledscene_plan(
    1,1,1,1,1,1,1,1,1,1,&dd)==LP_OK&&dd==1,1);
 ck("abi plan missing",lp_c594_scaledscene_plan(
    1,1,1,1,1,1,1,1,1,0,&dd)==LP_OK&&dd==0,1);
 ck("planOk",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("defects not copied",defectsNotCopied(),1);
 std::printf("scaled_scene_target: %d ok, %d bad\n",ok,bad);
 return bad?1:0;
}
