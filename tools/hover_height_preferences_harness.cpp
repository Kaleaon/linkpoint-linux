/* hover_height_preferences_harness — cycle 496 PR #232. */
#include "linkpoint_base.h"
#include "linkpoint_linux/HoverHeightPreferences.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
using namespace linkpoint::hoverprefs;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){
  checks++;if(got!=want){failures++;
    std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
  else std::printf("[ok] %s\n",n);}
static void ckd(const char*n,double got,double want){
  ck(n,std::llround(got*10000),std::llround(want*10000));}
static void cks(const char*n,const std::string&got,const char*w){
  ck(n,got==w?1:0,1);}
int main(){
  const double nan=std::numeric_limits<double>::quiet_NaN();
  const double inf=std::numeric_limits<double>::infinity();
  ck("pr files",kPrFiles,15);ck("pr additions",kPrAdditions,346);
  ck("pr deletions",kPrDeletions,241);ck("defects",kDefectCount,5);
  ck("standard 249 not 254",kStandardParamCount,249);
  ck("height idx",kIdxHeight,25);ck("height id",kHeightParamId,33);
  ck("waist idx",kIdxWaistHeight,200);ck("waist id",kWaistParamId,842);
  ck("byte50 id hair sides",kByte50ParamId,134);
  ck("hover idx identity",kIdxHoverParam,248);
  ck("hover id",kHoverParamId,11001);
  ck("timeout",kPostTimeoutMs,15000);
  cks("cap",kCapName,"AgentPreferences");
  cks("key",kPayloadKey,"hover_height");
  cks("content type",kContentType,"application/llsd+xml");
  ck("cap wanted",capWanted("AgentPreferences")?1:0,1);
  ck("cap other",capWanted("UpdateAvatarAppearance")?1:0,0);
  /* single source: no byte moves pelvis */
  for(int idx:{0,25,50,101,126,200,202,248})
    ck("byte never pelvis",byteAffectsPelvis(idx)?1:0,0);
  ckd("rig hover passthrough",rigHover(0.12),0.12);
  ckd("rig hover clamp hi",rigHover(3.0),2.0);
  ckd("rig hover clamp lo",rigHover(-3.0),-2.0);
  ckd("rig hover nan",rigHover(nan),0.0);
  ckd("rig hover inf",rigHover(inf),0.0);
  ckd("pelvis delta",pelvisDelta(0.37)-pelvisDelta(0.12),0.25);
  /* clamp/snap/reset */
  ckd("clamp in",*clampHover(0.25),0.25);
  ckd("clamp hi",*clampHover(9),0.50);
  ckd("clamp lo",*clampHover(-9),-0.50);
  ck("clamp nan invalid",clampHover(nan).has_value()?1:0,0);
  ck("clamp inf invalid",clampHover(inf).has_value()?1:0,0);
  ckd("snap small",*snapHover(0.014),0.0);
  ckd("snap neg small",*snapHover(-0.014),0.0);
  ckd("snap edge kept",*snapHover(0.015),0.015);
  ckd("snap normal",*snapHover(0.25),0.25);
  ck("snap nan invalid",snapHover(nan).has_value()?1:0,0);
  ck("reset enabled",resetEnabled(0.25)?1:0,1);
  ck("reset disabled tiny",resetEnabled(0.004)?1:0,0);
  ck("reset nan",resetEnabled(nan)?1:0,0);
  /* decision matrix */
  auto p=planHover(0.25,true,true,true,true);
  ck("post decision",(int)p.decision,(int)Decision::Post);
  ck("post applies local",p.applyLocal?1:0,1);
  ck("post posts",p.post?1:0,1);
  ck("never mutate params",p.mutateParams?1:0,0);
  ck("never appearance",p.sendAppearance?1:0,0);
  ckd("post value",p.value,0.25);
  ckd("post value clamped",planHover(2,true,true,true,true).value,0.5);
  ck("local only",(int)planHover(.25,false,true,true,true).decision,
     (int)Decision::LocalOnly);
  ck("no self",(int)planHover(.25,true,false,true,true).decision,
     (int)Decision::NoSelf);
  ck("not connected",(int)planHover(.25,true,true,false,true).decision,
     (int)Decision::NotConnected);
  auto cap=planHover(.25,true,true,true,false);
  ck("cap missing",(int)cap.decision,(int)Decision::CapMissing);
  ck("cap missing retains local",cap.applyLocal?1:0,1);
  ck("cap missing no post",cap.post?1:0,0);
  ck("invalid nan",(int)planHover(nan,true,true,true,true).decision,
     (int)Decision::Invalid);
  /* lifecycle */
  HoverSync hs;int g1=hs.beginPost(0.25);
  ck("gen1 positive",g1>0?1:0,1);
  ckd("override set",*hs.overrideValue(),0.25);
  int g2=hs.beginPost(0.30);
  ck("supersede gen",g2>g1?1:0,1);
  ck("stale completion ignored",hs.complete(g1,true)?1:0,0);
  ck("current completion",hs.complete(g2,false)?1:0,1);
  ckd("failure retains local",*hs.overrideValue(),0.30);
  ck("pending cleared",hs.pending(),0);
  hs.applyLocal(-0.1);ckd("apply local",*hs.overrideValue(),-0.1);
  ck("nan post rejected",hs.beginPost(nan),0);
  int g3=hs.beginPost(0.4);hs.teardown();
  ck("teardown clears override",hs.overrideValue().has_value()?1:0,0);
  ck("teardown pending 0",hs.pending(),0);
  ck("teardown stale ignored",hs.complete(g3,true)?1:0,0);
  /* bounding size */
  ck("valid size",validSize({0.52,0.68,1.94})?1:0,1);
  ck("zero axis invalid",validSize({0,0.6,1.75})?1:0,0);
  ck("tiny axis invalid",validSize({0.01,0.6,1.75})?1:0,0);
  ck("huge axis invalid",validSize({0.5,0.6,999})?1:0,0);
  ck("nan size invalid",validSize({nan,0.6,1.75})?1:0,0);
  auto s1=resolveSize(Vec3{0.52,0.68,1.94},Vec3{0.45,0.6,2.0});
  ckd("scene size wins",s1.z,1.94);
  auto s2=resolveSize(Vec3{0,0,0},Vec3{0.45,0.6,2.0});
  ckd("computed fallback",s2.z,2.0);
  auto s3=resolveSize(std::nullopt,std::nullopt);
  ckd("default x",s3.x,0.45);ckd("default y",s3.y,0.6);
  ckd("default z",s3.z,1.75);
  auto s4=resolveSize(Vec3{999,999,999},std::nullopt);
  ckd("huge scene rejected",s4.z,1.75);
  /* server gate + adoption */
  ServerParamsGate gate;
  ck("gate closed",gate.gridSyncEnabled()?1:0,0);
  ck("non-auth no latch",gate.apply(false,249)?1:0,0);
  ck("auth empty no latch",gate.apply(true,0)?1:0,0);
  ck("auth latch",gate.apply(true,249)?1:0,1);
  ck("latch survives empty",gate.apply(true,0)?1:0,1);
  ck("latch survives non-auth",gate.apply(false,0)?1:0,1);
  gate.reset();ck("gate reset",gate.received()?1:0,0);
  ck("adopt clean",adoptIncoming(false,false,249)?1:0,1);
  ck("adopt dirty slots no",adoptIncoming(true,false,249)?1:0,0);
  ck("adopt unsaved no",adoptIncoming(false,true,249)?1:0,0);
  ck("adopt empty no",adoptIncoming(false,false,0)?1:0,0);
  auto n1=normalizeParams(std::vector<uint8_t>{10,20,30});
  ck("normalize size",(long long)n1.size(),249);
  ck("normalize preserves",n1[2],30);
  ck("normalize pads 128",n1[248],128);
  std::vector<uint8_t> big(300,7);big[248]=99;
  auto n2=normalizeParams(big);
  ck("normalize truncates",n2[248],99);
  /* plan + ABI */
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)?1:0,1);
  ck("plan not ok",planOk(1,1,1,1,1,1,1,1,1,0)?1:0,0);
  int64_t v=0;const char*str=nullptr;int32_t o=0;
  ck("abi const rc",lp_c496_hover_constant(0,&v),0);
  ck("abi const 249",v,249);
  ck("abi timeout rc",lp_c496_hover_constant(1,&v),0);
  ck("abi timeout",v,15000);
  ck("abi const oob",lp_c496_hover_constant(99,&v)!=0?1:0,1);
  ck("abi const null",lp_c496_hover_constant(0,nullptr)!=0?1:0,1);
  ck("abi string rc",lp_c496_hover_string(0,&str),0);
  cks("abi string header",str,
      "include/linkpoint_linux/HoverHeightPreferences.h");
  ck("abi string harness rc",lp_c496_hover_string(1,&str),0);
  cks("abi string harness",str,"hover_height_preferences_harness");
  ck("abi decision rc",lp_c496_hover_decision(1,1,1,1,&o),0);
  ck("abi decision post",o,(int)Decision::Post);
  ck("abi decision cap rc",lp_c496_hover_decision(1,1,1,0,&o),0);
  ck("abi decision cap",o,(int)Decision::CapMissing);
  ck("abi plan rc",lp_c496_hover_plan(1,1,1,1,1,1,1,1,1,1,&o),0);
  ck("abi plan",o,1);
  std::printf("%d checks, %d failures\n",checks,failures);
  return failures?1:0;
}
