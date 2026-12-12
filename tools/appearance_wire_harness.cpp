/* appearance_wire_harness — cycle 488 PR #148. */
#include "linkpoint_base.h"
#include "linkpoint_linux/AppearanceWire.h"
#include <cmath>
#include <cstdio>
using namespace linkpoint::appwire;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){
  checks++; if(got!=want){failures++;
    std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
  else std::printf("[ok] %s\n",n);}
static void ckf(const char*n,float got,float want){
  ck(n,std::fabs(got-want)<1e-4f?1:0,1);}
int main(){
  ck("pr files",kPrFiles,8); ck("pr add",kPrAdditions,556);
  ck("pr del",kPrDeletions,69); ck("prod",kProdFiles,5);
  ck("test",kTestFiles,3);
  ck("msg setapp",kMsgAgentSetAppearance,84);
  ck("msg avatarapp",kMsgAvatarAppearance,158);
  ck("msg wearupd",kMsgAgentWearablesUpdate,382);
  ck("msg wearing",kMsgAgentIsNowWearing,383);
  ck("msg cachedresp",kMsgAgentCachedTextureResponse,385);
  ck("idx height",kIdxHeight,25);
  const int want[11]={8,9,10,11,19,20,40,41,42,43,44};
  for(int i=0;i<11;i++){auto s=bakedIndexToSlot(i);
    ck("baked slot",s?*s:-1,want[i]);}
  /* cycle 489 anti-divergence pins (viewer ETextureIndex) */
  ck("c489 skirt baked 19 not socks12",*bakedIndexToSlot(4),19);
  ck("c489 hair baked 20",*bakedIndexToSlot(5),20);
  ck("c489 leftarm baked 40 not alpha21",*bakedIndexToSlot(6),40);
  ck("c489 aux3 baked 44",*bakedIndexToSlot(10),44);
  ck("c489 height param id",kHeightParamId,33);
  ck("c489 idx != param id",kIdxHeight!=kHeightParamId?1:0,1);
  {std::vector<uint8_t>p(40,0);p[33]=255;
   ckf("c489 est ignores byte33",estimateAvatarSize(p).z,1.10f);
   p[25]=255;p[33]=0;
   ckf("c489 est reads byte25",estimateAvatarSize(p).z,2.40f);}
  {int32_t o489=0;
   ck("c489 abi slot skirt19",lp_c488_appwire_slot(4,&o489)==LP_OK&&o489==19?1:0,1);}
  ck("baked -1",bakedIndexToSlot(-1)?1:0,0);
  ck("baked 11",bakedIndexToSlot(11)?1:0,0);
  ck("unset null",isUnsetTexture(kNullUuid)?1:0,1);
  ck("unset default",isUnsetTexture(kImgDefaultAvatar)?1:0,1);
  ck("unset real",isUnsetTexture("aaaaaaaa-0000-0000-0000-000000000001")?1:0,0);
  ckf("default x",estimateAvatarSize({}).x,0.45f);
  ckf("default y",estimateAvatarSize({}).y,0.6f);
  ckf("default z",estimateAvatarSize({}).z,1.75f);
  ckf("short z",estimateAvatarSize(std::vector<uint8_t>(25,255)).z,1.75f);
  auto mk=[](int v){std::vector<uint8_t>p(26,0);p[25]=(uint8_t)v;return p;};
  ckf("min z",estimateAvatarSize(mk(0)).z,1.10f);
  ckf("max z",estimateAvatarSize(mk(255)).z,2.40f);
  ckf("mid z",estimateAvatarSize(mk(128)).z,1.10f+128/255.0f*1.30f);
  ckf("est x fixed",estimateAvatarSize(mk(255)).x,0.45f);
  auto plan=agentSetAppearancePlan();
  ck("plan id",plan.id,84); ck("plan reliable",plan.reliable?1:0,1);
  ck("plan zerocoded",plan.zeroCoded?1:0,1);
  ck("default not zerocoded",defaultPlan(383).zeroCoded?1:0,0);
  ck("client never 382",clientMaySend(382)?1:0,0);
  ck("client may 383",clientMaySend(383)?1:0,1);
  ck("transmit id",transmitWornPlanId(),383);
  ck("sim cap 300",(long long)simWearablesUpdateCount(300),255);
  ck("sim cap 3",(long long)simWearablesUpdateCount(3),3);
  WearablesGate g;
  ck("gate first",g.tryRequest()?1:0,1);
  ck("gate second blocked",g.tryRequest()?1:0,0);
  g.reset(); ck("gate after reset",g.tryRequest()?1:0,1);
  g.reset(); g.markSynced();
  ck("gate synced blocked",g.tryRequest()?1:0,0);
  std::map<int,std::string> baked{{0,"head-uuid"}};
  auto m1=mergeCached(baked,"self","self",
    {{0,kNullUuid,""},{1,"upper-uuid","h"}},false,true);
  ck("merge accepted",m1.accepted?1:0,1);
  ck("merge stored",m1.stored,1);
  ck("null preserves",baked[0]=="head-uuid"?1:0,1);
  ck("upper stored",baked[1]=="upper-uuid"?1:0,1);
  ck("merge triggers",m1.triggerAppearance?1:0,1);
  auto m2=mergeCached(baked,"other","self",{{2,"x",""}},false,true);
  ck("merge other rejected",m2.accepted?1:0,0);
  ck("merge other no store",baked.count(2),0);
  ck("merge other no trigger",m2.triggerAppearance?1:0,0);
  auto m3=mergeCached(baked,kNullUuid,"self",
    {{3,kImgDefaultAvatar,""}},true,true);
  ck("merge null-agent accepted",m3.accepted?1:0,1);
  ck("unset not stored",baked.count(3),0);
  ck("waiter no trigger",m3.triggerAppearance?1:0,0);
  auto m4=mergeCached(baked,"self","self",{},false,false);
  ck("no circuit no trigger",m4.triggerAppearance?1:0,0);
  ck("cached entry 17",cachedEntryReadable(17)?1:0,1);
  ck("cached entry 16",cachedEntryReadable(16)?1:0,0);
  ck("cached host 1",cachedHostReadable(1)?1:0,1);
  ck("cached host 0",cachedHostReadable(0)?1:0,0);
  auto faces=buildFaces({},{{0,"head-uuid"},{99,"x"},{1,kNullUuid}});
  ck("faces filled",(long long)faces.size(),1);
  ck("face slot8",faces.count(8),1);
  ckf("face white",faces[8].r,1.0f);
  auto faces2=buildFaces({{8,{"mine",1,1,1,1,1,1,0}}},{{0,"theirs"}});
  ck("existing wins",faces2[8].textureId=="mine"?1:0,1);
  auto faces3=buildFaces({{8,{kImgDefaultAvatar,1,1,1,1,1,1,0}}},
    {{0,"theirs"}});
  ck("unset replaced",faces3[8].textureId=="theirs"?1:0,1);
  ck("newbake none existing",
    hasNewCachedBake(std::nullopt,{{0,"h"}})?1:0,1);
  ck("newbake already",
    hasNewCachedBake(std::map<int,Face>{{8,{"h",1,1,1,1,1,1,0}}},
      {{0,"h"}})?1:0,0);
  ck("newbake null tex",
    hasNewCachedBake(std::nullopt,{{0,kNullUuid}})?1:0,0);
  ck("reuse te",reuseTextureEntryBytes(false,10)?1:0,1);
  ck("no reuse newbake",reuseTextureEntryBytes(true,10)?1:0,0);
  ck("no reuse empty",reuseTextureEntryBytes(false,0)?1:0,0);
  ck("params explicit",paramsSource(true,true),2);
  ck("params existing",paramsSource(false,true),1);
  ck("params default",paramsSource(false,false),0);
  auto wd=wearableData({{5,"e"},{0,"a"},{2,"c"}});
  ck("wd size",(long long)wd.size(),3);
  ck("wd sorted0",wd[0].first,0); ck("wd sorted1",wd[1].first,2);
  ck("wd sorted2",wd[2].first,5);
  ck("rebake shortcut empty",rebakeShortcut(true,true,false)?1:0,1);
  ck("rebake shortcut nocap",rebakeShortcut(true,false,false)?1:0,1);
  ck("rebake no shortcut cap",rebakeShortcut(true,false,true)?1:0,0);
  ck("rebake worn no shortcut",rebakeShortcut(false,true,false)?1:0,0);
  ck("upload cap a",hasUploadCap("u","")?1:0,1);
  ck("upload cap none",hasUploadCap("","")?1:0,0);
  ck("sync no ssa",syncOnWearablesUpdate(false,true)?1:0,1);
  ck("sync ssa no",syncOnWearablesUpdate(true,true)?1:0,0);
  /* decode: 2 params, 1 data(ver3,cof7),1 hover,1 attach */
  std::vector<uint8_t> b={2,10,20, 1,3,7,0,0,0,9,9,9,9,
    1,0,0,0,0,0,0,0,0,0,0,0,0,
    1}; for(int i=0;i<17;i++)b.push_back((uint8_t)i);
  auto d=decodeAppearanceTail(b);
  ck("dec params",d.params,2); ck("dec appver",d.appVer,3);
  ck("dec cofver",d.cofVer,7); ck("dec hover",d.hasHover?1:0,1);
  ck("dec attach",d.attachments,1);
  ck("dec consumed",(long long)d.consumed,(long long)b.size());
  auto d2=decodeAppearanceTail({200,1,2,3});
  ck("dec clamp params",d2.params,3);
  auto d3=decodeAppearanceTail({0,2,1,5,0,0,0,0,0,0,0});
  ck("dec truncated data appver",d3.appVer,1);
  ck("dec truncated data cof",d3.cofVer,5);
  auto d4=decodeAppearanceTail({0,0,1,0,0,0});
  ck("dec truncated hover",d4.hasHover?1:0,0);
  auto d5=decodeAppearanceTail({0,0,0,2,1,2,3});
  ck("dec truncated attach",d5.attachments,0);
  auto d6=decodeAppearanceTail({});
  ck("dec empty params",d6.params,0);
  ck("dec empty consumed",(long long)d6.consumed,0);
  ck("plan ok",planOk(true,true,true,true)?1:0,1);
  ck("plan not ok",planOk(true,false,true,true)?1:0,0);
  /* cycle 490 classic TE anti-divergence (shirt/pants
   * 1/2, bodypaint 5/6; swapped Apple assignment barred) */
  ck("c490 te shirt 1",kTeShirt,1);
  ck("c490 te pants 2",kTePants,2);
  ck("c490 te upper bodypaint 5",kTeUpperBodypaint,5);
  ck("c490 te lower bodypaint 6",kTeLowerBodypaint,6);
  ck("c490 te shirt != bodypaint",
     kTeShirt!=kTeUpperBodypaint?1:0,1);
  ck("c490 te pants != bodypaint",
     kTePants!=kTeLowerBodypaint?1:0,1);
  ck("c490 classic slots count",
     (long long)kClassicTeSlots.size(),4);
  ck("c490 classic slot order",kClassicTeSlots[0]==1&&
     kClassicTeSlots[1]==2&&kClassicTeSlots[2]==5&&
     kClassicTeSlots[3]==6?1:0,1);
  ck("c490 is classic 1/2/5/6",isClassicTeSlot(1)&&
     isClassicTeSlot(2)&&isClassicTeSlot(5)&&
     isClassicTeSlot(6)?1:0,1);
  ck("c490 baked 8 not classic",isClassicTeSlot(8)?1:0,0);
  /* C ABI */
  int64_t v=0; const char* s=nullptr; int32_t o=0;
  ck("abi const0",lp_c488_appwire_constant(0,&v)==LP_OK&&v==8?1:0,1);
  ck("abi const add",lp_c488_appwire_constant(1,&v)==LP_OK&&v==556?1:0,1);
  ck("abi const oob",lp_c488_appwire_constant(99,&v)!=LP_OK?1:0,1);
  ck("abi string",lp_c488_appwire_string(0,&s)==LP_OK&&s?1:0,1);
  ck("abi slot",lp_c488_appwire_slot(4,&o)==LP_OK&&o==19?1:0,1);
  ck("abi slot oob",lp_c488_appwire_slot(11,&o)!=LP_OK?1:0,1);
  ck("abi plan",lp_c488_appwire_plan(1,1,1,1,&o)==LP_OK&&o==1?1:0,1);
  std::printf("appearance_wire: %d checks, %d failures\n",checks,failures);
  return failures?1:0;
}
