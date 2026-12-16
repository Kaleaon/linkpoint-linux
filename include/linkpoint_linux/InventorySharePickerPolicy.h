/* InventorySharePickerPolicy.h — mirror cycle 677.
 * Origin: Linkpoint-Android 59167024..400e4663
 * (5 commits/26f exact via PAT compare), genuine
 * delta 8621cc13 "add shared inventory share
 * picker sheet to IM, profiles, and friends"
 * (PR #1178): one shared picker opened for a
 * recipient resident from the 1-to-1 IM leading
 * control, the friend detail chip, and the
 * profile dialog button; browse the current
 * folder or global-search loaded inventory;
 * items dispatch directly, no-copy items and
 * every folder confirm first, folders with an
 * unloaded subtree prefetch + re-verify before
 * the confirm enables; outcome feedback returns
 * to the originating surface by recipient +
 * monotonic sequence. The same range's gradle
 * build fix (760755af, PR #1189) and the
 * 11-locale string additions are build/resource
 * only — no Linux shell contract beyond the
 * catalogue keys below. Apple 60772092..7073195e
 * head is a CI/localization merge — no delta.
 * Linux gap was real: c562 owns the canonical
 * give sender and c473 the share guards, but no
 * recipient-targeted picker policy, browse/
 * search filter, candidate evaluation, or
 * confirm/prefetch consumer existed.
 * Linux parameters: desktop keyboard/mouse
 * shell, Qt 6 + Vulkan over the base
 * linuxX64/linuxArm64 C ABI. The Qt dialog
 * supplies inventory rows + catalogue text and
 * routes dispatch through the c562 canonical
 * sender; this policy owns eligibility,
 * filtering, evaluation, and consumer state
 * only. Qt6/moc compile and the base .so are
 * U-66 pending, labelled; arm64 CI pending.
 * Find Original (#1086) stays queued.
 * Never invent protocol behaviour. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace linkpoint::sharepicker {

inline constexpr int kCycle = 677;
inline constexpr int kDecisions = 4;
inline constexpr int kEntrySurfaceCount = 3;
inline constexpr std::uint32_t kPermTransfer = 0x2000u;
inline constexpr std::uint32_t kPermCopy = 0x8000u;
inline constexpr int kAssetTexture = 0;
inline constexpr int kAssetLandmark = 3;
inline constexpr int kAssetNotecard = 7;
inline constexpr int kAssetLink = 24;
inline constexpr int kAssetLinkFolder = 25;
inline constexpr int kAssetMaterial = 57;
inline constexpr int kFolderTypeTrash = 14;
inline constexpr int kFolderTypeCurrentOutfit = 46;
inline constexpr int kFolderTypeOutfit = 47;
inline constexpr const char* kNullUuid =
    "00000000-0000-0000-0000-000000000000";
inline constexpr const char* kDialogObjectName =
    "inventory_share_picker_dialog";
inline constexpr const char* kSearchFieldObjectName =
    "inventory_share_picker_search";
inline constexpr const char* kTitleKey =
    "inventory_share_picker_title";
inline constexpr const char* kOpenLabelKey =
    "inventory_share_picker_open_cd";
inline constexpr const char* kActionShortKey =
    "inventory_share_action_short";
inline constexpr const char* kInvalidRecipientKey =
    "inventory_share_picker_invalid_recipient";
inline constexpr const char* kEmptyKey =
    "inventory_share_picker_empty";
inline constexpr const char* kFolderConfirmTitleKey =
    "inventory_share_picker_folder_confirm_title";
inline constexpr const char* kFolderConfirmBodyKey =
    "inventory_share_picker_folder_confirm_body";
inline constexpr const char* kFolderConfirmActionKey =
    "inventory_share_picker_folder_confirm_action";
inline constexpr const char* kNoCopyTitleKey =
    "inventory_share_nocopy_title";
inline constexpr const char* kNoCopyBodyKey =
    "inventory_share_nocopy_body";
inline constexpr const char* kSuccessKey =
    "inventory_share_success";
inline constexpr const char* kStatusTextKey =
    "shell.inventory.share_picker_status";

inline bool isNullId(std::string_view id) {
  return id.empty() || id == kNullUuid;
}
inline std::string lowerAscii(std::string_view s) {
  std::string out(s);
  for (auto& c : out)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return out;
}
inline std::string trim(std::string_view s) {
  std::size_t b = 0, e = s.size();
  while (b < e && (s[b] == ' ' || s[b] == '\t' ||
                   s[b] == '\r' || s[b] == '\n')) b++;
  while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' ||
                   s[e - 1] == '\r' || s[e - 1] == '\n')) e--;
  return std::string(s.substr(b, e - b));
}

/* D-C677-1 recipient eligibility, entry surfaces,
 * and outcome feedback. The picker opens only
 * while connected, for a non-null, non-self
 * recipient (Android canOpenForRecipient +
 * ViewerHost.openInventorySharePicker, which
 * also resolves a blank name via knownName,
 * else "Resident"). Entry surfaces: IM leading
 * control, friend chip, profile button — all
 * route to the one shared picker, never a
 * per-surface copy. Android's profile button
 * shows for self and silently no-ops on open;
 * that defect is not copied: every surface
 * hides/disables for self + null alike.
 * Feedback carries recipient + monotonic seq;
 * a surface consumes only its own recipient's
 * events with seq greater than the last seen,
 * seeded at the current seq so stale feedback
 * never replays on reopen. Disconnect/logout
 * clears target + feedback. */
enum class EntrySurface { Im, Friend, Profile };
inline bool canOpenForRecipient(bool connected,
                                std::string_view selfId,
                                std::string_view recipientId) {
  return connected && !isNullId(recipientId) &&
         recipientId != selfId;
}
inline bool entryVisible(EntrySurface, std::string_view selfId,
                         std::string_view recipientId) {
  return !isNullId(recipientId) && recipientId != selfId;
}
inline bool entryEnabled(EntrySurface surface, bool connected,
                         std::string_view selfId,
                         std::string_view recipientId) {
  return entryVisible(surface, selfId, recipientId) &&
         canOpenForRecipient(connected, selfId, recipientId);
}
inline std::string resolveRecipientName(
    std::string_view supplied, std::string_view knownName) {
  if (!trim(supplied).empty()) return std::string(supplied);
  if (!trim(knownName).empty()) return std::string(knownName);
  return "Resident";
}
enum class Guard { None, Disconnected, InvalidRecipient };
inline Guard guardFor(bool connected, std::string_view selfId,
                      std::string_view recipientId) {
  if (!connected) return Guard::Disconnected;
  if (isNullId(recipientId) || recipientId == selfId)
    return Guard::InvalidRecipient;
  return Guard::None;
}
struct Feedback {
  std::string recipientId;
  std::string message;
  bool isError = false;
  std::int64_t seq = 0;
};
struct FeedbackChannel {
  std::optional<Feedback> latest;
  std::int64_t nextSeq = 0;
  Feedback report(std::string recipientId, std::string message,
                  bool isError) {
    Feedback f{std::move(recipientId), std::move(message),
               isError, ++nextSeq};
    latest = f;
    return f;
  }
  void clear() { latest.reset(); }
};
struct FeedbackCursor {
  std::int64_t lastSeenSeq = 0;
  void seed(const FeedbackChannel& ch) {
    lastSeenSeq = ch.latest ? ch.latest->seq : 0;
  }
  std::optional<Feedback> consume(const FeedbackChannel& ch,
                                  std::string_view recipientId) {
    if (!ch.latest) return std::nullopt;
    if (ch.latest->recipientId != recipientId) return std::nullopt;
    if (ch.latest->seq <= lastSeenSeq) return std::nullopt;
    lastSeenSeq = ch.latest->seq;
    return ch.latest;
  }
};

/* Inventory rows as the Qt model supplies them.
 * Ids are opaque strings here; the base .so
 * owns UUID parsing (U-66). */
struct Folder {
  std::string id;
  std::string parentId; /* empty = no parent */
  std::string name;
  int typeDefault = -1;
};
struct Item {
  std::string id;
  std::string parentId;
  std::string name;
  std::string description;
  int assetType = 6;
  std::uint32_t ownerMask = kPermCopy | kPermTransfer;
  bool isLink() const {
    return assetType == kAssetLink ||
           assetType == kAssetLinkFolder;
  }
  bool canOwnerTransfer() const {
    return (ownerMask & kPermTransfer) != 0;
  }
  bool canOwnerCopy() const {
    return (ownerMask & kPermCopy) != 0;
  }
};
struct Inventory {
  std::string rootId;
  std::string libraryRootId; /* empty = none */
  std::vector<Folder> folders;
  std::vector<Item> items;
  std::vector<std::string> loadedFolderIds;
  const Folder* folder(std::string_view id) const {
    for (const auto& f : folders)
      if (f.id == id) return &f;
    return nullptr;
  }
  bool isLoaded(std::string_view id) const {
    return std::find(loadedFolderIds.begin(),
                     loadedFolderIds.end(), id) !=
           loadedFolderIds.end();
  }
  bool isInSubtree(std::string_view id,
                   std::string_view ancestor) const {
    std::string_view cur = id;
    for (int depth = 0; depth < 512 && !cur.empty(); depth++) {
      if (cur == ancestor) return true;
      const Folder* f = folder(cur);
      if (!f) return false;
      cur = f->parentId;
    }
    return false;
  }
  std::vector<std::string> subtreeFolderIds(
      std::string_view id) const {
    std::vector<std::string> out;
    for (const auto& f : folders)
      if (isInSubtree(f.id, id)) out.push_back(f.id);
    return out;
  }
  std::optional<std::string> trashFolderId() const {
    for (const auto& f : folders)
      if (f.typeDefault == kFolderTypeTrash &&
          !isLibraryFolder(f.id))
        return f.id;
    return std::nullopt;
  }
  std::optional<std::string> currentOutfitFolderId() const {
    for (const auto& f : folders)
      if (f.typeDefault == kFolderTypeCurrentOutfit &&
          !isLibraryFolder(f.id))
        return f.id;
    return std::nullopt;
  }
  bool isLibraryFolder(std::string_view id) const {
    return !libraryRootId.empty() &&
           isInSubtree(id, libraryRootId);
  }
  bool isLibraryItem(const Item& item) const {
    return isLibraryFolder(item.parentId);
  }
  bool isProtectedFolder(std::string_view id) const {
    if (id == rootId) return true;
    const Folder* f = folder(id);
    if (!f) return false;
    return f->typeDefault != -1 &&
           f->typeDefault != kFolderTypeOutfit;
  }
  bool isFolderInTrash(std::string_view id) const {
    auto trash = trashFolderId();
    return trash && id != *trash && isInSubtree(id, *trash);
  }
  bool isItemInTrash(const Item& item) const {
    auto trash = trashFolderId();
    return trash && isInSubtree(item.parentId, *trash);
  }
  bool isCurrentOutfitFolder(std::string_view id) const {
    auto cof = currentOutfitFolderId();
    return cof && isInSubtree(id, *cof);
  }
  bool isItemInCurrentOutfit(const Item& item) const {
    auto cof = currentOutfitFolderId();
    return cof && isInSubtree(item.parentId, *cof);
  }
  std::vector<Folder> children(std::string_view id) const {
    std::vector<Folder> out;
    for (const auto& f : folders)
      if (f.parentId == id) out.push_back(f);
    std::sort(out.begin(), out.end(),
              [](const Folder& a, const Folder& b) {
                return lowerAscii(a.name) < lowerAscii(b.name);
              });
    return out;
  }
  std::vector<Item> itemsIn(std::string_view id) const {
    std::vector<Item> out;
    for (const auto& it : items)
      if (it.parentId == id) out.push_back(it);
    std::sort(out.begin(), out.end(),
              [](const Item& a, const Item& b) {
                return lowerAscii(a.name) < lowerAscii(b.name);
              });
    return out;
  }
  /* Breadcrumb names root..folder; blank names
   * render "Folder" (Android pathText). */
  std::vector<std::string> breadcrumbNames(
      std::string_view id) const {
    std::vector<std::string> rev;
    std::string_view cur = id;
    for (int depth = 0; depth < 512 && !cur.empty(); depth++) {
      const Folder* f = folder(cur);
      if (!f) break;
      rev.push_back(trim(f->name).empty() ? "Folder" : f->name);
      cur = f->parentId;
    }
    std::reverse(rev.begin(), rev.end());
    return rev;
  }
};

/* D-C677-2 browse vs global search. Blank query
 * browses direct child folders + direct items
 * of the current folder; a non-blank query
 * searches every loaded folder (root excluded)
 * by name and every item by name or
 * description, case-insensitive substring,
 * name-sorted (Android filterEntries; folders
 * keep children() order when browsing).
 * Navigating into a folder clears the query;
 * breadcrumbs + up show only while browsing;
 * refresh is connected-only and forces a
 * folder fetch, otherwise fetch only when the
 * folder is not loaded yet. */
struct VisibleEntries {
  bool isGlobalSearch = false;
  std::vector<Folder> folders;
  std::vector<Item> items;
  bool empty() const { return folders.empty() && items.empty(); }
};
inline VisibleEntries filterEntries(const Inventory& inv,
                                    std::string_view currentFolderId,
                                    std::string_view query) {
  std::string trimmed = trim(query);
  VisibleEntries out;
  if (trimmed.empty()) {
    out.isGlobalSearch = false;
    out.folders = inv.children(currentFolderId);
    out.items = inv.itemsIn(currentFolderId);
    return out;
  }
  std::string needle = lowerAscii(trimmed);
  out.isGlobalSearch = true;
  for (const auto& f : inv.folders) {
    if (f.id == inv.rootId) continue;
    if (lowerAscii(f.name).find(needle) != std::string::npos)
      out.folders.push_back(f);
  }
  for (const auto& it : inv.items) {
    if (lowerAscii(it.name).find(needle) != std::string::npos ||
        lowerAscii(it.description).find(needle) !=
            std::string::npos)
      out.items.push_back(it);
  }
  std::sort(out.folders.begin(), out.folders.end(),
            [](const Folder& a, const Folder& b) {
              return lowerAscii(a.name) < lowerAscii(b.name);
            });
  std::sort(out.items.begin(), out.items.end(),
            [](const Item& a, const Item& b) {
              return lowerAscii(a.name) < lowerAscii(b.name);
            });
  return out;
}
inline bool shouldFetchFolder(bool connected, bool loaded,
                              int refreshNonce) {
  return connected && (refreshNonce > 0 || !loaded);
}
enum class RowIcon { Texture, Material, Landmark, Notecard, Generic };
inline RowIcon iconForAssetType(int assetType) {
  switch (assetType) {
    case kAssetTexture: return RowIcon::Texture;
    case kAssetMaterial: return RowIcon::Material;
    case kAssetLandmark: return RowIcon::Landmark;
    case kAssetNotecard: return RowIcon::Notecard;
    default: return RowIcon::Generic;
  }
}

/* D-C677-3 candidate evaluation. Item order is
 * Android shareValidationError verbatim:
 * library, Current Outfit, Trash, link,
 * non-transferable; canShare also needs
 * canGive (!link && transfer). Folder order:
 * library, protected/system, Trash, Current
 * Outfit, then subtree scan — a link anywhere
 * blocks, a non-transferable item anywhere
 * blocks; no-copy descendant flags the confirm,
 * unloaded descendant flags prefetch. Both
 * flags only when canShare. Blocked rows stay
 * visible with their reason; they never
 * dispatch. */
enum class BlockReason {
  None, LibraryItem, LibraryFolder, CurrentOutfitItem,
  CurrentOutfitFolder, TrashItem, TrashFolder, LinkItem,
  FolderContainsLink, NotTransferable,
  FolderContainsNonTransferable, ProtectedFolder,
  CannotShareItem, CannotShareFolder
};
inline const char* blockReasonText(BlockReason r) {
  switch (r) {
    case BlockReason::LibraryItem:
      return "Library items cannot be shared directly. "
             "Copy the item to your inventory first.";
    case BlockReason::LibraryFolder:
      return "Library folders cannot be shared directly.";
    case BlockReason::CurrentOutfitItem:
      return "Items in Current Outfit cannot be shared directly.";
    case BlockReason::CurrentOutfitFolder:
      return "Current Outfit folders cannot be shared.";
    case BlockReason::TrashItem:
      return "Move this item out of Trash before sharing it.";
    case BlockReason::TrashFolder:
      return "Move this folder out of Trash before sharing it.";
    case BlockReason::LinkItem:
      return "Inventory links cannot be shared directly.";
    case BlockReason::FolderContainsLink:
      return "Folders containing inventory links cannot be "
             "shared directly.";
    case BlockReason::NotTransferable:
      return "This item is not transferable.";
    case BlockReason::FolderContainsNonTransferable:
      return "Folders containing non-transferable items cannot "
             "be shared.";
    case BlockReason::ProtectedFolder:
      return "System folders cannot be shared.";
    case BlockReason::CannotShareItem:
      return "This item cannot be shared.";
    case BlockReason::CannotShareFolder:
      return "This folder cannot be shared.";
    case BlockReason::None: return "";
  }
  return "";
}
struct Evaluation {
  bool canShare = false;
  bool requiresNoCopyConfirm = false;
  bool hasUnloadedSubtree = false;
  BlockReason blocked = BlockReason::None;
};
inline Evaluation evaluateItem(const Inventory& inv,
                               const Item& item) {
  BlockReason reason = BlockReason::None;
  if (inv.isLibraryItem(item)) reason = BlockReason::LibraryItem;
  else if (inv.isItemInCurrentOutfit(item))
    reason = BlockReason::CurrentOutfitItem;
  else if (inv.isItemInTrash(item)) reason = BlockReason::TrashItem;
  else if (item.isLink()) reason = BlockReason::LinkItem;
  else if (!item.canOwnerTransfer())
    reason = BlockReason::NotTransferable;
  bool canGive = !item.isLink() && item.canOwnerTransfer();
  bool capsCanShare = !inv.isLibraryItem(item) &&
                      !inv.isItemInCurrentOutfit(item) &&
                      !inv.isItemInTrash(item) && canGive;
  if (reason == BlockReason::None && !capsCanShare)
    reason = BlockReason::CannotShareItem;
  Evaluation ev;
  ev.blocked = reason;
  ev.canShare = reason == BlockReason::None && capsCanShare && canGive;
  ev.requiresNoCopyConfirm = ev.canShare && !item.canOwnerCopy();
  ev.hasUnloadedSubtree = false;
  return ev;
}
inline Evaluation evaluateFolder(const Inventory& inv,
                                 const Folder& folder) {
  BlockReason reason = BlockReason::None;
  auto trash = inv.trashFolderId();
  bool isTrashRoot = folder.typeDefault == kFolderTypeTrash ||
                     (trash && folder.id == *trash);
  if (inv.isLibraryFolder(folder.id))
    reason = BlockReason::LibraryFolder;
  else if (inv.isProtectedFolder(folder.id))
    reason = BlockReason::ProtectedFolder;
  else if (isTrashRoot || inv.isFolderInTrash(folder.id))
    reason = BlockReason::TrashFolder;
  else if (inv.isCurrentOutfitFolder(folder.id))
    reason = BlockReason::CurrentOutfitFolder;
  bool hasUnshareable = false, hasNoCopy = false,
       hasUnloaded = false;
  if (reason == BlockReason::None) {
    for (const auto& fid : inv.subtreeFolderIds(folder.id)) {
      if (!inv.isLoaded(fid)) hasUnloaded = true;
      for (const auto& item : inv.items) {
        if (item.parentId != fid) continue;
        if (item.isLink()) {
          if (reason == BlockReason::None)
            reason = BlockReason::FolderContainsLink;
          hasUnshareable = true;
        } else if (!item.canOwnerTransfer()) {
          if (reason == BlockReason::None)
            reason = BlockReason::FolderContainsNonTransferable;
          hasUnshareable = true;
        } else if (!item.canOwnerCopy()) {
          hasNoCopy = true;
        }
      }
    }
  }
  bool capsCanShare = reason == BlockReason::None &&
                      !hasUnshareable;
  if (reason == BlockReason::None && !capsCanShare)
    reason = BlockReason::CannotShareFolder;
  Evaluation ev;
  ev.blocked = reason;
  ev.canShare = reason == BlockReason::None && capsCanShare;
  ev.requiresNoCopyConfirm = ev.canShare && hasNoCopy;
  ev.hasUnloadedSubtree = ev.canShare && hasUnloaded;
  return ev;
}

/* D-C677-4 consumer lifecycle. One picker at a
 * time for one recipient. Item click: guard
 * banner first, blocked reason inline, no-copy
 * opens confirm, otherwise dispatch at once.
 * Folder share always confirms; an unloaded
 * subtree prefetches first and the confirm
 * stays disabled while verifying, on prefetch
 * error, on a re-evaluated block, while
 * sending, or when the recipient stops being
 * eligible. Confirm re-evaluates against the
 * current inventory — a folder that gained a
 * non-transferable item during prefetch blocks
 * instead of dispatching. Dispatch is
 * single-flight; success reports feedback and
 * closes, failure reports inline + feedback and
 * stays open for retry. Cancel is refused
 * while sending. Teardown/disconnect clears
 * target, pending, and feedback. The Qt dialog
 * performs the actual c562 sender call between
 * beginDispatch() and completeDispatch(). */
enum class PickerVerdict {
  Opened, RefusedGuard, RefusedAlreadyOpen, Navigated,
  RefusedUnknownFolder, QueryApplied, Refreshed,
  RefusedDisconnected, DispatchReady, ConfirmRequired,
  Blocked, GuardBanner, RefusedSending, RefusedNoPending,
  RefusedVerifying, PrefetchRequired, Cancelled,
  RefusedCancelWhileSending, Completed, FailedKeptOpen,
  Closed, RefusedClosed
};
struct PendingTarget {
  bool isFolder = false;
  std::string id;
  std::string name;
};
class SharePicker {
 public:
  PickerVerdict open(bool connected, std::string selfId,
                     std::string recipientId,
                     std::string recipientName,
                     std::string rootFolderId) {
    if (open_) return PickerVerdict::RefusedAlreadyOpen;
    if (guardFor(connected, selfId, recipientId) != Guard::None)
      return PickerVerdict::RefusedGuard;
    open_ = true;
    connected_ = connected;
    selfId_ = std::move(selfId);
    recipientId_ = std::move(recipientId);
    recipientName_ = resolveRecipientName(recipientName, "");
    currentFolderId_ = std::move(rootFolderId);
    query_.clear();
    pending_.reset();
    sending_ = false;
    verifying_ = false;
    prefetchError_.clear();
    inlineError_.clear();
    refreshNonce_ = 0;
    return PickerVerdict::Opened;
  }
  bool isOpen() const { return open_; }
  const std::string& recipientId() const { return recipientId_; }
  const std::string& recipientName() const {
    return recipientName_;
  }
  const std::string& currentFolderId() const {
    return currentFolderId_;
  }
  const std::string& query() const { return query_; }
  bool sending() const { return sending_; }
  bool verifying() const { return verifying_; }
  const std::string& inlineError() const { return inlineError_; }
  const std::string& prefetchError() const {
    return prefetchError_;
  }
  std::optional<PendingTarget> pending() const { return pending_; }
  int refreshNonce() const { return refreshNonce_; }
  Guard guard() const {
    return guardFor(connected_, selfId_, recipientId_);
  }
  void setConnected(bool connected) { connected_ = connected; }
  VisibleEntries visible(const Inventory& inv) const {
    if (!open_ || currentFolderId_.empty())
      return VisibleEntries{};
    return filterEntries(inv, currentFolderId_, query_);
  }
  PickerVerdict navigate(const Inventory& inv,
                         std::string folderId) {
    if (!open_) return PickerVerdict::RefusedClosed;
    if (!inv.folder(folderId))
      return PickerVerdict::RefusedUnknownFolder;
    currentFolderId_ = std::move(folderId);
    query_.clear(); /* Android folder click clears search */
    return PickerVerdict::Navigated;
  }
  PickerVerdict navigateUp(const Inventory& inv) {
    if (!open_) return PickerVerdict::RefusedClosed;
    const Folder* cur = inv.folder(currentFolderId_);
    if (!cur || cur->parentId.empty() ||
        currentFolderId_ == inv.rootId)
      return PickerVerdict::RefusedUnknownFolder;
    currentFolderId_ = cur->parentId;
    return PickerVerdict::Navigated;
  }
  PickerVerdict setQuery(std::string query) {
    if (!open_) return PickerVerdict::RefusedClosed;
    query_ = std::move(query);
    return PickerVerdict::QueryApplied;
  }
  PickerVerdict refresh() {
    if (!open_) return PickerVerdict::RefusedClosed;
    if (!connected_) return PickerVerdict::RefusedDisconnected;
    refreshNonce_++;
    return PickerVerdict::Refreshed;
  }
  PickerVerdict selectItem(const Inventory& inv,
                           const Item& item) {
    if (!open_) return PickerVerdict::RefusedClosed;
    if (sending_) return PickerVerdict::RefusedSending;
    if (guard() != Guard::None) {
      inlineError_ = guard() == Guard::Disconnected
                         ? "shell_reconnecting_action_unavailable"
                         : kInvalidRecipientKey;
      return PickerVerdict::GuardBanner;
    }
    Evaluation ev = evaluateItem(inv, item);
    if (!ev.canShare) {
      inlineError_ = blockReasonText(ev.blocked);
      return PickerVerdict::Blocked;
    }
    inlineError_.clear();
    if (ev.requiresNoCopyConfirm) {
      pending_ = PendingTarget{false, item.id, item.name};
      return PickerVerdict::ConfirmRequired;
    }
    pending_ = PendingTarget{false, item.id, item.name};
    return beginDispatch();
  }
  PickerVerdict selectFolder(const Inventory& inv,
                             const Folder& folder) {
    if (!open_) return PickerVerdict::RefusedClosed;
    if (sending_) return PickerVerdict::RefusedSending;
    if (guard() != Guard::None) {
      inlineError_ = guard() == Guard::Disconnected
                         ? "shell_reconnecting_action_unavailable"
                         : kInvalidRecipientKey;
      return PickerVerdict::GuardBanner;
    }
    Evaluation ev = evaluateFolder(inv, folder);
    if (!ev.canShare) {
      inlineError_ = blockReasonText(ev.blocked);
      return PickerVerdict::Blocked;
    }
    inlineError_.clear();
    pending_ = PendingTarget{true, folder.id, folder.name};
    prefetchError_.clear();
    if (ev.hasUnloadedSubtree) {
      verifying_ = true;
      return PickerVerdict::PrefetchRequired;
    }
    verifying_ = false;
    return PickerVerdict::ConfirmRequired;
  }
  /* Prefetch finished: re-evaluate before the
   * confirm may enable. */
  PickerVerdict completePrefetch(const Inventory& inv,
                                 bool ok, std::string error) {
    if (!open_) return PickerVerdict::RefusedClosed;
    if (!pending_ || !pending_->isFolder)
      return PickerVerdict::RefusedNoPending;
    verifying_ = false;
    if (!ok) {
      prefetchError_ = error.empty()
                           ? "inventory_share_subtree_load_failed"
                           : std::move(error);
      return PickerVerdict::Blocked;
    }
    prefetchError_.clear();
    const Folder* folder = inv.folder(pending_->id);
    if (!folder) return PickerVerdict::RefusedUnknownFolder;
    Evaluation ev = evaluateFolder(inv, *folder);
    if (!ev.canShare) {
      inlineError_ = blockReasonText(ev.blocked);
      return PickerVerdict::Blocked;
    }
    if (ev.hasUnloadedSubtree) {
      verifying_ = true;
      return PickerVerdict::PrefetchRequired;
    }
    return PickerVerdict::ConfirmRequired;
  }
  bool confirmEnabled(const Inventory& inv) const {
    if (!open_ || !pending_ || sending_ || verifying_)
      return false;
    if (guard() != Guard::None) return false;
    if (!prefetchError_.empty()) return false;
    if (pending_->isFolder) {
      const Folder* folder = inv.folder(pending_->id);
      return folder && evaluateFolder(inv, *folder).canShare;
    }
    for (const auto& item : inv.items)
      if (item.id == pending_->id)
        return evaluateItem(inv, item).canShare;
    return false;
  }
  PickerVerdict confirm(const Inventory& inv) {
    if (!open_) return PickerVerdict::RefusedClosed;
    if (!pending_) return PickerVerdict::RefusedNoPending;
    if (sending_) return PickerVerdict::RefusedSending;
    if (verifying_) return PickerVerdict::RefusedVerifying;
    if (!confirmEnabled(inv)) {
      inlineError_ = !prefetchError_.empty()
                         ? prefetchError_
                         : "inventory_share_failed";
      return PickerVerdict::Blocked;
    }
    return beginDispatch();
  }
  PickerVerdict cancelPending() {
    if (!open_) return PickerVerdict::RefusedClosed;
    if (sending_) return PickerVerdict::RefusedCancelWhileSending;
    if (!pending_) return PickerVerdict::RefusedNoPending;
    pending_.reset();
    verifying_ = false;
    prefetchError_.clear();
    return PickerVerdict::Cancelled;
  }
  PickerVerdict completeDispatch(bool ok, std::string message,
                                 FeedbackChannel& channel) {
    if (!open_) return PickerVerdict::RefusedClosed;
    if (!sending_ || !pending_)
      return PickerVerdict::RefusedNoPending;
    sending_ = false;
    std::string name = pending_->name;
    pending_.reset();
    verifying_ = false;
    if (ok) {
      channel.report(recipientId_,
                     message.empty() ? kSuccessKey : message,
                     false);
      close();
      (void)name;
      return PickerVerdict::Completed;
    }
    inlineError_ = message.empty() ? "inventory_share_failed"
                                   : message;
    channel.report(recipientId_, inlineError_, true);
    return PickerVerdict::FailedKeptOpen;
  }
  void close() {
    open_ = false;
    pending_.reset();
    sending_ = false;
    verifying_ = false;
    query_.clear();
    inlineError_.clear();
    prefetchError_.clear();
  }
  /* Disconnect/logout: target + feedback clear
   * together (ViewerHost teardown). */
  void teardown(FeedbackChannel& channel) {
    close();
    recipientId_.clear();
    recipientName_.clear();
    channel.clear();
  }
  std::string statusLine(const Inventory& inv) const {
    auto vis = visible(inv);
    return std::string(kStatusTextKey) +
           ": open=" + (open_ ? "1" : "0") +
           " folders=" + std::to_string(vis.folders.size()) +
           " items=" + std::to_string(vis.items.size()) +
           " sending=" + (sending_ ? "1" : "0");
  }

 private:
  PickerVerdict beginDispatch() {
    sending_ = true;
    inlineError_.clear();
    return PickerVerdict::DispatchReady;
  }
  bool open_ = false;
  bool connected_ = false;
  bool sending_ = false;
  bool verifying_ = false;
  int refreshNonce_ = 0;
  std::string selfId_, recipientId_, recipientName_;
  std::string currentFolderId_, query_;
  std::string inlineError_, prefetchError_;
  std::optional<PendingTarget> pending_;
};

inline bool sharePickerOk677() {
  Inventory inv;
  inv.rootId = "root";
  inv.libraryRootId = "lib";
  inv.folders = {{"root", "", "My Inventory", 8},
                 {"gifts", "root", "Gifts", -1},
                 {"lib", "", "Library", 8}};
  Item ok{"i1", "gifts", "Welcome Landmark", "",
          kAssetLandmark, kPermCopy | kPermTransfer};
  inv.items = {ok};
  inv.loadedFolderIds = {"root", "gifts", "lib"};
  return canOpenForRecipient(true, "self", "peer") &&
         !canOpenForRecipient(false, "self", "peer") &&
         !canOpenForRecipient(true, "self", "self") &&
         evaluateItem(inv, ok).canShare &&
         filterEntries(inv, "root", "").folders.size() == 1 &&
         filterEntries(inv, "root", "welcome").items.size() == 1;
}

}  // namespace linkpoint::sharepicker
