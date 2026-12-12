#pragma once
/* DestructiveGuard — mirror cycle 490 (Linux): PR #177(a)
 * confirm-destructive + 5s Undo (merge f9413493, 31 files
 * +17402/-9821; head ccd47ea5). PR #177(b) parcel-admin
 * permission gating is EXCLUDED (next cycle) — only the
 * parcel object-return CONFIRMATIONS are mirrored here.
 * Credits: c473 InventoryTabs QMessageBox no-copy confirm,
 * ShoppingSheets buy/remove confirm, c486 shape-editor
 * explicit-confirm note, c484 destructive HUD actions —
 * no reusable confirm/undo policy existed; this is the gap.
 * Qt-free contract; Qt6 wiring PENDING (labelled). Linux
 * params: QMessageBox (window-modal, parented to the
 * invoking QMainWindow/QDockWidget in multi-window use),
 * QStatusBar undo banner + Ctrl+Z, AT-SPI alertdialog,
 * keyboard-first (Esc cancels, default focus = Cancel). */
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace linkpoint::dguard {
inline constexpr int kPrFiles=31,kPrAdditions=17402;
inline constexpr int kPrDeletions=9821;
inline constexpr int64_t kUndoTimeoutMs=5000;
inline constexpr int kMinTargetPx=48; /* logical px */
/* D-C490-1 confirm catalogue: irreversible server /
 * session / credential / cache-root / local-permanent
 * actions. Every kind requires confirmation BEFORE the
 * mutation; none may fire from the invoking click. */
enum class ConfirmKind:int{
  WorldDeleteObject=0,BuildDeleteObject,ParcelReturnOthers,
  ParcelReturnGroup,Logout,CacheClearCurrentGrid,
  CacheClearAllGrids,CacheSwitchRootWipe,CacheClearBucket,
  CacheClearSavedPasswords,AudioClearBucket,
  ShaderClearCache,DeleteAoSet,RotateMcpToken,
  ClearMcpAuditLog,RemoveSavedAccount,DeletePosePreset};
inline constexpr int kConfirmKindCount=17;
inline bool validConfirmKind(int k){
  return k>=0&&k<kConfirmKindCount;}
inline bool requiresConfirm(ConfirmKind){return true;}
/* parcel return wire flags (confirm only; gating = 177b) */
inline int64_t parcelReturnFlag(ConfirmKind k){
  if(k==ConfirmKind::ParcelReturnOthers)return 8;
  if(k==ConfirmKind::ParcelReturnGroup)return 4;
  return 0;}
inline const char* confirmKey(ConfirmKind k){
  static const char* keys[kConfirmKindCount]={
   "world_confirm_delete_object","world_confirm_delete_object",
   "settings_parcel_admin_confirm_return_others",
   "settings_parcel_admin_confirm_return_group",
   "shell_root_confirm_logout",
   "settings_cache_settings_clear_current_grid",
   "settings_cache_settings_clear_all_grids",
   "settings_cache_confirm_switch_root",
   "settings_cache_confirm_clear_bucket",
   "settings_cache_settings_clear_saved_passwords",
   "settings_cache_confirm_clear_bucket",
   "shell_bug_report_confirm_clear_shader_cache",
   "world_ao_confirm_delete_set",
   "settings_mcp_confirm_rotate_token",
   "settings_mcp_confirm_clear_audit",
   "social_confirm_remove_account",
   "world_poser_confirm_delete_preset"};
  return validConfirmKind((int)k)?keys[(int)k]:"";}
inline const char* confirmTestTag(ConfirmKind k){
  static const char* tags[kConfirmKindCount]={
   "world_action_delete_confirm","build_delete_confirm",
   "parcel_return_others_confirm","parcel_return_group_confirm",
   "topbar_logout_confirm",
   "settings_cache_clear_current_grid_confirm",
   "settings_cache_clear_all_grids_confirm",
   "settings_cache_switch_root_confirm",
   "settings_cache_clear_bucket_confirm",
   "settings_clear_saved_passwords_confirm",
   "sound_clear_cache_confirm","filamat_clear_cache_confirm",
   "ao_delete_set_confirm","mcp_rotate_token_confirm",
   "mcp_clear_audit_confirm","alt_remove_confirm",
   "poser_delete_preset_confirm"};
  return validConfirmKind((int)k)?tags[(int)k]:"";}
/* D-C490-2 dialog plan: non-blank title+message+labels,
 * error-styled confirm, Cancel is default focus and the
 * Esc/close path; Enter never confirms by default. */
struct ConfirmPlan{bool valid;bool defaultIsCancel;
  bool escDismisses;bool enterConfirms;int minTargetPx;};
inline ConfirmPlan confirmPlan(const std::string& title,
    const std::string& message,const std::string& confirm,
    const std::string& dismiss){
  bool v=!title.empty()&&!message.empty()&&
         !confirm.empty()&&!dismiss.empty();
  return {v,true,true,false,kMinTargetPx};}
/* D-C490-3 confirm session state machine. One pending
 * request at a time (a second request is REJECTED, never
 * silently overwriting the pending target); confirm
 * fires exactly once; dismiss/Esc clears without firing;
 * a targetless request (e.g. AO set already gone) is
 * refused up front instead of showing a dead dialog. */
struct ConfirmSession{
  std::optional<ConfirmKind> pending;
  bool request(ConfirmKind k,bool hasTarget){
    if(pending||!hasTarget||!validConfirmKind((int)k))
      return false;
    pending=k;return true;}
  std::optional<ConfirmKind> confirm(){
    auto p=pending;pending.reset();return p;}
  bool dismiss(){bool had=pending.has_value();
    pending.reset();return had;}
  bool isPending()const{return pending.has_value();}};
/* D-C490-4 undo catalogue: local reversible resets.
 * Snapshot is captured BEFORE the mutation; Undo
 * restores the snapshot verbatim. */
enum class UndoKind:int{
  ContactDelete=0,BugReportsClearAll,ControlsClearPad,
  ControlsResetDefaults,ShapeResetNeutral,PoserResetAll};
inline constexpr int kUndoKindCount=6;
inline bool validUndoKind(int k){
  return k>=0&&k<kUndoKindCount;}
inline const char* undoKey(UndoKind k){
  static const char* keys[kUndoKindCount]={
   "shell_more_contact_deleted_undo",
   "shell_bug_report_cleared_undo",
   "settings_controls_clear_pad_undo",
   "settings_controls_reset_defaults_undo",
   "settings_outfits_reset_shape_undo",
   "world_poser_reset_all_undo"};
  return validUndoKind((int)k)?keys[(int)k]:"";}
inline const char* undoRestore(UndoKind k){
  static const char* r[kUndoKindCount]={
   "saveContact(removed)","restoreReports(snapshot)",
   "updateInputConfig(previousConfig)",
   "updateInputConfig(previousConfig)",
   "restore previousWearable+params+dirty",
   "restoreAvatarPose(previousPose)"};
  return validUndoKind((int)k)?r[(int)k]:"";}
/* Offer only when a snapshot exists and the reset was
 * not a no-op (poser: empty rotations = nothing to undo).
 * Shell-level host is mandatory with a per-window
 * fallback, so Undo survives navigation/recomposition. */
inline bool shouldOfferUndo(bool snapshotTaken,bool noop,
    bool hostOrFallback){
  return snapshotTaken&&!noop&&hostOrFallback;}
/* D-C490-5 undo window: monotonic deadline, generation-
 * tagged so a timeout can only dismiss ITS OWN banner
 * (never a replacement), single active offer, explicit
 * dismiss action, Undo valid strictly before deadline. */
struct UndoWindow{
  uint64_t generation=0;int64_t deadlineMs=0;
  std::optional<UndoKind> active;
  uint64_t offer(UndoKind k,int64_t nowMs,
      int64_t timeoutMs=kUndoTimeoutMs){
    if(timeoutMs<=0||!validUndoKind((int)k))return 0;
    active=k;deadlineMs=nowMs+timeoutMs;
    return ++generation;}
  bool undo(uint64_t gen,int64_t nowMs){
    if(!active||gen!=generation||nowMs>=deadlineMs)
      return false;
    active.reset();return true;}
  bool expire(uint64_t gen,int64_t nowMs){
    if(!active||gen!=generation||nowMs<deadlineMs)
      return false;
    active.reset();return true;}
  bool dismiss(uint64_t gen){
    if(!active||gen!=generation)return false;
    active.reset();return true;}
  int64_t remainingMs(int64_t nowMs)const{
    if(!active)return 0;
    return deadlineMs>nowMs?deadlineMs-nowMs:0;}};
/* D-C490-6 bug-report snapshot round-trip model:
 * snapshot ids+file bytes+pending id; clear empties;
 * restore merges distinct-by-id (current wins on clash
 * is NOT assumed — snapshot order first, distinct). */
inline std::vector<std::string> mergeRestore(
    const std::vector<std::string>& snapshot,
    const std::vector<std::string>& current){
  std::vector<std::string> out;
  for(auto&s:snapshot)
    if(std::find(out.begin(),out.end(),s)==out.end())
      out.push_back(s);
  for(auto&s:current)
    if(std::find(out.begin(),out.end(),s)==out.end())
      out.push_back(s);
  return out;}
inline bool planOk(bool confirm,bool undo,bool host,
    bool qt){
  return confirm&&undo&&host&&qt;}
/* Defects NOT copied (recorded): Android showUndoSnackbar
 * dismisses whatever snackbar is current at timeout (a
 * replacement banner can be killed by the old timer) and
 * dismisses the previous banner on entry (its Undo is
 * silently lost); withDismissAction=false (no explicit
 * dismiss); timeoutMs unvalidated (<=0 races); PoserDrawer
 * has NO fallback host (snack==null => reset with no Undo)
 * unlike Contacts/Controls/BugReport/Outfits; confirm
 * dialog allows blank title/message, caller must remember
 * to clear pending state (double-tap can re-fire), dismiss
 * label defaults to a cache-settings string, no default-
 * focus/destructive semantics pinned; pending-target
 * state can be overwritten by a second tap; AO dialog
 * gated on sets.size>1 at render (stale if set removed);
 * contact Undo saveContact can overwrite a contact
 * recreated in the window; bug-report file restore is
 * best-effort per file (partial restore possible);
 * guard tests are substring source contracts, not
 * behaviour, for 11 of 13 surfaces. */
} // namespace linkpoint::dguard
