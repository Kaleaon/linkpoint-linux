#include "linkpoint_linux/WearableUdpPersistence.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const char*want){
  ck(n,got==want?1:0,1);}
int main(){
  using namespace linkpoint::wearableudp;
  ck("pr",kPr,537);ck("cycle",kCycle,566);ck("files",kFiles,10);
  ck("add",kAdditions,2800);ck("del",kDeletions,682);
  ck("create timeout",kCreateTimeoutMs,1500);
  ck("update timeout",kUpdateTimeoutMs,1500);
  ck("fallback attempts",kFallbackAttempts,4);
  ck("fallback delay",kFallbackDelayMs,450);
  ck("decisions",kDecisions,8);
  Flow flows[]={Flow::SaveAndSyncShape,Flow::SaveWornShape,
    Flow::SaveWornShapeAs,Flow::SaveInPlace,Flow::SaveAsCopy,
    Flow::UploadPublic};
  for(int i=0;i<6;++i){
    ck("wearable flow udp",usesUdpPipeline(flows[i]),1);
    ck("wearable never newfile",
       usesNewFileAgentInventory(flows[i]),0);}
  ck("nonwearable newfile",
     usesNewFileAgentInventory(Flow::NonWearable),1);
  ck("copy pipeline ordered",ordered(pipeline(true)),1);
  ck("inplace pipeline ordered",ordered(pipeline(false)),1);
  ck("copy pipeline size",(long long)pipeline(true).size(),8);
  ck("inplace pipeline size",(long long)pipeline(false).size(),7);
  ck("asset bodypart",assetType(true),13);
  ck("asset clothing",assetType(false),5);
  ck("invtype",kInvTypeWearable,18);
  cks("name trim",trimTake("  Shape  ",63),"Shape");
  ck("name cap",(long long)trimTake(std::string(80,'a'),63).size(),63);
  ck("desc cap",(long long)trimTake(std::string(200,'b'),127).size(),127);
  ck("delay0",fallbackDelayMs(0),450);
  ck("delay1",fallbackDelayMs(1),600);
  ck("delay3",fallbackDelayMs(3),600);
  ck("delay oob",fallbackDelayMs(4),-1);
  ck("delay neg",fallbackDelayMs(-1),-1);
  ck("fallback total",fallbackTotalMs(),2250);
  ck("null uuid",isNullUuid(kNullUuid),1);
  ck("empty uuid",isNullUuid(""),1);
  ck("real uuid",isNullUuid("11111111-1111-1111-1111-111111111111"),0);
  ck("candidate ok",candidateOk({"id1",13,false},13),1);
  ck("candidate known",candidateOk({"id1",13,true},13),0);
  ck("candidate type",candidateOk({"id1",5,false},13),0);
  ck("candidate null",candidateOk({kNullUuid,13,false},13),0);
  ck("create replied",(int)createResult(true,true,"id1",false),
     (int)CreateResult::Created);
  ck("create null reply",(int)createResult(true,true,kNullUuid,false),
     (int)CreateResult::RetryableFailure);
  ck("create timeout fallback",
     (int)createResult(true,false,"",true),(int)CreateResult::Created);
  ck("create timeout",(int)createResult(true,false,"",false),
     (int)CreateResult::RetryableFailure);
  ck("create offline",(int)createResult(false,true,"id1",true),
     (int)CreateResult::RetryableFailure);
  ck("no synthetic",syntheticIdAllowed(),0);
  Pending p{7,"tx1","item1","asset1"};
  ck("match cb",matchCreation(p,7,""),1);
  ck("match tx",matchCreation(p,0,"tx1"),1);
  ck("match cb0 never",matchCreation(p,0,kNullUuid),0);
  ck("match wrong",matchCreation(p,8,"tx2"),0);
  ck("update match pair",matchUpdate(p,0,"","item1","asset1"),1);
  ck("update pair asset mismatch",
     matchUpdate(p,0,"","item1","asset2"),0);
  ck("update pair null item",matchUpdate(p,0,"",kNullUuid,"asset1"),0);
  ck("confirm cap lower",confirmTimeoutMs(900),900);
  ck("confirm cap higher",confirmTimeoutMs(5000),1500);
  ck("confirm cap zero",confirmTimeoutMs(0),1500);
  ck("fallback parent",fallbackAllowed("folder1"),1);
  ck("fallback null parent",fallbackAllowed(kNullUuid),0);
  cks("confirmed asset",confirmedAsset("a2","a1"),"a2");
  cks("confirmed asset fallback",confirmedAsset(kNullUuid,"a1"),"a1");
  ck("ack required",ackRequiredBeforeSuccess(),1);
  cks("cache key",cacheKey("shape","a1"),"wearable_shape_a1");
  cks("legacy key",legacyShapeKey("a1"),"wearable_a1");
  ck("cache safe",cacheKeySafe(cacheKey("shape","a1")),1);
  ck("cache traversal",cacheKeySafe("../etc"),0);
  ck("fetch ok",(int)fetchDecision("a1",true,true),
     (int)FetchResult::Fetched);
  ck("fetch missing abort",(int)fetchDecision("a1",false,false),
     (int)FetchResult::AbortRetryable);
  ck("fetch corrupt abort",(int)fetchDecision("a1",true,false),
     (int)FetchResult::AbortRetryable);
  ck("fetch none",(int)fetchDecision(kNullUuid,false,false),
     (int)FetchResult::NoExisting);
  ck("no blank",blankWearableFabricated(),0);
  cks("prefer worn",preferredShapeAsset("worn","item"),"worn");
  cks("prefer item",preferredShapeAsset(kNullUuid,"item"),"item");
  cks("prefer null",preferredShapeAsset("",""),kNullUuid);
  Perms cp=copyPerms(0x1ffffffffull,"agent1");
  ck("copy base",(long long)cp.base,(long long)kPermAll);
  ck("copy owner",(long long)cp.owner,(long long)kPermAll);
  ck("copy group",cp.group,0);ck("copy everyone",cp.everyone,0);
  ck("copy next masked",(long long)cp.next,0xffffffffLL);
  cks("copy creator",cp.creator,"agent1");
  cks("copy lastowner null",cp.lastOwner,kNullUuid);
  cks("copy groupid null",cp.groupId,kNullUuid);
  ck("copy sale off",copySale().forSale,0);
  ck("copy sale price",copySale().price,0);
  ck("copy flow as",isCopyFlow(Flow::SaveAsCopy),1);
  ck("copy flow inplace",isCopyFlow(Flow::SaveInPlace),0);
  ck("flags created",copyFlags(9,1),9);
  ck("flags fallback type",copyFlags(0,1),1);
  cks("parent created",copyParent("p1","t1"),"p1");
  cks("parent target",copyParent(kNullUuid,"t1"),"t1");
  cks("agent fallback",agentFallback(kNullUuid,"agent1"),"agent1");
  cks("folder explicit",targetFolder("f1","d1"),"f1");
  cks("folder default",targetFolder(kNullUuid,"d1"),"d1");
  ck("folder none",folderOk(targetFolder(kNullUuid,kNullUuid)),0);
  CofOutcome good=cofOutcome(true),badcof=cofOutcome(false);
  ck("cof good synced",good.synced,1);
  ck("cof good bake",good.bakeTriggered,1);
  ck("cof bad not synced",badcof.synced,0);
  ck("cof bad no worn mutate",badcof.wornMutated,0);
  ck("cof bad no bake",badcof.bakeTriggered,0);
  ck("cof triggerSync false",cofTriggerSync(),0);
  Logout lo=logoutTeardown();
  ck("logout creations",lo.creationsCleared,1);
  ck("logout updates",lo.updatesCleared,1);
  ck("logout callbacks",lo.callbacksReset,1);
  ck("origin tests",kOriginTests,8);
  ck("suites passed",kSuitesPassed,59);
  /* ABI */
  int64_t v=0;const char*s=nullptr;int32_t d=0;
  ck("abi const pr",lp_c566_wearable_constant(0,&v)==LP_OK&&v==537,1);
  ck("abi const timeout",
     lp_c566_wearable_constant(2,&v)==LP_OK&&v==1500,1);
  ck("abi const oob",lp_c566_wearable_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c566_wearable_constant(0,nullptr)!=LP_OK,1);
  ck("abi string",lp_c566_wearable_string(1,&s)==LP_OK&&
     std::strcmp(s,"wearable_udp_persistence_harness")==0,1);
  ck("abi string oob",lp_c566_wearable_string(9,&s)!=LP_OK,1);
  for(int i=0;i<4;++i)
    ck("abi decision",lp_c566_wearable_decision(i,&d)==LP_OK&&d==1,1);
  ck("abi decision oob",lp_c566_wearable_decision(9,&d)!=LP_OK,1);
  ck("abi plan",lp_c566_wearable_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("abi plan fail",
     lp_c566_wearable_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK&&d==0,1);
  std::printf("wearable_udp_persistence_harness: %d checks, %d failures\n",ok,bad);
  return bad?1:0;
}
