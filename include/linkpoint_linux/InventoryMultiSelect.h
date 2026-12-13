/* InventoryMultiSelect.h — mirror cycle 547 (Linux leg).
 * Target: Android PR #356 "feat(inventory): add multi-select
 * mode and bulk actions", merge
 * b281bbdf8a3e8e97492538e99d96fd8553b3b683, head
 * e39e199208d6de24855faf2944606e9fedce15a0, base
 * bfc2a50d3709cd1995047a3cbf16829ca5e51e1e, 1 commit, 7 files
 * +2054/-641, read exact via PAT gh.py pulls/356+files
 * (GH_LIMIT=10000000, uppercase).
 *
 * Android semantics (exact): immutable InventorySelectionState
 * (enter with optional initial id, exit clears, toggle forces
 * mode on, selectAll unions visible ids, clear keeps mode,
 * retainValid prunes stale ids). bulkCapabilitiesFor is the
 * intersection over targets of Move / Delete-to-Trash / Wear-Add
 * / Detach / Share: any folder kills Wear-Add+Detach; a
 * protected folder (system folder, root, Trash root typeDefault
 * 14, Lost & Found root typeDefault 16) kills Move+Trash+Share
 * and sets hasProtectedSelection; trashed or non-wearable/
 * attachable items kill Wear-Add; Detach needs every item worn
 * non-body-part or attached; requiresNoCopyTransferConfirm only
 * when Share survives. eligibleBulkMoveTargets excludes Trash
 * subtree and every selected folder's subtree (cycle guard).
 * Session bulk ops (move/trash/wear-add/detach/share) dedupe
 * ids, run folders-then-items sequentially, collect
 * BulkInventoryResult{succeeded,failed,failedIds,errors} with
 * (done,total) progress, rethrow cancellation, and pace
 * sequential UDP fallback by UDP_BULK_THROTTLE_MS=50 between
 * items (move/trash only when InventoryAPIv3 cap absent/blank
 * or AIS disabled; wear/detach/share always). Trash op guards
 * protected folders in-session; wear/add classifies effective
 * asset type 5/13 wear, 6/49 attach, else unsupported. UI:
 * Select toolbar toggle, long-press entry, checkbox rows,
 * Select All / Clear, Back exits mode first, contextual bulk
 * bar with inline progress, ONE destructive confirm for bulk
 * Trash, move destination picker (searchable), share resident
 * picker with no-copy confirm, completion snackbar via
 * formatBulkActionSummary exact strings.
 *
 * Credits: c473 InventoryTabs (protected defaults), c493
 * OutfitActions (wear/detach), c499 RecentGive (share),
 * c461/c483/c500 inventory streaming/parent/batch-fetch.
 * Not duplicated: no prior Linux multi-select/bulk contract.
 * Linux translation (Qt parameters, not a copy): mouse+
 * keyboard QItemSelectionModel ExtendedSelection — Ctrl+click
 * toggles, Shift+click ranges from the anchor, Ctrl+A selects
 * exactly the visible rows, Esc exits, Delete opens the single
 * Trash confirm, current index stays distinct from selection,
 * Edit-menu + context-menu bulk actions mirror the bulk bar,
 * status-bar progress, one AT-SPI summary announcement.
 * Contract only: Qt6, base linux .so and live inventory are
 * U-66 pending, labelled. Base untouched (U-67).
 */
#pragma once
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::invmultiselect {

inline constexpr int32_t kPrNumber = 356;
inline constexpr int32_t kPrFiles = 7;
inline constexpr int32_t kPrAdd = 2054;
inline constexpr int32_t kPrDel = 641;
inline constexpr int32_t kPrCommits = 1;
inline constexpr int32_t kDefectCount = 8;
inline constexpr const char* kMergeSha =
    "b281bbdf8a3e8e97492538e99d96fd8553b3b683";
inline constexpr const char* kHeadSha =
    "e39e199208d6de24855faf2944606e9fedce15a0";
inline constexpr const char* kBaseSha =
    "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e";

/* D-C547-1 exact constants. */
inline constexpr int32_t kFolderTypeTrash = 14;
inline constexpr int32_t kFolderTypeLostAndFound = 16;
inline constexpr int64_t kUdpBulkThrottleMs = 50;
inline constexpr const char* kAisCap = "InventoryAPIv3";
inline bool isWearAssetType(int32_t t) { return t == 5 || t == 13; }
inline bool isAttachAssetType(int32_t t) { return t == 6 || t == 49; }

/* D-C547-2 selection state: ordered unique ids (Android Set
 * order is unstable; Linux keeps selection order for a stable
 * bulk order). Anchor is the Qt current-index/range origin. */
struct SelectionState {
  bool multiSelectMode = false;
  std::vector<std::string> selectedIds;
  std::string anchorId;
  int32_t selectedCount() const {
    return static_cast<int32_t>(selectedIds.size());
  }
  bool hasSelection() const { return !selectedIds.empty(); }
  bool contains(const std::string& id) const {
    for (auto& s : selectedIds) if (s == id) return true;
    return false;
  }
};
inline SelectionState enterMultiSelect(SelectionState s,
                                       const std::string& initialId = "") {
  s.multiSelectMode = true;
  if (!initialId.empty() && !s.contains(initialId)) {
    s.selectedIds.push_back(initialId);
    s.anchorId = initialId;
  }
  return s;
}
inline SelectionState exitMultiSelect() { return SelectionState{}; }
inline SelectionState toggle(SelectionState s, const std::string& id) {
  s.multiSelectMode = true;
  if (id.empty()) return s;
  for (auto it = s.selectedIds.begin(); it != s.selectedIds.end(); ++it)
    if (*it == id) { s.selectedIds.erase(it); s.anchorId = id; return s; }
  s.selectedIds.push_back(id);
  s.anchorId = id;
  return s;
}
/* Qt Ctrl+A: exactly the visible rows. Android unions, which
 * lets off-screen ids ride into a bulk op unseen (defect). */
inline SelectionState selectAllVisible(SelectionState s,
    const std::vector<std::string>& visibleIds) {
  s.multiSelectMode = true;
  s.selectedIds.clear();
  for (auto& id : visibleIds)
    if (!id.empty() && !s.contains(id)) s.selectedIds.push_back(id);
  if (!s.selectedIds.empty() && !s.contains(s.anchorId))
    s.anchorId = s.selectedIds.front();
  return s;
}
/* Shift+click range over the visible order, anchor-inclusive;
 * additive keeps the prior selection (Ctrl+Shift+click). */
inline SelectionState rangeSelect(SelectionState s,
    const std::vector<std::string>& visibleOrder,
    const std::string& targetId, bool additive) {
  s.multiSelectMode = true;
  int32_t a = -1, b = -1;
  for (int32_t i = 0; i < static_cast<int32_t>(visibleOrder.size()); i++) {
    if (visibleOrder[i] == s.anchorId) a = i;
    if (visibleOrder[i] == targetId) b = i;
  }
  if (b < 0) return s;
  if (a < 0) a = b;
  if (!additive) s.selectedIds.clear();
  int32_t lo = a < b ? a : b, hi = a < b ? b : a;
  for (int32_t i = lo; i <= hi; i++)
    if (!s.contains(visibleOrder[i]))
      s.selectedIds.push_back(visibleOrder[i]);
  return s;
}
inline SelectionState clearSelection(SelectionState s) {
  s.selectedIds.clear();  /* mode stays open (Android exact) */
  return s;
}
inline SelectionState retainValid(SelectionState s,
    const std::set<std::string>& validIds) {
  std::vector<std::string> kept;
  for (auto& id : s.selectedIds)
    if (validIds.count(id)) kept.push_back(id);
  s.selectedIds = kept;
  if (!s.contains(s.anchorId)) s.anchorId.clear();
  return s;
}

/* D-C547-3 protected guard + target resolution. */
struct FolderInfo {
  std::string id;
  int32_t typeDefault = -1;
  bool isRoot = false;
  bool isProtectedSystem = false;
  bool isTrashRoot = false;
};
inline bool isProtectedForBulkDelete(const FolderInfo& f) {
  return f.isProtectedSystem || f.isRoot || f.isTrashRoot ||
         f.typeDefault == kFolderTypeTrash ||
         f.typeDefault == kFolderTypeLostAndFound;
}
struct ResolvedTarget { std::string id; bool isFolder; bool ambiguous; };
inline std::vector<ResolvedTarget> resolveSelectedTargets(
    const std::vector<std::string>& selectedIds,
    const std::set<std::string>& folderIds,
    const std::set<std::string>& itemIds) {
  std::vector<ResolvedTarget> out;
  std::set<std::string> seen;
  for (auto& id : selectedIds) {
    if (!seen.insert(id).second) continue;
    bool folder = folderIds.count(id) != 0;
    bool item = itemIds.count(id) != 0;
    if (!folder && !item) continue;  /* stale id dropped */
    out.push_back({id, folder, folder && item});
  }
  return out;
}

/* D-C547-4 bulk capability intersection (Android exact rules;
 * duplicate ids counted once). Per-target single caps come
 * from the existing single-action logic (c473/c493/c499). */
struct TargetCaps {
  std::string id;
  bool isFolder = false;
  bool protectedForBulkDelete = false;
  bool canMove = false;
  bool canMoveToTrash = false;
  bool canShare = false;
  bool requiresNoCopyTransferConfirm = false;
  bool inTrash = false;
  bool wearableOrAttachable = false;
  bool wornNonBodyPart = false;
  bool attached = false;
};
struct BulkCapabilities {
  int32_t selectedCount = 0;
  bool canMove = false, canMoveToTrash = false;
  bool canWearOrAdd = false, canDetach = false, canShare = false;
  bool requiresNoCopyTransferConfirm = false;
  bool hasProtectedSelection = false;
  bool hasAnyAction() const {
    return canMove || canMoveToTrash || canWearOrAdd ||
           canDetach || canShare;
  }
};
inline BulkCapabilities bulkCapabilitiesFor(
    const std::vector<TargetCaps>& targets) {
  BulkCapabilities c;
  std::set<std::string> seen;
  bool first = true;
  bool anyNoCopy = false;
  for (auto& t : targets) {
    if (!seen.insert(t.id).second) continue;
    c.selectedCount++;
    if (first) {
      c.canMove = c.canMoveToTrash = c.canWearOrAdd =
          c.canDetach = c.canShare = true;
      first = false;
    }
    if (t.protectedForBulkDelete) {
      c.hasProtectedSelection = true;
      c.canMove = c.canMoveToTrash = c.canShare = false;
    }
    if (!t.canMove) c.canMove = false;
    if (!t.canMoveToTrash) c.canMoveToTrash = false;
    if (!t.canShare) c.canShare = false;
    if (t.requiresNoCopyTransferConfirm) anyNoCopy = true;
    if (t.isFolder) {
      c.canWearOrAdd = false;
      c.canDetach = false;
    } else {
      if (t.inTrash || !t.wearableOrAttachable)
        c.canWearOrAdd = false;
      if (!t.wornNonBodyPart && !t.attached) c.canDetach = false;
    }
  }
  c.requiresNoCopyTransferConfirm = c.canShare && anyNoCopy;
  return c;
}

/* D-C547-5 eligible bulk-move destinations: exclude Trash
 * subtree and every selected folder + descendants. A candidate
 * that is the current parent of every target is a no-op move
 * and is flagged, not silently offered. */
struct MoveCandidate {
  std::string id;
  bool inTrashSubtree = false;
  bool isSelectedFolderOrDescendant = false;
  bool isCurrentParentOfAll = false;
};
struct MoveDestination { std::string id; bool noOp; };
inline std::vector<MoveDestination> eligibleBulkMoveTargets(
    const std::vector<MoveCandidate>& candidates) {
  std::vector<MoveDestination> out;
  for (auto& c : candidates) {
    if (c.inTrashSubtree || c.isSelectedFolderOrDescendant)
      continue;
    out.push_back({c.id, c.isCurrentParentOfAll});
  }
  return out;
}

/* D-C547-6 bulk execution plan: folders-then-items, deduped
 * across both lists (Android dedupes each list separately, so
 * one id in both runs twice — defect). Throttle 50 ms between
 * items, never after the last; move/trash only on UDP
 * fallback, wear/detach/share always. */
enum class BulkOp { Move, Trash, WearOrAdd, Detach, Share };
inline bool throttleApplies(BulkOp op, bool aisCapPresent,
                            bool aisDisabled) {
  if (op == BulkOp::Move || op == BulkOp::Trash)
    return !aisCapPresent || aisDisabled;
  return true;
}
struct BulkPlan {
  std::vector<std::string> order;
  bool throttle = false;
  int64_t totalDelayMs = 0;
};
inline BulkPlan planBulk(BulkOp op,
    const std::vector<std::string>& folderIds,
    const std::vector<std::string>& itemIds,
    bool aisCapPresent, bool aisDisabled) {
  BulkPlan p;
  std::set<std::string> seen;
  for (auto& id : folderIds)
    if (!id.empty() && seen.insert(id).second) p.order.push_back(id);
  for (auto& id : itemIds)
    if (!id.empty() && seen.insert(id).second) p.order.push_back(id);
  p.throttle = throttleApplies(op, aisCapPresent, aisDisabled);
  if (p.throttle && p.order.size() > 1)
    p.totalDelayMs = kUdpBulkThrottleMs *
        static_cast<int64_t>(p.order.size() - 1);
  return p;
}
/* In-session guards for every op, not only Trash (Android
 * move/share bulk rely on UI caps alone — defect). */
enum class Guard { Allowed, ProtectedFolder, UnknownFolder,
                   DestinationInOwnSubtree, NotTransferable,
                   UnsupportedAssetType, NoRecipient };
inline Guard trashGuard(bool folderKnown, const FolderInfo& f) {
  if (!folderKnown) return Guard::UnknownFolder;
  if (isProtectedForBulkDelete(f)) return Guard::ProtectedFolder;
  return Guard::Allowed;
}
inline Guard moveGuard(const FolderInfo& f, bool isFolder,
                       bool destinationInOwnSubtree) {
  if (isFolder && isProtectedForBulkDelete(f))
    return Guard::ProtectedFolder;
  if (isFolder && destinationInOwnSubtree)
    return Guard::DestinationInOwnSubtree;
  return Guard::Allowed;
}
inline Guard shareGuard(const TargetCaps& t,
                        const std::string& recipientId) {
  if (recipientId.empty()) return Guard::NoRecipient;
  if (t.protectedForBulkDelete) return Guard::ProtectedFolder;
  if (!t.canShare) return Guard::NotTransferable;
  return Guard::Allowed;
}
enum class WearAction { Wear, Attach, Unsupported };
inline WearAction wearActionFor(int32_t effectiveAssetType) {
  if (isWearAssetType(effectiveAssetType)) return WearAction::Wear;
  if (isAttachAssetType(effectiveAssetType)) return WearAction::Attach;
  return WearAction::Unsupported;
}

/* D-C547-7 result + summary (exact Android strings; negative
 * counts clamped). Partial failure keeps failed ids selected
 * for retry instead of exiting mode unconditionally. */
struct BulkResult {
  int32_t succeeded = 0, failed = 0;
  std::vector<std::string> failedIds;
  int32_t total() const { return succeeded + failed; }
  bool allSucceeded() const { return failed == 0 && succeeded > 0; }
  bool hasFailures() const { return failed > 0; }
};
inline std::string formatBulkActionSummary(
    const std::string& actionPastTense, int32_t succeeded,
    int32_t failed) {
  if (succeeded < 0) succeeded = 0;
  if (failed < 0) failed = 0;
  std::string noun = succeeded == 1 ? "item" : "items";
  if (failed == 0 && succeeded > 0)
    return actionPastTense + " " + std::to_string(succeeded) +
           " " + noun + ".";
  if (succeeded > 0 && failed > 0)
    return actionPastTense + " " + std::to_string(succeeded) +
           " " + noun + " (" + std::to_string(failed) +
           " failed).";
  if (failed > 0)
    return "Failed for " + std::to_string(failed) +
           (failed == 1 ? " item." : " items.");
  return "No items were changed.";
}
inline SelectionState afterBulk(const SelectionState& s,
                                const BulkResult& r) {
  if (r.failed == 0) return exitMultiSelect();
  SelectionState next;
  next.multiSelectMode = true;
  std::set<std::string> failed(r.failedIds.begin(),
                               r.failedIds.end());
  for (auto& id : s.selectedIds)
    if (failed.count(id)) next.selectedIds.push_back(id);
  if (!next.selectedIds.empty())
    next.anchorId = next.selectedIds.front();
  return next;
}

/* D-C547-8 Linux shell surface: bulk bar + Edit/context menus
 * share one enablement source; busy disables every action and
 * shows progress; Delete asks once for the whole selection;
 * Esc exits mode before any other back navigation. */
struct ShellSurface {
  bool bulkBarVisible = false;
  bool moveEnabled = false, trashEnabled = false;
  bool wearEnabled = false, detachEnabled = false;
  bool shareEnabled = false, selectAllEnabled = false;
  bool clearEnabled = false;
  bool confirmTrashOnce = false;
  std::string progressText;
  bool announceSummaryOnce = false;
};
inline ShellSurface shellSurface(const SelectionState& s,
    const BulkCapabilities& caps, bool busy,
    const std::string& verb, int32_t done, int32_t total,
    bool isOwnerWindow) {
  ShellSurface out;
  out.bulkBarVisible = s.multiSelectMode && s.hasSelection();
  out.selectAllEnabled = s.multiSelectMode && !busy;
  out.clearEnabled = out.bulkBarVisible && !busy;
  if (out.bulkBarVisible && !busy) {
    out.moveEnabled = caps.canMove;
    out.trashEnabled = caps.canMoveToTrash;
    out.wearEnabled = caps.canWearOrAdd;
    out.detachEnabled = caps.canDetach;
    out.shareEnabled = caps.canShare;
    out.confirmTrashOnce = caps.canMoveToTrash;
  }
  if (busy && total > 0)
    out.progressText = verb + " " + std::to_string(done) +
                       " of " + std::to_string(total) + "…";
  out.announceSummaryOnce = isOwnerWindow;
  return out;
}
enum class KeyAction { None, ExitMultiSelect, SelectAllVisible,
                       ConfirmTrash, ToggleCurrent };
inline KeyAction keyAction(const std::string& key, bool ctrl,
                           const SelectionState& s,
                           const BulkCapabilities& caps,
                           bool busy) {
  if (busy) return KeyAction::None;
  if (key == "Escape" && s.multiSelectMode)
    return KeyAction::ExitMultiSelect;
  if (ctrl && (key == "a" || key == "A") && s.multiSelectMode)
    return KeyAction::SelectAllVisible;
  if (ctrl && key == "space") return KeyAction::ToggleCurrent;
  if (key == "Delete" && s.hasSelection() && caps.canMoveToTrash)
    return KeyAction::ConfirmTrash;
  return KeyAction::None;
}

/* Plan gate + defects not copied (8): selectAll unioning
 * off-screen ids into unseen bulk ops; Set-order bulk order
 * with folder/item id collision silently folder-first;
 * duplicate targets inflating selectedCount; same id in
 * folder+item lists executing twice; move/share bulk with no
 * in-session protected/destination/recipient guard (UI caps
 * only); unknown folder reported as protected in trash op;
 * mode exited + selection dropped even when every item
 * failed (no retry); empty bulk throwing when disconnected
 * instead of returning a zero result, and cancellation
 * discarding the partial result. */
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::invmultiselect
