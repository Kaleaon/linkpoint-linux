#include "linkpoint_linux/CofTrashGuards.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
int main(){
  using namespace linkpoint::coftrash;
  ck("cycle",kCycle,579);ck("pr",kPr,609);ck("decisions",kDecisions,8);
  ck("ft trash",kFtTrash,14);ck("ft cof",kFtCurrentOutfit,46);
  ck("at link folder",kAtLinkFolder,25);ck("min px",kLinuxMinPx,36);
  /* D1 identity */
  ck("cof by type",isCurrentOutfitFolder(46,false,false),1);
  ck("cof by id",isCurrentOutfitFolder(-1,true,false),1);
  ck("cof subtree",isCurrentOutfitFolder(-1,false,true),1);
  ck("plain folder",isCurrentOutfitFolder(-1,false,false),0);
  ck("trash not cof",isCurrentOutfitFolder(14,false,false),0);
  ck("item in cof",isItemInCurrentOutfit(true),1);
  ck("item plain",isItemInCurrentOutfit(false),0);
  ck("trash by type",isTrashFolder(14,false,false),1);
  ck("trash subtree",isTrashFolder(-1,false,true),1);
  ck("cof not trash",isTrashFolder(46,false,false),0);
  /* D2 folder caps: COF */
  {auto c=folderCaps(false,false,false,true,true,false,false);
   ck("cof folder no subfolder",c.canCreateSubfolder,0);
   ck("cof folder no rename",c.canRename,0);
   ck("cof folder no move",c.canMove,0);
   ck("cof folder no copy",c.canCopy,0);
   ck("cof folder no link",c.canCreateLink,0);
   ck("cof folder no restore",c.canRestoreFromTrash,0);
   ck("cof folder no trash",c.canMoveToTrash,0);
   ck("cof folder no delete",c.canDeletePermanentlyWithConfirm,0);
   ck("cof folder no empty",c.canEmptyTrashWithConfirm,0);
   ck("cof folder no share",c.canShare,0);
   ck("cof folder no nocopy confirm",c.requiresNoCopyTransferConfirm,0);
   ck("cof folder properties",c.canViewProperties,1);}
  {auto c=folderCaps(false,false,false,false,true,false,true);
   ck("plain folder subfolder",c.canCreateSubfolder,1);
   ck("plain folder rename",c.canRename,1);
   ck("plain folder move",c.canMove,1);
   ck("plain folder trash",c.canMoveToTrash,1);
   ck("plain folder share",c.canShare,1);
   ck("plain nocopy confirm",c.requiresNoCopyTransferConfirm,1);
   ck("plain folder no delete",c.canDeletePermanentlyWithConfirm,0);}
  {auto c=folderCaps(false,true,false,false,true,false,false);
   ck("trash root empty",c.canEmptyTrashWithConfirm,1);
   ck("trash root no subfolder",c.canCreateSubfolder,0);
   ck("trash root no share",c.canShare,0);}
  {auto c=folderCaps(false,false,true,false,true,false,false);
   ck("in-trash restore",c.canRestoreFromTrash,1);
   ck("in-trash delete",c.canDeletePermanentlyWithConfirm,1);}
  ck("share scan plain",shareScanRuns(false,false,false,false),1);
  ck("share scan skipped cof",shareScanRuns(false,false,false,true),0);
  ck("share scan skipped trash",shareScanRuns(false,true,false,false),0);
  ck("share scan skipped protected",shareScanRuns(true,false,false,false),0);
  /* D3 item caps: COF */
  {auto c=itemCaps(false,false,true,false,true,true,true,false);
   ck("cof item no subfolder",c.canCreateSubfolder,0);
   ck("cof item no rename",c.canRename,0);
   ck("cof item no move",c.canMove,0);
   ck("cof item no copy",c.canCopy,0);
   ck("cof item no link",c.canCreateLink,0);
   ck("cof item no restore",c.canRestoreFromTrash,0);
   ck("cof item no trash",c.canMoveToTrash,0);
   ck("cof item no delete",c.canDeletePermanentlyWithConfirm,0);
   ck("cof item no share",c.canShare,0);
   ck("cof item properties",c.canViewProperties,1);
   ck("cof item takeoff kept",c.canTakeOffOrDetach,1);}
  {auto c=itemCaps(false,false,false,false,true,true,true,false);
   ck("plain item rename",c.canRename,1);
   ck("plain item copy",c.canCopy,1);
   ck("plain item link",c.canCreateLink,1);
   ck("plain item share",c.canShare,1);
   ck("plain item use",c.canUseItemActions,1);}
  {auto c=itemCaps(true,true,false,false,true,true,true,true);
   ck("trashed item no use",c.canUseItemActions,0);
   ck("trashed item restore",c.canRestoreFromTrash,1);
   ck("trashed item delete",c.canDeletePermanentlyWithConfirm,1);
   ck("trashed item properties",c.canViewProperties,1);
   ck("trashed item no copy",c.canCopy,0);}
  {auto c=itemCaps(false,true,false,true,true,true,true,false);
   ck("link to trashed no use",c.canUseItemActions,0);
   ck("link itself not trashed restore",c.canRestoreFromTrash,0);}
  {auto c=itemCaps(false,false,false,true,true,true,true,false);
   ck("link to live use",c.canUseItemActions,1);
   ck("link no share",c.canShare,0);}
  /* D4 bulk + toolbar */
  ck("bulk cof protected",protectedForBulkDelete(false,true,false,false,-1,false),1);
  ck("bulk trash protected",protectedForBulkDelete(false,false,false,false,14,false),1);
  ck("bulk root protected",protectedForBulkDelete(false,false,true,false,-1,false),1);
  ck("bulk plain free",protectedForBulkDelete(false,false,false,false,-1,false),0);
  ck("bulk all allowed",bulkEnabled(3,3),1);
  ck("bulk one guarded",bulkEnabled(3,2),0);
  ck("bulk empty",bulkEnabled(0,0),0);
  ck("toolbar plain",toolbarCreationVisible(false,false,false,false),1);
  ck("toolbar cof hidden",toolbarCreationVisible(false,false,false,true),0);
  ck("toolbar trash hidden",toolbarCreationVisible(false,false,true,false),0);
  ck("toolbar search hidden",toolbarCreationVisible(true,false,false,false),0);
  ck("toolbar recent hidden",toolbarCreationVisible(false,true,false,false),0);
  ck("banner plain",outfitBannerVisible(2,false,false),1);
  ck("banner cof hidden",outfitBannerVisible(2,false,true),0);
  ck("banner trash hidden",outfitBannerVisible(2,true,false),0);
  ck("banner none hidden",outfitBannerVisible(0,false,false),0);
  /* D5 COF sync */
  ck("base plain kept",effectiveBaseOutfitFolder(true,false,false),1);
  ck("base cof dropped",effectiveBaseOutfitFolder(true,true,false),0);
  ck("base in cof dropped",effectiveBaseOutfitFolder(true,false,true),0);
  ck("no base",effectiveBaseOutfitFolder(false,false,false),0);
  ck("sweep plain",staleLinkFolderSweep(true,false,false),1);
  ck("sweep not on cof base",staleLinkFolderSweep(true,true,false),0);
  ck("link folder plain",createLinkFolderEntry(true,false,false),1);
  ck("no self link folder",createLinkFolderEntry(true,false,true),0);
  /* D6 session guards */
  for(int i=0;i<12;++i)
    ck("raw rejected in cof",rawActionRejected((RawAction)i,true),1);
  ck("takeoff allowed",rawActionRejected(RawAction::TakeOff,true),0);
  ck("detach allowed",rawActionRejected(RawAction::Detach,true),0);
  ck("properties allowed",rawActionRejected(RawAction::Properties,true),0);
  ck("raw plain allowed",rawActionRejected(RawAction::DeleteItem,false),0);
  ck("reject before wire",rejectBeforeWire(RawAction::ShareItem,true),1);
  cks("key create inside",rawRejectKey(RawAction::CreateFolderInside),
      "cof_cannot_create_folders_inside");
  cks("key trash item",rawRejectKey(RawAction::TrashItem),
      "cof_item_cannot_trash");
  cks("key share",rawRejectKey(RawAction::ShareItem),"cof_item_cannot_share");
  cks("key takeoff empty",rawRejectKey(RawAction::TakeOff),"");
  ck("move dest plain",eligibleMoveTarget(false,false),1);
  ck("move dest cof",eligibleMoveTarget(true,false),0);
  ck("move dest trash",eligibleMoveTarget(false,true),0);
  ck("wear cof rejected",(long long)wearOutfitReject(true,false,-1,false),
     (long long)WearReject::CurrentOutfit);
  ck("wear cof subtree",(long long)wearOutfitReject(false,true,-1,false),
     (long long)WearReject::CurrentOutfit);
  ck("wear trash rejected",(long long)wearOutfitReject(false,false,14,false),
     (long long)WearReject::Trash);
  ck("wear in trash",(long long)wearOutfitReject(false,false,-1,true),
     (long long)WearReject::Trash);
  ck("wear plain ok",(long long)wearOutfitReject(false,false,-1,false),
     (long long)WearReject::None);
  cks("wear cof key",wearRejectKey(WearReject::CurrentOutfit),
      "cof_cannot_wear_as_outfit");
  cks("wear trash key",wearRejectKey(WearReject::Trash),
      "trash_cannot_wear_as_outfit");
  /* D7 Linux expression */
  cks("object name",actionObjectName("delete"),"inventory_action_delete");
  ck("present disabled",actionPresentButDisabled(true),1);
  ck("shortcut noop reason",shortcutNoOpsWithReason(true),1);
  ck("disabled skipped tab",disabledInTabOrder(true),0);
  ck("enabled in tab",disabledInTabOrder(false),1);
  ck("xdg not world trash",xdgTrashIsWorldTrash(),0);
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan not ok",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  {int64_t v=0;ck("abi const rc",lp_c579_coftrash_constant(0,&v),LP_OK);
   ck("abi const cycle",v,579);
   ck("abi const bad",lp_c579_coftrash_constant(99,&v)!=LP_OK,1);
   ck("abi const null",lp_c579_coftrash_constant(0,nullptr)!=LP_OK,1);}
  {const char*s=nullptr;ck("abi str rc",lp_c579_coftrash_string(1,&s),LP_OK);
   cks("abi str harness",s?s:"","cof_trash_guards_harness");}
  for(int k=0;k<4;++k){int32_t o=0;
    ck("abi decision rc",lp_c579_coftrash_decision(k,&o),LP_OK);
    ck("abi decision true",o,1);}
  {int32_t o=0;ck("abi plan rc",
     lp_c579_coftrash_plan(1,1,1,1,1,1,1,1,1,1,&o),LP_OK);
   ck("abi plan true",o,1);}
  std::printf("cof_trash_guards: %d ok, %d fail\n",ok,bad);
  return bad?1:0;
}
