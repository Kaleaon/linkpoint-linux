/* OutfitRemoveLinkGuardPolicy — mirror cycle 680 (Linux).
 *
 * Origin: Linkpoint-Android 124577fc..07351bd1 (57 commits /
 * 139 files) + Apple d755a055..f4762078 (20/35), exact via
 * PAT compare. Genuine bounded delta mirrored here:
 * 285b678f "Restrict saved outfit item removal to ASSET_LINK
 * entries" (InventoryActionLogic + SavedOutfitContentsList).
 * Rest of both bursts stays queued (Apple burst remainder,
 * Find Original, reminders, data-saver, ...).
 *
 * Linux gap was real: c678 OutfitItemActionsPolicy set
 * canRemoveFromOutfit=true unconditionally and always showed
 * the overflow button, so an original (non-link) asset placed
 * directly in an outfit folder could be permanently deleted
 * by "Remove from outfit", and a row with zero actions still
 * showed an empty overflow menu.
 *
 * D-C680-1  classification + resolution: removal iff the
 *           outfit entry itself is ASSET_LINK (24); resolved
 *           target type never authorises removal.
 * D-C680-2  overflow visibility: hasOverflowActions =
 *           canAdd || canWearReplace || isWorn ||
 *           canRemoveFromOutfit (Android verbatim); empty
 *           overflow button is hidden, not disabled.
 * D-C680-3  execution guard: non-link rejected BEFORE the
 *           connected check and removeItem is never invoked;
 *           link removal uses the link's own id.
 * D-C680-4  consumer: counters, status line, teardown;
 *           stale-row dispatch re-checks entry type.
 *
 * Qt parameters: expanded outfit child rows (QTreeWidget),
 * overflow QToolButton hidden when hasOverflowActions is
 * false, Remove QMenu action only for link entries,
 * keyboard-first, AT-SPI labels unchanged. Qt-free header;
 * Qt6/moc + base .so inventory feed U-66 pending, labelled. */
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "linkpoint_linux/OutfitItemActionsPolicy.h"

namespace linkpoint::outfitremove {

inline constexpr int kCycle = 680;
inline constexpr int kDecisions = 4;
inline constexpr int kAssetLink = 24;
inline constexpr int kAssetLinkFolder = 25;
inline constexpr int kAssetNotecard = 7;
inline const char* kOverflowObjectName = "outfit_item_overflow";
inline const char* kRemoveObjectName = "outfit_item_menu_remove";
inline const char* kStatusKey = "shell.outfits.remove_status";

/* ---- D-C680-1: classification + resolution ---- */
enum class EntryKind { Link, LinkFolder, Original, Unknown };

inline EntryKind classify(int entryAssetType) {
  if (entryAssetType == kAssetLink) return EntryKind::Link;
  if (entryAssetType == kAssetLinkFolder)
    return EntryKind::LinkFolder;
  if (entryAssetType < 0) return EntryKind::Unknown;
  return EntryKind::Original;
}
inline const char* entryKindKey(EntryKind k) {
  switch (k) {
    case EntryKind::Link: return "link";
    case EntryKind::LinkFolder: return "link_folder";
    case EntryKind::Original: return "original";
    case EntryKind::Unknown: return "unknown";
  }
  return "unknown";
}
inline bool canRemoveFromOutfit(int entryAssetType) {
  return entryAssetType == kAssetLink;
}

/* Resolve through c678, then apply the link guard using the
 * ENTRY type. The resolved target's type (effectiveAssetType)
 * must never authorise deleting an original. */
inline outfititem::ItemActionState resolveGuarded(
    outfititem::ItemInputs in, int entryAssetType) {
  in.entryAssetType = entryAssetType;
  auto s = outfititem::resolve(in);
  s.canRemoveFromOutfit = canRemoveFromOutfit(entryAssetType);
  return s;
}

/* ---- D-C680-2: overflow visibility ---- */
inline bool hasOverflowActions(
    const outfititem::ItemActionState& s) {
  return s.canAdd || s.canWearReplace || s.isWorn ||
         s.canRemoveFromOutfit;
}

struct RowGuard {
  bool primaryVisible = false;
  bool overflowVisible = false;
  bool overflowEnabled = false;
  bool removeEntryVisible = false;
  std::size_t overflowEntryCount = 0;
};

inline RowGuard projectRowGuard(
    const outfititem::ItemActionState& s, bool mutations) {
  RowGuard r;
  auto base = outfititem::projectRow(s, mutations);
  r.primaryVisible = base.primaryVisible;
  r.overflowVisible = hasOverflowActions(s);
  r.overflowEnabled = r.overflowVisible && mutations;
  r.removeEntryVisible = s.canRemoveFromOutfit;
  r.overflowEntryCount =
      outfititem::overflowMenu(s, mutations).size();
  return r;
}

/* ---- D-C680-3: execution guard ---- */
enum class RemoveOutcome {
  Removed, RejectedNonLink, NotConnected, RefusedStale
};
inline const char* removeOutcomeKey(RemoveOutcome o) {
  switch (o) {
    case RemoveOutcome::Removed: return "removed";
    case RemoveOutcome::RejectedNonLink:
      return "rejected_non_link";
    case RemoveOutcome::NotConnected: return "not_connected";
    case RemoveOutcome::RefusedStale: return "refused_stale";
  }
  return "refused_stale";
}

struct RemovePlan {
  RemoveOutcome outcome = RemoveOutcome::RefusedStale;
  bool invokeRemove = false;   /* removeItem seam may run */
  std::string removeId;        /* link's own id, never target */
  bool isError = true;
  std::string statusText;
};

/* Android order verbatim: non-link rejection first (even
 * while disconnected), then connected check, then remove
 * by the link entry's own id. */
inline RemovePlan planRemove(const std::string& entryId,
                             int entryAssetType,
                             bool connected,
                             const std::string& successText,
                             const std::string& failureText) {
  RemovePlan p;
  if (!canRemoveFromOutfit(entryAssetType)) {
    p.outcome = RemoveOutcome::RejectedNonLink;
    p.statusText = failureText;
    return p;
  }
  if (!connected) {
    p.outcome = RemoveOutcome::NotConnected;
    p.statusText = "Not connected";
    return p;
  }
  if (entryId.empty()) {
    p.outcome = RemoveOutcome::RefusedStale;
    p.statusText = failureText;
    return p;
  }
  p.outcome = RemoveOutcome::Removed;
  p.invokeRemove = true;
  p.removeId = entryId;
  p.isError = false;
  p.statusText = successText;
  return p;
}

/* Stale-row re-check: a row resolved when the entry was a
 * link must not dispatch Remove after the entry changed. */
inline bool dispatchStillValid(
    const outfititem::ItemActionState& resolved,
    int currentEntryAssetType) {
  return !resolved.canRemoveFromOutfit ||
         canRemoveFromOutfit(currentEntryAssetType);
}

/* ---- D-C680-4: consumer ---- */
struct Consumer {
  std::uint64_t resolvedRows = 0;
  std::uint64_t linkRows = 0;
  std::uint64_t originalRows = 0;
  std::uint64_t hiddenOverflow = 0;
  std::uint64_t removals = 0;
  std::uint64_t rejectedNonLink = 0;
  bool tornDown = false;

  outfititem::ItemActionState resolve(
      const outfititem::ItemInputs& in, int entryAssetType) {
    auto s = resolveGuarded(in, entryAssetType);
    if (!tornDown) {
      resolvedRows++;
      if (canRemoveFromOutfit(entryAssetType)) linkRows++;
      else originalRows++;
      if (!hasOverflowActions(s)) hiddenOverflow++;
    }
    return s;
  }
  RemovePlan remove(const std::string& entryId,
                    int entryAssetType, bool connected,
                    const std::string& ok,
                    const std::string& fail) {
    if (tornDown) {
      RemovePlan p; p.statusText = fail; return p;
    }
    auto p = planRemove(entryId, entryAssetType, connected,
                        ok, fail);
    if (p.invokeRemove) removals++;
    if (p.outcome == RemoveOutcome::RejectedNonLink)
      rejectedNonLink++;
    return p;
  }
  std::string statusLine() const {
    return std::string(kStatusKey) +
           " rows=" + std::to_string(resolvedRows) +
           " links=" + std::to_string(linkRows) +
           " originals=" + std::to_string(originalRows) +
           " hidden=" + std::to_string(hiddenOverflow) +
           " removed=" + std::to_string(removals) +
           " rejected=" + std::to_string(rejectedNonLink);
  }
  void teardown() { tornDown = true; }
};

inline bool outfitRemoveOk680() {
  outfititem::ItemInputs jacket;
  jacket.linkId = "orig1"; jacket.itemName = "Jacket";
  jacket.isWearable = true; jacket.wearableLayering = true;
  auto orig = resolveGuarded(jacket, 5 /* clothing */);
  outfititem::ItemInputs note;
  note.linkId = "note1"; note.itemName = "Instructions";
  auto n = resolveGuarded(note, kAssetNotecard);
  auto link = resolveGuarded(jacket, kAssetLink);
  auto rej = planRemove("orig1", 5, true, "Removed", "No");
  auto ok = planRemove("link9", kAssetLink, true,
                       "Removed", "No");
  return !orig.canRemoveFromOutfit && orig.canAdd &&
         hasOverflowActions(orig) &&
         !n.canRemoveFromOutfit && !hasOverflowActions(n) &&
         link.canRemoveFromOutfit &&
         !rej.invokeRemove && ok.invokeRemove &&
         ok.removeId == "link9" &&
         classify(kAssetLinkFolder) == EntryKind::LinkFolder;
}

}  // namespace linkpoint::outfitremove
