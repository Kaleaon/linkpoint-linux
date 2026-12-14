// Mirror cycle 571 (Linux): Android PR #523 shared async state.
// AsyncLoadState / AsyncActionFeedback + accessible container/banner
// wired across six workflows so failures/timeouts never read as
// empty, false success, or silent no-op. Linux parameters: Qt6
// widgets, AT-SPI polite live region, keyboard-first (Tab/Enter/Esc),
// objectName in place of Compose testTag, XDG/QSettings untouched.
// Qt6 / base linux .so wiring is U-66 pending -- contract-only,
// labelled. Credits: c567 SharedStateParity (state blocks/skeletons),
// c555/c556 polite atomic announcer, c433 search waiter, c473/c499
// inventory guards, c562 give consolidation.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::asyncstate {

inline constexpr int kPr = 523;
inline constexpr int kCycle = 571;
inline constexpr int kLoadStateCount = 6;
inline constexpr int kActionStateCount = 4;
inline constexpr int kWorkflowCount = 6;
inline constexpr int kGridTabCount = 6;  // places/land/people/events/groups/classifieds
inline constexpr int64_t kGridSearchTimeoutMs = 8000;
inline constexpr int kMinActionTargetPx = 48;
inline constexpr int kFailureIconPx = 20;
inline constexpr int kNewStringCount = 19;
inline constexpr int kLocaleCount = 9;  // en ar de es fr ja ko pt-BR zh-CN
inline constexpr int kAttachCallSites = 3;
inline constexpr int kAoPickerCount = 2;  // animations + notecards

// D-C571-1: two sealed state families, never conflated. A load that
// failed/timed out is not Empty; an action that failed is not Success
// and never silent. Cancellation is neither (see D3/D7).
enum class LoadState { Idle, Loading, Loaded, Empty, TimedOut, Error };
enum class ActionState { Idle, Running, Success, Error };
inline const char* loadStateName(LoadState s) {
  switch (s) {
    case LoadState::Idle: return "idle";
    case LoadState::Loading: return "loading";
    case LoadState::Loaded: return "loaded";
    case LoadState::Empty: return "empty";
    case LoadState::TimedOut: return "timed_out";
    default: return "error";
  }
}
inline const char* actionStateName(ActionState s) {
  switch (s) {
    case ActionState::Idle: return "idle";
    case ActionState::Running: return "running";
    case ActionState::Success: return "success";
    default: return "error";
  }
}
inline bool isLoadTerminal(LoadState s) {
  return s == LoadState::Loaded || s == LoadState::Empty ||
         s == LoadState::TimedOut || s == LoadState::Error;
}
inline bool loadShowsRetry(LoadState s) {
  return s == LoadState::TimedOut || s == LoadState::Error;
}
inline bool loadShowsContent(LoadState s) { return s == LoadState::Loaded; }
inline bool actionShowsBanner(ActionState s) {
  return s == ActionState::Success || s == ActionState::Error;
}
inline bool actionShowsRetry(ActionState s) { return s == ActionState::Error; }
inline bool actionShowsSpinner(ActionState s) {
  return s == ActionState::Running;
}
// Message resolution: trimmed primary, else trimmed override, else
// fallback. Hardened vs origin: fallback is trimmed too, and an
// all-blank triple resolves to the caller's catalogue default key
// rather than rendering an empty banner.
inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}
inline std::string resolveMessage(const std::string& primary,
                                  const std::string& overrideMsg,
                                  const std::string& fallback) {
  std::string p = trim(primary);
  if (!p.empty()) return p;
  std::string o = trim(overrideMsg);
  if (!o.empty()) return o;
  std::string f = trim(fallback);
  if (!f.empty()) return f;
  return "async_state_error_default";
}
inline const char* defaultMessageKey(LoadState s) {
  switch (s) {
    case LoadState::Empty: return "async_state_empty_default";
    case LoadState::TimedOut: return "async_state_timeout_default";
    case LoadState::Error: return "async_state_error_default";
    default: return "";
  }
}

// D-C571-2: grid directory search. hasSearched/timedOut are explicit
// state (back-compatible defaults false); the 8000 ms timeout marks
// timedOut only while still searching the same query; every Dir*
// reply (all six kinds, not five) clears timedOut. Retry re-runs
// the same tab+query.
enum class GridTab { Places, LandSales, People, Events, Groups, Classifieds };
inline const char* gridTabName(GridTab t) {
  switch (t) {
    case GridTab::Places: return "places";
    case GridTab::LandSales: return "land_sales";
    case GridTab::People: return "people";
    case GridTab::Events: return "events";
    case GridTab::Groups: return "groups";
    default: return "classifieds";
  }
}
struct GridSearchSnapshot {
  GridTab tab = GridTab::Places;
  bool searching = false;
  bool hasSearched = false;
  bool timedOut = false;
  size_t itemCount = 0;
};
struct ResolvedLoad {
  LoadState state = LoadState::Idle;
  bool staleItems = false;  // items shown are from an earlier reply
};
inline ResolvedLoad resolveGridSearch(const GridSearchSnapshot& s,
                                      GridTab tab) {
  // Hardened vs origin: a tab mismatch never surfaces another tab's
  // items as Loaded, and a timeout is never masked by stale items.
  if (s.tab != tab) return {LoadState::Idle, false};
  if (s.searching) return {LoadState::Loading, s.itemCount > 0};
  if (s.timedOut) return {LoadState::TimedOut, s.itemCount > 0};
  if (s.itemCount > 0) return {LoadState::Loaded, false};
  if (s.hasSearched) return {LoadState::Empty, false};
  return {LoadState::Idle, false};
}
inline bool timeoutMarksTimedOut(bool sameQuery, bool stillSearching,
                                 int64_t elapsedMs) {
  return sameQuery && stillSearching && elapsedMs >= kGridSearchTimeoutMs;
}
inline GridSearchSnapshot onDirReply(GridSearchSnapshot s, size_t items) {
  s.searching = false;
  s.hasSearched = true;
  s.timedOut = false;
  s.itemCount = items;
  return s;
}
inline GridSearchSnapshot onSearchStart(GridTab tab) {
  GridSearchSnapshot s;
  s.tab = tab;
  s.searching = true;
  s.hasSearched = false;
  s.timedOut = false;
  return s;
}
inline const char* gridTimeoutKey() { return "grid_search_timed_out"; }
inline const char* gridFailedKey() { return "grid_search_failed"; }

// D-C571-3: resident profile tabs (About/Picks/Classifieds/Notes)
// each own an AsyncLoadState; a failed load never caches as Empty,
// so re-entering the tab retries. CancellationException is rethrown
// (Qt: QFuture cancelled) and changes no state -- never Error.
enum class ProfileTab { About, Picks, Classifieds, Notes };
inline bool profileLoadShouldStart(LoadState s) {
  return s == LoadState::Idle || s == LoadState::Error;
}
inline LoadState profileOnSuccess(size_t items) {
  return items == 0 ? LoadState::Empty : LoadState::Loaded;
}
inline LoadState profileOnFailure() { return LoadState::Error; }
inline LoadState profileOnCancelled(LoadState before) { return before; }
inline const char* profileFailureKey(ProfileTab t) {
  switch (t) {
    case ProfileTab::Picks: return "profile_picks_load_failed";
    case ProfileTab::Classifieds: return "profile_classifieds_load_failed";
    case ProfileTab::Notes: return "profile_notes_load_failed";
    default: return "async_state_error_default";
  }
}

// D-C571-4: voice moderation (mute-all/unmute-all) and IM voice-call
// start: no empty catch blocks. Failure -> Error banner, dismiss ->
// Idle; both the permission callback and the button click paths.
enum class VoiceAction { MuteAll, UnmuteAll, StartImCall };
inline ActionState voiceOnFailure() { return ActionState::Error; }
inline ActionState voiceOnDismiss() { return ActionState::Idle; }
inline const char* voiceFailureKey(VoiceAction a) {
  switch (a) {
    case VoiceAction::MuteAll: return "voice_moderation_mute_all_failed";
    case VoiceAction::UnmuteAll: return "voice_moderation_unmute_all_failed";
    default: return "voice_call_start_failed";
  }
}

// D-C571-5: inventory properties save keeps the sheet/dialog open
// with inline Error on failure; attach (all 3 call sites) and
// take-off check their boolean result -- false is user-visible
// Error naming the item, never a silent no-op.
inline bool propertiesSheetStaysOpen(ActionState s) {
  return s == ActionState::Error || s == ActionState::Running;
}
inline ActionState boolActionFeedback(bool ok) {
  return ok ? ActionState::Success : ActionState::Error;
}
inline const char* attachFailureKey() { return "inventory_attach_failed"; }
inline const char* takeoffFailureKey() { return "inventory_takeoff_failed"; }
inline bool failureNamesItem(const std::string& key) {
  return key == attachFailureKey() || key == takeoffFailureKey();
}

// D-C571-6: Build Studio Copy & Wear tracks Running (inline loading
// with step label) / Success (summary) / Error per stage -- folder
// create, folder refresh, wear. Unconfirmed is Error, never Success.
enum class CopyWearStage { Idle, Working, Done, Unconfirmed, Failed };
inline ActionState copyWearFeedback(CopyWearStage s, bool hasLocalError) {
  switch (s) {
    case CopyWearStage::Working: return ActionState::Running;
    case CopyWearStage::Done: return ActionState::Success;
    case CopyWearStage::Unconfirmed:
    case CopyWearStage::Failed: return ActionState::Error;
    default: return hasLocalError ? ActionState::Error : ActionState::Idle;
  }
}
inline const char* copyWearKey(const std::string& stage) {
  if (stage == "copying") return "world_build_studio_copying_contents";
  if (stage == "folder_create")
    return "world_build_studio_copy_folder_create_failed";
  if (stage == "folder_refresh")
    return "world_build_studio_copy_folder_refresh_failed";
  if (stage == "wear") return "world_build_studio_copy_wear_failed";
  return "";
}

// D-C571-7: AO folder pickers (animations + notecards): fetch
// failure -> Error with Retry; cancellation -> Idle (not Error,
// not Empty). Picker resolution hardened vs origin: Idle stays
// Idle instead of collapsing to Empty before any fetch ran.
enum class AoPicker { Animations, Notecards };
inline const char* aoFailureKey(AoPicker p) {
  return p == AoPicker::Animations ? "world_ao_load_animations_failed"
                                   : "world_ao_load_notecards_failed";
}
inline LoadState aoOnCancelled() { return LoadState::Idle; }
inline ResolvedLoad resolveInventoryPicker(LoadState folder,
                                           size_t itemCount) {
  switch (folder) {
    case LoadState::Loading: return {LoadState::Loading, itemCount > 0};
    case LoadState::Error: return {LoadState::Error, itemCount > 0};
    case LoadState::TimedOut: return {LoadState::TimedOut, itemCount > 0};
    case LoadState::Idle: return {LoadState::Idle, false};
    case LoadState::Empty:
    case LoadState::Loaded:
      return itemCount == 0 ? ResolvedLoad{LoadState::Empty, false}
                            : ResolvedLoad{LoadState::Loaded, false};
  }
  return {LoadState::Idle, false};
}

// D-C571-8: Qt6 presentation. Container: Idle->idle content,
// Loading->spinner+label, Loaded->content, Empty->polite text +
// optional action, TimedOut/Error->failure card (schedule/error
// icon, error palette roles, Retry). Banner: Idle->hidden,
// Running->inline spinner, Success/Error->card with Dismiss and
// (Error only) Retry. Status changes announce politely via a
// pre-existing AT-SPI live region (never assertive, never a fresh
// region per state -- c555/c556 rule); actions are real QPushButtons,
// >=48 logical px, Tab-reachable, Enter activates, Esc dismisses.
enum class BannerIcon { None, Schedule, ErrorOutline, CheckCircle };
inline BannerIcon loadIcon(LoadState s) {
  if (s == LoadState::TimedOut) return BannerIcon::Schedule;
  if (s == LoadState::Error) return BannerIcon::ErrorOutline;
  return BannerIcon::None;
}
inline BannerIcon actionIcon(ActionState s) {
  if (s == ActionState::Error) return BannerIcon::ErrorOutline;
  if (s == ActionState::Success) return BannerIcon::CheckCircle;
  return BannerIcon::None;
}
inline const char* liveRegionPoliteness() { return "polite"; }
inline bool liveRegionPreExisting() { return true; }
inline bool bannerVisible(ActionState s) { return s != ActionState::Idle; }
inline std::string objectName(const std::string& prefix, LoadState s) {
  if (prefix.empty()) return "";
  return prefix + "_" + loadStateName(s);
}
inline std::string retryObjectName(const std::string& prefix) {
  return prefix.empty() ? "" : prefix + "_retry";
}
inline const char* retryLabelKey() { return "action_retry"; }
inline const char* dismissLabelKey() { return "social_info_dismiss"; }
inline bool actionTargetOk(int wPx, int hPx) {
  return wPx >= kMinActionTargetPx && hPx >= kMinActionTargetPx;
}
inline const std::vector<std::string>& newStringKeys() {
  static const std::vector<std::string> keys = {
      "async_state_empty_default", "async_state_timeout_default",
      "async_state_error_default", "grid_search_timed_out",
      "grid_search_failed", "profile_picks_load_failed",
      "profile_classifieds_load_failed", "profile_notes_load_failed",
      "voice_moderation_mute_all_failed",
      "voice_moderation_unmute_all_failed", "voice_call_start_failed",
      "inventory_attach_failed", "inventory_takeoff_failed",
      "world_build_studio_copying_contents",
      "world_build_studio_copy_folder_create_failed",
      "world_build_studio_copy_folder_refresh_failed",
      "world_build_studio_copy_wear_failed",
      "world_ao_load_animations_failed",
      "world_ao_load_notecards_failed"};
  return keys;
}
inline bool isNewStringKey(const std::string& k) {
  for (const auto& key : newStringKeys())
    if (key == k) return true;
  return false;
}

inline bool planOk(bool loadStates, bool gridSearch, bool profileTabs,
                   bool voiceFeedback, bool inventoryFeedback,
                   bool copyWear, bool aoPickers, bool qtPresentation,
                   bool i18n, bool noSilentFailure) {
  return loadStates && gridSearch && profileTabs && voiceFeedback &&
         inventoryFeedback && copyWear && aoPickers && qtPresentation &&
         i18n && noSilentFailure;
}

}  // namespace linkpoint::asyncstate
