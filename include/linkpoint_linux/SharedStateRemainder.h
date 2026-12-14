/* Mirror cycle 577: Android PR #540 remainder convergence.
 * c567 (962672e8+052e4445) landed transactions tabs/search/
 * totals/receipt, LocalGrid account store, OAR codec and the
 * CACHE/NOTICES/PROFILE route keys. This contract pins the
 * remainder the c567 code did not carry: offline status tab,
 * runtime delegation, OAR notices, notices filtering, profile
 * load states, cache reuse, subview codes/objectNames.
 * Origin merge 7cbeceea0e4ebfd2c8f5d232fd8514ae21da2d99,
 * 56 files +3696/-488, re-read exact via PAT gh.py
 * pulls/540/files GH_LIMIT=1000000. Qt-free; Qt6 wiring +
 * base linux .so U-66 pending, contract-only, labelled.
 *
 * D-C577-1 offline tabs: FIVE sub-views status (default) /
 * account / oar / assets / cache; c567 offlineTabKnown had
 * only the last four. Unknown/blank resolves to status,
 * never a blank pane. Per-tab refresh on entry (and on
 * hosting-status change): account reloads the account list,
 * assets reloads the scene-prim snapshot, cache refreshes
 * the cache overview; status/oar trigger no fetch. Linux:
 * QTabWidget in its own window, Ctrl+Tab, AT-SPI tab roles,
 * objectNames offline_grid_* (see D-C577-8).
 * D-C577-2 runtime delegation, single writer: while hosting,
 * list/create/reset/scene/export/import go through the live
 * server; while not hosting, accounts go through the store
 * file local-grid/residents.properties under XDG data, the
 * scene snapshot is empty, export writes an empty-region
 * OAR and import is codec-only. DEFECT NOT COPIED: Android
 * shows "Imported N prims..." even when not hosting and the
 * prims were never applied to any scene; Linux labels a
 * not-hosting import as parsed-not-applied (or queues it for
 * next hosting) and never reports it as applied. Likewise a
 * not-hosting export is labelled empty-region, not silent.
 * OAR work runs on a worker thread with a working flag:
 * buttons disabled while working, previous notice cleared
 * on start, failure notice carries the error message or
 * "unknown error", never a blank notice.
 * D-C577-3 OAR result/notice formats: import result carries
 * regionName, prims, assetEntryCount; export result carries
 * primCount, bytesWritten. Notices exactly "Imported <n>
 * prims (<m> archive entries) from <region>.", "Exported
 * <n> prims (<formatted bytes>).", "OAR import failed:
 * <msg>", "OAR export failed: <msg>". Counts are clamped
 * non-negative; a blank region name renders as an em dash,
 * not a dangling "from .". Linux QFileDialog filter
 * "*.oar", gzip content; byte formatting is locale-aware
 * (Android formatBytes), values here are the en pin.
 * D-C577-4 account form: first/last/password single-line
 * fields (objectNames offline_grid_first_name_input,
 * offline_grid_last_name_input, offline_grid_password_input),
 * create button offline_grid_create_account_button; password
 * optional (blank = no custom password, hasCustomPassword
 * false), list refreshes after create/reset, reset targets
 * an existing account. Cross-ref c567 D-C567-6: the UI
 * projection never carries passwordHash and malformed
 * residents.properties lines are preserved, not deleted.
 * Password field is echo-masked, cleared after submit, and
 * never logged or shown in a notice.
 * D-C577-5 notices screen: sub-views im (default) / system.
 * im = kinds OFFER + WEB_LINK; system = SIMULATOR_ALERT +
 * SCRIPT_DIALOG + SCRIPT_PERMISSION, plus group notices
 * shown only under system. Unknown sub-view falls to the
 * system filter (Android else-branch), pinned, not blank.
 * Mark-all-read button renders only when at least one
 * notification is UNREAD (any kind); its AT-SPI label
 * carries the unread count. Empty state shows iff the
 * filtered list is empty AND (im tab OR no group notices);
 * message key differs per tab (notices_empty_im /
 * notices_empty_system). Rows keyed by notification id.
 * D-C577-6 profile screen: sub-views 2nd_life (default) /
 * picks; loads profile + picks for selfId only (null selfId
 * = no fetch, signed-out state, no spinner forever).
 * DEFECTS NOT COPIED: Android runCatching{}.getOrDefault(
 * emptyList()) for picks and getOrNull() for profile make
 * failure indistinguishable from empty/missing; Linux keeps
 * Loading / Loaded / Empty / Failed distinct for both, with
 * retry on Failed. Picks keyed by pickId, duplicates
 * dropped. Open-editor button (profile_open_editor_btn)
 * always available, launches the own-profile editor;
 * desktop min height 36 logical px (Android 48dp
 * translated, c567), visible focus ring, AT-SPI tab roles.
 * D-C577-7 cache screen: standalone CACHE route reuses the
 * one storage/cache item source (Android
 * storageAndCacheSettingsItems) — the settings section and
 * the standalone screen render the same items, never two
 * divergent copies. Refresh overview on entry; per-bucket
 * clear (offline_grid_clear_bucket_<dirName> in the offline
 * cache tab) and clear-all (offline_grid_clear_all_caches_
 * button) both require confirmation (c567 D-C567-8) and
 * refresh sizes afterwards; a bucket with zero bytes has
 * its clear action disabled, not hidden.
 * D-C577-8 registry + objectNames: transactions sub-views
 * all/payments/receipts carry codes 01/02/03 and short
 * labels ALL/PAYMENTS/RECEIPTS (LCARS NAME - CODE, no
 * flavour text); receipts (03) is the #540 addition.
 * CACHE/NOTICES/PROFILE resolve from MORE (c567
 * resolveRoute); unknown keys resolve to nothing, never a
 * guessed screen. objectName inventory pinned below
 * (Android testTags translated 1:1): transactions_*,
 * offline_grid_*, notices_*, profile_*, cache_screen.
 * Defects not copied (summary): passwordHash to UI,
 * malformed-line deletion, regex OAR, stale/NaN (all c567),
 * failure-as-empty profile/picks, not-hosting import
 * reported as applied, silent empty-region export, blank
 * region in import notice, negative counts in notices. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace linkpoint::sharedremainder {
inline constexpr int kPr=540,kCycle=577,kFiles=56;
inline constexpr int kAdditions=3696,kDeletions=488;
inline constexpr int kDecisions=8,kOfflineTabs=5;
inline constexpr int kLinuxMinPx=36,kAndroidDp=48;
inline constexpr const char* kResidentsRelPath=
  "local-grid/residents.properties";
inline constexpr const char* kOarFilter="*.oar";
inline constexpr const char* kOarMime="application/gzip";

/* D-C577-1 offline tabs */
inline bool offlineTabKnown(std::string_view t){
  return t=="status"||t=="account"||t=="oar"||
    t=="assets"||t=="cache";}
inline std::string resolveOfflineTab(std::string_view t){
  return offlineTabKnown(t)?std::string(t):"status";}
enum class TabRefresh{None,Accounts,Scene,CacheOverview};
inline TabRefresh tabRefresh(std::string_view t){
  std::string r=resolveOfflineTab(t);
  if(r=="account")return TabRefresh::Accounts;
  if(r=="assets")return TabRefresh::Scene;
  if(r=="cache")return TabRefresh::CacheOverview;
  return TabRefresh::None;}

/* D-C577-2 runtime delegation */
enum class AccountRoute{LiveServer,StoreFile};
inline AccountRoute accountRoute(bool hosting){
  return hosting?AccountRoute::LiveServer
                :AccountRoute::StoreFile;}
inline bool sceneSnapshotEmpty(bool hosting){return !hosting;}
enum class OarApply{AppliedToScene,ParsedNotApplied};
inline OarApply importApply(bool hosting){
  return hosting?OarApply::AppliedToScene
                :OarApply::ParsedNotApplied;}
inline bool importNoticeMayClaimApplied(bool hosting){
  return hosting;}
inline bool exportIsEmptyRegion(bool hosting){return !hosting;}
inline bool exportMustLabelEmpty(bool hosting){return !hosting;}
struct OarWork{bool working=false;std::string notice;};
inline OarWork oarStart(){return OarWork{true,""};}
inline bool oarButtonsEnabled(const OarWork&w){return !w.working;}
inline std::string oarFailureNotice(bool importOp,
    std::string_view msg){
  std::string m(msg);
  if(m.find_first_not_of(" \t\r\n")==std::string::npos)
    m="unknown error";
  return std::string(importOp?"OAR import failed: "
                             :"OAR export failed: ")+m;}

/* D-C577-3 OAR notices */
inline int64_t clampCount(int64_t n){return std::max<int64_t>(0,n);}
inline std::string importNotice(int64_t prims,int64_t entries,
    std::string_view region){
  std::string r(region);
  if(r.find_first_not_of(" \t\r\n")==std::string::npos)
    r="\xE2\x80\x94";
  return "Imported "+std::to_string(clampCount(prims))+
    " prims ("+std::to_string(clampCount(entries))+
    " archive entries) from "+r+".";}
inline std::string formatBytes(int64_t bytes){
  int64_t b=clampCount(bytes);
  if(b<1024)return std::to_string(b)+" B";
  if(b<1024*1024){
    int64_t v=b*10/1024;
    return std::to_string(v/10)+"."+std::to_string(v%10)+" KiB";}
  int64_t v=b*10/(1024*1024);
  return std::to_string(v/10)+"."+std::to_string(v%10)+" MiB";}
inline std::string exportNotice(int64_t prims,int64_t bytes){
  return "Exported "+std::to_string(clampCount(prims))+
    " prims ("+formatBytes(bytes)+").";}

/* D-C577-4 account form */
inline bool passwordOptional(){return true;}
inline bool hasCustomPassword(std::string_view pw){
  return pw.find_first_not_of(" \t\r\n")!=std::string::npos;}
inline bool passwordFieldMasked(){return true;}
inline bool passwordClearedAfterSubmit(){return true;}
inline bool hashExposedToUi(){return false;}
inline bool preserveMalformed(){return true;}
inline bool listRefreshAfterCreateReset(){return true;}

/* D-C577-5 notices */
enum class NoticeKind{Offer,WebLink,SimulatorAlert,
  ScriptDialog,ScriptPermission,Other};
inline bool noticesSubKnown(std::string_view s){
  return s=="im"||s=="system";}
inline std::string resolveNoticesSub(std::string_view s){
  return s=="im"?"im":"system";}
inline bool noticeInTab(NoticeKind k,std::string_view sub){
  if(resolveNoticesSub(sub)=="im")
    return k==NoticeKind::Offer||k==NoticeKind::WebLink;
  return k==NoticeKind::SimulatorAlert||
    k==NoticeKind::ScriptDialog||
    k==NoticeKind::ScriptPermission;}
inline bool groupNoticesShown(std::string_view sub){
  return resolveNoticesSub(sub)=="system";}
inline bool markAllVisible(int64_t unread){
  return unread>0;}
inline bool noticesEmptyShown(int64_t filtered,
    std::string_view sub,int64_t groupCount){
  return filtered<=0&&
    (resolveNoticesSub(sub)=="im"||groupCount<=0);}
inline const char* noticesEmptyKey(std::string_view sub){
  return resolveNoticesSub(sub)=="im"?"notices_empty_im"
                                    :"notices_empty_system";}

/* D-C577-6 profile */
inline bool profileSubKnown(std::string_view s){
  return s=="2nd_life"||s=="picks";}
inline std::string resolveProfileSub(std::string_view s){
  return s=="picks"?"picks":"2nd_life";}
enum class LoadState{Idle,Loading,Loaded,Empty,Failed};
inline bool profileFetchDue(bool hasSelfId){return hasSelfId;}
inline LoadState picksState(bool loading,bool failed,
    int64_t count){
  if(loading)return LoadState::Loading;
  if(failed)return LoadState::Failed;
  return count>0?LoadState::Loaded:LoadState::Empty;}
inline bool failureShownAsEmpty(){return false;}
inline bool editorAlwaysAvailable(){return true;}
inline std::vector<std::string> dedupePicks(
    const std::vector<std::string>&ids){
  std::vector<std::string>out;
  for(auto&id:ids)
    if(std::find(out.begin(),out.end(),id)==out.end())
      out.push_back(id);
  return out;}

/* D-C577-7 cache */
inline bool cacheSingleSource(){return true;}
inline bool cacheRefreshOnEntry(){return true;}
inline bool clearNeedsConfirmation(){return true;}
inline bool clearEnabled(int64_t bucketBytes){
  return bucketBytes>0;}
inline bool sizesRefreshAfterClear(){return true;}

/* D-C577-8 registry + objectNames */
struct SubView{const char*id;const char*label;
  const char*shortLabel;const char*code;};
inline std::vector<SubView> txSubViews(){
  return {{"all","All","ALL","01"},
          {"payments","Payments","PAYMENTS","02"},
          {"receipts","Receipts","RECEIPTS","03"}};}
inline const char* resolveRoute(std::string_view key){
  if(key=="CACHE")return "SCREEN_CACHE";
  if(key=="NOTICES")return "SCREEN_NOTICES";
  if(key=="PROFILE")return "SCREEN_PROFILE";
  return "";}
inline std::vector<const char*> objectNames(){
  return {"transactions_subview_tabs","transactions_tab_all",
    "transactions_tab_payments","transactions_tab_receipts",
    "transactions_balance_amount","transactions_refresh_button",
    "transactions_send_linden_button",
    "transactions_buy_linden_button",
    "transactions_session_inflow_card",
    "transactions_session_outflow_card",
    "transactions_search_input","transactions_copy_receipt_button",
    "offline_grid_first_name_input","offline_grid_last_name_input",
    "offline_grid_password_input","offline_grid_create_account_button",
    "offline_grid_oar_loading","offline_grid_oar_import_button",
    "offline_grid_oar_export_button","offline_grid_assets_filter",
    "offline_grid_clear_all_caches_button",
    "cache_screen","notices_screen","notices_tab_im",
    "notices_tab_system","notices_mark_all_read",
    "notices_empty_state","profile_screen","profile_tab_2nd_life",
    "profile_tab_picks","profile_open_editor_btn",
    "profile_picks_empty"};}
inline bool defectsNotCopied(){
  return !hashExposedToUi()&&preserveMalformed()&&
    !failureShownAsEmpty()&&
    !importNoticeMayClaimApplied(false)&&
    exportMustLabelEmpty(false);}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
    bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
} // namespace linkpoint::sharedremainder
