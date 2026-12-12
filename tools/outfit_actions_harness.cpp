/* outfit_actions_harness — cycle 493 PR #149. */
#include "linkpoint_base.h"
#include "linkpoint_linux/OutfitActions.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace linkpoint::outfit;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){
  checks++;if(got!=want){failures++;
    std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
  else std::printf("[ok] %s\n",n);}
static void cks(const char*n,const std::string&got,
                const char*want){ck(n,got==want?1:0,1);}
int main(){
  ck("pr files",kPrFiles,10);ck("pr add",kPrAdditions,1002);
  ck("pr del",kPrDeletions,186);
  ck("methods",kResultMethods,10);
  ck("kinds",kResultKinds,7);
  ck("new strings",kNewStringKeys,6);
  ck("changed strings",kChangedStringKeys,2);
  ck("removed strings",kRemovedStringKeys,1);
  ck("defects",kDefectCount,12);
  ck("min target",kMinTargetPx,48);
  ck("add flag",kAddFlag,0x80);
  /* typed result + format */
  auto s=success();ck("success kind",(int)s.kind,0);
  ck("success count default",s.itemCount,1);
  ck("success isSuccess",s.isSuccess()?1:0,1);
  ck("success bool",boolDelegate(s)?1:0,1);
  ck("nc isSuccess",notConnected().isSuccess()?1:0,0);
  ck("blocked bool",boolDelegate(blocked("x"))?1:0,0);
  cks("fmt success",format(success(2,"ignored"),"Done"),
      "Done");
  ck("fmt nc contains",
     format(notConnected(),"ok").find("Not connected")!=
     std::string::npos?1:0,1);
  cks("fmt blocked verbatim",
      format(blocked("Locked by RLVa"),"ok"),
      "Locked by RLVa");
  cks("fmt blocked blank",format(blocked("  "),"ok"),
      "Action is restricted by RLVa.");
  ck("fmt mandatory shape",
     format(mandatory(0),"ok").find("Shape")!=
     std::string::npos?1:0,1);
  ck("fmt mandatory no rlva",
     format(mandatory(0),"ok").find("RLVa")==
     std::string::npos?1:0,1);
  cks("fmt mandatory null",format(mandatory(std::nullopt),
      "ok"),"Cannot remove required body part without "
      "a replacement.");
  cks("fmt mandatory skin",format(mandatory(1),"ok"),
      "Cannot remove required Skin without a "
      "replacement.");
  cks("fmt unsupported verbatim",
      format(unsupported(7,"Notecards cannot be worn."),
             "ok"),"Notecards cannot be worn.");
  cks("fmt unsupported blank",
      format(unsupported(7,""),"ok"),
      "This item type cannot be worn, attached, or "
      "rezzed.");
  cks("fmt notworn verbatim",
      format(notWorn("Shirt is not currently worn."),
             "ok"),"Shirt is not currently worn.");
  cks("fmt notworn blank",format(notWorn(""),"ok"),
      "Item is not currently worn.");
  cks("fmt failed verbatim",
      format(failed("Network timeout"),"ok"),
      "Network timeout");
  cks("fmt failed blank",format(failed(" "),"ok"),
      "Outfit action failed.");
  ck("unsupported asset kept",
     unsupported(7).assetType.value_or(-1),7);
  ck("mandatory slot kept",
     mandatory(3).slot.value_or(-1),3);
  /* classification: Android test vectors */
  Item mesh{"m1","f","Cyber Visor Mesh",49,22,0,
            std::string("a1")};
  Item shirt{"s1","f","Bom Shirt",5,18,4,
             std::string("a2")};
  Item meshLink{"l1","f","Cyber Visor Link",24,22,0,
                std::string("m1")};
  Item unloadedMesh{"l2","f","Unloaded Mesh Link",24,22,
                    0,std::string("zz49")};
  Item shirtLink{"l3","f","Bom Shirt Link",24,18,4,
                 std::string("s1")};
  Item unknown{"l4","f","Unknown Link",24,-1,0,
               std::string("zz99")};
  Item object{"o1","f","Box",6,6,0,std::string("a3")};
  Item notecard{"n1","f","Readme",7,7,0,
                std::string("a4")};
  std::vector<Item> inv{mesh,shirt,object,notecard};
  ck("mesh eff",effectiveType(inv,mesh),49);
  ck("mesh attachable",isAttachable(inv,mesh)?1:0,1);
  ck("mesh not wearable",isWearable(inv,mesh)?1:0,0);
  ck("mesh either",isWearableOrAttachable(inv,mesh)?1:0,1);
  ck("loaded link eff",effectiveType(inv,meshLink),49);
  ck("loaded link attachable",
     isAttachable(inv,meshLink)?1:0,1);
  ck("unloaded mesh eff",effectiveType(inv,unloadedMesh),
     49);
  ck("unloaded mesh attachable",
     isAttachable(inv,unloadedMesh)?1:0,1);
  ck("shirt wearable",isWearable(inv,shirt)?1:0,1);
  ck("shirt link wearable",isWearable(inv,shirtLink)?1:0,1);
  ck("object attachable",isAttachable(inv,object)?1:0,1);
  ck("notecard neither",
     isWearableOrAttachable(inv,notecard)?1:0,0);
  ck("unknown eff link",effectiveType(inv,unknown),24);
  ck("unknown neither",
     isWearableOrAttachable(inv,unknown)?1:0,0);
  std::vector<Worn> worn{{4,"s1","a2","Bom Shirt"}};
  auto fw=findWornWearable(inv,shirt,worn);
  ck("find worn direct",fw?1:0,1);
  fw=findWornWearable(inv,shirtLink,worn);
  ck("find worn via link",fw?1:0,1);
  ck("find worn slot",fw?fw->slot:-1,4);
  ck("find worn mesh null",
     findWornWearable(inv,mesh,worn)?1:0,0);
  /* encode */
  ck("enc 0 add",encodeAttachmentPoint(0,true),0x80);
  ck("enc 0 replace",encodeAttachmentPoint(0,false),0);
  ck("enc 2 add",encodeAttachmentPoint(2,true),0x82);
  ck("enc 2 replace",encodeAttachmentPoint(2,false),2);
  ck("enc masks flag",encodeAttachmentPoint(0x82,false),2);
  ck("enc masks high",encodeAttachmentPoint(0x1FF,true),
     0xFF);
  ck("base decode",attachmentBase(0x82),2);
  ck("add decode",attachmentAdd(0x82)?1:0,1);
  ck("replace decode",attachmentAdd(2)?1:0,0);
  /* connected gate */
  ck("connected both",connectedForAction(true,true)?1:0,1);
  ck("connected no circuit",
     connectedForAction(true,false)?1:0,0);
  ck("connected no state",
     connectedForAction(false,true)?1:0,0);
  /* wear outcomes */
  WearInput w;w.name="Shirt";w.slot=4;w.slotLabel="Shirt";
  w.maxWorn=60;
  ck("wear ok",(int)wearOutcome(w).result.kind,0);
  cks("wear detail",wearOutcome(w).result.detail,
      "Wearing Shirt (Shirt)");
  w.connected=false;
  auto o=wearOutcome(w);
  ck("wear nc",(int)o.result.kind,1);
  ck("wear nc notice",o.noticeError?1:0,1);
  cks("wear nc notice text",o.notice,
      "Not connected to Second Life");
  w.connected=true;w.needsFetch=true;w.rlvaCanAdd=false;
  ck("wear fetch rlva",(int)wearOutcome(w).result.kind,2);
  w.rlvaCanAdd=true;w.hasFetchCap=true;
  o=wearOutcome(w);
  ck("wear fetch success-early",(int)o.result.kind,0);
  ck("wear fetch async",o.asyncFetch?1:0,1);
  ck("wear fetch count",o.result.itemCount,1);
  w.hasFetchCap=false;o=wearOutcome(w);
  ck("wear fetch nocap failed",(int)o.result.kind,6);
  ck("wear fetch nocap request",o.requestWearables?1:0,1);
  w.needsFetch=false;w.slot=std::nullopt;
  w.resolvedAssetType=49;w.replace=false;
  o=wearOutcome(w);
  ck("wear mesh routes attach",o.routeAttach?1:0,1);
  ck("wear mesh add wire",o.wirePt,0x80);
  w.replace=true;ck("wear mesh replace wire",
                    wearOutcome(w).wirePt,0);
  w.resolvedAssetType=7;o=wearOutcome(w);
  ck("wear notecard unsupported",(int)o.result.kind,4);
  ck("wear unsupported asset",
     o.result.assetType.value_or(-1),7);
  w.slot=4;w.rlvaLayerOk=false;
  ck("wear rlva layer",(int)wearOutcome(w).result.kind,2);
  w.rlvaLayerOk=true;w.hasAsset=false;
  ck("wear no asset",(int)wearOutcome(w).result.kind,6);
  w.hasAsset=true;w.wearablesSynced=false;
  o=wearOutcome(w);
  ck("wear unsynced",(int)o.result.kind,6);
  ck("wear unsynced request",o.requestWearables?1:0,1);
  w.wearablesSynced=true;w.currentTotal=60;
  ck("wear over max",(int)wearOutcome(w).result.kind,6);
  w.alreadyInSlot=true;
  ck("wear already in slot ok",
     (int)wearOutcome(w).result.kind,0);
  ck("effective replace body",effectiveReplace(false,0)?1:0,1);
  ck("effective replace shirt",
     effectiveReplace(false,4)?1:0,0);
  ck("effective replace explicit",
     effectiveReplace(true,4)?1:0,1);
  /* take off slot */
  o=takeOffSlotOutcome(true,0,true,true,1,"Shape");
  ck("takeoff shape mandatory",(int)o.result.kind,3);
  ck("takeoff shape slot",o.result.slot.value_or(-1),0);
  o=takeOffSlotOutcome(true,4,false,false,1,"Shirt");
  ck("takeoff rlva",(int)o.result.kind,2);
  cks("takeoff rlva msg",o.result.detail,
      "Removing Shirt is restricted by RLVa");
  o=takeOffSlotOutcome(true,4,false,true,0,"Shirt");
  ck("takeoff notworn",(int)o.result.kind,5);
  cks("takeoff notworn msg",o.result.detail,
      "Shirt is not currently worn.");
  o=takeOffSlotOutcome(true,4,false,true,3,"Shirt");
  ck("takeoff ok count",o.result.itemCount,3);
  ck("takeoff nc",
     (int)takeOffSlotOutcome(false,4,false,true,1,
                             "Shirt").result.kind,1);
  /* take off item */
  TakeOffItemInput t;t.matchedWorn=true;t.slot=4;
  t.label="Shirt";t.name="Bom Shirt";
  o=takeOffItemOutcome(t);
  ck("takeoff item ok",(int)o.result.kind,0);
  cks("takeoff item detail",o.result.detail,
      "Took off Bom Shirt");
  t.isBodyPart=true;t.slot=0;t.label="Shape";
  ck("takeoff item mandatory",
     (int)takeOffItemOutcome(t).result.kind,3);
  t=TakeOffItemInput{};t.cofFallback=true;
  t.cofSlot=4;t.label="Shirt";
  ck("takeoff cof ok",(int)takeOffItemOutcome(t).result.kind,0);
  t.cofBodyPart=true;
  ck("takeoff cof mandatory",
     (int)takeOffItemOutcome(t).result.kind,3);
  t=TakeOffItemInput{};
  ck("takeoff item notworn",
     (int)takeOffItemOutcome(t).result.kind,5);
  /* routing */
  ck("route mandatory",(int)takeOffOrDetachRoute(
       true,true,success(),false),0);
  ck("route detach",(int)takeOffOrDetachRoute(
       false,false,success(),false),3);
  ck("route primary ok",(int)takeOffOrDetachRoute(
       false,true,success(),false),1);
  ck("route retry notworn",(int)takeOffOrDetachRoute(
       false,true,notWorn(),false),2);
  ck("route same id no retry",(int)takeOffOrDetachRoute(
       false,true,notWorn(),true),1);
  ck("route blocked no retry",(int)takeOffOrDetachRoute(
       false,true,blocked(),false),1);
  /* folder */
  FolderInput fi;fi.folderName="Party";fi.totalApplied=5;
  o=wearFolderOutcome(fi);
  ck("folder ok",(int)o.result.kind,0);
  ck("folder count",o.result.itemCount,5);
  cks("folder detail",o.result.detail,
      "Applied outfit \"Party\"");
  fi.connected=false;
  ck("folder nc",(int)wearFolderOutcome(fi).result.kind,1);
  fi.connected=true;fi.replace=true;fi.rlvaCanModify=false;
  ck("folder replace rlva modify",
     (int)wearFolderOutcome(fi).result.kind,2);
  fi.replace=false;fi.rlvaCanAdd=false;
  ck("folder add rlva add",
     (int)wearFolderOutcome(fi).result.kind,2);
  fi.rlvaCanModify=true;fi.rlvaCanAdd=true;
  fi.loadError=std::string("boom");o=wearFolderOutcome(fi);
  ck("folder load failed",(int)o.result.kind,6);
  ck("folder load notice",o.noticeError?1:0,1);
  fi.loadError=std::nullopt;fi.folderEmpty=true;
  o=wearFolderOutcome(fi);
  ck("folder empty failed",(int)o.result.kind,6);
  ck("folder empty no notice",o.noticeError?1:0,0);
  fi.folderEmpty=false;fi.wearablesSynced=false;
  ck("folder unsynced",(int)wearFolderOutcome(fi).result.kind,6);
  fi.wearablesSynced=true;fi.totalApplied=0;
  fi.rlvaBlockedCount=2;
  ck("folder all blocked",(int)wearFolderOutcome(fi).result.kind,2);
  fi.rlvaBlockedCount=0;o=wearFolderOutcome(fi);
  ck("folder zero success defect",(int)o.result.kind,0);
  ck("folder zero count",o.result.itemCount,0);
  /* attach */
  AttachInput a;a.effType=49;a.name="Visor";
  a.attachmentPt=2|0x80;
  o=attachOutcome(a);
  ck("attach add ok",(int)o.result.kind,0);
  ck("attach add wire",o.wirePt,0x82);
  a.attachmentPt=2;o=attachOutcome(a);
  ck("attach replace wire",o.wirePt,2);
  a.add=true;o=attachOutcome(a);
  ck("attach explicit add wire",o.wirePt,0x82);
  a.add=false;a.attachmentPt=0x82;o=attachOutcome(a);
  ck("attach explicit replace strips",o.wirePt,2);
  a=AttachInput{};a.effType=5;a.name="Shirt";
  o=attachOutcome(a);
  ck("attach clothing routes wear",o.routeWear?1:0,1);
  a.effType=7;o=attachOutcome(a);
  ck("attach notecard unsupported",(int)o.result.kind,4);
  a.effType=6;a.add=true;a.rlvaCanAdd=false;
  ck("attach rlva add",(int)attachOutcome(a).result.kind,2);
  a.add=false;a.rlvaCanAdd=true;a.rlvaCanDetach=false;
  ck("attach rlva replace detach",
     (int)attachOutcome(a).result.kind,2);
  a.connected=false;
  ck("attach nc",(int)attachOutcome(a).result.kind,1);
  /* detach */
  cks("detach target cof",
      detachTargetId(std::string("x"),std::string("y"),
                     "z"),"x");
  cks("detach target found",
      detachTargetId(std::nullopt,std::string("y"),"z"),
      "y");
  cks("detach target self",
      detachTargetId(std::nullopt,std::nullopt,"z"),"z");
  o=detachOutcome(true,true,true,"");
  ck("detach worn routes",o.routeTakeOff?1:0,1);
  o=detachOutcome(true,false,false,"Locked");
  ck("detach rlva",(int)o.result.kind,2);
  cks("detach rlva detail",o.result.detail,"Locked");
  o=detachOutcome(true,false,true,"");
  ck("detach ok",(int)o.result.kind,0);
  cks("detach detail",o.result.detail,"Detached attachment");
  ck("detach nc",(int)detachOutcome(false,false,true,"")
     .result.kind,1);
  /* rez */
  o=rezOutcome(true,49,false,"Visor","Visor");
  ck("rez mesh ok",(int)o.result.kind,0);
  o=rezOutcome(true,7,false,"Readme","Readme");
  ck("rez notecard unsupported",(int)o.result.kind,4);
  o=rezOutcome(true,49,true,"Visor Link","Visor Link");
  ck("rez unresolved link failed",(int)o.result.kind,6);
  ck("rez nc",(int)rezOutcome(false,49,false,"V","V")
     .result.kind,1);
  /* folder admin */
  o=folderAdminOutcome(true,false,false,std::nullopt);
  cks("rename detail",o.result.detail,"Renamed folder");
  o=folderAdminOutcome(true,true,false,std::nullopt);
  cks("delete detail",o.result.detail,"Deleted folder");
  o=folderAdminOutcome(true,false,true,std::nullopt);
  ck("admin cancel rethrow",o.rethrowCancel?1:0,1);
  o=folderAdminOutcome(true,true,false,
                       std::string("denied"));
  ck("admin error failed",(int)o.result.kind,6);
  ck("admin nc",(int)folderAdminOutcome(false,false,false,
     std::nullopt).result.kind,1);
  /* UI */
  cks("chip replace",folderChipLabel(true,3),"Replace (3)");
  cks("chip add",folderChipLabel(false,3),"Add (3)");
  cks("folder notice wearing",
      folderNotice(true,success(1),"Party"),
      "Wearing 1 outfit item from \"Party\".");
  cks("folder notice added plural",
      folderNotice(false,success(4),"Party"),
      "Added 4 outfit items from \"Party\".");
  cks("folder notice empty",
      folderNotice(true,success(0),"Party"),
      "No wearable or attachable items found in "
      "\"Party\".");
  cks("folder notice nc",
      folderNotice(true,notConnected(),"Party"),
      "Not connected to Second Life. Connect first to "
      "make outfit changes.");
  cks("attach notice add",
      attachNotice(true,success(),"Visor","Skull"),
      "Added Visor to Skull.");
  cks("attach notice replace",
      attachNotice(false,success(),"Visor","Skull"),
      "Attached Visor to Skull.");
  ck("picker add desc",
     std::string(pickerModeDescription(true)).find(
       "alongside")!=std::string::npos?1:0,1);
  ck("picker replace desc",
     std::string(pickerModeDescription(false)).find(
       "Replaces")!=std::string::npos?1:0,1);
  PickerPlan pp;
  ck("picker add default",pp.addDefault?1:0,1);
  ck("picker row px",pp.minRowPx,48);
  ck("picker list h",pp.listHeightDp,300);
  ck("picker cancel only",pp.cancelOnly?1:0,1);
  cks("exec typed",executeWearMessage(true,"Party",
      LegacyKind::Typed,success()),"Wearing Party");
  cks("exec typed blocked",executeWearMessage(false,
      "Party",LegacyKind::Typed,blocked("Locked")),
      "Locked");
  cks("exec legacy true",executeWearMessage(false,
      "Party",LegacyKind::True,failed("x")),"Added Party");
  cks("exec legacy false",executeWearMessage(true,
      "Party",LegacyKind::False,success()),
      "Blocked by RLVa");
  cks("exec other",executeWearMessage(true,"Party",
      LegacyKind::Other,success()),
      "Could not wear Party");
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)?1:0,1);
  ck("plan missing",planOk(1,1,1,1,1,1,1,1,1,0)?1:0,0);
  /* C ABI */
  int64_t v=0;const char*str=nullptr;int32_t out=0;
  ck("abi const",lp_c493_outfit_constant(0,&v),LP_OK);
  ck("abi const files",(long long)v,10);
  ck("abi const oob",lp_c493_outfit_constant(99,&v),
     LP_INVALID_ARGUMENT);
  ck("abi string",lp_c493_outfit_string(1,&str),LP_OK);
  cks("abi harness name",str?str:"","outfit_actions_harness");
  ck("abi encode",lp_c493_outfit_encode(2,1,&out),LP_OK);
  ck("abi encode val",out,0x82);
  ck("abi classify",lp_c493_outfit_classify(49,&out),LP_OK);
  ck("abi classify mesh",out,2);
  ck("abi plan",lp_c493_outfit_plan(1,1,1,1,1,1,1,1,1,1,
     &out),LP_OK);
  ck("abi plan ok",out,1);
  std::printf("%d checks, %d failures\n",checks,failures);
  return failures?1:0;
}
