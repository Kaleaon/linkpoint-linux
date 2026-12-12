#include "linkpoint_linux/AvatarVersionCache.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::avcache;
static int fails=0;
static void ck(const char*n,bool c){printf("%s %s\n",c?"[ok]":"[FAIL]",n);if(!c)fails++;}
int main(){
 ck("pr files",kPrFiles==10);ck("pr add",kPrAdd==868);ck("pr del",kPrDel==78);
 ck("merge sha len",std::strlen(kMergeSha)==40);
 ck("head sha len",std::strlen(kHeadSha)==40);
 ck("base sha len",std::strlen(kBaseSha)==40);
 ck("unversioned -1",kUnversioned==-1);
 ck("no ready -2",kNoReadyFilterVersion==-2);
 ck("no pbr -3",kNoPbrVersion==-3);
 ck("min faces 8",kMinPbrFaces==8);
 ck("defects 10",kDefectCount==10);
 // D-C501-1 completion version
 ck("job success increments",completionIncrements(CacheEvent::JobSuccess));
 ck("job failure no",!completionIncrements(CacheEvent::JobFailure));
 ck("job cancel no",!completionIncrements(CacheEvent::JobCancelled));
 ck("release removed increments",completionIncrements(CacheEvent::ReleaseRemoved));
 ck("release miss no",!completionIncrements(CacheEvent::ReleaseMiss));
 ck("trim any increments",completionIncrements(CacheEvent::TrimRemovedAny));
 ck("trim none no",!completionIncrements(CacheEvent::TrimRemovedNone));
 ck("clear nonempty increments",completionIncrements(CacheEvent::ClearNonEmpty));
 ck("clear empty no",!completionIncrements(CacheEvent::ClearEmpty));
 // D-C501-2 base color precedence
 ck("override wins",resolveBaseColor(std::string("ov"),std::string("base"))=="ov");
 ck("override null slot falls to base",resolveBaseColor(std::nullopt,std::string("base"))=="base");
 ck("override empty falls to base",resolveBaseColor(std::string(""),std::string("base"))=="base");
 ck("base only",resolveBaseColor(std::nullopt,std::string("base"))=="base");
 ck("both null",resolveBaseColor(std::nullopt,std::nullopt).empty());
 ck("nofetch override wins",resolveBaseColorNoFetch(std::string("ov"),false,false,std::nullopt)=="ov");
 ck("nofetch peeked",resolveBaseColorNoFetch(std::nullopt,true,false,std::string("mat"))=="mat");
 ck("nofetch no material id",resolveBaseColorNoFetch(std::nullopt,false,false,std::string("mat")).empty());
 ck("nofetch null id",resolveBaseColorNoFetch(std::nullopt,true,true,std::string("mat")).empty());
 ck("nofetch not peekable",resolveBaseColorNoFetch(std::nullopt,true,false,std::nullopt).empty());
 // D-C501-3 scan gating
 ck("no pbr no scan",!needsPbrScan(false,4,true));
 ck("material ids scan",needsPbrScan(true,1,false));
 ck("no ids with overrides scan",needsPbrScan(true,0,true));
 ck("no ids no overrides skip",!needsPbrScan(true,0,false));
 ck("no ids unknown overrides scan",needsPbrScan(true,0,std::nullopt));
 ck("face floor 8",pbrFaceCount(0,-1)==8);
 ck("face material count",pbrFaceCount(12,-1)==12);
 ck("face explicit beyond",pbrFaceCount(2,10)==11);
 ck("face explicit inside floor",pbrFaceCount(2,3)==8);
 ck("effective resolver wins",effectiveFaceTexture("bom","face")=="bom");
 ck("effective face fallback",effectiveFaceTexture("","face")=="face");
 ck("effective none",effectiveFaceTexture("","").empty());
 // D-C501-4 settings version
 ck("settings change increments",settingsVersionIncrements(true));
 ck("settings same no",!settingsVersionIncrements(false));
 // D-C501-5 tokens / dirty
 {Tokens t;ck("tokens init min",t.bomStructural==INT64_MIN&&t.material==INT64_MIN&&!t.isSelf);}
 ck("eff ready filter",effectiveReadyVersion(true,7)==7);
 ck("eff ready none -2",effectiveReadyVersion(false,7)==-2);
 ck("eff mat pbr",effectiveMaterialVersion(true,9)==9);
 ck("eff mat no pbr -3",effectiveMaterialVersion(false,9)==-3);
 {FrameInputs f;f.structural=5;f.settings=2;f.readyVersion=3;f.materialVersion=4;
  Tokens t=storeTokens(f);
  ck("steady bom clean",!bomDirty(t,f));
  ck("steady arc clean",!arcDirty(t,f));
  ck("steady no fetch",!fetchAttachments(false,t,f));
  ck("new avatar fetch",fetchAttachments(true,t,f));
  FrameInputs g=f;g.structural=6;
  ck("structural bom dirty",bomDirty(t,g));
  ck("structural arc dirty",arcDirty(t,g));
  g=f;g.readyVersion=4;
  ck("ready bom dirty",bomDirty(t,g));
  ck("ready arc clean",!arcDirty(t,g));
  g=f;g.materialVersion=5;
  ck("material bom dirty",bomDirty(t,g));
  ck("material arc clean",!arcDirty(t,g));
  g=f;g.settings=3;
  ck("settings arc dirty",arcDirty(t,g));
  ck("settings bom clean",!bomDirty(t,g));
  g=f;g.isSelf=true;
  ck("self arc dirty",arcDirty(t,g));
  ck("self bom clean (defect b)",!bomDirty(t,g));
  g=f;g.sameFullId=false;
  ck("identity arc dirty",arcDirty(t,g));
  ck("identity bom clean (defect b)",!bomDirty(t,g));
  g=f;g.hasReadyFilter=false;
  ck("ready filter dropped dirty",bomDirty(t,g));
  g=f;g.hasPbr=false;
  ck("pbr dropped dirty",bomDirty(t,g));
  ck("dirty fetches",fetchAttachments(false,t,g));}
 {FrameInputs f;f.readyVersion=-1;f.materialVersion=-1;
  Tokens t=storeTokens(f);
  ck("unversioned ready always dirty",readyDirty(t,f));
  ck("unversioned material always dirty",materialDirty(t,f));}
 {FrameInputs f;f.hasReadyFilter=false;f.hasPbr=false;
  f.readyVersion=-1;f.materialVersion=-1;
  Tokens t=storeTokens(f);
  ck("sentinels steady clean",!bomDirty(t,f)&&!arcDirty(t,f));}
 // D-C501-6 visual params
 ck("vp same ref no decode",!visualParamsDecode(true,false));
 ck("vp same hash no decode",!visualParamsDecode(false,true));
 ck("vp new ref new hash decode",visualParamsDecode(false,false));
 ck("vp same both no decode",!visualParamsDecode(true,true));
 // D-C501-7 ready version / refresh gate
 ck("sig destroy increments",readyVersionIncrements(DrawnEvent::SignatureDestroy));
 ck("insert increments",readyVersionIncrements(DrawnEvent::Insert));
 ck("prune increments",readyVersionIncrements(DrawnEvent::Prune));
 ck("teardown increments",readyVersionIncrements(DrawnEvent::TeardownClear));
 ck("steady no increment",!readyVersionIncrements(DrawnEvent::SteadyFrame));
 ck("refresh on change",refreshHiddenSlots(3,4));
 ck("refresh skipped steady",!refreshHiddenSlots(4,4));
 // C ABI
 {int64_t v=0;ck("abi const unversioned",lp_c501_avcache_constant(0,&v)==LP_OK&&v==-1);
  ck("abi const faces",lp_c501_avcache_constant(3,&v)==LP_OK&&v==8);
  ck("abi const bad",lp_c501_avcache_constant(99,&v)!=LP_OK);
  ck("abi const null",lp_c501_avcache_constant(0,nullptr)!=LP_OK);}
 {const char*s=nullptr;ck("abi string ok",lp_c501_avcache_string(0,&s)==LP_OK&&s!=nullptr);
  ck("abi string bad",lp_c501_avcache_string(9,&s)!=LP_OK);}
 {int32_t o=-1;ck("abi decision steady clean",lp_c501_avcache_decision(5,5,0,0,&o)==LP_OK&&o==0);
  ck("abi decision structural dirty",lp_c501_avcache_decision(6,5,0,0,&o)==LP_OK&&o==1);
  ck("abi decision null",lp_c501_avcache_decision(1,1,0,0,nullptr)!=LP_OK);}
 {int32_t o=0;ck("abi plan all",lp_c501_avcache_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
  ck("abi plan one false",lp_c501_avcache_plan(1,1,1,1,1,1,1,1,1,0,&o)==LP_OK&&o==0);}
 ck("planOk direct",planOk(1,1,1,1,1,1,1,1,1,1)&&!planOk(0,1,1,1,1,1,1,1,1,1));
 printf("%s avatar_version_cache %s\n",fails?"[FAIL]":"[ok]","summary");
 return fails?1:0;
}
