/* wearable_link_fetch_harness — mirror cycle 476 (PR #144). */
#include "linkpoint_base.h"
#include "linkpoint_linux/WearableLinkFetch.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace linkpoint::wearlink;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){checks++;
 if(got!=want){failures++;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
 else std::printf("[ok] %s\n",n);}
static void cks(const char*n,const std::string&got,const char*want){checks++;
 if(got!=want){failures++;std::printf("[FAIL] %s got %s want %s\n",n,got.c_str(),want);}
 else std::printf("[ok] %s\n",n);}
static Item it(const char*id,int at,int inv,int flags,const char*asset=nullptr,const char*name="x",const char*parent="f"){
 Item i;i.id=id;i.parentId=parent;i.name=name;i.assetType=at;i.invType=inv;i.flags=flags;
 if(asset)i.assetId=asset;
 return i;}
int main(){
 ck("plan",planOk(1,1,1,1,1,1,1,1),1);ck("plan gap",planOk(1,1,1,1,1,1,1,0),0);
 ck("files",kFiles,3);ck("additions",kAdditions,696);ck("deletions",kDeletions,72);
 cks("merge sha",kMergeSha,"51d0368108122e6f014a9bba17e584c373c2b446");
 cks("queued sha",kQueuedSha,"e8b0e8345c960059c8ef5822f6d5e376d58d603c");
 /* D-C476-1 classification */
 std::vector<Item> inv={it("shapeLink",24,18,0,"shapeT","Classic Shape"),
  it("shirt0",5,18,0,"a1","Legacy Shirt"),it("shapeT2",13,18,0,"a2")};
 ck("unloaded shape link eff 13",effectiveAssetType(inv,inv[0]),13);
 ck("unloaded shape link type SHAPE",resolveWearableType(inv,inv[0]).value_or(-1),0);
 ck("flags0 clothing eff 5",effectiveAssetType(inv,inv[1]),5);
 ck("flags0 clothing SHIRT not SHAPE",resolveWearableType(inv,inv[1]).value_or(-1),4);
 ck("direct shape flags0",resolveWearableType(inv,inv[2]).value_or(-1),0);
 for(int code=0;code<=16;code++){auto l=it("l",24,18,code,"missing");
  ck("link code resolves",resolveWearableType(inv,l).value_or(-1),code);
  ck("link eff body/cloth",effectiveAssetType(inv,l),code<=3?13:5);}
 ck("link code17 none",resolveWearableType(inv,it("l",24,18,17,"m")).value_or(-1),-1);
 ck("link code255 none",resolveWearableType(inv,it("l",24,18,255,"m")).value_or(-1),-1);
 ck("link inv17 none",resolveWearableType(inv,it("l",24,17,4,"m")).value_or(-1),-1);
 ck("body asset clothing code -> SHAPE",resolveWearableType(inv,it("b",13,18,4,"a")).value_or(-1),0);
 ck("body asset skin code",resolveWearableType(inv,it("b",13,18,1,"a")).value_or(-1),1);
 ck("cloth asset body code -> SHIRT",resolveWearableType(inv,it("c",5,18,1,"a")).value_or(-1),4);
 ck("cloth asset pants",resolveWearableType(inv,it("c",5,18,5,"a")).value_or(-1),5);
 ck("cloth flags high byte masked",resolveWearableType(inv,it("c",5,18,0x104,"a")).value_or(-1),4);
 ck("object none",resolveWearableType(inv,it("o",6,6,0,"a")).value_or(-1),-1);
 /* loaded target wins over link flags */
 std::vector<Item> inv2={it("link",24,18,0,"shirtT"),it("shirtT",5,18,4,"shirtA")};
 ck("zero-flag shirt link loaded -> SHIRT",resolveWearableType(inv2,inv2[0]).value_or(-1),4);
 ck("loaded eff 5",effectiveAssetType(inv2,inv2[0]),5);
 cks("resolveItem target",resolveItem(inv2,inv2[0]).id,"shirtT");
 cks("linkTargetId loaded",linkTargetId(inv2,inv2[0]),"shirtT");
 cks("linkTargetId unloaded",linkTargetId(inv,inv[0]),"shapeT");
 /* slot: worn first (item id or target), else state */
 std::vector<Worn> worn={{4,"shirtT","shirtA","Shirt"},{0,"shapeT","shapeA","Shape"}};
 ck("slot worn by target",resolveWearableSlot(inv2,inv2[0],worn).value_or(-1),4);
 ck("slot worn by item id",resolveWearableSlot(inv,inv[0],{{14,"shapeLink","x","T"}}).value_or(-1),14);
 ck("slot state fallback",resolveWearableSlot(inv,inv[0],{}).value_or(-1),0);
 ck("stackable shirt",allowsMultipleLayers(4),1);ck("stackable skirt",allowsMultipleLayers(12),1);
 ck("stackable physics no",allowsMultipleLayers(15),0);ck("stackable shape no",allowsMultipleLayers(0),0);
 /* D-C476-2 capability + needs fetch */
 ck("cap fetch2",hasItemFetchCapability("http://x",""),1);
 ck("cap ais",hasItemFetchCapability("","http://y"),1);
 ck("cap blank",hasItemFetchCapability("  ",""),0);ck("cap none",hasItemFetchCapability("",""),0);
 ck("needs unloaded link",needsLinkTargetFetch(inv,inv[0],{}),1);
 ck("needs loaded no",needsLinkTargetFetch(inv2,inv2[0],{}),0);
 ck("needs direct no",needsLinkTargetFetch(inv,inv[1],{}),0);
 ck("needs nil target no",needsLinkTargetFetch(inv,it("l",24,18,0,kNil.c_str()),{}),0);
 ck("needs null target no",needsLinkTargetFetch(inv,it("l",24,18,0),{}),0);
 ck("needs inv6 no",needsLinkTargetFetch(inv,it("l",24,6,0,"m"),{}),0);
 ck("needs inv17 no",needsLinkTargetFetch(inv,it("l",24,17,0,"m"),{}),0);
 ck("needs worn-with-asset no",needsLinkTargetFetch(inv,inv[0],worn),0);
 ck("needs worn-nil-asset yes",needsLinkTargetFetch(inv,inv[0],{{0,"shapeT",kNil,"S"}}),1);
 /* ensure rounds: chain, visited, cap, empty */
 std::vector<Item> catalog={it("a",24,18,4,"b"),it("b",5,18,4,"bA")};
 auto rounds=ensurePlan({}, {it("l",24,18,0,"a")}, catalog, true);
 ck("ensure chain rounds",rounds.size(),2);
 cks("ensure round1",rounds[0][0],"a");cks("ensure round2",rounds[1][0],"b");
 ck("ensure no cap",ensurePlan({},{it("l",24,18,0,"a")},catalog,false).size(),0);
 ck("ensure empty fetch stops",ensurePlan({},{it("l",24,18,0,"zz")},catalog,true).size(),1);
 ck("ensure loaded none",ensurePlan(catalog,{it("l",24,18,0,"a")},catalog,true).size(),0);
 auto dup=ensurePlan({},{it("l1",24,18,0,"a"),it("l2",24,18,0,"a")},catalog,true);
 ck("ensure visited dedupe",dup[0].size(),1);
 /* chunks of 50 */
 ck("chunk 0",fetchChunks(0).size(),0);ck("chunk 50",fetchChunks(50).size(),1);
 ck("chunk 51",fetchChunks(51).size(),2);ck("chunk 51 tail",fetchChunks(51)[1],1);
 ck("chunk 120",fetchChunks(120).size(),3);ck("chunk 120 tail",fetchChunks(120)[2],20);
 /* merge fetched */
 auto merged=mergeFetched({it("x",5,18,4,"a","Beta","f1"),it("y",5,18,4,"a","alpha","f1")},
  {it("x",5,18,5,"a2","aardvark","f2"),it(kNil.c_str(),5,18,4,"a","nil","f2")});
 ck("merge count (nil skipped, x moved)",merged.items.size(),2);
 ck("merge parent not loaded",merged.parentMarkedLoaded,0);
 cks("merge sorted f1 first",merged.items[0].id,"y");
 cks("merge x new parent",merged.items[1].parentId,"f2");
 /* D-C476-3 wear plans */
 auto p1=planWearItem(true,false,true);
 ck("wear rlva refuse",(int)p1.action,(int)WearAction::RefuseRlva);ck("wear rlva ret",p1.returnValue,0);
 cks("wear rlva notice",p1.notice,"Outfit changes are restricted by RLVa");
 auto p2=planWearItem(true,true,true);
 ck("wear async",(int)p2.action,(int)WearAction::AsyncFetch);ck("wear async ret true",p2.returnValue,1);
 auto p3=planWearItem(true,true,false);
 ck("wear no cap",(int)p3.action,(int)WearAction::ErrorNoCap);
 ck("wear no cap ret",p3.returnValue,0);ck("wear no cap request",p3.requestWearables,1);
 ck("wear direct",(int)planWearItem(false,true,false).action,(int)WearAction::WearResolved);
 auto p4=planWearResolved(0,13,true,false,"Tall Shape");
 ck("resolved null asset refuse",(int)p4.action,(int)WearAction::ErrorNullAsset);
 cks("resolved null notice",p4.notice,"Could not load linked item \"Tall Shape\"");
 ck("resolved null request",p4.requestWearables,1);
 ck("never AgentWearablesUpdate",p4.sendsAgentWearablesUpdate,0);
 ck("resolved rlva before asset",(int)planWearResolved(4,5,false,false,"S").action,(int)WearAction::RefuseRlva);
 ck("resolved ok",(int)planWearResolved(4,5,true,true,"S").action,(int)WearAction::WearResolved);
 ck("resolved object attach",(int)planWearResolved(std::nullopt,6,true,true,"O").action,(int)WearAction::Attachment);
 ck("resolved mesh attach",(int)planWearResolved(std::nullopt,49,true,true,"M").action,(int)WearAction::Attachment);
 /* D-C476-4 outfit entry + notices + estimate + transmit */
 ck("outfit has asset",planOutfitEntry(true,false,4,false,false).skip,0);
 ck("outfit null hasCap skip",planOutfitEntry(false,true,14,false,false).skip,1);
 ck("outfit null body skip",planOutfitEntry(false,false,0,false,false).skip,1);
 ck("outfit null physics occupied skip",planOutfitEntry(false,false,15,true,false).skip,1);
 ck("outfit null matching skip",planOutfitEntry(false,false,14,false,true).skip,1);
 auto wouldNull=planOutfitEntry(false,false,14,false,false);
 ck("outfit null multi no-cap wouldStoreNull (defect)",wouldNull.wouldStoreNull,1);
 cks("notice broken 1",skippedNotice(1,false),"Skipped 1 broken outfit link");
 cks("notice broken 3",skippedNotice(3,false),"Skipped 3 broken outfit links");
 cks("notice unresolved 1",skippedNotice(1,true),"Skipped 1 unresolved wearable link");
 cks("notice unresolved 2",skippedNotice(2,true),"Skipped 2 unresolved wearable links");
 std::vector<Item> folder={it("l1",24,18,0,"m1"),it("o1",6,6,0,"a"),it("t1",0,0,0,"a"),it("m1x",49,22,0,"a")};
 ck("estimated folder count",estimatedFolderCount(folder,folder,{}),3);
 ck("transmit nil refresh",transmitRequestsRefresh({{0,"a",kNil,"S"}}),1);
 ck("transmit clean no refresh",transmitRequestsRefresh(worn),0);
 /* C ABI */
 int64_t cv=-1;ck("abi constant status",(int)lp_c476_wearlink_constant(1,&cv),0);ck("abi additions",cv,696);
 const char*sv=nullptr;ck("abi string status",(int)lp_c476_wearlink_string(0,&sv),0);
 cks("abi header path",sv,"include/linkpoint_linux/WearableLinkFetch.h");
 int32_t ov=-1;lp_c476_wearlink_plan(1,1,1,1,1,1,1,1,&ov);ck("abi plan",ov,1);
 lp_c476_wearlink_resolve(24,18,0,0,&ov);ck("abi link code0 SHAPE",ov,0);
 lp_c476_wearlink_resolve(5,18,0,0,&ov);ck("abi cloth flags0 SHIRT",ov,4);
 lp_c476_wearlink_resolve(13,18,4,0,&ov);ck("abi body cloth code SHAPE",ov,0);
 lp_c476_wearlink_resolve(24,18,17,0,&ov);ck("abi code17 none",ov,-1);
 lp_c476_wearlink_needs_fetch(24,18,0,0,0,&ov);ck("abi needs fetch",ov,1);
 lp_c476_wearlink_needs_fetch(24,6,0,0,0,&ov);ck("abi needs inv6 no",ov,0);
 lp_c476_wearlink_wear_plan(1,1,0,&ov);ck("abi wear no-cap",ov,(int)WearAction::ErrorNoCap);
 lp_c476_wearlink_chunk(51,&ov);ck("abi chunks 51",ov,2);
 std::printf("wearable_link_fetch_harness: %d checks, %d failures\n",checks,failures);
 return failures?1:0;
}
