/* Mirror cycle 499: PR #280 inline Recent, asset-type filter
 * chips, Give to resident. Qt-free exact contract, Linux desktop.
 * Android origin: merge ef4e9a3cfa4bc82d6b5c5996b18202ee335ec916,
 * head 96f4ae432129df7d07fb6aa23ad1b18af6359ede, base
 * d92d55df7a0a33e9bc695bebff4e8322c852df00, 14 files +1459/-271,
 * read exact via PAT (gh.py GET pulls/280 + files + contents,
 * GH_LIMIT=1000000, uppercase).
 * Credits cycle-473 InventoryTabs (tabs/grouped chips/share
 * guards/permission bits -- not duplicated), cycle-495 fetch
 * fallback, cycle-493 typed outfit results, cycle-490 confirm/
 * undo. This chunk fills only the PR #280 delta: inline
 * All/Recent + time windows, 9 single-type multi-select chips,
 * sort order, unloaded-folder count, relative age, Give flow.
 * Camera-bookmark Linux leg still owed separately.
 *
 * D-C499-1: view mode + time windows exact. InventoryViewMode
 * ALL/RECENT inline toggle (RLVa @showinv lock preserved on
 * Android; Linux: action disabled with reason tooltip, never
 * hidden silently). RecentTimeWindow SINCE_LOGIN (duration
 * null), LAST_24H 86400, LAST_7D 604800, LAST_30D 2592000.
 * cutoff = since-login ? loginEpochSec (0 if unknown) :
 * max(0, now-duration), clamped 0..INT_MAX. loginTimestampSec
 * set on connect (clock/1000, >=0), cleared on teardown.
 * Linux: QButtonGroup exclusive All/Recent + window combo in
 * inventory dock toolbar, Ctrl+R toggles Recent, AT-SPI
 * checked states; mouse+keyboard, no segmented-touch idiom.
 * D-C499-2: 9 single-type chips exact, multi-select (OR):
 * Clothing 5, Object 6, Landmark 3, Notecard 7, Texture 0,
 * Animation 20, Gesture 21, Script 10, Sound 1. Empty set =
 * no type filter. Matching uses EFFECTIVE asset type (link
 * target type) where a link survives. Linux: checkable
 * QToolButtons in wrapping toolbar (c498 flow), Esc clears,
 * count badge per chip from loaded items only.
 * D-C499-3: queries exact. recentItems: dedupe by id, Trash
 * excluded, creationDate >= cutoff when cutoff>0, type set,
 * trimmed case-insensitive name/description query. Sort:
 * NAME_ASC lowercased name; NEWEST_FIRST creationDate desc
 * then name asc (Linux adds id tiebreak -- Android ties are
 * unstable, defect not copied). filterAndSortItems applies
 * same to a folder listing; searchItems blank query = empty,
 * optional type set + sort. All+blank+types active hides
 * folders; All+query+types hides search folders. Recent
 * shows no folders, isRecentView=true. unloadedFolderCount =
 * skeleton folders not in loaded set; indicator + MANUAL
 * refresh only, zero background crawl from this surface
 * (c473 crawler bounds still govern any crawl). Linux:
 * QTreeView/QListView model over c461/c473 state, status-bar
 * "N folders not loaded" + Refresh button (F5).
 * D-C499-4: relative age exact buckets: creation<=0 unknown;
 * diff=max(0,now-creation); <60 Just now, <3600 Nm ago,
 * <86400 Nh ago, <30d Nd ago, else Nmo ago (30d months).
 * Recent rows show folder breadcrumb + age. Linux returns
 * (unit,value) for i18n, never hardcoded English; breadcrumb
 * is a path label with tooltip, keyboard-focusable row.
 * D-C499-5: Give exact. canGive = !inTrash && !isLink &&
 * owner PERM_TRANSFER 0x2000; isNoCopy = !(owner PERM_COPY
 * 0x8000); folder canGive=false, isNoCopy=false. Gate order:
 * connected, recipient non-null, recipient != self, !link
 * (AT_LINK 24 / AT_LINK_FOLDER 25), canTransfer, !inTrash,
 * circuit present. Offer: ImprovedInstantMessage dialog
 * INVENTORY_OFFERED=4, text=item name, session=item id,
 * binary bucket (assetType,itemId) per c473. No-copy items
 * removed from local state after send; destructive confirm
 * required before send when no-copy (c490 dialog plan).
 * Resident picker order: nearby, friends, debounced directory
 * search, UUID fallback; deduped, self excluded. Linux:
 * Give... QMenu action (hidden when !canGive, reason in
 * status bar), picker QDialog with QLineEdit + QListWidget,
 * Enter confirms, Esc cancels; typed result, never throw
 * across the shell boundary (c493 pattern).
 * D-C499-6: defects recorded, not copied: (a) since-login
 * with unknown login ts silently becomes all-time; Linux
 * labels it unknown and uses cutoff 0 explicitly. (b) Android
 * viewMode recentItems includes links while tab Recent
 * excludes them; Linux excludes links in both. (c) single-
 * type chips regress c473 groups (Clothing misses bodypart
 * 13, Object misses mesh 49, Script misses bytecode 11);
 * chips pinned exact, grouped c473 chips remain available.
 * (d) no-copy local removal before accept/decline -- declined
 * offers vanish until refetch; Linux marks pending-offer and
 * restores on decline/timeout. (e) giveInventoryItem throws
 * require() instead of typed result; core enforces no
 * confirm. (f) duplicated PERM constants vs
 * InventoryPermissions. (g) age months hardcoded English, no
 * years, future dates read "Just now". (h) unloaded count
 * includes system/trash skeleton folders, may never hit 0.
 * Qt build/wiring PENDING (no Qt6 inventory surface in src/):
 * contract-only, labelled honestly. */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::recentgive {

inline constexpr const char* kMergeSha =
    "ef4e9a3cfa4bc82d6b5c5996b18202ee335ec916";
inline constexpr const char* kHeadSha =
    "96f4ae432129df7d07fb6aa23ad1b18af6359ede";
inline constexpr const char* kBaseSha =
    "d92d55df7a0a33e9bc695bebff4e8322c852df00";
inline constexpr int kPrFiles = 14, kPrAdd = 1459, kPrDel = 271;
inline constexpr int64_t kPermTransfer = 0x2000, kPermCopy = 0x8000;
inline constexpr int kDialogInventoryOffered = 4;
inline constexpr int kAtLink = 24, kAtLinkFolder = 25;

enum class ViewMode { All, Recent };
enum class TimeWindow { SinceLogin, Last24h, Last7d, Last30d };
enum class SortOrder { NameAsc, NewestFirst };

inline int64_t windowDurationSec(TimeWindow w) {
  switch (w) {
    case TimeWindow::SinceLogin: return -1;
    case TimeWindow::Last24h: return 86400;
    case TimeWindow::Last7d: return 7LL * 86400;
    case TimeWindow::Last30d: return 30LL * 86400;
  }
  return -1;
}
/* Exact Android cutoff; loginKnown=false is the labelled
 * all-time fallback (defect a), never silent. */
inline int32_t cutoffEpochSec(TimeWindow w, int64_t nowSec,
                              std::optional<int64_t> loginSec) {
  int64_t raw;
  int64_t dur = windowDurationSec(w);
  if (dur < 0) raw = loginSec.value_or(0);
  else raw = std::max<int64_t>(0, nowSec - dur);
  raw = std::clamp<int64_t>(raw, 0, INT32_MAX);
  return (int32_t)raw;
}

struct Chip { const char* label; int assetType; };
inline constexpr Chip kChips[9] = {
    {"Clothing", 5}, {"Object", 6},   {"Landmark", 3},
    {"Notecard", 7}, {"Texture", 0},  {"Animation", 20},
    {"Gesture", 21}, {"Script", 10},  {"Sound", 1}};

struct Item {
  std::string id, name, description, folderPath;
  int assetType = 0, effectiveType = 0;
  int64_t creationDate = 0, ownerMask = 0;
  bool inTrash = false;
  bool isLink() const {
    return assetType == kAtLink || assetType == kAtLinkFolder;
  }
  bool canTransfer() const { return (ownerMask & kPermTransfer) != 0; }
  bool canCopy() const { return (ownerMask & kPermCopy) != 0; }
};

inline std::string lower(std::string s) {
  for (char& c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}
inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}
inline bool matchesTypes(const Item& it,
                         const std::vector<int>& types) {
  return types.empty() ||
         std::find(types.begin(), types.end(), it.effectiveType) !=
             types.end();
}
inline bool matchesQuery(const Item& it, const std::string& q) {
  if (q.empty()) return true;
  std::string n = lower(q);
  return lower(it.name).find(n) != std::string::npos ||
         lower(it.description).find(n) != std::string::npos;
}
inline std::vector<Item> sortItems(std::vector<Item> v, SortOrder o) {
  std::sort(v.begin(), v.end(), [o](const Item& a, const Item& b) {
    if (o == SortOrder::NewestFirst &&
        a.creationDate != b.creationDate)
      return a.creationDate > b.creationDate;
    std::string an = lower(a.name), bn = lower(b.name);
    if (an != bn) return an < bn;
    return a.id < b.id; /* Linux tiebreak, defect list */
  });
  return v;
}
inline std::vector<Item> filterAndSort(
    const std::vector<Item>& src, const std::vector<int>& types,
    SortOrder o) {
  std::vector<Item> out;
  for (auto& it : src)
    if (matchesTypes(it, types)) out.push_back(it);
  return sortItems(std::move(out), o);
}
/* Links excluded in both Recent paths (defect b). */
inline std::vector<Item> recentItems(
    const std::vector<Item>& all, int32_t cutoff,
    const std::vector<int>& types, const std::string& query,
    SortOrder o = SortOrder::NewestFirst) {
  std::string q = trim(query);
  std::vector<Item> out;
  std::vector<std::string> seen;
  for (auto& it : all) {
    if (std::find(seen.begin(), seen.end(), it.id) != seen.end())
      continue;
    seen.push_back(it.id);
    if (it.inTrash || it.isLink()) continue;
    if (cutoff > 0 && it.creationDate < cutoff) continue;
    if (!matchesTypes(it, types) || !matchesQuery(it, q)) continue;
    out.push_back(it);
  }
  return sortItems(std::move(out), o);
}
inline std::vector<Item> searchItems(
    const std::vector<Item>& all, const std::string& query,
    const std::vector<int>& types, bool includeTrash, SortOrder o) {
  std::string q = trim(query);
  if (q.empty()) return {};
  std::vector<Item> out;
  std::vector<std::string> seen;
  for (auto& it : all) {
    if (std::find(seen.begin(), seen.end(), it.id) != seen.end())
      continue;
    seen.push_back(it.id);
    if (it.inTrash && !includeTrash) continue;
    if (!matchesTypes(it, types) || !matchesQuery(it, q)) continue;
    out.push_back(it);
  }
  return sortItems(std::move(out), o);
}
inline int unloadedFolderCount(int skeletonFolders, int loadedFolders) {
  return std::max(0, skeletonFolders - loadedFolders);
}

struct VisiblePlan {
  bool isRecentView, foldersVisible, isGlobalSearch, showUnloaded;
};
inline VisiblePlan visiblePlan(ViewMode mode, const std::string& query,
                               bool typesActive, int unloaded) {
  bool recent = mode == ViewMode::Recent;
  bool global = recent || !trim(query).empty();
  return {recent, !recent && !typesActive, global, unloaded > 0};
}

enum class AgeUnit { Unknown, JustNow, Minutes, Hours, Days, Months };
struct Age { AgeUnit unit; int64_t value; };
inline Age relativeAge(int64_t creationSec, int64_t nowSec) {
  if (creationSec <= 0) return {AgeUnit::Unknown, 0};
  int64_t diff = std::max<int64_t>(0, nowSec - creationSec);
  if (diff < 60) return {AgeUnit::JustNow, 0};
  if (diff < 3600) return {AgeUnit::Minutes, diff / 60};
  if (diff < 86400) return {AgeUnit::Hours, diff / 3600};
  if (diff < 30LL * 86400) return {AgeUnit::Days, diff / 86400};
  return {AgeUnit::Months, diff / (30LL * 86400)};
}

struct GiveCaps { bool canGive, isNoCopy; };
inline GiveCaps giveCaps(const Item& it) {
  return {!it.inTrash && !it.isLink() && it.canTransfer(),
          !it.canCopy()};
}
inline GiveCaps folderGiveCaps() { return {false, false}; }

enum class GiveGate {
  Ok, NotConnected, InvalidRecipient, SelfRecipient, Link,
  NoTransfer, InTrash, NoCircuit
};
inline GiveGate giveGate(bool connected, bool recipientValid,
                         bool recipientIsSelf, const Item& it,
                         bool circuitPresent) {
  if (!connected) return GiveGate::NotConnected;
  if (!recipientValid) return GiveGate::InvalidRecipient;
  if (recipientIsSelf) return GiveGate::SelfRecipient;
  if (it.isLink()) return GiveGate::Link;
  if (!it.canTransfer()) return GiveGate::NoTransfer;
  if (it.inTrash) return GiveGate::InTrash;
  if (!circuitPresent) return GiveGate::NoCircuit;
  return GiveGate::Ok;
}
struct OfferPlan {
  int dialog; int bucketAssetType; std::string bucketItemId, text;
  bool needsConfirm, removeLocalAfterSend, restoreOnDecline;
};
inline OfferPlan offerPlan(const Item& it) {
  bool noCopy = !it.canCopy();
  return {kDialogInventoryOffered, it.assetType, it.id, it.name,
          noCopy, noCopy, noCopy /* Linux pending-offer, defect d */};
}
/* Nearby > friends > directory search > UUID fallback, deduped,
 * self excluded. Directory search is debounced by the shell. */
inline std::vector<std::string> residentSuggestions(
    const std::vector<std::string>& nearby,
    const std::vector<std::string>& friends,
    const std::vector<std::string>& search,
    const std::optional<std::string>& uuidFallback,
    const std::string& selfId) {
  std::vector<std::string> out;
  auto add = [&](const std::string& id) {
    if (!id.empty() && id != selfId &&
        std::find(out.begin(), out.end(), id) == out.end())
      out.push_back(id);
  };
  for (auto& id : nearby) add(id);
  for (auto& id : friends) add(id);
  for (auto& id : search) add(id);
  if (uuidFallback) add(*uuidFallback);
  return out;
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
} // namespace linkpoint::recentgive
