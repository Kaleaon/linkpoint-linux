/* Mirror cycle 476: PR #144 wearables shape-code-zero +
 * FetchInventory2 unloaded link targets. Qt-free exact
 * contract, translated to Linux desktop.
 * Android origin: merge 51d0368108122e6f014a9bba17e584c373c2b446
 * (PR #144), parents b1aaaf5ac91fbba69e351936caca54246f67ce43 +
 * fc379b039bb388c50803b38cd60ca4b9d8a6813d, 3 files +696/-72,
 * read exact via PAT (gh.py GET commits, GH_LIMIT=1000000).
 * Bounded chunk of b1aaaf5a..e8b0e834: PR #292 BoM/ARC/
 * VisualParams cache (e8b0e834) is QUEUED, not this cycle.
 * Credits c420/c421 wearable resolution, c422 AgentWearables
 * Update/COF, c449 outfit test vectors, c461/c473 inventory.
 * This cycle SUPERSEDES the c420/c421 resolver clauses below
 * where they conflict (code 0, session==slot, never-NULL).
 *
 * D-C476-1: classification exact. Wearable codes 0..16,
 * body parts 0..3. InventoryState.resolveWearableType:
 * resolved asset 13 -> fromCode(flags&0xFF) if body part
 * else SHAPE(0); asset 5 -> fromCode if NOT body part else
 * SHIRT(4) (flags-0 clothing never overwrites SHAPE);
 * unresolved link 24 + invType 18 -> code 0..16 inclusive
 * (0 = SHAPE, the fix), else none; other assets none.
 * effectiveAssetType inv18: fromCode body part (incl. 0)
 * -> 13 else 5. Session resolveWearableType ==
 * resolveWearableSlot: first worn entry with itemId ==
 * item.id or linkTargetId wins, else state resolver.
 * Linux: outfit QDockWidget/QTreeView rows classify by
 * this only; classification alone never equips (D-C476-6).
 * D-C476-2: fetch need + capability exact.
 * hasItemFetchCapability = FetchInventory2 or
 * InventoryAPIv3 cap non-blank. needsLinkTargetFetch:
 * asset 24, target non-null/non-NIL, target not loaded,
 * invType not 6/17, and no worn entry for target with
 * non-NIL asset. ensureLinkTargetsLoaded: at most 3
 * rounds, visited target set, fetch missing, stop on
 * empty fetch, next round = fetched items (link chains).
 * fetchInventoryItems: chunks of 50, LLSD {agent_id,
 * items[{item_id, owner_id=agent_id}]}, cancellation
 * rethrown, other errors -> empty batch; AIS fallback
 * same cancellation rule. Merge: skip NIL id, remove
 * same id from other folders, insert under parent sorted
 * by lowercase name, parent folder NOT marked loaded.
 * Linux: QThreadPool fetch off GUI thread, results via
 * queued signal; caps/LLSD stay base-side (.so C ABI).
 * D-C476-3: wearItem exact. If needs fetch: RLVa
 * canAddOutfit() false -> error "Outfit changes are
 * restricted by RLVa", return false. With cap: async
 * ensure, then if still connected and resolved non-link
 * wear it, else error Could not load linked item
 * "<name>" + AgentWearablesRequest; return true at once.
 * Without cap: same error + request, return false.
 * wearResolvedItem: RLVa layer add/remove check BEFORE
 * asset check; effective asset (resolved, else matching
 * worn) null/NIL -> error + request, false -- a worn
 * entry NEVER stores NULL_UUID on this path, and the
 * client never sends server-only AgentWearablesUpdate.
 * D-C476-4: outfit folders exact. wearOutfitFolder
 * prefetches all links in folder (+ COF links when
 * replace) before classifying, so a zero-flag shirt link
 * resolves SHIRT with real asset, preserving worn
 * Shape/Skin. Still-link asset comes from worn entry.
 * Skip+count unresolved when asset null and (hasCap or
 * body part or single-layer slot occupied or matching
 * worn has asset); notice "Skipped N broken outfit
 * link(s)"; nothing applied/removed + unresolved ->
 * AgentWearablesRequest. wearFolderOutfitItems: if
 * unresolved links + cap, async ensure then apply,
 * returning ESTIMATED count (slot or eff 5/13/6/49);
 * apply skips every null-asset wearable, notice
 * "Skipped N unresolved wearable link(s)", request if
 * none applied. Transmit: AgentIsNowWearing all slots,
 * capped; any NIL asset in list -> AgentWearablesRequest
 * after it. Broken/missing-cap links never overwrite
 * worn Shape and never transmit NULL_UUID.
 * D-C476-5: Linux desktop translation. QMainWindow
 * outfit/inventory QDockWidgets, QTreeView + context
 * menu (Wear/Replace), keyboard + AT-SPI labels, status
 * banner for ViewerNotice errors (never modal per link),
 * progress state while async fetch runs, multi-window
 * safe (one session model). No Compose/coroutine shape.
 * D-C476-6: defects NOT copied. (a) Zero-flag unloaded
 * link classifies SHAPE/13 even if target is a shirt --
 * fetch-before-classify is mandatory; broken zero-flag
 * link resolving SHAPE must not equip. (b) wearItem
 * returns true / folder returns estimated count before
 * async success -- Linux UI shows pending, not success.
 * (c) wearOutfitFolder no-cap multi-layer path can still
 * store NULL_UUID (plan flag wouldStoreNull; Linux
 * skips instead, stricter). (d) Notices say "broken"
 * even for merely-unloaded links. (e) Fetch merge does
 * not mark parent loaded (pinned, labelled).
 * Qt build/wiring PENDING (no Qt6, no outfit surface in
 * src/): contract-only, labelled honestly. */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace linkpoint::wearlink {
inline constexpr const char* kMergeSha="51d0368108122e6f014a9bba17e584c373c2b446";
inline constexpr const char* kBaseSha="b1aaaf5ac91fbba69e351936caca54246f67ce43";
inline constexpr const char* kHeadSha="fc379b039bb388c50803b38cd60ca4b9d8a6813d";
inline constexpr const char* kQueuedSha="e8b0e8345c960059c8ef5822f6d5e376d58d603c";
inline constexpr int kFiles=3,kAdditions=696,kDeletions=72;
inline constexpr int kAssetClothing=5,kAssetObject=6,kAssetBodyPart=13,kAssetLink=24,kAssetMesh=49;
inline constexpr int kInvWearable=18,kShape=0,kShirt=4,kFetchChunk=50,kEnsureRounds=3;
inline const std::string kNil="00000000-0000-0000-0000-000000000000";
inline bool planOk(int a,int b,int c,int d,int e,int f,int g,int h){return a&&b&&c&&d&&e&&f&&g&&h;}
inline std::optional<int> fromCode(int code){if(code<0||code>16)return std::nullopt;return code;}
inline bool isBodyPart(int code){return code>=0&&code<=3;}
inline bool allowsMultipleLayers(int code){return code>=4&&code<=16&&code!=15;} /* isStackable: non-body, non-Physics */
struct Item{std::string id,parentId,name;int assetType=0,invType=0,flags=0;std::optional<std::string> assetId;};
struct Worn{int slot=-1;std::string itemId,assetId,name;};
inline const Item* findItem(const std::vector<Item>& items,const std::string& id){
 for(auto&i:items){if(i.id==id)return &i;}
 return nullptr;}
inline Item resolveItem(const std::vector<Item>& items,Item cur){
 std::set<std::string> seen;
 while(cur.assetType==kAssetLink&&cur.assetId&&seen.insert(cur.id).second){
  const Item* t=findItem(items,*cur.assetId);if(!t)break;cur=*t;}
 return cur;}
inline std::string linkTargetId(const std::vector<Item>& items,const Item& item){
 Item cur=item;std::set<std::string> seen;
 while(cur.assetType==kAssetLink&&cur.assetId&&seen.insert(cur.id).second){
  const Item* t=findItem(items,*cur.assetId);if(!t)return *cur.assetId;cur=*t;}
 return cur.assetType==kAssetLink&&cur.assetId?*cur.assetId:cur.id;}
inline int effectiveAssetType(const std::vector<Item>& items,const Item& item){
 Item r=resolveItem(items,item);if(r.assetType!=kAssetLink)return r.assetType;
 switch(r.invType){case 0:case 15:return 0;case 1:return 1;case 2:return 2;case 3:return 3;
  case 6:case 17:return 6;case 7:return 7;case 10:return 10;
  case 18:{auto wt=fromCode(r.flags&0xFF);return wt&&isBodyPart(*wt)?13:5;}
  case 19:return 20;case 20:return 21;case 22:return 49;case 25:return 56;case 26:return 57;
  default:return 24;}}
inline std::optional<int> resolveWearableType(const std::vector<Item>& items,const Item& item){
 Item r=resolveItem(items,item);int code=r.flags&0xFF;
 if(r.assetType==13){auto wt=fromCode(code);return wt&&isBodyPart(*wt)?wt:std::optional<int>(kShape);}
 if(r.assetType==5){auto wt=fromCode(code);return wt&&!isBodyPart(*wt)?wt:std::optional<int>(kShirt);}
 if(r.assetType==24&&r.invType==18&&code>=0&&code<=16)return fromCode(code);
 return std::nullopt;}
inline std::optional<int> resolveWearableSlot(const std::vector<Item>& items,const Item& item,
    const std::vector<Worn>& worn){
 std::string target=linkTargetId(items,item);
 for(auto&w:worn)if(w.itemId==item.id||w.itemId==target)return w.slot;
 return resolveWearableType(items,item);}
inline bool hasItemFetchCapability(const std::string& fetch2,const std::string& ais){
 auto nonblank=[](const std::string&s){for(char c:s)if(!std::isspace((unsigned char)c))return true;return false;};
 return nonblank(fetch2)||nonblank(ais);}
inline bool needsLinkTargetFetch(const std::vector<Item>& items,const Item& item,
    const std::vector<Worn>& worn){
 if(item.assetType!=kAssetLink||!item.assetId||*item.assetId==kNil)return false;
 if(findItem(items,*item.assetId))return false;
 if(item.invType==6||item.invType==17)return false;
 for(auto&w:worn)if(w.itemId==*item.assetId&&w.assetId!=kNil)return false;
 return true;}
/* ensure rounds: rounds[r] = missing target ids that round */
inline std::vector<std::vector<std::string>> ensurePlan(
    const std::vector<Item>& loaded,std::vector<Item> current,
    const std::vector<Item>& fetchedCatalog,bool hasCap){
 std::vector<std::vector<std::string>> rounds;std::set<std::string> visited;
 if(!hasCap)return rounds;
 for(int round=0;round<kEnsureRounds;round++){
  std::vector<std::string> missing;
  for(auto&i:current){if(i.assetType!=kAssetLink||!i.assetId||*i.assetId==kNil)continue;
   if(!findItem(loaded,*i.assetId)&&visited.insert(*i.assetId).second)missing.push_back(*i.assetId);}
  if(missing.empty())break;
  rounds.push_back(missing);
  std::vector<Item> fetched;
  for(auto&id:missing)if(auto*t=findItem(fetchedCatalog,id))fetched.push_back(*t);
  if(fetched.empty())break;
  current=fetched;}
 return rounds;}
inline std::vector<int> fetchChunks(int count){std::vector<int> v;
 for(int n=count;n>0;n-=kFetchChunk){v.push_back(std::min(n,kFetchChunk));}
 return v;}
struct MergeResult{std::vector<Item> items;bool parentMarkedLoaded=false;};
inline MergeResult mergeFetched(std::vector<Item> items,const std::vector<Item>& fetched){
 for(auto&f:fetched){if(f.id==kNil)continue;
  items.erase(std::remove_if(items.begin(),items.end(),
   [&](const Item&i){return i.id==f.id;}),items.end());
  items.push_back(f);}
 std::stable_sort(items.begin(),items.end(),[](const Item&a,const Item&b){
  if(a.parentId!=b.parentId)return a.parentId<b.parentId;
  std::string x=a.name,y=b.name;
  for(auto&c:x)c=std::tolower((unsigned char)c);
  for(auto&c:y){c=std::tolower((unsigned char)c);}
  return x<y;});
 return {items,false};}
enum class WearAction{RefuseRlva,AsyncFetch,ErrorNoCap,WearResolved,ErrorNullAsset,Attachment};
struct WearPlan{WearAction action;bool returnValue=false;bool noticeError=false;
 bool requestWearables=false;bool sendsAgentWearablesUpdate=false;std::string notice;};
inline WearPlan planWearItem(bool needsFetch,bool rlvaCanAdd,bool hasCap){
 if(!needsFetch)return {WearAction::WearResolved,true,false,false,false,""};
 if(!rlvaCanAdd)return {WearAction::RefuseRlva,false,true,false,false,
  "Outfit changes are restricted by RLVa"};
 if(hasCap)return {WearAction::AsyncFetch,true,false,false,false,""};
 return {WearAction::ErrorNoCap,false,true,true,false,""};}
inline WearPlan planWearResolved(std::optional<int> slot,int resolvedAssetType,
    bool rlvaLayerOk,bool hasEffectiveAsset,const std::string& name){
 if(!slot)return {(resolvedAssetType==6||resolvedAssetType==49)?
   WearAction::Attachment:WearAction::ErrorNullAsset,false,false,false,false,""};
 if(!rlvaLayerOk)return {WearAction::RefuseRlva,false,true,false,false,
  "Outfit changes are restricted by RLVa"};
 if(!hasEffectiveAsset)return {WearAction::ErrorNullAsset,false,true,true,false,
  "Could not load linked item \""+name+"\""};
 return {WearAction::WearResolved,true,false,false,false,""};}
struct OutfitEntryPlan{bool skip=false;bool wouldStoreNull=false;};
inline OutfitEntryPlan planOutfitEntry(bool hasEffectiveAsset,bool hasCap,int slot,
    bool existingHasAsset,bool matchingHasAsset){
 if(hasEffectiveAsset)return {false,false};
 bool skip=hasCap||isBodyPart(slot)||
   (!allowsMultipleLayers(slot)&&existingHasAsset)||matchingHasAsset;
 return {skip,!skip};}
inline std::string skippedNotice(int n,bool folderItems){
 if(folderItems)return "Skipped "+std::to_string(n)+" unresolved wearable link"+(n==1?"":"s");
 return "Skipped "+std::to_string(n)+" broken outfit link"+(n==1?"":"s");}
inline int estimatedFolderCount(const std::vector<Item>& items,
    const std::vector<Item>& folder,const std::vector<Worn>& worn){
 int n=0;for(auto&i:folder){int eff=effectiveAssetType(items,i);
  if(resolveWearableSlot(items,i,worn)||eff==5||eff==13||eff==6||eff==49)n++;}return n;}
inline bool transmitRequestsRefresh(const std::vector<Worn>& worn){
 for(auto&w:worn){if(w.assetId==kNil)return true;}
 return false;}
} // namespace linkpoint::wearlink
