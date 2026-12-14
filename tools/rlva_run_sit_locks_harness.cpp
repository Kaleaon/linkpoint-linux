#include "linkpoint_linux/RlvaRunSitLocks.h"
#include "linkpoint_linux/RlvaEngine.h"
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
 using namespace linkpoint::rlvarunsit;
 using linkpoint::rlva::Engine;
 ck("pr",796,796); ck("cycle",591,591);
 ck("files",kChangedFiles,21); ck("additions",kAdditions,510);
 ck("deletions",kDeletions,45);
 ck("locales",kLocaleFolders,11); ck("keys",kNewStringKeys,5);
 ckf("bare sittp",kBareSittpMeters,1.5f);
 ckf("epsilon",kSitEpsilonMeters,1e-3f);
 ckf("autopilot dist",kAutopilotFastMeters,8.0f);
 /* D1/D2 engine gates, origin test vectors */
 {Engine e(false); float d=-1;
  e.processCommand("collar","Collar",
    "@alwaysrun=n,temprun=n,sitground=n,sittp=n");
  ck("disabled always",e.canAlwaysRun(),1);
  ck("disabled temp",e.canTempRun(),1);
  ck("disabled ground",e.canSitGround(),1);
  ck("disabled sittp",e.maxSitDistance(&d),0);
  e.enabled=true;
  e.processCommand("collar","Collar",
    "@alwaysrun=n,temprun=n,sitground=n,sittp=n");
  ck("always locked",e.canAlwaysRun(),0);
  ck("temp locked",e.canTempRun(),0);
  ck("ground locked",e.canSitGround(),0);
  ck("sit still allowed",e.canSit(),1);
  ck("sittp bare has",e.maxSitDistance(&d),1); ckf("sittp 1.5",d,1.5f);
  e.processCommand("cuff","Cuff","@sittp:0.8=n");
  ck("sittp min has",e.maxSitDistance(&d),1); ckf("sittp 0.8",d,0.8f);
  e.processCommand("cuff","Cuff","@sittp:3.5=n");
  e.maxSitDistance(&d); ckf("looser no weaken",d,0.8f);
  e.releaseObject("cuff");
  e.maxSitDistance(&d); ckf("release restores 1.5",d,1.5f);
  ck("collar locks remain",!e.canAlwaysRun()&&!e.canTempRun()&&
     !e.canSitGround(),1);
  e.releaseObject("collar");
  ck("all released",e.canAlwaysRun()&&e.canTempRun()&&
     e.canSitGround(),1);
  ck("sittp gone",e.maxSitDistance(&d),0);
  e.processCommand("collar","Collar","@sittp:-2=n,sittp:2.5=n");
  e.maxSitDistance(&d); ckf("negative ignored 2.5",d,2.5f);
  e.processCommand("cuff","Cuff","@sittp:0=n");
  e.maxSitDistance(&d); ckf("zero allowed",d,0.f);
  e.clearAll(); ck("clearAll sittp",e.maxSitDistance(&d),0);
  /* defects: Inf/NaN/unparsable ignored */
  e.processCommand("collar","Collar",
    "@sittp:inf=n,sittp:nan=n,sittp:abc=n");
  ck("inf nan abc ignored",e.maxSitDistance(&d),0);
  e.processCommand("collar","Collar","@sittp:4=n");
  e.maxSitDistance(&d); ckf("finite after junk",d,4.f);
  ck("null out",e.maxSitDistance(nullptr),0);
  /* =y releases a single gate */
  e.processCommand("collar","Collar","@alwaysrun=n,temprun=n");
  e.processCommand("collar","Collar","@alwaysrun=y");
  ck("alwaysrun=y releases",e.canAlwaysRun(),1);
  ck("temprun still locked",e.canTempRun(),0);}
 /* D3 owner-say clearing */
 {RunState s{true,false,true,kFastMask|8};
  auto r=onRestrictionsChanged(s,false,true,false,true);
  ck("always cleared",r.state.alwaysRun,0);
  ck("cleared flag",r.runStateCleared,1);
  ck("effective off",r.effectiveRun,0);
  ck("fast stripped",r.state.controlFlags,8);
  ck("isRunning cleared",r.state.isRunning,0);
  ck("sync requested",r.syncAlwaysRun,1);
  ck("agent update",r.sendAgentUpdate,1);}
 {RunState s{true,true,true,kFastAt};
  auto r=onRestrictionsChanged(s,false,true,false,true);
  ck("transient keeps run",r.effectiveRun,1);
  ck("fast kept",r.state.controlFlags,(long long)kFastAt);
  ck("isRunning kept",r.state.isRunning,1);
  ck("no agent update",r.sendAgentUpdate,0);}
 {RunState s{false,true,true,kFastLeft};
  auto r=onRestrictionsChanged(s,true,false,false,false);
  ck("temp cleared",r.state.transientRun,0);
  ck("disconnected no update",r.sendAgentUpdate,0);
  ck("sync still decided",r.syncAlwaysRun,1);}
 {RunState s{false,false,false,0};
  auto r=onRestrictionsChanged(s,true,true,true,true);
  ck("fly cleared update",r.sendAgentUpdate,1);
  ck("idle sync (origin)",r.syncAlwaysRun,1);}
 /* D4 setAlwaysRun + sync packet dedupe */
 {auto r=setAlwaysRun(true,false,false);
  ck("enable locked rejected",r.accepted,0);
  ck("state unchanged",r.alwaysRun,0);
  ck("notice exact",r.notice==kNoticeAlwaysRun,1);
  ck("disable allowed",setAlwaysRun(false,true,false).accepted,1);
  ck("enable allowed",setAlwaysRun(true,false,true).alwaysRun,1);
  ck("sync disconnected",syncPacket(true,false,true,true,
     false,std::nullopt).has_value(),0);
  ck("sync dedupe",syncPacket(true,false,true,true,
     true,true).has_value(),0);
  auto p=syncPacket(true,false,false,true,true,true);
  ck("sync sends false",p&&!*p,1);
  p=syncPacket(false,true,true,true,true,false);
  ck("sync transient true",p&&*p,1);
  ck("sync transient locked dedupe",
     syncPacket(false,true,true,false,true,false).has_value(),0);}
 /* D5 movement / autopilot / toggle */
 {auto m=movement(true,false,true,false,true);
  ck("temprun masks transient",m.transientRunActive,0);
  ck("temprun walks",m.runActive,0);
  m=movement(true,false,true,true,true);
  ck("sprint runs",m.runActive,1);
  m=movement(false,true,false,true,true);
  ck("alwaysrun masked",m.runActive,0);
  m=movement(false,true,true,true,false);
  ck("stationary not running",m.runActive,0);
  ck("fast requested stationary",m.fastRequested,1);
  ck("autopilot far sprint",autopilotFast(22.f,true),1);
  ck("autopilot temprun walks",autopilotFast(22.f,false),0);
  ck("autopilot exactly 8 walks",autopilotFast(8.f,true),0);
  ck("autopilot nan",autopilotFast(std::nan(""),true),0);
  ck("toggle on locked",toggleRunAllowed(true,true,false),0);
  ck("toggle off always",toggleRunAllowed(false,true,false),1);
  ck("toggle rlva off",toggleRunAllowed(true,false,false),1);}
 /* D6 sitOn */
 {SitInput in;
  ck("sit allow",sitOn(in)==SitVerdict::Allow,1);
  in.connected=false;
  ck("sit disconnected",sitOn(in)==SitVerdict::NotConnected,1);
  in.connected=true; in.hasCircuit=false;
  ck("sit no circuit",sitOn(in)==SitVerdict::NoCircuit,1);
  in.hasCircuit=true; in.canSit=false;
  ck("sit locked",sitOn(in)==SitVerdict::SitLocked,1);
  ck("sit notice",noticeFor(SitVerdict::SitLocked)==kNoticeSit,1);
  in.canSit=true; in.maxSitMeters=1.5f; in.distanceMeters=5.f;
  ck("sittp far",sitOn(in)==SitVerdict::TooFar,1);
  ck("too far notice",tooFarNotice(1.5f)==
     "Object is too far to sit (RLVa limit: 1.5 m)",1);
  in.distanceMeters=1.0f;
  ck("sittp near",sitOn(in)==SitVerdict::Allow,1);
  in.distanceMeters=1.501f;
  ck("epsilon boundary",sitOn(in)==SitVerdict::Allow,1);
  in.distanceMeters=1.502f;
  ck("past epsilon",sitOn(in)==SitVerdict::TooFar,1);
  in.distanceMeters=std::nan("");
  ck("nan fail closed",sitOn(in)==SitVerdict::TooFar,1);
  in.distanceMeters=std::numeric_limits<float>::infinity();
  ck("inf fail closed",sitOn(in)==SitVerdict::TooFar,1);
  in.distanceMeters.reset();
  ck("unknown fail closed",sitOn(in)==SitVerdict::TooFar,1);
  /* force bypass: sit+sittp only */
  in.canSit=false; in.forceSit=true; in.distanceMeters=99.f;
  ck("force bypass",sitOn(in)==SitVerdict::Allow,1);
  in.seated=true; in.canUnsit=false;
  ck("force not unsit",sitOn(in)==SitVerdict::UnsitLocked,1);
  ck("unsit notice",noticeFor(SitVerdict::UnsitLocked)==
     kNoticeUnsit,1);
  in.forceSit=false; in.canSit=true; in.maxSitMeters.reset();
  ck("seated unsit locked",sitOn(in)==SitVerdict::UnsitLocked,1);}
 /* D7 ground sit order */
 ck("ground allow",sitOnGround(true,true,true,false,true)==
    SitVerdict::Allow,1);
 ck("ground disconnected",sitOnGround(false,true,true,false,
    true)==SitVerdict::NotConnected,1);
 ck("ground sit locked first",sitOnGround(true,false,false,
    false,true)==SitVerdict::SitLocked,1);
 ck("ground locked",sitOnGround(true,true,false,false,true)==
    SitVerdict::GroundLocked,1);
 ck("ground notice",noticeFor(SitVerdict::GroundLocked)==
    kNoticeGroundSit,1);
 ck("ground unsit locked",sitOnGround(true,true,true,true,
    false)==SitVerdict::UnsitLocked,1);
 /* D8 UI gates + audit + strings */
 ck("toggle enabled rlva off",alwaysRunToggleEnabled(false,
    false),1);
 ck("toggle disabled locked",alwaysRunToggleEnabled(true,
    false),0);
 ck("ground chip sit locked",groundChipEnabled(true,false,
    true),0);
 ck("ground chip ground locked",groundChipEnabled(true,true,
    false),0);
 ck("ground chip rlva off",groundChipEnabled(false,false,
    false),1);
 ck("action sit near",actionSitEnabled(true,1.5f,1.0f),1);
 ck("action sit far",actionSitEnabled(true,1.5f,5.f),0);
 ck("action sit unknown closed",actionSitEnabled(true,1.5f,
    std::nullopt),0);
 ck("action sit no limit",actionSitEnabled(true,std::nullopt,
    std::nullopt),1);
 ck("notice row",sitNoticeRowVisible(false,true,true),1);
 ck("notice row seated hidden",sitNoticeRowVisible(true,true,
    true),0);
 ck("notice row no target",sitNoticeRowVisible(false,false,
    true),0);
 {auto f=auditFlags(false,false,false,false,false,0.8f);
  ck("audit count",f.size(),6);
  ck("audit order",f[0]=="Fly locked"&&
     f[1]=="Always Run locked"&&f[2]=="Sprint locked"&&
     f[3]=="Sit locked"&&f[4]=="Ground sit locked",1);
  ck("audit sittp label",f[5].find("0.8m")!=std::string::npos,1);
  ck("audit empty",auditFlags(true,true,true,true,true,
     std::nullopt).size(),0);}
 ck("emergency always",emergencyAlwaysEnabled(),1);
 for(int i=0;i<5;++i){
  ck("string key present",!kStringKeys[i].empty(),1);
  ck("string en present",!kStringEn[i].empty(),1);}
 ck("key 0",kStringKeys[0]=="world_always_run_locked_cd",1);
 ck("key 4",kStringKeys[4]=="world_action_sit_blocked_rlva_max",1);
 ck("en max format",kStringEn[4].find("%1$.1f")!=
    std::string_view::npos,1);
 /* ABI */
 {int64_t v=0; const char*s=nullptr; int32_t dd=0;
  ck("abi const pr",lp_c591_rlvarunsit_constant(0,&v)==LP_OK&&v==796,1);
  ck("abi const cycle",lp_c591_rlvarunsit_constant(1,&v)==LP_OK&&v==591,1);
  ck("abi const files",lp_c591_rlvarunsit_constant(2,&v)==LP_OK&&v==21,1);
  ck("abi const locales",lp_c591_rlvarunsit_constant(3,&v)==LP_OK&&v==11,1);
  ck("abi const bad",lp_c591_rlvarunsit_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c591_rlvarunsit_constant(0,nullptr)!=LP_OK,1);
  ck("abi string 0",lp_c591_rlvarunsit_string(0,&s)==LP_OK&&
     std::string(s)=="include/linkpoint_linux/RlvaRunSitLocks.h",1);
  ck("abi string 1",lp_c591_rlvarunsit_string(1,&s)==LP_OK&&
     std::string(s)=="rlva_run_sit_locks_harness",1);
  ck("abi string 3",lp_c591_rlvarunsit_string(3,&s)==LP_OK&&
     std::string(s)=="alwaysrun",1);
  ck("abi string bad",lp_c591_rlvarunsit_string(9,&s)!=LP_OK,1);
  for(int k=0;k<4;++k)
   ck("abi decision",lp_c591_rlvarunsit_decision(k,&dd)==LP_OK&&dd==1,1);
  ck("abi decision bad",lp_c591_rlvarunsit_decision(9,&dd)!=LP_OK,1);
  ck("abi plan all",lp_c591_rlvarunsit_plan(1,1,1,1,1,1,1,1,1,1,&dd)==LP_OK&&dd==1,1);
  ck("abi plan one off",lp_c591_rlvarunsit_plan(1,1,1,1,1,1,1,1,1,0,&dd)==LP_OK&&dd==0,1);}
 ck("defects",defectsNotCopied(),1);
 std::printf("%d [ok] %d fail\n",ok,bad);
 return bad?1:0;
}
