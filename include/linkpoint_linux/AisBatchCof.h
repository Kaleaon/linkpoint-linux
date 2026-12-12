/* AisBatchCof.h — mirror cycle 480 (Linux leg).
 *
 * Target: Android PR #259 "Batch AISv3 link creation and
 * bounded-parallel COF sync", merge
 * d92d55df7a0a33e9bc695bebff4e8322c852df00, head
 * 43d196df4a4a3b2f4d7781a32c40ab0417db4a55, base
 * f79265aa50d43e96a544b273f21cc10ed704e0c0, 9 files +1130/-213,
 * read exact via PAT gh.py (GET pulls/259 + files, GH_LIMIT
 * large, uppercase). Android HEAD at cycle start
 * f512f59a0fde9764a4469a9d38d883051d80bdbd; semantics are the
 * PR #259 diff/HEAD form (later HEAD changes are other PRs).
 *
 * Android semantics (exact): AisLinkRequest(targetId,
 * assetType=24 AT_LINK, invType=18, name, description="").
 * AisOperations.createLinks default throws
 * AisCapabilityUnavailableException(501, "createLinks not
 * implemented by <class>"); createLinksWithVersions default
 * wraps it (empty versions, usedAis=true). AisClient
 * maxLinksPerBatch=MAX_LINKS_PER_BATCH=50, require >0 else
 * "maxLinksPerBatch must be positive, got <n>". Empty list ->
 * empty result, no POST. Otherwise chunked(50): one
 * POST {cap}/category/{folderId}?tid=<uuid> per chunk,
 * Content-Type application/llsd+xml, LLSD body
 * {links:[{linked_id,type,inv_type,name,desc}...]} (linked_id
 * UUID-parsed when possible). Category versions merged across
 * chunks keeping max per category; onFolderVersionsUpdated
 * per chunk when non-empty. Single createLink now delegates
 * to a 1-element chunk and throws AisHttpException(status,
 * "AIS link creation response did not include a new link ID")
 * when id blank / == target / == folder (case-insensitive).
 *
 * Response _embedded.links parsing, JSON and LLSD XML:
 * linkId = item_id else id (non-empty), target =
 * target_id else linked_id; UUID-keyed map form falls back
 * to the map key as linkId. Matching: pass 1 by target
 * (case-insensitive, each parsed entry used once), pass 2
 * positional index else next unused; a candidate equal to
 * folder or its own target (case-insensitive) or blank ->
 * null, never the request target. Blank body -> all null.
 * No parsed entries: single request falls back to generic
 * id extraction (validated), multi -> all null.
 *
 * InventoryRepository.createLinks[/WithVersions]: empty ->
 * empty (no fallback probe); else withFallback: no AIS ->
 * UDP; AisCapabilityUnavailableException -> UDP;
 * AisHttpException 400/405/415/501 -> UDP, other statuses
 * rethrown; cancellation never caught. UDP fallback is
 * strictly sequential linkItem per request in order,
 * onUdpFolderMutated(folderId) after each, versions empty,
 * usedAis=false. deleteItems[/WithVersions](maxConcurrency
 * =6, coerceAtLeast(1), no upper bound): AIS deletes run
 * async under Semaphore(concurrency), awaitAll preserves
 * input order; versions merged max-per-category. UDP
 * fallback sequential deleteItem in order,
 * onUdpFolderMutated(parent) only when deleted && parent
 * != null.
 *
 * CofSyncCoordinator.syncAddItems: stale set = COF entries
 * whose id in replaced, or AT_LINK with assetId in replaced,
 * plus (when baseOutfitFolder != null) every AT_LINK_FOLDER
 * entry; distinct, order preserved; removed in ONE
 * removeLinksByIdsLocked call before creating. Pending
 * links: existing targets = COF entry ids + AT_LINK assetIds;
 * each item deduped by linkTargetId against that growing
 * set; link invType = 18 when effective type 5 or 13 else
 * resolved invType; assetType AT_LINK(24). Base outfit
 * folder appended last as AT_LINK_FOLDER(25), invType 8,
 * description "", flags 0. ONE repo.createLinksWithVersions
 * for all pending. Per returned id (trimmed): empty ->
 * needsCofRefresh; invalid UUID -> firstCreateError
 * IllegalStateException("Inventory service returned invalid
 * COF link UUID: '<id>'"), anyCreateFailed; NULL/target/COF
 * id -> needsCofRefresh; else local entry added (parent COF,
 * assetId=target, flags preserved). AisHttpException 2xx ->
 * needsCofRefresh only; other exception -> first error +
 * anyCreateFailed; cancellation rethrown. Refresh is
 * best-effort fetchFolder when canFetchCof; anyCreateFailed
 * -> markCofStale + onSyncFailure("Failed to save Current
 * Outfit Folder link on server").
 * removeLinksByIdsLocked: unique ids; deletable = entry
 * exists && isLink && assetId != null && id != assetId;
 * non-deletable removed locally only. ONE
 * deleteItemsWithVersions(deletable, parent=cofId); true ->
 * deleted, false/missing -> anyFailed; exception ->
 * firstError + anyFailed (cancellation rethrown). Local
 * removal = deleted + non-link; anyFailed -> markCofStale +
 * onSyncFailure("Failed to delete Current Outfit Folder
 * link on server"), return !anyFailed.
 *
 * ViewerSession.wearOutfitFolder: needOutfit = folder not
 * loaded; needCof = cofId != null && cofId != folderId &&
 * cof not loaded. Both -> concurrent async fetches (outfit
 * awaited first); one -> that fetch; none -> no fetch.
 * Cancellation rethrown; other exception ->
 * WearOutfitResult.Failed(msg ?: "Could not load outfit
 * folder"). ensureCofLoaded itself swallows fetch errors
 * (returns loaded-ness). Round trips (PR claim): outfit
 * switch 2+D+N+1 serial -> 1+ceil(D/6)+1.
 *
 * Credits (not duplicated): c422 COF sync/AgentWearables,
 * c420/c421 wearable resolution/reconciliation, c449 outfit
 * vectors, c461 inventory streaming, c473 inventory tabs
 * (AIS PATCH/UDP), c476 wearable link fetch, c479 SSA COF
 * syncAddItems call. PR #292 still queued.
 *
 * Linux translation (never Compose/coroutines): Qt-free
 * value logic here; QThreadPool bounded to 6 delete workers
 * (QSemaphore), QNetworkAccessManager POST per 50-chunk,
 * outfit/COF fetches as two concurrent QNAM requests joined
 * before mutation, QDockWidget outfit panel + QTreeView COF
 * (mouse+keyboard, multi-window: one COF sync mutex app-wide,
 * status via AT-SPI live region, no per-window duplicate
 * sync). Contract-only: no inventory Qt surface in src/ yet,
 * no Qt6 on this VM, base .so has no such export (U-67).
 *
 * Defects NOT copied (D-C480-6): (1) a later chunk failing
 * 400/405/415/501 after earlier chunks succeeded falls back
 * to UDP for ALL links -> duplicates; Linux tracks per-chunk
 * completion and only falls back for unposted chunks.
 * (2) deleteItems partial AIS success then fallback
 * re-deletes every id sequentially; Linux falls back only
 * for ids not confirmed deleted. (3) positional pass-2 can
 * assign a link id to the wrong target when target_id is
 * absent; Linux requires target match for multi-link
 * responses, else refresh. (4) an invalid matched candidate
 * still consumes its parsed entry. (5) base-folder pending
 * link is not deduped against existing targets. (6) outfit
 * awaited before COF: outfit failure cancels the COF fetch
 * via coroutineScope. (7) round-trip formula omits
 * ceil(N/50) create chunks and folder fetches. (8) no upper
 * bound on maxConcurrency. (9) empty-list results carry
 * default usedAis=true though no AIS call happened.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::aisbatch {

inline constexpr int32_t kFiles = 9;
inline constexpr int32_t kAdditions = 1130;
inline constexpr int32_t kDeletions = 213;
inline constexpr const char* kMergeSha =
    "d92d55df7a0a33e9bc695bebff4e8322c852df00";
inline constexpr const char* kHeadSha =
    "43d196df4a4a3b2f4d7781a32c40ab0417db4a55";
inline constexpr int32_t kMaxLinksPerBatch = 50;
inline constexpr int32_t kDefaultDeleteConcurrency = 6;
inline constexpr int32_t kAtLink = 24;
inline constexpr int32_t kAtLinkFolder = 25;
inline constexpr int32_t kInvTypeLink = 18;
inline constexpr int32_t kInvTypeFolderLink = 8;
inline constexpr const char* kContentTypeLlsdXml =
    "application/llsd+xml";
inline constexpr const char* kNoLinkIdMsg =
    "AIS link creation response did not include a new link ID";
inline constexpr const char* kSaveCofFailMsg =
    "Failed to save Current Outfit Folder link on server";
inline constexpr const char* kDeleteCofFailMsg =
    "Failed to delete Current Outfit Folder link on server";
inline constexpr const char* kLoadOutfitFailMsg =
    "Could not load outfit folder";
inline constexpr const char* kNullUuid =
    "00000000-0000-0000-0000-000000000000";

inline bool planOk(int32_t a,int32_t b,int32_t c,int32_t d,
                   int32_t e,int32_t f,int32_t g,int32_t h) {
  return a&&b&&c&&d&&e&&f&&g&&h;
}
inline std::string lower(std::string s) {
  for (auto& ch : s) if (ch>='A'&&ch<='Z') ch += 32;
  return s;
}
inline bool eqCi(const std::string& a, const std::string& b) {
  return lower(a) == lower(b);
}
inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e-b+1);
}
inline bool isUuid(const std::string& s) {
  if (s.size() != 36) return false;
  for (size_t i = 0; i < 36; i++) {
    if (i==8||i==13||i==18||i==23) { if (s[i]!='-') return false; }
    else if (!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')
               ||(s[i]>='A'&&s[i]<='F'))) return false;
  }
  return true;
}

/* D-C480-1: batch create plan. */
struct LinkRequest {
  std::string targetId;
  int32_t assetType = kAtLink;
  int32_t invType = kInvTypeLink;
  std::string name;
  std::string description;
};
inline bool validBatchSize(int32_t n) { return n > 0; }
inline std::string batchSizeError(int32_t n) {
  return "maxLinksPerBatch must be positive, got " +
         std::to_string(n);
}
inline std::vector<int32_t> chunkSizes(int64_t total,
                                       int32_t per = kMaxLinksPerBatch) {
  std::vector<int32_t> out;
  if (total <= 0 || per <= 0) return out;
  for (int64_t left = total; left > 0; left -= per)
    out.push_back((int32_t)std::min<int64_t>(left, per));
  return out;
}
inline int64_t chunkCount(int64_t total,
                          int32_t per = kMaxLinksPerBatch) {
  return (int64_t)chunkSizes(total, per).size();
}
inline std::string categoryPath(const std::string& folderId,
                                const std::string& tid) {
  return "/category/" + folderId + "?tid=" + tid;
}
inline std::map<std::string,int32_t> mergeVersions(
    std::map<std::string,int32_t> acc,
    const std::map<std::string,int32_t>& next) {
  for (auto& kv : next) {
    auto it = acc.find(kv.first);
    if (it == acc.end() || kv.second > it->second)
      acc[kv.first] = kv.second;
  }
  return acc;
}
inline int64_t roundTripsOld(int64_t d, int64_t n) {
  return 2 + d + n + 1;
}
inline int64_t roundTripsNew(int64_t d) {
  return 1 + (d + 5) / 6 + 1;
}

/* D-C480-2: response matching. */
struct ParsedEntry {
  std::string linkId;
  std::optional<std::string> targetId;
};
inline ParsedEntry parsedFrom(const std::string& itemId,
                              const std::string& id,
                              const std::string& targetId,
                              const std::string& linkedId,
                              const std::string& mapKey = "") {
  ParsedEntry e;
  e.linkId = !itemId.empty() ? itemId
           : !id.empty() ? id : mapKey;
  std::string t = !targetId.empty() ? targetId : linkedId;
  if (!t.empty()) e.targetId = t;
  return e;
}
inline bool validLinkId(const std::string& cand,
                        const std::string& folderId,
                        const std::string& targetId) {
  return !trim(cand).empty() && !eqCi(cand, folderId)
      && !eqCi(cand, targetId);
}
inline std::vector<std::optional<std::string>> matchLinkIds(
    const std::string& folderId,
    const std::vector<std::string>& targets,
    const std::vector<ParsedEntry>& parsed,
    const std::string& singleFallback = "") {
  std::vector<std::optional<std::string>> matched(targets.size());
  if (targets.empty()) return matched;
  if (parsed.empty()) {
    if (targets.size() == 1 &&
        validLinkId(singleFallback, folderId, targets[0]))
      matched[0] = singleFallback;
    return matched;
  }
  std::vector<bool> used(parsed.size(), false);
  for (size_t i = 0; i < targets.size(); i++) {
    for (size_t j = 0; j < parsed.size(); j++) {
      if (!used[j] && parsed[j].targetId &&
          eqCi(*parsed[j].targetId, targets[i])) {
        used[j] = true;
        if (validLinkId(parsed[j].linkId, folderId, targets[i]))
          matched[i] = parsed[j].linkId;
        break;
      }
    }
  }
  for (size_t i = 0; i < targets.size(); i++) {
    if (matched[i]) continue;
    int64_t idx = -1;
    if (i < parsed.size() && !used[i]) idx = (int64_t)i;
    else for (size_t j = 0; j < parsed.size(); j++)
      if (!used[j]) { idx = (int64_t)j; break; }
    if (idx >= 0) {
      used[(size_t)idx] = true;
      if (validLinkId(parsed[(size_t)idx].linkId, folderId,
                      targets[i]))
        matched[i] = parsed[(size_t)idx].linkId;
    }
  }
  return matched;
}
inline bool singleLinkOk(const std::optional<std::string>& id,
                         const std::string& folderId,
                         const std::string& targetId) {
  return id && validLinkId(*id, folderId, targetId);
}

/* D-C480-3: repository fallback + bounded deletes. */
enum class Route { Ais, Udp, Rethrow };
inline bool udpFallbackStatus(int32_t s) {
  return s==400||s==405||s==415||s==501;
}
inline Route route(bool hasAis, bool capabilityUnavailable,
                   std::optional<int32_t> httpStatus,
                   bool cancellation = false) {
  if (cancellation) return Route::Rethrow;
  if (!hasAis) return Route::Udp;
  if (capabilityUnavailable) return Route::Udp;
  if (httpStatus)
    return udpFallbackStatus(*httpStatus) ? Route::Udp
                                           : Route::Rethrow;
  return Route::Ais;
}
inline int32_t deleteConcurrency(int32_t requested) {
  return std::max(requested, 1);
}
inline int64_t deleteWaves(int64_t n, int32_t concurrency) {
  int32_t c = deleteConcurrency(concurrency);
  return n <= 0 ? 0 : (n + c - 1) / c;
}
inline int64_t deletePeak(int64_t n, int32_t concurrency) {
  return std::min<int64_t>(n, deleteConcurrency(concurrency));
}
inline int64_t udpDeleteNotifyCount(
    const std::vector<bool>& deleted, bool hasParent) {
  if (!hasParent) return 0;
  int64_t n = 0; for (bool d : deleted) if (d) n++;
  return n;
}
inline int64_t udpCreateNotifyCount(int64_t links) {
  return links;
}

/* D-C480-4: COF stale + pending plan. */
struct CofEntry {
  std::string id;
  int32_t assetType = 0;
  std::optional<std::string> assetId;
  bool isLink = false;
};
inline std::vector<std::string> staleLinks(
    const std::vector<CofEntry>& cof,
    const std::set<std::string>& replaced,
    bool hasBaseFolder) {
  std::vector<std::string> out;
  auto add = [&](const std::string& id) {
    if (std::find(out.begin(), out.end(), id) == out.end())
      out.push_back(id);
  };
  for (auto& e : cof)
    if (replaced.count(e.id) ||
        (e.assetType == kAtLink && e.assetId &&
         replaced.count(*e.assetId)))
      add(e.id);
  if (hasBaseFolder)
    for (auto& e : cof)
      if (e.assetType == kAtLinkFolder) add(e.id);
  return out;
}
struct PendingItem {
  std::string targetId;
  int32_t effectiveType = 0;
  int32_t resolvedInvType = 0;
  std::string name, description;
  int32_t flags = 0;
};
inline int32_t linkInvType(int32_t eff, int32_t resolved) {
  return (eff == 5 || eff == 13) ? kInvTypeLink : resolved;
}
inline std::vector<LinkRequest> pendingLinks(
    const std::vector<CofEntry>& currentCof,
    const std::vector<PendingItem>& items,
    const std::optional<std::pair<std::string,std::string>>&
        baseFolder) {
  std::set<std::string> seen;
  for (auto& e : currentCof) {
    seen.insert(e.id);
    if (e.assetType == kAtLink && e.assetId)
      seen.insert(*e.assetId);
  }
  std::vector<LinkRequest> out;
  for (auto& it : items) {
    if (!seen.insert(it.targetId).second) continue;
    LinkRequest r;
    r.targetId = it.targetId;
    r.assetType = kAtLink;
    r.invType = linkInvType(it.effectiveType,
                            it.resolvedInvType);
    r.name = it.name; r.description = it.description;
    out.push_back(r);
  }
  if (baseFolder) {
    LinkRequest r;
    r.targetId = baseFolder->first;
    r.assetType = kAtLinkFolder;
    r.invType = kInvTypeFolderLink;
    r.name = baseFolder->second;
    out.push_back(r);
  }
  return out;
}

/* D-C480-5: batch result + delete result + fetch plan. */
enum class BatchId { Added, Refresh, InvalidUuid };
inline BatchId classifyBatchId(const std::string& raw,
                               const std::string& targetId,
                               const std::string& cofId) {
  std::string t = trim(raw);
  if (t.empty()) return BatchId::Refresh;
  if (!isUuid(t)) return BatchId::InvalidUuid;
  if (eqCi(t, kNullUuid) || eqCi(t, targetId) || eqCi(t, cofId))
    return BatchId::Refresh;
  return BatchId::Added;
}
inline std::string invalidUuidMsg(const std::string& raw) {
  return "Inventory service returned invalid COF link UUID: '"
       + trim(raw) + "'";
}
enum class BatchError { Refresh, Failed, Rethrow };
inline BatchError batchError(std::optional<int32_t> httpStatus,
                             bool cancellation = false) {
  if (cancellation) return BatchError::Rethrow;
  if (httpStatus && *httpStatus >= 200 && *httpStatus <= 299)
    return BatchError::Refresh;
  return BatchError::Failed;
}
struct DeletePlan {
  std::vector<std::string> deletable, localOnly;
};
inline DeletePlan deletePlan(
    const std::vector<std::string>& ids,
    const std::vector<CofEntry>& cof) {
  DeletePlan p;
  std::set<std::string> seen;
  for (auto& id : ids) {
    if (!seen.insert(id).second) continue;
    const CofEntry* e = nullptr;
    for (auto& c : cof) if (c.id == id) e = &c;
    if (e && e->isLink && e->assetId && e->id != *e->assetId)
      p.deletable.push_back(id);
    else p.localOnly.push_back(id);
  }
  return p;
}
inline bool deleteAnyFailed(
    const std::vector<std::optional<bool>>& results,
    bool threw) {
  if (threw) return true;
  for (auto& r : results) if (!r || !*r) return true;
  return false;
}
enum class FetchPlan { None, Outfit, Cof, Concurrent };
inline FetchPlan fetchPlan(bool outfitLoaded, bool hasCof,
                           bool cofIsOutfit, bool cofLoaded) {
  bool needOutfit = !outfitLoaded;
  bool needCof = hasCof && !cofIsOutfit && !cofLoaded;
  if (needOutfit && needCof) return FetchPlan::Concurrent;
  if (needOutfit) return FetchPlan::Outfit;
  if (needCof) return FetchPlan::Cof;
  return FetchPlan::None;
}
inline std::string loadFailureMsg(const std::string& msg) {
  return trim(msg).empty() ? kLoadOutfitFailMsg : msg;
}

}  // namespace linkpoint::aisbatch
