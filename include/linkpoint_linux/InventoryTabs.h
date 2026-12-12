/* Mirror cycle 473: PR #190 inventory tabs/filters, outbound
 * sharing, item properties, background crawler.
 * Qt-free exact contract, translated to Linux desktop.
 * Android origin: merge 1878bf86046526e2c07fdd06578894fa37484ec4,
 * head 3fb5388a9a39c3d11a0ed7071205fdc9670a97ba, base
 * 4fba852fbf97b1c7f738f32adf3ff05a16d25a43, 13 files +3306/-411,
 * read exact via PAT (gh.py GET pulls/190 + files + contents,
 * GH_LIMIT=1000000, uppercase).
 * Credits cycle-461 InventoryStreaming (live merge, folder
 * types, CRC, buy/delivery -- not duplicated), cycle-463
 * ShoppingSheets (buy/unpack UI), PR15/PR22 inventory and
 * inventory favourites/streaming/skip harnesses. This chunk
 * fills only the PR #190 tab/filter/permission/share/
 * properties/crawler policy gap. No Compose is copied.
 *
 * D-C473-1: tabs + filters exact. Four tabs All/Recent/Worn/
 * Inbox (Inbox badge = received-items count). Asset chips:
 * All, Clothing{5,13}, Objects{6,49}, Landmarks{3},
 * Notecards{7}, Textures{0}, Animations{20,21}; permission
 * chips Transfer/Copy/Modify test the RESOLVED (link target)
 * owner mask, all selected chips must pass (AND). Query is
 * trimmed, case-insensitive substring over item+resolved
 * name and description. hasActiveItemFilter = asset!=All or
 * any permission chip. Linux: QTabBar (Ctrl+Tab / arrow keys,
 * AT-SPI tab roles) + checkable QToolButton chips in a
 * wrapping toolbar, QLineEdit search with Esc-to-clear,
 * QTreeView/QListView model; mouse+keyboard, never touch
 * PrimaryTabRow/FilterChip/bottom-sheet idioms.
 * D-C473-2: tab resolution exact. All: blank query and no
 * item filter -> browse direct children+items of current
 * folder (not global); otherwise global: folders only when
 * query non-blank AND no item filter (searchFolders,
 * trash excluded unless includeTrash), items from search
 * (assetTypes null when chip=All) or allLoadedItems
 * (excludeTrash=!includeTrash), matchesFilters, sorted by
 * lowercased name. Recent: global, no folders, links
 * excluded, sorted creationDate desc then name asc. Worn:
 * global, no folders; worn wearables first (resolved,
 * deduped by resolved id, insertion order), then Current
 * Outfit folder FT 46 items resolved+deduped, filtered,
 * name-sorted. Inbox: FT_INBOX 50; absent -> empty, not
 * global; child folders name-filtered only when no item
 * filter; direct items filtered, creationDate desc/name.
 * allLoadedItems dedupes by id across folders (trash
 * optional); totalLoadedItemCount = distinct ids. Linux:
 * same model queries over the c461 state; eager Inbox/Worn
 * folder load on tab show, indexed-count subtitle.
 * D-C473-3: permission bitmask exact (llpermissionsflags.h).
 * TRANSFER 0x2000, MODIFY 0x4000, COPY 0x8000, MOVE 0x80000,
 * ALL 0x7FFFFFFF, CMT = COPY|MODIFY|TRANSFER. can{Owner,
 * Base,NextOwner,Group,Everyone}{Copy,Modify,Transfer} test
 * the respective mask; canModify = owner MODIFY.
 * effectiveAllowedMask = ownerMask & baseMask -- the bits
 * the owner may grant; NEVER widened. permissionSummary =
 * "Copy|No Copy . Mod|No Mod . Trans|No Trans" (owner).
 * Sale types NOT_FOR_SALE 0, ORIGINAL 1, COPY 2, CONTENTS 3.
 * Linux: QCheckBox switches in a Properties QDialog, each
 * enabled only when its bit is in effectiveAllowedMask,
 * AT-SPI labelled; summary text in the item row tooltip.
 * D-C473-4: sharing guards exact. Item share requires:
 * connected, recipient != null UUID, item found, not a link
 * (AT_LINK 24 / AT_LINK_FOLDER 25), owner PERM_TRANSFER;
 * offer = ImDialog.INVENTORY_OFFERED, bucket(assetType,
 * itemId), text = item name, fresh offer session UUID.
 * Folder share: recipient non-null, folder found and NOT
 * protected; bucket(AT_CATEGORY=8, folderId). Protected =
 * rootId, or typeDefault != -1 && typeDefault != 47
 * (FT_OUTFIT user outfits exempt). Capabilities: item
 * canShare = !inTrash && !isLink && canOwnerTransfer;
 * requiresNoCopyTransferConfirm = canShare && !canOwnerCopy;
 * canViewProperties = true for items, false for folders;
 * folder canShare = !protected && !inTrash && !trashRoot.
 * Linux: Share... QMenu action + resident picker QDialog
 * (Friends/Nearby QTabWidget + search), no-copy transfer
 * QMessageBox confirmation before sending; disabled actions
 * carry the guard reason as tooltip/status text.
 * D-C473-5: properties-update intent exact. Sanitise:
 * name trimmed, max 63 chars, empty -> unchanged (null);
 * description max 127; nextOwner/group/everyone masks
 * clamped per mask: (requested & allowed) |
 * (current & ~PERM_CMT) -- CMT bits can only narrow to
 * effectiveAllowedMask, non-CMT bits preserved verbatim;
 * saleType must be 0..3, salePrice >= 0, else reject.
 * Transport order: AISv3 PATCH /item/{itemId} first, UDP
 * UpdateInventoryItem (Low 266, authentic CRC32) fallback;
 * local state updated immediately, list re-sorted by name.
 * Update fields: name, description, nextOwnerMask,
 * groupMask, everyoneMask, saleType, salePrice, groupId,
 * groupOwned (all optional). Linux: Properties QDialog
 * (creator/owner/acquired read-only, description QLineEdit,
 * Next Owner/Group/Everyone switches clamped as above,
 * For Sale combo+price spinbox); Apply emits this intent
 * only -- no wire code in the shell contract.
 * D-C473-6: background crawler bounds exact. Defaults
 * batchSize 8, maxConcurrentBatches 2, batchDelayMs 50;
 * coerced batch 1..8, concurrency 1..2 (never above 2x8).
 * Start guards: CONNECTED, FetchInventoryDescendents2 cap
 * present, not already crawling. Unloaded+unattempted
 * folders ordered: FT_INBOX 50 first, FT_CURRENT_OUTFIT 46
 * second, others, Trash (FT 14 / in-trash) last, then name.
 * Wave = chunked(batch).take(concurrency); failed batch
 * skipped, crawl continues; progress {isCrawling,
 * loadedFolders, totalFolders, indexedItems=
 * totalLoadedItemCount}. Stop: teardown/disconnect and
 * leaving the Inventory screen (DisposableEffect) cancel
 * and publish isCrawling=false with final counts. Linux:
 * QThreadPool with maxThreadCount=2, generation-token
 * cancellation on window close/teardown, QProgressBar +
 * status-bar indexed count; never blocks the GUI thread.
 * Qt build/wiring PENDING (no Qt6 on VM, no inventory
 * surface in src/): contract-only, labelled honestly. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::invtabs {

inline constexpr const char* kMergeSha =
    "1878bf86046526e2c07fdd06578894fa37484ec4";
inline constexpr const char* kHeadSha =
    "3fb5388a9a39c3d11a0ed7071205fdc9670a97ba";
inline constexpr const char* kBaseSha =
    "4fba852fbf97b1c7f738f32adf3ff05a16d25a43";
inline constexpr int kFiles = 13, kAdditions = 3306, kDeletions = 411;

/* D-C473-3 permission bits */
inline constexpr int64_t kPermTransfer = 0x00002000LL;
inline constexpr int64_t kPermModify   = 0x00004000LL;
inline constexpr int64_t kPermCopy     = 0x00008000LL;
inline constexpr int64_t kPermMove     = 0x00080000LL;
inline constexpr int64_t kPermAll      = 0x7FFFFFFFLL;
inline constexpr int64_t kPermCmt =
    kPermCopy | kPermModify | kPermTransfer;
inline constexpr int kSaleNotForSale = 0, kSaleOriginal = 1,
                     kSaleCopy = 2, kSaleContents = 3;
inline constexpr int kFtTrash = 14, kFtCurrentOutfit = 46,
                     kFtOutfit = 47, kFtInbox = 50;
inline constexpr int kAtCategory = 8, kAtLink = 24, kAtLinkFolder = 25;
inline constexpr int kMsgUpdateInventoryItem = 266; /* Low */
inline constexpr int kNameMax = 63, kDescriptionMax = 127;

struct Masks {
  int64_t base = kPermAll, owner = kPermAll, group = 0,
          everyone = 0, nextOwner = kPermAll;
};
inline bool has(int64_t mask, int64_t bit) { return (mask & bit) != 0; }
inline bool canOwnerCopy(const Masks& m) { return has(m.owner, kPermCopy); }
inline bool canOwnerModify(const Masks& m) { return has(m.owner, kPermModify); }
inline bool canOwnerTransfer(const Masks& m) { return has(m.owner, kPermTransfer); }
inline bool canModify(const Masks& m) { return canOwnerModify(m); }
inline bool canBaseCopy(const Masks& m) { return has(m.base, kPermCopy); }
inline bool canBaseModify(const Masks& m) { return has(m.base, kPermModify); }
inline bool canBaseTransfer(const Masks& m) { return has(m.base, kPermTransfer); }
inline bool canNextOwnerCopy(const Masks& m) { return has(m.nextOwner, kPermCopy); }
inline bool canNextOwnerModify(const Masks& m) { return has(m.nextOwner, kPermModify); }
inline bool canNextOwnerTransfer(const Masks& m) { return has(m.nextOwner, kPermTransfer); }
inline bool canGroupCopy(const Masks& m) { return has(m.group, kPermCopy); }
inline bool canGroupModify(const Masks& m) { return has(m.group, kPermModify); }
inline bool canGroupTransfer(const Masks& m) { return has(m.group, kPermTransfer); }
inline bool canEveryoneCopy(const Masks& m) { return has(m.everyone, kPermCopy); }
inline bool canEveryoneModify(const Masks& m) { return has(m.everyone, kPermModify); }
inline bool canEveryoneTransfer(const Masks& m) { return has(m.everyone, kPermTransfer); }
/* Bits the owner may grant; intersection, never widened. */
inline int64_t effectiveAllowedMask(const Masks& m) {
  return m.owner & m.base;
}
inline std::string permissionSummary(const Masks& m) {
  return std::string(canOwnerCopy(m) ? "Copy" : "No Copy") +
         " \xC2\xB7 " + (canOwnerModify(m) ? "Mod" : "No Mod") +
         " \xC2\xB7 " + (canOwnerTransfer(m) ? "Trans" : "No Trans");
}
/* D-C473-5 clamp: CMT narrows to allowed, non-CMT preserved. */
inline int64_t clampMask(int64_t requested, int64_t current,
                         int64_t allowed) {
  return (requested & allowed) | (current & ~kPermCmt);
}

/* D-C473-1 tabs/filters */
enum class Tab { All, Recent, Worn, Inbox };
inline constexpr const char* kTabNames[] = {"All", "Recent", "Worn", "Inbox"};
enum class AssetFilter { All, Clothing, Objects, Landmarks,
                         Notecards, Textures, Animations };
inline constexpr const char* kAssetFilterLabels[] = {
    "All", "Clothing", "Objects", "Landmarks",
    "Notecards", "Textures", "Animations"};
inline std::vector<int> assetTypes(AssetFilter f) {
  switch (f) {
    case AssetFilter::Clothing: return {5, 13};
    case AssetFilter::Objects: return {6, 49};
    case AssetFilter::Landmarks: return {3};
    case AssetFilter::Notecards: return {7};
    case AssetFilter::Textures: return {0};
    case AssetFilter::Animations: return {20, 21};
    default: return {};
  }
}
inline bool assetTypeMatches(AssetFilter f, int effType) {
  if (f == AssetFilter::All) return true;
  auto v = assetTypes(f);
  return std::find(v.begin(), v.end(), effType) != v.end();
}
enum class PermFilter { Transferable, Copyable, Modifiable };
struct FilterState {
  Tab tab = Tab::All;
  AssetFilter asset = AssetFilter::All;
  std::vector<PermFilter> perms;
  bool includeTrash = false;
  bool hasActiveItemFilter() const {
    return asset != AssetFilter::All || !perms.empty();
  }
};
inline std::string lower(std::string s) {
  for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
  return s;
}
inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}
struct ItemView { /* resolved view for filter/sort decisions */
  std::string id, name, description;
  std::string resolvedName, resolvedDescription;
  int assetType = 6, effType = 6, creationDate = 0;
  Masks masks; /* resolved masks */
  bool isLink() const {
    return assetType == kAtLink || assetType == kAtLinkFolder;
  }
};
inline bool matchesFilters(const ItemView& it, const std::string& query,
                           const FilterState& f) {
  std::string q = lower(trim(query));
  if (!q.empty()) {
    bool name = lower(it.name).find(q) != std::string::npos ||
                lower(it.resolvedName).find(q) != std::string::npos;
    bool desc = lower(it.description).find(q) != std::string::npos ||
                lower(it.resolvedDescription).find(q) != std::string::npos;
    if (!name && !desc) return false;
  }
  if (!assetTypeMatches(f.asset, it.effType)) return false;
  for (auto p : f.perms) {
    bool ok = p == PermFilter::Transferable ? canOwnerTransfer(it.masks)
            : p == PermFilter::Copyable     ? canOwnerCopy(it.masks)
                                            : canOwnerModify(it.masks);
    if (!ok) return false;
  }
  return true;
}
/* D-C473-2 resolution plan (shape, not the state itself) */
struct ResolvePlan {
  bool global = false, folders = false, excludeLinks = false;
  int sort = 0; /* 0 browse, 1 name, 2 creation desc+name, 3 worn order+name */
};
inline ResolvePlan resolvePlan(const FilterState& f,
                               const std::string& query,
                               bool inboxPresent = true) {
  bool blank = trim(query).empty();
  switch (f.tab) {
    case Tab::All:
      if (blank && !f.hasActiveItemFilter()) return {false, true, false, 0};
      return {true, !blank && !f.hasActiveItemFilter(), false, 1};
    case Tab::Recent: return {true, false, true, 2};
    case Tab::Worn: return {true, false, false, 3};
    case Tab::Inbox:
      if (!inboxPresent) return {false, false, false, 0};
      return {false, !f.hasActiveItemFilter(), false, 2};
  }
  return {};
}
inline bool nameLess(const ItemView& a, const ItemView& b) {
  return lower(a.name) < lower(b.name);
}
inline bool recentLess(const ItemView& a, const ItemView& b) {
  if (a.creationDate != b.creationDate)
    return a.creationDate > b.creationDate;
  return lower(a.name) < lower(b.name);
}
/* Distinct-id count over loaded folders (totalLoadedItemCount). */
inline size_t distinctCount(const std::vector<std::vector<std::string>>& byFolder) {
  std::vector<std::string> seen;
  for (auto& v : byFolder) for (auto& id : v)
    if (std::find(seen.begin(), seen.end(), id) == seen.end())
      seen.push_back(id);
  return seen.size();
}

/* D-C473-4 sharing guards */
inline bool isProtectedDefault(int typeDefault) {
  return typeDefault != -1 && typeDefault != kFtOutfit;
}
inline bool isProtectedFolder(bool isRoot, bool found, int typeDefault) {
  if (isRoot) return true;
  if (!found) return false;
  return isProtectedDefault(typeDefault);
}
enum class ShareBlock { None, Disconnected, NullRecipient, NotFound,
                        IsLink, NotTransferable, ProtectedFolder };
inline ShareBlock shareItemBlock(bool connected, bool recipientNull,
                                 bool found, bool isLink,
                                 const Masks& m) {
  if (!connected) return ShareBlock::Disconnected;
  if (recipientNull) return ShareBlock::NullRecipient;
  if (!found) return ShareBlock::NotFound;
  if (isLink) return ShareBlock::IsLink;
  if (!canOwnerTransfer(m)) return ShareBlock::NotTransferable;
  return ShareBlock::None;
}
inline ShareBlock shareFolderBlock(bool connected, bool recipientNull,
                                   bool found, bool isRoot,
                                   int typeDefault) {
  if (!connected) return ShareBlock::Disconnected;
  if (recipientNull) return ShareBlock::NullRecipient;
  if (!found) return ShareBlock::NotFound;
  if (isProtectedFolder(isRoot, found, typeDefault))
    return ShareBlock::ProtectedFolder;
  return ShareBlock::None;
}
struct ShareCaps { bool canShare = false, noCopyConfirm = false,
                         canViewProperties = false; };
inline ShareCaps itemShareCaps(bool inTrash, bool isLink, const Masks& m) {
  bool t = !inTrash && !isLink && canOwnerTransfer(m);
  return {t, t && !canOwnerCopy(m), true};
}
inline ShareCaps folderShareCaps(bool protectedFolder, bool inTrash,
                                 bool trashRoot) {
  return {!protectedFolder && !inTrash && !trashRoot, false, false};
}

/* D-C473-5 properties-update intent */
struct PropertiesUpdate {
  std::optional<std::string> name, description;
  std::optional<int64_t> nextOwnerMask, groupMask, everyoneMask;
  std::optional<int> saleType, salePrice;
  std::optional<std::string> groupId;
  std::optional<bool> groupOwned;
};
struct SanitisedUpdate { bool valid = false; PropertiesUpdate update; };
inline SanitisedUpdate sanitiseUpdate(const PropertiesUpdate& in,
                                      const Masks& current) {
  SanitisedUpdate out;
  if (in.saleType && (*in.saleType < kSaleNotForSale ||
                      *in.saleType > kSaleContents)) return out;
  if (in.salePrice && *in.salePrice < 0) return out;
  int64_t allowed = effectiveAllowedMask(current);
  PropertiesUpdate u = in;
  if (u.name) {
    std::string n = trim(*u.name).substr(0, kNameMax);
    u.name = n.empty() ? std::nullopt
                       : std::optional<std::string>(n);
  }
  if (u.description)
    u.description = u.description->substr(0, kDescriptionMax);
  if (u.nextOwnerMask)
    u.nextOwnerMask = clampMask(*u.nextOwnerMask, current.nextOwner, allowed);
  if (u.groupMask)
    u.groupMask = clampMask(*u.groupMask, current.group, allowed);
  if (u.everyoneMask)
    u.everyoneMask = clampMask(*u.everyoneMask, current.everyone, allowed);
  out.valid = true; out.update = u;
  return out;
}
/* Transport order: 0 AISv3 PATCH, 1 UDP UpdateInventoryItem. */
inline constexpr int kTransportOrder[] = {0, 1};

/* D-C473-6 crawler bounds */
inline constexpr int kCrawlBatchDefault = 8, kCrawlConcurrencyDefault = 2,
                     kCrawlDelayMsDefault = 50;
inline int clampBatch(int n) { return std::max(1, std::min(8, n)); }
inline int clampConcurrency(int n) { return std::max(1, std::min(2, n)); }
inline bool crawlCanStart(bool connected, bool hasCap, bool active) {
  return connected && hasCap && !active;
}
inline int crawlPriority(int typeDefault, bool inTrash) {
  if (typeDefault == kFtInbox) return 0;
  if (typeDefault == kFtCurrentOutfit) return 1;
  if (inTrash || typeDefault == kFtTrash) return 3;
  return 2;
}
/* Folders in one wave: at most concurrency batches of batch. */
inline int waveFolderCap(int batch, int concurrency) {
  return clampBatch(batch) * clampConcurrency(concurrency);
}
struct CrawlProgress {
  bool isCrawling = false;
  int loadedFolders = 0, totalFolders = 0, indexedItems = 0;
};
enum class CrawlStop { Teardown, LeaveInventory, Disconnect, Complete };
inline CrawlProgress stoppedProgress(int loaded, int total, int indexed) {
  return {false, loaded, total, indexed};
}

inline bool planOk(int tabs, int filters, int perms, int share,
                   int properties, int crawler, int desktop, int noCopy) {
  return tabs && filters && perms && share && properties &&
         crawler && desktop && noCopy;
}

}  // namespace linkpoint::invtabs
