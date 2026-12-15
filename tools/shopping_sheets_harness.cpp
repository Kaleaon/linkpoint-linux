/* Mirror cycle 463: PR #117B shopping sheets / safe unpack.
 * Vectors from ShoppingSheetsAndUnpackTest.kt + patch edges.
 * Qt-free; credits c461 core, does not duplicate it. */
#include <cstdio>
#include <limits>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/ShoppingSheets.h"
using namespace linkpoint::shopping;
static int ok=0,fail=0;
static void ck(const std::string&n,bool c){if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());}}
static std::string readf(const char*p){std::ifstream f(p);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 /* Android test: affordability / remaining */
 ck("formatLinden 1420",formatLinden(1420)=="1,420");
 ck("formatLinden 250",formatLinden(250)=="250");
 ck("formatLinden 0",formatLinden(0)=="0");
 ck("formatLinden million",formatLinden(1234567)=="1,234,567");
 ck("formatLinden negative",formatLinden(-1420)=="-1,420");
 ck("remaining 1170",remainingBalance(1420,250)==std::optional<int64_t>(1170));
 ck("affordable",!isUnaffordable(1420,250));
 ck("exact balance affordable",!isUnaffordable(250,250));
 ck("remaining -50",remainingBalance(200,250)==std::optional<int64_t>(-50));
 ck("unaffordable",isUnaffordable(200,250));
 ck("free not blocked",!isUnaffordable(0,0));
 ck("unknown balance not blocked",!isUnaffordable(std::nullopt,250));
 ck("remaining unknown null",!remainingBalance(std::nullopt,250));
 /* Android test: perms / delivery */
 ck("perms copy modify",formatNextOwnerPerms(0xC000)=="Copy \xC2\xB7 Modify");
 ck("perms copy",formatNextOwnerPerms(0x8000)=="Copy");
 ck("perms copy transfer",formatNextOwnerPerms(0xA000)=="Copy \xC2\xB7 Transfer");
 ck("perms all",formatNextOwnerPerms(0xE000)=="Copy \xC2\xB7 Modify \xC2\xB7 Transfer");
 ck("perms none",formatNextOwnerPerms(0)=="No transfer");
 ck("perms modify only",formatNextOwnerPerms(0x4000)=="Modify");
 ck("perms unrelated bits ignored",formatNextOwnerPerms(0x7FFFFFFF & ~0xE000)=="No transfer");
 ck("delivery original",has(deliverySummary(1,"Vase"),"original"));
 ck("delivery copy received",has(deliverySummary(2,"Jacket"),"Received Items"));
 ck("delivery contents named",has(deliverySummary(3,"Cyberpunk Vendor"),"Cyberpunk Vendor"));
 ck("delivery contents blank fallback",deliverySummary(3,"  ")=="Delivers live to \"Purchased Contents\" folder");
 ck("delivery other sale received",deliverySummary(0,"X")=="Delivers live to Received Items folder");
 /* task icons */
 ck("icon image",taskItemIcon(0)==TaskIcon::Image);
 ck("icon audio",taskItemIcon(1)==TaskIcon::Audio);
 ck("icon landmark",taskItemIcon(3)==TaskIcon::Landmark);
 ck("icon clothing 5",taskItemIcon(5)==TaskIcon::Clothing);
 ck("icon clothing 13",taskItemIcon(13)==TaskIcon::Clothing);
 ck("icon object 6",taskItemIcon(6)==TaskIcon::Object);
 ck("icon object 49",taskItemIcon(49)==TaskIcon::Object);
 ck("icon notecard",taskItemIcon(7)==TaskIcon::Notecard);
 ck("icon script",taskItemIcon(10)==TaskIcon::Script);
 ck("icon default tune",taskItemIcon(99)==TaskIcon::Tune);
 /* buy presentation */
 {auto p=buyPresentation("Vase","disp",2,250,1420,false);
  ck("buy title props",p.title=="Vase");ck("buy price fmt",p.priceFormatted=="L$250");
  ck("buy balance fmt",p.balanceFormatted=="L$1,420");
  ck("buy remaining fmt",p.remainingFormatted=="L$1,170");
  ck("buy confirm enabled",p.confirmEnabled&&p.cancelEnabled);
  ck("buy confirm label",p.confirmLabel=="Confirm Buy L$250");
  ck("buy no insufficient line",p.insufficientLine.empty());
  ck("buy on-open requests",p.requestTaskInventoryOnOpen&&p.refreshBalanceOnOpen);}
 {auto p=buyPresentation("","Fallback",3,-5,std::nullopt,false);
  ck("buy title fallback",p.title=="Fallback");
  ck("buy price coerced 0",p.price==0&&p.priceFormatted=="L$0");
  ck("buy balance unknown dash",p.balanceFormatted=="\xE2\x80\x94");
  ck("buy remaining unknown dash",p.remainingFormatted=="\xE2\x80\x94");
  ck("buy delivery contents title",has(p.deliveryLine,"Fallback"));}
 {auto p=buyPresentation("Vase","d",2,250,200,false);
  ck("buy unaffordable flag",p.unaffordable&&!p.confirmEnabled&&p.cancelEnabled);
  ck("buy remaining negative fmt",p.remainingFormatted=="-L$50");
  ck("buy insufficient line",p.insufficientLine=="Insufficient balance: you need L$250 but have L$200.");}
 {auto p=buyPresentation("Vase","d",2,250,1420,true);
  ck("buy submitting disables both",!p.confirmEnabled&&!p.cancelEnabled);
  ck("buy submitting label",p.confirmLabel=="Processing\xE2\x80\xA6");}
 ck("contents label loading",contentsCountLabel(std::nullopt)=="Contents (loading\xE2\x80\xA6)");
 ck("contents label one",contentsCountLabel(1)=="Contents (1 item)");
 ck("contents label many",contentsCountLabel(4)=="Contents (4 items)");
 ck("contents label zero",contentsCountLabel(0)=="Contents (0 items)");
 ck("contents empty contents-sale",contentsEmptyText(3)=="No contained items reported for this object.");
 ck("contents empty other",contentsEmptyText(2)=="No extra items inside; purchases the object itself.");
 /* buy feedback mapping */
 {auto f=buyFeedback(BuyResultKind::Sent,"Vase","L$250",0,0,"");
  ck("feedback sent",f.purchased&&f.dismiss&&f.message=="Purchased Vase (L$250)");}
 {auto f=buyFeedback(BuyResultKind::InsufficientBalance,"V","",200,250,"");
  ck("feedback insufficient",!f.purchased&&!f.dismiss&&f.message=="Insufficient balance (have L$200, need L$250).");}
 {auto f=buyFeedback(BuyResultKind::InvalidSale,"V","",0,0,"bad sale");
  ck("feedback invalid reason",f.message=="bad sale"&&!f.dismiss);}
 {auto f=buyFeedback(BuyResultKind::Disconnected,"V","",0,0,"");
  ck("feedback disconnected",f.message=="Not connected to simulator.");}
 {auto f=buyFeedback(BuyResultKind::Exception,"V","",0,0,"boom");
  ck("feedback exception msg",f.message=="boom");}
 {auto f=buyFeedback(BuyResultKind::Exception,"V","",0,0,"");
  ck("feedback exception fallback",f.message=="Purchase failed.");}
 /* entry gates */
 ck("world buy visible",worldBuySheetVisible(true,true,false));
 ck("world buy avatar hidden",!worldBuySheetVisible(true,true,true));
 ck("world buy not-for-sale hidden",!worldBuySheetVisible(true,false,false));
 ck("world buy closed hidden",!worldBuySheetVisible(false,true,false));
 ck("details buy gate",detailsBuyVisible(true)&&!detailsBuyVisible(false));
 ck("details pay gate",detailsPayVisible(true)&&!detailsPayVisible(false));
 ck("pay owner known",payUsesKnownOwner(false));
 ck("pay owner null fallback",!payUsesKnownOwner(true));
 /* safe unpack verification */
 ck("confirmed delivery",isConfirmedDelivery(true,false));
 ck("delivery wrong folder no",!isConfirmedDelivery(false,false));
 ck("delivery pre-existing no",!isConfirmedDelivery(true,true));
 ck("const copy delay 60",kUnpackCopyDelayMs==60);
 ck("const deadline 8000",kUnpackVerifyDeadlineMs==8000);
 ck("const poll 250",kUnpackVerifyPollMs==250);
 ck("const stable 3",kUnpackStableTicks==3);
 {VerifyState st;ck("verify complete",verifyStep(3,3,0,8000,st)==VerifyStep::Complete);}
 {VerifyState st;ck("verify over-complete",verifyStep(4,3,0,8000,st)==VerifyStep::Complete);}
 {VerifyState st;ck("verify deadline first",verifyStep(3,3,8000,8000,st)==VerifyStep::Deadline);}
 {VerifyState st;ck("verify zero continue",verifyStep(0,3,0,8000,st)==VerifyStep::Continue&&st.stableTicks==0);}
 {VerifyState st;
  ck("verify partial first",verifyStep(1,3,0,8000,st)==VerifyStep::Continue&&st.lastArrivalCount==1&&st.stableTicks==0);
  ck("verify stable 1",verifyStep(1,3,250,8000,st)==VerifyStep::Continue&&st.stableTicks==1);
  ck("verify stable 2",verifyStep(1,3,500,8000,st)==VerifyStep::Continue&&st.stableTicks==2);
  ck("verify stable 3 breaks",verifyStep(1,3,750,8000,st)==VerifyStep::StablePartial);}
 {VerifyState st;verifyStep(1,5,0,8000,st);verifyStep(1,5,250,8000,st);
  ck("verify growth resets stable",verifyStep(2,5,500,8000,st)==VerifyStep::Continue&&st.stableTicks==0&&st.lastArrivalCount==2);}
 ck("verifying label 1",verifyingLabel(1)=="Verifying 1 copied item from simulator\xE2\x80\xA6");
 ck("verifying label many",verifyingLabel(3)=="Verifying 3 copied items from simulator\xE2\x80\xA6");
 {auto o=unpackOutcome(0,3,"Starter Box",12345);
  ck("unconfirmed kind",o.state.kind==UnpackKind::Unconfirmed);
  ck("unconfirmed keeps box",o.keepBoxInWorld&&!o.deleteBox&&!o.fetchDestFolder);
  ck("unconfirmed box id",o.state.boxLocalId==12345);
  ck("unconfirmed reason",o.state.detail=="Simulator did not confirm delivery into \"Starter Box\" yet. Kept the box in-world so no-copy items are safe.");}
 {auto o=unpackOutcome(2,3,"Box",9);
  ck("done kind",o.state.kind==UnpackKind::Done);
  ck("done cleanup",o.deleteBox&&o.fetchDestFolder&&!o.keepBoxInWorld);
  ck("done summary",o.state.detail=="Verified 2 of 3 items in \"Box\".");}
 {auto o=unpackOutcome(1,1,"Box",9);
  ck("done summary singular",o.state.detail=="Verified 1 of 1 item in \"Box\".");}
 ck("delete box connected",deleteUnpackedBoxPlan(true).deleteObject&&deleteUnpackedBoxPlan(true).next==UnpackKind::Idle);
 ck("delete box disconnected still idle",!deleteUnpackedBoxPlan(false).deleteObject&&deleteUnpackedBoxPlan(false).next==UnpackKind::Idle);
 /* banner */
 ck("banner idle hidden",!unpackBanner(UnpackState{}).visible);
 {auto b=unpackBanner({UnpackKind::Working,"Box","step",0});
  ck("banner working",b.visible&&b.title=="Unpacking Box"&&b.detail=="step"&&!b.dismissVisible&&!b.deleteBoxVisible&&b.containerRole=="secondaryContainer");}
 {auto b=unpackBanner({UnpackKind::Done,"Box","sum",0});
  ck("banner done",b.title=="Unpacked Box"&&b.dismissVisible&&b.containerRole=="primaryContainer");}
 {auto b=unpackBanner({UnpackKind::Unconfirmed,"Box","why",7});
  ck("banner unconfirmed",b.title=="Copy unconfirmed \xE2\x80\x94 box kept in-world"&&b.deleteBoxVisible&&b.dismissVisible&&b.containerRole=="tertiaryContainer"&&b.iconKind=="ErrorOutline");}
 {auto b=unpackBanner({UnpackKind::Error,"Box","bad",0});
  ck("banner error",b.title=="Could not unpack Box"&&b.containerRole=="errorContainer"&&b.iconKind=="Inventory2"&&!b.deleteBoxVisible);}
 /* BuildStudio contents */
 ck("container name inspect",containerName("Crate",42)=="Crate");
 ck("container name fallback",containerName(" ",42)=="Prim #42");
 ck("contents actions visible",contentsActionsVisible(2));
 ck("contents actions empty hidden",!contentsActionsVisible(0));
 ck("contents actions loading hidden",!contentsActionsVisible(std::nullopt));
 ck("copying status 1",copyingStatus(1)=="Copying 1 item to inventory\xE2\x80\xA6");
 ck("copying status many",copyingStatus(3)=="Copying 3 items to inventory\xE2\x80\xA6");
 ck("copied status",copiedStatus(2,"Crate")=="Copied 2 items into \"Crate\"");
 ck("copied status 1",copiedStatus(1,"Crate")=="Copied 1 item into \"Crate\"");
 ck("copy wear worn",copyWearStatus(2,"Crate")=="Copied into \"Crate\" and wearing 2 items");
 ck("copy wear worn 1",copyWearStatus(1,"Crate")=="Copied into \"Crate\" and wearing 1 item");
 ck("copy wear none",copyWearStatus(0,"Crate")=="Copied into \"Crate\" (no wearable items ready yet)");
 ck("copy wear wait",copyWearShouldWait(0,3000,1,3));
 ck("copy wear wait done arrived",!copyWearShouldWait(0,3000,3,3));
 ck("copy wear wait deadline",!copyWearShouldWait(3000,3000,1,3));
 ck("copy wear fetch empty",copyWearShouldFetch(0)&&!copyWearShouldFetch(1));
 ck("const contents delay 50",kContentsCopyDelayMs==50);
 ck("const wear wait 3000/200",kCopyWearWaitMs==3000&&kCopyWearPollMs==200);
 ck("copy item status",copyItemStatus("Hat")=="Copied Hat to inventory");
 ck("remove title",removeConfirmTitle()=="Remove from Object?");
 ck("remove text",removeConfirmText("Hat")=="Remove \"Hat\" from this object's contents? This cannot be undone for no-copy items.");
 ck("removed status",removedStatus("Hat")=="Removed Hat");
 ck("const min target 48",kMinTargetDp==48);
 /* inventory refresh / rez */
 {auto d=inventoryRefresh(0,0,true);ck("refresh loaded skip",!d.fetch&&!d.forced&&d.lastHandledNonce==0);}
 {auto d=inventoryRefresh(0,0,false);ck("refresh unloaded fetch",d.fetch&&!d.forced);}
 {auto d=inventoryRefresh(1,0,true);ck("refresh forced bypass loaded",d.fetch&&d.forced&&d.lastHandledNonce==1);}
 {auto d=inventoryRefresh(1,1,true);ck("refresh forced consumed once",!d.fetch&&!d.forced);}
 ck("refresh button hidden search",!refreshButtonVisible(true)&&refreshButtonVisible(false));
 ck("refresh button enabled",refreshButtonEnabled(false,false));
 ck("refresh button disabled loading",!refreshButtonEnabled(true,false));
 ck("refresh button disabled mutation",!refreshButtonEnabled(false,true));
 ck("rez label",std::string(rezInWorldLabel())=="Rez in World");
 ck("rez support 2m",has(rezInWorldSupport(),"2 m in front"));
 ck("unpack support verifies",has(unpackSupport(),"verifies arrival before cleanup"));
 /* testTag contract */
 ck("test tags count",testTags().size()==19);
 for(auto&t:testTags()) ck("tag "+t,!t.empty());
 /* C ABI */
 {int64_t c=0;ck("cabi const deadline",lp_c463_shop_constant(0,&c)==LP_OK&&c==8000);
  ck("cabi const poll",lp_c463_shop_constant(1,&c)==LP_OK&&c==250);
  ck("cabi const stable",lp_c463_shop_constant(2,&c)==LP_OK&&c==3);
  ck("cabi const oob",lp_c463_shop_constant(99,&c)==LP_INVALID_ARGUMENT);
  const char*s=nullptr;ck("cabi string header",lp_c463_shop_string(0,&s)==LP_OK&&std::string(s)=="include/linkpoint_linux/ShoppingSheets.h");
  int32_t plan=-1;ck("cabi plan",lp_c463_shop_plan(1,1,1,1,1,1,1,1,&plan)==LP_OK&&plan==1);
  ck("cabi plan rejects",lp_c463_shop_plan(1,1,1,0,1,1,1,1,&plan)==LP_OK&&plan==0);
  int32_t v=-1;ck("cabi unaffordable",lp_c463_unaffordable(1,200,250,&v)==LP_OK&&v==1);
  ck("cabi affordable unknown",lp_c463_unaffordable(0,0,250,&v)==LP_OK&&v==0);
  ck("cabi unpack unconfirmed keeps",lp_c463_unpack_outcome(0,3,&v)==LP_OK&&v==1);
  ck("cabi unpack done cleans",lp_c463_unpack_outcome(2,3,&v)==LP_OK&&v==0);}
 {std::string stub=readf("tools/linkpoint_base_stub.cpp");
  ck("stub includes header",has(stub,"linkpoint_linux/ShoppingSheets.h"));
  std::string cm=readf("CMakeLists.txt");
  ck("cmake harness",has(cm,"shopping_sheets_harness"));
  ck("cmake header app source",has(cm,"include/linkpoint_linux/ShoppingSheets.h"));
  std::string hdr=readf("include/linkpoint_linux/ShoppingSheets.h");
  ck("header no hardcoded hex color",!has(hdr,"Color(0x"));
  ck("header credits c461",has(hdr,"cycle-461"));
  std::string doc=readf("docs/C463-SHOPPING-SHEETS-PARAMETERS.md");
  ck("doc D-C463-1",has(doc,"D-C463-1"));ck("doc qt pending",has(doc,"Qt build pending"));
  ck("doc 117B",has(doc,"117B"));}
 /* c619 rez distance + unpack summary */
 ck("c619 verified summary 1/1",verifiedSummary(1,1,"Verified Outfit Box")=="Verified 1 of 1 item in \"Verified Outfit Box\".");
 ck("c619 verified summary 2/3",verifiedSummary(2,3,"Box")=="Verified 2 of 3 items in \"Box\".");
 ck("c619 counts consistent",unpackCountsConsistent(1,1)&&unpackCountsConsistent(2,3));
 ck("c619 counts zero no",!unpackCountsConsistent(0,3));
 ck("c619 counts negative no",!unpackCountsConsistent(-1,1)&&!unpackCountsConsistent(1,-1));
 ck("c619 counts over no",!unpackCountsConsistent(2,1));
 {auto o=unpackOutcome(-1,1,"Box",9);ck("c619 negative keeps box",o.state.kind==UnpackKind::Unconfirmed&&o.keepBoxInWorld&&!o.deleteBox&&!o.fetchDestFolder);}
 {auto o=unpackOutcome(2,1,"Box",9);ck("c619 over keeps box",o.state.kind==UnpackKind::Unconfirmed&&o.keepBoxInWorld&&!o.deleteBox);}
 {auto o=unpackOutcome(1,0,"Box",9);ck("c619 zero copied keeps box",o.state.kind==UnpackKind::Unconfirmed&&!o.deleteBox);}
 {auto o=unpackOutcome(1,1,"Verified Outfit Box",9002);ck("c619 done two strings",o.state.kind==UnpackKind::Done&&o.state.itemName=="Verified Outfit Box"&&o.state.detail==verifiedSummary(1,1,"Verified Outfit Box"));}
 ck("c619 rez distance ok",rezDistanceValid(2.0f)&&rezDistanceValid(0.5f));
 ck("c619 rez distance zero no",!rezDistanceValid(0.0f));
 ck("c619 rez distance negative no",!rezDistanceValid(-2.0f));
 ck("c619 rez distance nan no",!rezDistanceValid(std::numeric_limits<float>::quiet_NaN()));
 ck("c619 rez distance inf no",!rezDistanceValid(std::numeric_limits<float>::infinity()));
 ck("c619 rez request default distance",RezRequest{"item"}.distanceMetres==float(kRezInWorldFrontMetres)&&rezRequestValid(RezRequest{"item"}));
 ck("c619 rez request empty id no",!rezRequestValid(RezRequest{"",2.0f}));
 ck("c619 rezUnpackOk",rezUnpackOk());
 ck("c619 abi rez at not linked",lp_inventory_rez_item_at("item",2.0f)==LP_NOT_LINKED);
 ck("c619 abi rez at bad distance",lp_inventory_rez_item_at("item",0.0f)==LP_INVALID_ARGUMENT&&lp_inventory_rez_item_at("item",-1.0f)==LP_INVALID_ARGUMENT);
 ck("c619 abi rez at bad id",lp_inventory_rez_item_at(nullptr,2.0f)==LP_INVALID_ARGUMENT&&lp_inventory_rez_item_at("",2.0f)==LP_INVALID_ARGUMENT);
 {int64_t cv=-1;ck("c619 abi constant",lp_c619_rezunpack_constant(1,&cv)==LP_OK&&cv==619);}
 {const char*sv=nullptr;ck("c619 abi string",lp_c619_rezunpack_string(3,&sv)==LP_OK&&std::string(sv)=="lp_inventory_rez_item_at");}
 {int32_t dv=-1;ck("c619 abi decision0",lp_c619_rezunpack_decision(0,&dv)==LP_OK&&dv==1);}
 {int32_t dv=-1;ck("c619 abi decision1",lp_c619_rezunpack_decision(1,&dv)==LP_OK&&dv==1);}
 {int32_t dv=-1;ck("c619 abi decision2",lp_c619_rezunpack_decision(2,&dv)==LP_OK&&dv==1);}
 {int32_t dv=-1;ck("c619 abi decision3",lp_c619_rezunpack_decision(3,&dv)==LP_OK&&dv==1);}
 {int32_t pv=-1;ck("c619 abi plan",lp_c619_rezunpack_plan(1,1,1,1,1,1,1,1,0,0,&pv)==LP_OK&&pv==1);}
 {std::string doc=readf("docs/C619-REZ-DISTANCE-UNPACK-SUMMARY-PARAMETERS.md");
  ck("c619 doc D-C619-1",has(doc,"D-C619-1"));ck("c619 doc qt pending",has(doc,"Qt build pending"));}
 /* c624 unpack deadline from timing config */
 {UnpackTimingConfig c;ck("c624 config default deadline",c.verifyDeadlineMs==8000&&c.effectiveDeadlineMs()==8000);}
 {UnpackTimingConfig c;UnpackVerificationTracker t(3,c);ck("c624 tracker default",t.deadlineMs==8000&&!t.deadlineWasRefused);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=1000;UnpackVerificationTracker t(3,c);ck("c624 tracker configured",t.deadlineMs==1000);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=1000;UnpackVerificationTracker t(3,c);ck("c624 before deadline continue",t.tick(999,0)==VerifyStep::Continue);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=1000;UnpackVerificationTracker t(3,c);ck("c624 at deadline stops",t.tick(1000,1)==VerifyStep::Deadline);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=1000;UnpackVerificationTracker t(3,c);c.verifyDeadlineMs=99999;ck("c624 snapshot ignores later config",t.deadlineMs==1000&&t.tick(1000,0)==VerifyStep::Deadline);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=0;UnpackVerificationTracker t(3,c);ck("c624 zero deadline refused",t.deadlineWasRefused&&t.deadlineMs==8000);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=-5;UnpackVerificationTracker t(3,c);ck("c624 negative deadline refused",t.deadlineWasRefused&&t.tick(0,0)==VerifyStep::Continue);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=1000;UnpackVerificationTracker t(3,c);ck("c624 negative elapsed clamps",t.tick(-500,0)==VerifyStep::Continue);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=1000;UnpackVerificationTracker t(3,c);ck("c624 complete before deadline",t.tick(500,3)==VerifyStep::Complete);}
 {UnpackTimingConfig c;c.verifyDeadlineMs=100000;UnpackVerificationTracker t(3,c);t.tick(0,1);t.tick(250,1);t.tick(500,1);ck("c624 stable partial via tracker",t.tick(750,1)==VerifyStep::StablePartial);}
 ck("c624 unpackDeadlineOk",unpackDeadlineOk());
 {int64_t cv=-1;ck("c624 abi constant",lp_c624_deadlineorphan_constant(1,&cv)==LP_OK&&cv==624);}
 {int64_t cv=-1;ck("c624 abi deadline const",lp_c624_deadlineorphan_constant(2,&cv)==LP_OK&&cv==8000);}
 {const char*sv=nullptr;ck("c624 abi string",lp_c624_deadlineorphan_string(3,&sv)==LP_OK&&std::string(sv)=="reconcileOrphans");}
 {int32_t dv=-1;ck("c624 abi decision0",lp_c624_deadlineorphan_decision(0,&dv)==LP_OK&&dv==1);}
 {int32_t dv=-1;ck("c624 abi decision1",lp_c624_deadlineorphan_decision(1,&dv)==LP_OK&&dv==1);}
 {int32_t dv=-1;ck("c624 abi decision2",lp_c624_deadlineorphan_decision(2,&dv)==LP_OK&&dv==1);}
 {int32_t dv=-1;ck("c624 abi decision3",lp_c624_deadlineorphan_decision(3,&dv)==LP_OK&&dv==1);}
 {int32_t pv=-1;ck("c624 abi plan",lp_c624_deadlineorphan_plan(1,1,1,1,1,1,1,1,1,1,&pv)==LP_OK&&pv==1);}
 {std::string doc=readf("docs/C624-UNPACK-DEADLINE-GRID-ORPHAN-PARAMETERS.md");
  ck("c624 doc D-C624-1",has(doc,"D-C624-1"));ck("c624 doc qt pending",has(doc,"Qt build pending"));}
 printf("shopping_sheets_harness: %d [ok], %d [FAIL]\n",ok,fail);
 return fail?1:0;
}
