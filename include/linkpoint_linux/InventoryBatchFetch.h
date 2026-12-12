/* Mirror cycle 500: PR #291 batched FetchInventoryDescendents2
 * with level-order BFS hydration. Qt-free exact contract,
 * Linux desktop (mouse/keyboard, QTreeView inventory dock,
 * linuxX64/linuxArm64 .so C ABI) -- translation, never copy.
 * Android origin: merge 5bdff57c4b596a1ab8b4061857d4af189de38c6c,
 * head db416028da73213e174371ab005422993323597b, base
 * d92d55df7a0a33e9bc695bebff4e8322c852df00, 13 files +796/-217,
 * read exact via PAT (gh.py GET pulls/291 + files,
 * GH_LIMIT=1000000, uppercase). Genuine feature; no
 * fall-through to #292. Camera-bookmark Linux leg still owed
 * separately, not bundled.
 * Credits cycle-495 InventoryFetchFallback (AIS cap identity,
 * breaker, owner/sort pass-through -- not duplicated),
 * cycle-499 RecentGive (unloaded-folder count, manual refresh),
 * cycle-473 InventoryTabs, cycle-493 outfit typed results,
 * cycle-456 RLVa. This chunk fills only the PR #291 delta:
 * bounded multi-folder POSTs, partial-response fallback,
 * BFS wave hydration, outfit-folder batching.
 *
 * D-C500-1: batch core exact. INVENTORY_FETCH_BATCH_SIZE=12.
 * fetchInventoryFolders: distinct() preserving first-seen
 * order; empty input returns BEFORE the connected check (no
 * POST, no error); then requireConnected, cap
 * "FetchInventoryDescendents2" or IOException "This region
 * does not offer inventory fetching"; sequential chunks of
 * <=12, one POST per chunk (never parallel). Each LLSD entry:
 * folder_id, owner_id=agentId, fetch_folders=true,
 * fetch_items=true, sort_order=1; Content-Type/Accept
 * application/llsd+xml, 60000 ms timeout, non-OK ->
 * "Inventory service answered HTTP <status>".
 * fetchInventoryFolder(id) is a thin wrapper over the
 * singleton list. Linux: request built by base .so, POST off
 * GUI thread (QNetworkAccessManager worker), dock model
 * updated per chunk, status-bar "Loading folders n/N" +
 * Cancel; sort/owner stay pass-through per c495, the pinned
 * 1/agent values are the Android defaults, not constants
 * baked into the shell.
 * D-C500-2: partial response + fallback exact. Returned set
 * = folder ids with a usable record in the reply. Missing =
 * chunk minus returned. Multi-folder chunk with missing:
 * retry each missing folder INDIVIDUALLY, sequentially, in
 * chunk order; a retry still missing throws IOException
 * "Inventory service did not return the requested folder."
 * Single-folder chunk missing: same throw, no retry. Throw
 * aborts later chunks; earlier chunks stay applied (no
 * transaction). fetchInventoryFoldersBatch(requireAll=true)
 * delegates to the strict path; requireAll=false is
 * best-effort: dedupe, chunk 12, missing folders silently
 * tolerated, but connected/cap/HTTP/parse errors still
 * throw. Linux: typed result (c493 pattern) distinguishes
 * MissingFolder / NoCap / Http / Cancelled; partial-apply
 * state is surfaced in the dock, never hidden.
 * D-C500-3: merge/record exact (pre-existing parser credited,
 * delta pinned). Malformed records (no usable id/parent) are
 * skipped + telemetry-counted; valid folders in the same
 * batch still land. Refreshed parents = returned ids;
 * removed child folders drop from folders/items/loaded;
 * loaded = (loaded - removed) + returned; system-folder
 * typeDefault/version preserved when reply omits them or
 * reports -1. recordKnownInventoryIds(returned + child
 * categories + items) -- requested-but-unreturned ids are
 * NOT recorded. COF sync runs after merge. Linux: same
 * merge in the Qt model on the GUI thread, one
 * begin/endResetModel per chunk, AT-SPI live-region summary
 * per c497 (not per folder).
 * D-C500-4: ensure-loaded + BFS hydration exact.
 * ensureInventoryFoldersLoaded: distinct, filter loaded;
 * none unloaded -> true (even disconnected); not CONNECTED
 * -> false; caps empty while caps job active -> wait up to
 * 3000 ms; cap absent -> false; strict fetch, any exception
 * -> false, CancellationException rethrown.
 * hydrateSharedFolderPath(includeDescendants=false): ensure
 * current only. True: frontier waves -- BFS over currently
 * known visible shared subfolders from the frontier
 * (expanded/discovered sets, each folder expanded once,
 * cycles safe), batch-ensure the wave's unloaded folders,
 * next frontier = children newly discovered in the updated
 * inventory; repeat until frontier empty; command ordering
 * of the RLVa effects loop preserved. A fully-known
 * 50-folder depth-3 #RLV tree is ONE wave -> ceil(50/12)=5
 * POSTs. Linux: hydration driven from dock expansion /
 * RLVa command queue on a worker, progress + cancel in
 * status bar, Esc cancels; never blocks painting.
 * D-C500-5: outfit batching exact. wearOutfitFolder:
 * needOutfit/needCof from loaded-before (cof non-null,
 * cof != outfit); both needed -> ONE POST [outfit, cof];
 * on non-cancellation failure, if outfit now loaded proceed
 * (COF best-effort), else retry outfit alone, failure ->
 * Failed(message or "Could not load outfit folder");
 * outfit-only -> singleton fetch, same Failed mapping;
 * cof-only -> cofCoordinator.ensureCofLoaded, result
 * ignored. Outfits screen fetchOutfitScreenFolders: order
 * [Current Outfit, My Outfits], skip nulls, skip loaded when
 * a loaded set is given (initial load), refresh both when
 * null (manual refresh); empty -> no fetch, no error; one
 * batched call, single fallback error "Could not load
 * outfit folders." / "Could not refresh outfit folders."
 * Linux: QDockWidget outfit panel, F5 refresh, Ctrl+W wear;
 * error names the folder in the status bar (see defects).
 * D-C500-6: test-fixture contract. LocalGridServer/MockGrid
 * iterate every entry in request["folders"] and return all
 * matching records in one reply; MockGrid records batch
 * requests and can cap folders-per-response to simulate a
 * single-folder server (drives D-C500-2 fallback test).
 * Android tests: 50-folder tree <=5 POSTs, single-folder
 * fallback, wear 1 POST, multi-folder server reply,
 * malformed record isolation. Linux: same fixture shape for
 * the local-grid harness; no live-socket test in this leg.
 * D-C500-7: defects recorded, not copied: (a) batch 12 is a
 * bare constant -- no response-size/payload bound, a folder
 * with huge contents still rides a 12-wide POST; Linux caps
 * by estimated entries too. (b) Fallback is N sequential
 * single POSTs and a throw mid-way leaves earlier chunks/
 * retries applied with no marker of what landed; Linux
 * reports per-folder outcome. (c) Unrequested folders in a
 * reply are merged, marked loaded and recorded as known;
 * Linux ignores unrequested records. (d) A reply with NO
 * usable requested folder discards even valid child-category
 * updates (empty-set early return before merge); Linux
 * merges valid children, then reports missing. (e) BFS
 * ensure result ignored -- hydration failure is silent and
 * the caller proceeds as if loaded; Linux propagates a
 * typed partial-hydration result. (f) wearOutfit batch path
 * bypasses cofCoordinator (its dedupe/serialization), and
 * cof-only ensure result is discarded; Linux routes COF
 * through one coordinator. (g) Outfit-screen single error
 * loses which folder failed (was per-folder); Linux keeps
 * attribution. (h) sort_order=1 and fetch_items/folders=true
 * hardcoded, 60 s timeout per chunk with no overall budget
 * or backoff; Linux passes sort through (c495) and bounds
 * total hydration time. (i) ensure-loaded snapshot race:
 * loaded set read once, concurrent fetch can double-POST;
 * Linux keeps an in-flight set (c495).
 * Qt/.so/live wiring PENDING (no Qt6 inventory surface in
 * src/): contract-only, labelled honestly. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::invbatch {

inline constexpr const char* kMergeSha =
    "5bdff57c4b596a1ab8b4061857d4af189de38c6c";
inline constexpr const char* kHeadSha =
    "db416028da73213e174371ab005422993323597b";
inline constexpr const char* kBaseSha =
    "d92d55df7a0a33e9bc695bebff4e8322c852df00";
inline constexpr int kPrFiles = 13, kPrAdd = 796, kPrDel = 217;
inline constexpr int kBatchSize = 12;
inline constexpr int kSortOrder = 1;
inline constexpr int64_t kHttpTimeoutMs = 60000;
inline constexpr int64_t kCapsWaitMs = 3000;
inline constexpr const char* kCapName = "FetchInventoryDescendents2";
inline constexpr const char* kContentType = "application/llsd+xml";
inline constexpr const char* kErrNoCap =
    "This region does not offer inventory fetching";
inline constexpr const char* kErrMissing =
    "Inventory service did not return the requested folder.";
inline constexpr const char* kErrOutfitLoad =
    "Could not load outfit folder";
inline constexpr const char* kErrOutfitFoldersLoad =
    "Could not load outfit folders.";
inline constexpr const char* kErrOutfitFoldersRefresh =
    "Could not refresh outfit folders.";
inline constexpr int kDefectCount = 9;

using Id = std::string;
using IdList = std::vector<Id>;

/* distinct() preserving first-seen order (D-C500-1). */
inline IdList distinctIds(const IdList& in) {
  IdList out;
  std::set<Id> seen;
  for (const auto& id : in)
    if (seen.insert(id).second) out.push_back(id);
  return out;
}

/* Sequential chunks of <= kBatchSize (D-C500-1). */
inline std::vector<IdList> chunkIds(const IdList& in,
                                    int size = kBatchSize) {
  std::vector<IdList> out;
  if (size <= 0) return out;
  for (size_t i = 0; i < in.size(); i += (size_t)size) {
    size_t n = std::min((size_t)size, in.size() - i);
    out.emplace_back(in.begin() + (long)i,
                     in.begin() + (long)(i + n));
  }
  return out;
}

inline int postCountFor(int folders) {
  if (folders <= 0) return 0;
  return (folders + kBatchSize - 1) / kBatchSize;
}

/* One LLSD folders[] entry (D-C500-1). */
struct FolderRequest {
  Id folderId;
  Id ownerId;
  bool fetchFolders = true;
  bool fetchItems = true;
  int sortOrder = kSortOrder;
};
inline FolderRequest makeRequest(const Id& folder, const Id& agent) {
  FolderRequest r;
  r.folderId = folder;
  r.ownerId = agent;
  return r;
}

enum class FetchOutcome {
  Ok,            /* all requested returned (possibly after retry) */
  MissingFolder, /* strict throw: still missing after fallback */
  BestEffortOk,  /* requireAll=false, missing tolerated */
};

/* Plan for one chunk given the returned set (D-C500-2):
 * retries = missing folders to re-POST individually, in
 * chunk order; empty when chunk is singleton (throw instead)
 * or nothing missing. */
struct ChunkPlan {
  IdList missing;
  IdList retries;
  bool throwMissing = false;
};
inline ChunkPlan planChunk(const IdList& chunk,
                           const std::set<Id>& returned,
                           bool requireAll) {
  ChunkPlan p;
  for (const auto& id : chunk)
    if (!returned.count(id)) p.missing.push_back(id);
  if (p.missing.empty() || !requireAll) return p;
  if (chunk.size() == 1) {
    p.throwMissing = true;
    return p;
  }
  p.retries = p.missing;
  return p;
}

/* After individual retries: still-missing -> throw. */
inline FetchOutcome outcomeAfterRetries(const IdList& retries,
                                        const std::set<Id>& retryReturned) {
  for (const auto& id : retries)
    if (!retryReturned.count(id)) return FetchOutcome::MissingFolder;
  return FetchOutcome::Ok;
}

/* ensure-loaded gate (D-C500-4). */
enum class EnsureGate { AlreadyLoaded, Fetch, NotConnected, NoCap };
inline EnsureGate ensureGate(const IdList& wanted,
                             const std::set<Id>& loaded,
                             bool connected, bool capPresent) {
  bool anyUnloaded = false;
  for (const auto& id : distinctIds(wanted))
    if (!loaded.count(id)) anyUnloaded = true;
  if (!anyUnloaded) return EnsureGate::AlreadyLoaded;
  if (!connected) return EnsureGate::NotConnected;
  if (!capPresent) return EnsureGate::NoCap;
  return EnsureGate::Fetch;
}
inline IdList unloadedOf(const IdList& wanted,
                         const std::set<Id>& loaded) {
  IdList out;
  for (const auto& id : distinctIds(wanted))
    if (!loaded.count(id)) out.push_back(id);
  return out;
}

/* BFS wave over known visible children (D-C500-4). childrenOf
 * is supplied as (parent, children) pairs; expanded/discovered
 * carry across waves. Returns the wave in BFS order. */
using ChildMap = std::vector<std::pair<Id, IdList>>;
inline IdList bfsWave(const IdList& frontier, const ChildMap& kids,
                      std::set<Id>& expanded,
                      std::set<Id>& discovered) {
  IdList wave, queue = frontier;
  for (size_t head = 0; head < queue.size(); ++head) {
    const Id id = queue[head];
    if (!expanded.insert(id).second) continue;
    wave.push_back(id);
    for (const auto& kv : kids)
      if (kv.first == id)
        for (const auto& c : kv.second)
          if (discovered.insert(c).second) queue.push_back(c);
  }
  return wave;
}
/* Next frontier: children of wave members newly discovered in
 * the updated inventory (D-C500-4). */
inline IdList nextFrontier(const IdList& wave, const ChildMap& kids,
                           std::set<Id>& discovered) {
  IdList out;
  for (const auto& id : wave)
    for (const auto& kv : kids)
      if (kv.first == id)
        for (const auto& c : kv.second)
          if (discovered.insert(c).second) out.push_back(c);
  return out;
}

/* wearOutfitFolder fetch decision (D-C500-5). */
enum class WearFetch { None, BatchBoth, OutfitOnly, CofOnly };
inline WearFetch wearFetch(const Id& outfit, const Id& cof,
                           bool hasCof,
                           const std::set<Id>& loaded) {
  bool needOutfit = !loaded.count(outfit);
  bool needCof = hasCof && cof != outfit && !loaded.count(cof);
  if (needOutfit && needCof) return WearFetch::BatchBoth;
  if (needOutfit) return WearFetch::OutfitOnly;
  if (needCof) return WearFetch::CofOnly;
  return WearFetch::None;
}
/* BatchBoth failure recovery: proceed if outfit landed, else
 * retry outfit alone (D-C500-5). */
inline bool wearProceedAfterBatchFailure(
    const Id& outfit, const std::set<Id>& loadedNow) {
  return loadedNow.count(outfit) > 0;
}

/* Outfits-screen folder selection (D-C500-5): order
 * [cof, myOutfits]; hasLoadedSet=false means refresh all. */
inline IdList outfitScreenFolders(const Id& cof, bool hasCof,
                                  const Id& myOutfits, bool hasMy,
                                  bool hasLoadedSet,
                                  const std::set<Id>& loaded) {
  IdList out;
  if (hasCof && (!hasLoadedSet || !loaded.count(cof)))
    out.push_back(cof);
  if (hasMy && (!hasLoadedSet || !loaded.count(myOutfits)))
    out.push_back(myOutfits);
  return out;
}

/* recordKnown set (D-C500-3): returned + children + items,
 * never requested-but-unreturned. */
inline std::set<Id> knownIds(const std::set<Id>& returned,
                             const IdList& childCategories,
                             const IdList& items) {
  std::set<Id> out = returned;
  out.insert(childCategories.begin(), childCategories.end());
  out.insert(items.begin(), items.end());
  return out;
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

} // namespace linkpoint::invbatch
