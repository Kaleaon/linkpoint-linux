#pragma once
/* OutfitActions — mirror cycle 493 (Linux): Android
 * PR #149 "Unify link-aware outfit actions with typed
 * session results" (merge bc68a81bfa829d4cb06cd6b3ecc7
 * 2247fec2cce3, head 10243d55, base 5bdff57c, 10 files
 * +1002/-186). Exact via PAT gh.py GH_LIMIT=1000000
 * pulls/149 + files (all patches read).
 * Credits: c476 WearableLinkFetch (link/effective-type
 * resolution reused below, not re-derived), c456 RLVa,
 * c422 COF sync, c479/c486 appearance, c473 inventory.
 * Qt-free contract; Qt6 wiring PENDING (labelled) — no
 * outfit/inventory dock surface exists in src/ yet.
 * Linux params (TRANSLATE, never copy touch sheet):
 * QDockWidget inventory/outfits + QTreeView rows,
 * context menus + keyboard shortcuts, QDialog picker
 * with QRadioButton Add/Replace + QListWidget points,
 * status-bar/QStatusBar notices (not modal), AT-SPI
 * names/roles, multi-window (one session model),
 * worker-thread folder load, focus cleanup on close.
 * Never invent protocol behaviour. */
#include "linkpoint_linux/WearableLinkFetch.h"
#include <cctype>
#include <optional>
#include <string>
#include <vector>
namespace linkpoint::outfit {
inline constexpr int kPrFiles=10,kPrAdditions=1002;
inline constexpr int kPrDeletions=186;
inline constexpr int kAssetClothing=5,kAssetObject=6;
inline constexpr int kAssetBodyPart=13,kAssetLink=24;
inline constexpr int kAssetMesh=49,kAddFlag=0x80;
inline constexpr int kMinTargetPx=48; /* Android dp */
inline constexpr int kResultMethods=10,kResultKinds=7;
inline constexpr int kNewStringKeys=6;
inline constexpr int kChangedStringKeys=2;
inline constexpr int kRemovedStringKeys=1;
inline const char* kNotConnectedNotice=
  "Not connected to Second Life";
inline const char* kRlvaNotice=
  "Outfit changes are restricted by RLVa";
inline const char* kSyncingNotice=
  "Syncing current wearables from server; "
  "try again in a moment";
using Item=wearlink::Item;
using Worn=wearlink::Worn;
/* D-C493-1 typed result (Models.kt exact): sealed
 * OutfitActionResult replaces WearOutfitResult
 * (Applied/BlockedByRlva/Failed). Success carries
 * itemCount (default 1) + optional detail; the six
 * failure kinds distinguish not-connected, RLVa,
 * mandatory body part, unsupported, not-worn, failed.
 * isSuccess == (kind == Success) only. */
enum class Kind{Success,NotConnected,BlockedByRlva,
  MandatoryBodyPart,UnsupportedItem,NotWorn,Failed};
struct Result{
  Kind kind=Kind::Failed;int itemCount=0;
  std::optional<int> assetType,slot;
  std::string detail; /* reason/detail, may be empty */
  bool isSuccess()const{return kind==Kind::Success;}
};
inline Result success(int count=1,
    const std::string&detail=""){
  return {Kind::Success,count,std::nullopt,
          std::nullopt,detail};}
inline Result notConnected(){
  return {Kind::NotConnected,0,std::nullopt,
          std::nullopt,""};}
inline Result blocked(const std::string&reason=""){
  return {Kind::BlockedByRlva,0,std::nullopt,
          std::nullopt,reason};}
inline Result mandatory(std::optional<int>slot){
  return {Kind::MandatoryBodyPart,0,std::nullopt,
          slot,""};}
inline Result unsupported(std::optional<int>asset,
    const std::string&detail=""){
  return {Kind::UnsupportedItem,0,asset,
          std::nullopt,detail};}
inline Result notWorn(const std::string&detail=""){
  return {Kind::NotWorn,0,std::nullopt,
          std::nullopt,detail};}
inline Result failed(const std::string&reason){
  return {Kind::Failed,0,std::nullopt,
          std::nullopt,reason};}
/* Boolean compatibility delegates = result.isSuccess
 * (wear/takeOff/takeOffItem/takeOffOrDetach/folder/
 * attach/detach). NOT delegates: rezInventoryItem
 * still returns position + requireConnected() throws;
 * rename/delete async originals and
 * takeOffWearableItemAsync still throw. */
inline bool boolDelegate(const Result&r){
  return r.isSuccess();}
inline bool isBlank(const std::string&s){
  for(unsigned char c:s)if(!std::isspace(c))
    return false;
  return true;}
inline const char* mandatoryLabel(
    std::optional<int>slot){
  if(!slot)return "body part";
  switch(*slot){case 0:return "Shape";
    case 1:return "Skin";case 2:return "Hair";
    case 3:return "Eyes";default:return "body part";}}
/* formatOutfitActionResult exact: Success -> caller
 * message (detail ignored); blank reason/detail ->
 * per-kind fallback; non-blank passes verbatim. */
inline std::string format(const Result&r,
    const std::string&successMessage){
  switch(r.kind){
    case Kind::Success:return successMessage;
    case Kind::NotConnected:return
      "Not connected to Second Life. Connect first "
      "to make outfit changes.";
    case Kind::BlockedByRlva:return
      isBlank(r.detail)?"Action is restricted by RLVa."
                       :r.detail;
    case Kind::MandatoryBodyPart:return
      std::string("Cannot remove required ")+
      mandatoryLabel(r.slot)+
      " without a replacement.";
    case Kind::UnsupportedItem:return
      isBlank(r.detail)?
      "This item type cannot be worn, attached, "
      "or rezzed.":r.detail;
    case Kind::NotWorn:return isBlank(r.detail)?
      "Item is not currently worn.":r.detail;
    case Kind::Failed:return isBlank(r.detail)?
      "Outfit action failed.":r.detail;}
  return "Outfit action failed.";}
/* D-C493-2 link-aware classification (split of the
 * pre-existing isWearableOrAttachable, which already
 * included mesh 49 — PR body overstates that part).
 * Effective type via c476: loaded AT_LINK target,
 * else invType inference (22->49 mesh, 18->5/13,
 * 6/17->6 object, unknown->24 link). */
inline int effectiveType(const std::vector<Item>&inv,
    const Item&item){
  return wearlink::effectiveAssetType(inv,item);}
inline bool isWearable(const std::vector<Item>&inv,
    const Item&item){
  int e=effectiveType(inv,item);
  return e==kAssetClothing||e==kAssetBodyPart;}
inline bool isAttachable(const std::vector<Item>&inv,
    const Item&item){
  int e=effectiveType(inv,item);
  return e==kAssetObject||e==kAssetMesh;}
inline bool isWearableOrAttachable(
    const std::vector<Item>&inv,const Item&item){
  return isWearable(inv,item)||
         isAttachable(inv,item);}
/* findWornWearable: first worn entry (map-flatten
 * order) whose itemId == linkTargetId OR item.id. */
inline std::optional<Worn> findWornWearable(
    const std::vector<Item>&inv,const Item&item,
    const std::vector<Worn>&worn){
  std::string target=wearlink::linkTargetId(inv,item);
  for(auto&w:worn)
    if(w.itemId==target||w.itemId==item.id)return w;
  return std::nullopt;}
/* encodeAttachmentPoint exact: base masked 0x7F,
 * Add sets 0x80 (stack), Replace plain. */
inline int encodeAttachmentPoint(int pt,bool add){
  int base=pt&0x7F;
  return add?base|kAddFlag:base;}
inline int attachmentBase(int wire){return wire&0x7F;}
inline bool attachmentAdd(int wire){
  return (wire&kAddFlag)!=0;}
/* D-C493-3 session gates. Connected ==
 * state CONNECTED && circuit != null; every one of
 * the 10 *Result methods returns NotConnected +
 * error notice instead of throwing. Outcome carries
 * side-effect flags for the shell/base to perform. */
enum class Action{Wear,TakeOffSlot,TakeOffItem,
  TakeOffOrDetach,WearFolder,Attach,Detach,Rez,
  RenameFolder,DeleteFolder};
inline bool connectedForAction(bool stateConnected,
    bool circuitPresent){
  return stateConnected&&circuitPresent;}
struct Outcome{
  Result result;bool noticeError=false;
  std::string notice;bool requestWearables=false;
  bool asyncFetch=false;bool routeAttach=false;
  bool routeWear=false;bool routeDetach=false;
  bool routeTakeOff=false;int wirePt=0;
  bool rethrowCancel=false;};
inline Outcome outcome(Result r){
  Outcome o;o.result=r;return o;}
inline Outcome notConnectedOutcome(){
  Outcome o=outcome(notConnected());
  o.noticeError=true;o.notice=kNotConnectedNotice;
  return o;}
inline Outcome blockedOutcome(
    const std::string&msg=kRlvaNotice){
  Outcome o=outcome(blocked(msg));
  o.noticeError=true;o.notice=msg;return o;}
inline bool effectiveReplace(bool replace,int slot){
  return replace||!wearlink::allowsMultipleLayers(slot);}
/* wearItemResult order exact. needsFetch+cap ->
 * Success BEFORE async fetch completes (defect a,
 * Linux UI must show pending, not done). Slotless
 * object/mesh routes attach with add=!replace. */
struct WearInput{
  bool connected=true,needsFetch=false;
  bool rlvaCanAdd=true,hasFetchCap=false;
  std::optional<int>slot;int resolvedAssetType=0;
  bool replace=false,rlvaLayerOk=true;
  bool hasAsset=true,wearablesSynced=true;
  int currentTotal=0,replacedCount=0,maxWorn=0;
  bool alreadyInSlot=false;
  std::string name,slotLabel;};
inline Outcome wearOutcome(const WearInput&in){
  if(!in.connected)return notConnectedOutcome();
  if(in.needsFetch){
    if(!in.rlvaCanAdd)return blockedOutcome();
    if(in.hasFetchCap){
      Outcome o=outcome(success(1,
        "Loading linked item \""+in.name+"\"..."));
      o.asyncFetch=true;return o;}
    std::string msg="Could not load linked item \""+
      in.name+"\"";
    Outcome o=outcome(failed(msg));
    o.noticeError=true;o.notice=msg;
    o.requestWearables=true;return o;}
  if(!in.slot){
    if(in.resolvedAssetType==kAssetObject||
       in.resolvedAssetType==kAssetMesh){
      Outcome o=outcome(success(0));
      o.routeAttach=true;
      o.wirePt=encodeAttachmentPoint(0,!in.replace);
      return o;}
    return outcome(unsupported(in.resolvedAssetType,
      "\""+in.name+"\" cannot be worn or attached."));}
  if(!in.rlvaLayerOk)return blockedOutcome();
  if(!in.hasAsset){
    std::string msg="Could not load linked item \""+
      in.name+"\"";
    Outcome o=outcome(failed(msg));
    o.noticeError=true;o.notice=msg;
    o.requestWearables=true;return o;}
  if(!in.wearablesSynced){
    Outcome o=outcome(failed(kSyncingNotice));
    o.noticeError=true;o.notice=kSyncingNotice;
    o.requestWearables=true;return o;}
  int newTotal=in.currentTotal-in.replacedCount+
    (in.alreadyInSlot?0:1);
  if(in.maxWorn>0&&newTotal>in.maxWorn){
    std::string msg="Cannot wear more than "+
      std::to_string(in.maxWorn)+
      " wearables at once";
    Outcome o=outcome(failed(msg));
    o.noticeError=true;o.notice=msg;return o;}
  return outcome(success(1,"Wearing "+in.name+
    " ("+in.slotLabel+")"));}
/* takeOffWearableResult order: mandatory BEFORE
 * RLVa BEFORE empty(NotWorn); success count = layers
 * removed. */
inline Outcome takeOffSlotOutcome(bool connected,
    int slot,bool isBodyPart,bool rlvaCanRemove,
    int existingCount,const std::string&label){
  if(!connected)return notConnectedOutcome();
  if(isBodyPart){
    Outcome o=outcome(mandatory(slot));
    o.noticeError=true;
    o.notice="Cannot remove required body part ("+
      label+") without a replacement";return o;}
  if(!rlvaCanRemove)return blockedOutcome(
    "Removing "+label+" is restricted by RLVa");
  if(existingCount<=0)return outcome(notWorn(
    label+" is not currently worn."));
  return outcome(success(existingCount,
    "Took off "+std::to_string(existingCount)+" "+
    label+(existingCount==1?" layer":" layers")));}
/* takeOffWearableItemResult: worn match first, else
 * COF-link fallback; both mandatory->RLVa order;
 * neither -> NotWorn. */
struct TakeOffItemInput{
  bool connected=true,matchedWorn=false;
  int slot=-1;bool isBodyPart=false;
  bool rlvaCanRemove=true;std::string label,name;
  bool cofFallback=false,cofBodyPart=false;
  std::optional<int>cofSlot;bool cofRlvaCanRemove=true;};
inline Outcome takeOffItemOutcome(
    const TakeOffItemInput&in){
  if(!in.connected)return notConnectedOutcome();
  if(in.matchedWorn){
    if(in.isBodyPart){
      Outcome o=outcome(mandatory(in.slot));
      o.noticeError=true;
      o.notice="Cannot remove required body part ("+
        in.label+") without a replacement";return o;}
    if(!in.rlvaCanRemove)return blockedOutcome(
      "Removing "+in.label+" is restricted by RLVa");
    return outcome(success(1,"Took off "+
      (isBlank(in.name)?in.label:in.name)));}
  if(in.cofFallback){
    if(in.cofBodyPart){
      Outcome o=outcome(mandatory(in.cofSlot));
      o.noticeError=true;
      o.notice="Cannot remove required body part ("+
        (in.cofSlot?in.label:std::string("Body part"))+
        ") without a replacement";return o;}
    if(in.cofSlot){
      if(!in.cofRlvaCanRemove)
        return blockedOutcome("Removing "+in.label+
          " is restricted by RLVa");
      return outcome(success(1,
        "Took off "+in.label));}}
  return outcome(notWorn(
    "Item is not currently worn."));}
/* takeOffOrDetachItemResult routing: body part ->
 * Mandatory; wearable -> takeOff(target), retry
 * takeOff(item.id) ONLY on NotWorn and id!=target;
 * else detach(target). */
enum class TakeOffRoute{Mandatory,WearablePrimary,
  WearableRetry,Detach};
inline TakeOffRoute takeOffOrDetachRoute(
    bool isBodyPartItem,bool isWearableItem,
    const Result&primary,bool sameId){
  if(isBodyPartItem)return TakeOffRoute::Mandatory;
  if(!isWearableItem)return TakeOffRoute::Detach;
  if(primary.kind!=Kind::NotWorn||sameId)
    return TakeOffRoute::WearablePrimary;
  return TakeOffRoute::WearableRetry;}
/* wearOutfitFolderResult order: RLVa gate is
 * replace?canModifyOutfit:canAddOutfit; load failure
 * Failed+notice; empty Failed (no notice); unsynced
 * Failed; applied 0 + rlvaBlocked>0 -> Blocked;
 * else Success(total) — including Success(0) when
 * nothing applied and nothing blocked (defect b). */
struct FolderInput{
  bool connected=true,replace=true;
  bool rlvaCanModify=true,rlvaCanAdd=true;
  std::optional<std::string>loadError;
  bool folderEmpty=false,hasWearables=true;
  bool wearablesSynced=true;int totalApplied=0;
  int rlvaBlockedCount=0;std::string folderName;};
inline Outcome wearFolderOutcome(const FolderInput&in){
  if(!in.connected)return notConnectedOutcome();
  bool allowed=in.replace?in.rlvaCanModify
                         :in.rlvaCanAdd;
  if(!allowed)return blockedOutcome();
  if(in.loadError){
    std::string msg=isBlank(*in.loadError)?
      "Could not load outfit folder":*in.loadError;
    Outcome o=outcome(failed(msg));
    o.noticeError=true;o.notice=msg;return o;}
  if(in.folderEmpty)
    return outcome(failed("Outfit folder is empty"));
  if(in.hasWearables&&!in.wearablesSynced){
    Outcome o=outcome(failed(kSyncingNotice));
    o.requestWearables=true;return o;}
  if(in.totalApplied==0&&in.rlvaBlockedCount>0)
    return blockedOutcome();
  return outcome(success(in.totalApplied,
    "Applied outfit \""+
    (isBlank(in.folderName)?std::string("Outfit")
                           :in.folderName)+"\""));}
/* attachInventoryItemResult: add defaults to the
 * 0x80 bit already in attachmentPt (explicit add
 * overrides; bool delegate defaults add=true —
 * inconsistent defaults, defect c). Clothing/body
 * part routes wear(replace=!add); non-object/mesh
 * Unsupported; RLVa add?canAdd:(canModify&&
 * canDetach(point)); wire pt encoded; tracker
 * records wirePt (was raw pt). */
struct AttachInput{
  bool connected=true;int effType=0;
  std::string name;int attachmentPt=0;
  std::optional<bool>add;bool rlvaCanAdd=true;
  bool rlvaCanModify=true,rlvaCanDetach=true;};
inline Outcome attachOutcome(const AttachInput&in){
  if(!in.connected)return notConnectedOutcome();
  bool add=in.add?*in.add:
    attachmentAdd(in.attachmentPt);
  if(in.effType==kAssetClothing||
     in.effType==kAssetBodyPart){
    Outcome o=outcome(success(0));
    o.routeWear=true;o.wirePt=
      encodeAttachmentPoint(in.attachmentPt,add);
    return o;}
  if(in.effType!=kAssetObject&&
     in.effType!=kAssetMesh)
    return outcome(unsupported(in.effType,
      "\""+in.name+"\" cannot be attached."));
  bool allowed=add?in.rlvaCanAdd:
    (in.rlvaCanModify&&in.rlvaCanDetach);
  if(!allowed)return blockedOutcome();
  Outcome o=outcome(success(1,
    std::string(add?"Adding ":"Attaching ")+
    in.name+"\xE2\x80\xA6"));
  o.wirePt=encodeAttachmentPoint(in.attachmentPt,add);
  return o;}
/* detachInventoryItemResult: worn wearable match
 * routes takeOff; target = COF link assetId, else
 * linkTargetId(findItem), else itemId (new fallback);
 * RLVa detail passed through; success detail exact. */
inline std::string detachTargetId(
    const std::optional<std::string>&cofLinkAsset,
    const std::optional<std::string>&foundTarget,
    const std::string&itemId){
  if(cofLinkAsset)return *cofLinkAsset;
  if(foundTarget)return *foundTarget;
  return itemId;}
inline Outcome detachOutcome(bool connected,
    bool wornMatch,bool rlvaAllowed,
    const std::string&rlvaDetail){
  if(!connected)return notConnectedOutcome();
  if(wornMatch){
    Outcome o=outcome(success(0));
    o.routeTakeOff=true;return o;}
  if(!rlvaAllowed)return blockedOutcome(
    isBlank(rlvaDetail)?
      "Detaching is restricted by RLVa":rlvaDetail);
  return outcome(success(1,"Detached attachment"));}
/* rezInventoryItemResult: effType on the ITEM (link
 * invType 22 -> 49 passes), then still-link resolved
 * -> Failed; position packet split out unchanged
 * (2 m in front). Bool/Vec3 path bypasses both
 * checks and throws when disconnected (defect e). */
inline Outcome rezOutcome(bool connected,int effType,
    bool resolvedIsLink,const std::string&name,
    const std::string&resolvedName){
  if(!connected)return notConnectedOutcome();
  if(effType!=kAssetObject&&effType!=kAssetMesh)
    return outcome(unsupported(effType,
      "\""+resolvedName+
      "\" cannot be rezzed in world."));
  if(resolvedIsLink)return outcome(failed(
    "Open the original item's folder first before "
    "rezzing \""+name+"\"."));
  return outcome(success(1,"Rezzed "+resolvedName+
    " in front of avatar"));}
/* rename/delete folder Result: cancellation
 * rethrown, other errors Failed+notice; delete =
 * purge then remove, in that order. */
inline Outcome folderAdminOutcome(bool connected,
    bool isDelete,bool cancelled,
    const std::optional<std::string>&error){
  if(!connected)return notConnectedOutcome();
  if(cancelled){
    Outcome o=outcome(failed("cancelled"));
    o.rethrowCancel=true;return o;}
  if(error){
    std::string msg=isBlank(*error)?
      (isDelete?"Could not delete folder"
               :"Could not rename folder"):*error;
    Outcome o=outcome(failed(msg));
    o.noticeError=true;o.notice=msg;return o;}
  return outcome(success(1,isDelete?
    "Deleted folder":"Renamed folder"));}
/* D-C493-4 UI unification. Folder Replace/Add both
 * 48px, count in label, async result formatted;
 * picker shared by Inventory + Outfits: Add default,
 * radio Add/Replace, point rows 48px, select encodes
 * and closes, Cancel only (no confirm). BoM card:
 * removable layers take-off via callback else
 * takeOffWearableResult formatted; mandatory badges
 * non-clickable. Save/Rename dialogs use the shared
 * world-input focus guard, no manual focus flag. */
inline std::string folderChipLabel(bool replace,
    int count){
  return std::string(replace?"Replace (":"Add (")+
    std::to_string(count)+")";}
inline std::string folderNotice(bool replace,
    const Result&r,const std::string&folderName){
  return format(r,r.itemCount>0?
    std::string(replace?"Wearing ":"Added ")+
      std::to_string(r.itemCount)+" outfit item"+
      (r.itemCount==1?"":"s")+" from \""+folderName+
      "\".":
    "No wearable or attachable items found in \""+
      folderName+"\".");}
inline std::string attachNotice(bool add,
    const Result&r,const std::string&name,
    const std::string&pointName){
  return format(r,std::string(add?"Added ":"Attached ")+
    name+" to "+pointName+".");}
inline const char* pickerModeDescription(bool add){
  return add?"Adds alongside existing attachments "
             "on the chosen point."
            :"Replaces existing attachments on the "
             "chosen point.";}
struct PickerPlan{
  bool addDefault=true;int minRowPx=kMinTargetPx;
  int listHeightDp=300;bool radioRoles=true;
  bool cancelOnly=true;bool encodesOnSelect=true;};
/* executeOutfitWearAction mapping: typed result ->
 * format; legacy true/false retained (false still
 * reads "Blocked by RLVa" — defect l); other ->
 * Could not wear/add. */
enum class LegacyKind{Typed,True,False,Other};
inline std::string executeWearMessage(bool replace,
    const std::string&folderName,LegacyKind k,
    const Result&r){
  switch(k){
    case LegacyKind::Typed:return format(r,
      std::string(replace?"Wearing ":"Added ")+
      folderName);
    case LegacyKind::True:return
      std::string(replace?"Wearing ":"Added ")+
      folderName;
    case LegacyKind::False:return "Blocked by RLVa";
    case LegacyKind::Other:return
      std::string(replace?"Could not wear "
                          :"Could not add ")+
      folderName;}
  return "";}
/* D-C493-5 strings: 6 new keys (wear_attach,
 * add_to_outfit{,_desc}, choose_attachment_point_
 * mode, detach_desc, outfit_attach_item_title),
 * 2 reworded (wear_add_outfit_items -> "Wear Outfit
 * (Replace)", attach_wear... -> replaces-current),
 * 1 removed (outfit_items_in_folder). Picker
 * Add/Replace + descriptions stay hardcoded literals
 * (defect k) — Linux routes them via i18n catalogue. */
inline const char* kStringWearAttach=
  "Attach to Point (Add / Replace)\xE2\x80\xA6";
inline const char* kStringAddToOutfit="Add to Outfit";
inline const char* kStringDetachDesc=
  "Detach from avatar back into inventory";
/* D-C493-6 Linux translation plan + defects. */
struct QtPlan{bool dockTree,contextMenu,keyboard,
  pickerDialog,radioModes,statusNotices,atSpi,
  focusGuard,multiWindow,workerLoad;};
inline bool planOk(bool a,bool b,bool c,bool d,
    bool e,bool f,bool g,bool h,bool i,bool j){
  QtPlan p{a,b,c,d,e,f,g,h,i,j};
  return p.dockTree&&p.contextMenu&&p.keyboard&&
    p.pickerDialog&&p.radioModes&&p.statusNotices&&
    p.atSpi&&p.focusGuard&&p.multiWindow&&
    p.workerLoad;}
/* Defects NOT copied (recorded): (a) wear Success
 * before async link fetch lands; (b) folder
 * Success(0)/bool true when nothing applied;
 * (c) attach add-default differs Result vs bool
 * delegate; (d) session error notice + UI formatted
 * notice duplicate the same failure; (e) rez Vec3
 * path bypasses type/link checks, throws offline;
 * (f) takeOffItemAsync + folder-admin originals
 * still throw; (g) BoM AssistChip claim absent from
 * diff (button callback only); (h) mesh already in
 * isWearableOrAttachable pre-PR; (i) picker labels
 * hardcoded, unlocalized; (j) legacy false ->
 * "Blocked by RLVa"; (k) empty/unsynced folder
 * failures emit no notice, load failures do;
 * (l) encode masks pt>127 silently. */
inline constexpr int kDefectCount=12;
} // namespace linkpoint::outfit
