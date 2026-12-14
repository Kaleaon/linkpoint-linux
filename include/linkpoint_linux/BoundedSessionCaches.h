#pragma once
/* Mirror cycle 585: Android PR #676 "Bound animation
 * caches, session maps, and texture hints", merge
 * 73d869cb58b9141924f19171264d3d5282c439d6 head
 * e955bb26349d1fd685d295aa2eaed26d114542b8 base
 * 1a30b9f52f2da1d4b293ee5bcb057e11f54f1b57, 7 files
 * +598/-11, read exact via PAT gh.py pulls/676+files
 * (GH_LIMIT=10000000, uppercase). Range 3bce7eca..73d869cb
 * ahead 59; #676 is the newest substantive landing,
 * fallback #583/#584/#619 not needed. Qt-free exact
 * contract, Linux desktop (C++ + Qt6, mouse+keyboard,
 * resizable multi-window, XDG cache/config). Qt6 wiring +
 * base linux .so U-66 pending, contract-only, labelled.
 *
 * D-C585-1 session caps (entries, exact): objectProperties
 * 4096, objectOwners 4096, groupOwnedObjects 4096,
 * requestedObjectProps 8192, landmarkAssetCache 512,
 * knownNames 8192, requestedNames 8192, groupNames 2048,
 * requestedGroupNames 2048. Every one is bounded; no
 * session metadata/name map grows without limit in a long
 * multi-region session.
 * D-C585-2 SynchronizedLruMap/Set: thread-safe (one mutex
 * guards every operation incl. snapshot export), access-
 * ordered: get/put refresh recency, containsKey/contains
 * do NOT, insertion past cap evicts the eldest (LRU) entry,
 * re-put replaces without growing. toMap/toSet return an
 * isolated snapshot in LRU->MRU order; mutating the
 * snapshot never touches the live map, and a snapshot taken
 * while packet writers run is never torn. compute /
 * computeIfPresent run under the same lock; a null result
 * removes. Defects not copied: Android cap<=0 silently
 * evicts every put (Linux clamps cap to >=1 and reports
 * validCap); Android pendingOwnerNameRequests /
 * pendingGroupNameRequests / inFlightLandmarkFetches /
 * startedGroupSessions stay unbounded (Linux bounds every
 * pending/in-flight set at its sibling cap, D1 table).
 * D-C585-3 animation cache: AnimFetcher maxCachedBytes
 * default 8 MiB, byte-LRU eviction via estimateAnimBytes:
 * 128 + 2*emoteNameLen + sum joints(64 + 2*nameLen +
 * 48*rotations + 48*positions) + sum constraints(128 +
 * 2*sourceVolumeLen + 2*targetVolumeLen). peek refreshes
 * recency; inserting past the byte cap evicts LRU completed
 * animations until within cap (a single animation larger
 * than the cap is not retained). trimMemory drops completed
 * animations from heap but preserves cached failure entries;
 * clear drops everything. Defect not copied: Android
 * estimate arithmetic can overflow on pathological counts
 * (Linux saturates at INT64_MAX, negative counts = 0).
 * D-C585-4 region change: enterSimulator, right after
 * scene.clear(), resets region-scoped object metadata --
 * objectProperties/objectOwners/groupOwnedObjects backing
 * and published flows empty, metadata flush cancelled --
 * and clears requestedObjectProps, while grid-wide known
 * names are preserved (clearKnownNames=false) up to their
 * LRU cap; a full reset (logout) also clears known names
 * backing + flow. Defect not copied: Android leaves
 * pending owner/group name requests to leak across regions
 * (Linux clears region-scoped pending requests on hop,
 * keeps grid-wide name caches).
 * D-C585-5 queuedHints completion prune: once every
 * requested colour-space variant of a texture is resident
 * full-resolution, its queuedHints entry is removed -- on
 * both the priority-queue drain path and the shared-pool
 * tryUpload path. Defect not copied: Android gates the
 * prune on the frame-global deferredThisFrame flag, so one
 * texture's deferral strands another's completed hints
 * (Linux prunes per-id: only this id's own deferral or
 * preview state retains its hints).
 * D-C585-6 queuedHints eviction: evicting a variant removes
 * queuedHints only when no non-media resident variant
 * (SRGB or LINEAR) remains; while another variant is still
 * resident the hints stay. Media residency alone does not
 * retain hints. queuedHintCount/hasQueuedHints are the
 * observable test surface.
 * D-C585-7 deferral/preview retention: hints survive a
 * budget-deferred upload and a preview mip awaiting
 * promotion, so a non-compact (allowRgb565=false)
 * restriction is still honoured on the promotion upload;
 * only full-resolution completion prunes them (D5).
 * D-C585-8 Linux parameters: Qt6 Settings > Cache shows
 * per-cache count/cap (objectName cache_bounds_*), keyboard
 * reachable, AT-SPI announces trim/reset outcomes only --
 * never per-eviction chatter. XDG keys below; caps are
 * session policy, not user data, and live in config, while
 * cached payloads live under the XDG cache dir (c584 quota
 * still governs disk). Resizable window, no touch targets.
 */
#include <cstdint>
#include <limits>
#include <list>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace linkpoint::boundedcaches {

inline constexpr int kCycle = 585;
inline constexpr int kDecisions = 8;
inline constexpr int kTipFiles = 7;
inline constexpr int kTipAdd = 598;
inline constexpr int kTipDel = 11;
inline constexpr const char* kMergeSha =
  "73d869cb58b9141924f19171264d3d5282c439d6";
inline constexpr const char* kHeadSha =
  "e955bb26349d1fd685d295aa2eaed26d114542b8";
inline constexpr const char* kBaseSha =
  "1a30b9f52f2da1d4b293ee5bcb057e11f54f1b57";

/* D1 caps table. */
enum class SessionCache : int {
  ObjectProperties = 0, ObjectOwners, GroupOwnedObjects,
  RequestedObjectProps, LandmarkAssetCache, KnownNames,
  RequestedNames, GroupNames, RequestedGroupNames, Count
};
inline constexpr int kSessionCacheCount = 9;
inline constexpr int64_t kCaps[kSessionCacheCount] = {
  4096, 4096, 4096, 8192, 512, 8192, 8192, 2048, 2048};
inline int64_t capFor(SessionCache c) {
  int i = static_cast<int>(c);
  return (i >= 0 && i < kSessionCacheCount) ? kCaps[i] : 0;
}
inline const char* cacheName(SessionCache c) {
  static const char* n[kSessionCacheCount] = {
    "objectProperties", "objectOwners", "groupOwnedObjects",
    "requestedObjectProps", "landmarkAssetCache", "knownNames",
    "requestedNames", "groupNames", "requestedGroupNames"};
  int i = static_cast<int>(c);
  return (i >= 0 && i < kSessionCacheCount) ? n[i] : "";
}
/* Pending/in-flight siblings are bounded too (D2 defect). */
inline int64_t pendingCapFor(SessionCache c) { return capFor(c); }
inline bool validCap(int64_t cap) { return cap >= 1; }
inline int64_t clampedCap(int64_t cap) { return cap < 1 ? 1 : cap; }

/* D2 access-ordered LRU map/set, one mutex, snapshot export. */
template <typename K, typename V>
class SynchronizedLruMap {
 public:
  explicit SynchronizedLruMap(int64_t maxEntries)
      : cap_(clampedCap(maxEntries)) {}
  int64_t cap() const { return cap_; }
  int64_t size() const {
    std::lock_guard<std::mutex> g(mu_);
    return static_cast<int64_t>(order_.size());
  }
  std::optional<V> get(const K& key) {
    std::lock_guard<std::mutex> g(mu_);
    auto it = index_.find(key);
    if (it == index_.end()) return std::nullopt;
    order_.splice(order_.end(), order_, it->second);
    return it->second->second;
  }
  std::optional<V> put(const K& key, const V& value) {
    std::lock_guard<std::mutex> g(mu_);
    return putLocked(key, value);
  }
  void putAll(const std::vector<std::pair<K, V>>& from) {
    std::lock_guard<std::mutex> g(mu_);
    for (auto& kv : from) putLocked(kv.first, kv.second);
  }
  bool containsKey(const K& key) const {
    std::lock_guard<std::mutex> g(mu_);
    return index_.find(key) != index_.end();
  }
  template <typename F>
  std::optional<V> compute(const K& key, F&& fn) {
    std::lock_guard<std::mutex> g(mu_);
    auto it = index_.find(key);
    std::optional<V> cur =
        it == index_.end() ? std::nullopt
                           : std::optional<V>(it->second->second);
    std::optional<V> next = fn(key, cur);
    if (!next) {
      if (it != index_.end()) eraseLocked(it);
      return std::nullopt;
    }
    putLocked(key, *next);
    return next;
  }
  template <typename F>
  std::optional<V> computeIfPresent(const K& key, F&& fn) {
    std::lock_guard<std::mutex> g(mu_);
    auto it = index_.find(key);
    if (it == index_.end()) return std::nullopt;
    std::optional<V> next = fn(key, it->second->second);
    if (!next) {
      eraseLocked(it);
      return std::nullopt;
    }
    putLocked(key, *next);
    return next;
  }
  std::optional<V> remove(const K& key) {
    std::lock_guard<std::mutex> g(mu_);
    auto it = index_.find(key);
    if (it == index_.end()) return std::nullopt;
    V old = it->second->second;
    eraseLocked(it);
    return old;
  }
  void clear() {
    std::lock_guard<std::mutex> g(mu_);
    order_.clear();
    index_.clear();
  }
  /* Isolated snapshot, LRU -> MRU. */
  std::vector<std::pair<K, V>> toMap() const {
    std::lock_guard<std::mutex> g(mu_);
    return {order_.begin(), order_.end()};
  }

 private:
  using Node = std::pair<K, V>;
  using Iter = typename std::list<Node>::iterator;
  std::optional<V> putLocked(const K& key, const V& value) {
    auto it = index_.find(key);
    if (it != index_.end()) {
      V old = it->second->second;
      it->second->second = value;
      order_.splice(order_.end(), order_, it->second);
      return old;
    }
    order_.emplace_back(key, value);
    auto node = std::prev(order_.end());
    index_.emplace(key, node);
    while (static_cast<int64_t>(order_.size()) > cap_) {
      index_.erase(order_.front().first);
      order_.pop_front();
    }
    return std::nullopt;
  }
  void eraseLocked(
      typename std::unordered_map<K, Iter>::iterator it) {
    order_.erase(it->second);
    index_.erase(it);
  }
  int64_t cap_;
  mutable std::mutex mu_;
  std::list<Node> order_;
  std::unordered_map<K, Iter> index_;
};

template <typename E>
class SynchronizedLruSet {
 public:
  explicit SynchronizedLruSet(int64_t maxEntries)
      : map_(maxEntries) {}
  int64_t size() const { return map_.size(); }
  bool add(const E& e) {
    bool present = map_.containsKey(e);
    map_.put(e, true); /* re-add refreshes recency */
    return !present;
  }
  bool remove(const E& e) { return map_.remove(e).has_value(); }
  bool contains(const E& e) const { return map_.containsKey(e); }
  void clear() { map_.clear(); }
  std::vector<E> toSet() const {
    std::vector<E> out;
    for (auto& kv : map_.toMap()) out.push_back(kv.first);
    return out;
  }

 private:
  SynchronizedLruMap<E, bool> map_;
};

/* D3 animation byte estimate + byte-LRU cache. */
inline constexpr int64_t kDefaultMaxAnimCacheBytes =
  8LL * 1024 * 1024;
inline int64_t satAdd(int64_t a, int64_t b) {
  if (b > 0 && a > std::numeric_limits<int64_t>::max() - b)
    return std::numeric_limits<int64_t>::max();
  return a + b;
}
inline int64_t satMul(int64_t a, int64_t b) {
  if (a <= 0 || b <= 0) return 0;
  if (a > std::numeric_limits<int64_t>::max() / b)
    return std::numeric_limits<int64_t>::max();
  return a * b;
}
struct JointShape {
  int64_t nameLen = 0, rotations = 0, positions = 0;
};
struct ConstraintShape {
  int64_t sourceLen = 0, targetLen = 0;
};
inline int64_t estimateAnimBytes(
    int64_t emoteNameLen,
    const std::vector<JointShape>& joints,
    const std::vector<ConstraintShape>& constraints) {
  int64_t total = satAdd(128, satMul(2, emoteNameLen));
  for (auto& j : joints) {
    total = satAdd(total, 64);
    total = satAdd(total, satMul(2, j.nameLen));
    total = satAdd(total, satMul(48, j.rotations));
    total = satAdd(total, satMul(48, j.positions));
  }
  for (auto& c : constraints) {
    total = satAdd(total, 128);
    total = satAdd(total, satMul(2, c.sourceLen));
    total = satAdd(total, satMul(2, c.targetLen));
  }
  return total;
}

struct AnimEntry {
  int64_t bytes = 0;
  bool completed = true; /* false = cached failure */
};
class AnimByteCache {
 public:
  explicit AnimByteCache(
      int64_t maxCachedBytes = kDefaultMaxAnimCacheBytes)
      : cap_(maxCachedBytes < 0 ? 0 : maxCachedBytes) {}
  int64_t cap() const { return cap_; }
  int64_t totalBytes() const { return total_; }
  int64_t size() const { return entries_.size(); }
  void put(int64_t id, AnimEntry e) {
    if (e.bytes < 0) e.bytes = 0;
    if (auto old = entries_.remove(id)) total_ -= old->bytes;
    entries_.put(id, e);
    total_ += e.bytes;
    /* Evict LRU completed until within cap; failures are
     * small and preserved (trimMemory contract). */
    while (total_ > cap_) {
      bool evicted = false;
      for (auto& kv : entries_.toMap()) {
        if (kv.second.completed) {
          total_ -= kv.second.bytes;
          entries_.remove(kv.first);
          evicted = true;
          break;
        }
      }
      if (!evicted) break;
    }
  }
  bool peek(int64_t id) { return entries_.get(id).has_value(); }
  bool hasFailure(int64_t id) {
    auto e = entries_.get(id);
    return e && !e->completed;
  }
  void trimMemory() {
    for (auto& kv : entries_.toMap()) {
      if (kv.second.completed) {
        total_ -= kv.second.bytes;
        entries_.remove(kv.first);
      }
    }
  }
  void clear() {
    entries_.clear();
    total_ = 0;
  }

 private:
  int64_t cap_;
  int64_t total_ = 0;
  SynchronizedLruMap<int64_t, AnimEntry> entries_{1 << 20};
};

/* D4 region-change reset plan. */
struct ResetPlan {
  bool clearObjectProperties = false;
  bool clearObjectOwners = false;
  bool clearGroupOwned = false;
  bool clearRequestedObjectProps = false;
  bool cancelMetadataFlush = false;
  bool clearKnownNames = false;
  bool clearPendingRegionRequests = false;
};
inline ResetPlan enterSimulatorPlan() {
  ResetPlan p;
  p.clearObjectProperties = p.clearObjectOwners = true;
  p.clearGroupOwned = p.clearRequestedObjectProps = true;
  p.cancelMetadataFlush = true;
  p.clearKnownNames = false; /* grid-wide names survive */
  p.clearPendingRegionRequests = true; /* defect not copied */
  return p;
}
inline ResetPlan fullResetPlan() {
  ResetPlan p = enterSimulatorPlan();
  p.clearKnownNames = true; /* backing + flow, logout */
  return p;
}

/* D5-D7 queued texture hints. */
enum class ColorSpace : int { Srgb = 0, Linear = 1 };
struct HintState {
  bool hasHints = false;
  bool wantSrgb = false, wantLinear = false;
  bool allowRgb565Srgb = true, allowRgb565Linear = true;
  bool residentFullSrgb = false, residentFullLinear = false;
  bool residentVariantSrgb = false, residentVariantLinear = false;
  bool mediaResident = false;
  bool deferredThisId = false;   /* this id's own deferral */
  bool previewAwaitingPromotion = false;
};
inline bool allRequestedFull(const HintState& h) {
  if (!h.wantSrgb && !h.wantLinear) return true;
  return (!h.wantSrgb || h.residentFullSrgb) &&
         (!h.wantLinear || h.residentFullLinear);
}
/* Prune after an upload attempt on either path (drain or
 * shared-pool). Per-id: another texture's deferral never
 * blocks this prune (defect not copied). */
inline bool pruneCompletedHints(HintState& h) {
  if (!h.hasHints) return false;
  if (h.deferredThisId || h.previewAwaitingPromotion)
    return false;
  if (!allRequestedFull(h)) return false;
  h.hasHints = false;
  return true;
}
inline bool hasAnyNonMediaResident(const HintState& h) {
  return h.residentVariantSrgb || h.residentVariantLinear;
}
/* Evict one variant; hints go only with the last variant. */
inline bool onVariantEvicted(HintState& h, ColorSpace cs) {
  if (cs == ColorSpace::Srgb) {
    h.residentVariantSrgb = false;
    h.residentFullSrgb = false;
  } else {
    h.residentVariantLinear = false;
    h.residentFullLinear = false;
  }
  if (h.hasHints && !hasAnyNonMediaResident(h)) {
    h.hasHints = false;
    return true;
  }
  return false;
}
/* Restriction honoured while hints are retained (D7). */
inline bool uploadAllowRgb565(const HintState& h,
                              ColorSpace cs) {
  if (!h.hasHints) return true;
  return cs == ColorSpace::Srgb ? h.allowRgb565Srgb
                                : h.allowRgb565Linear;
}

/* D8 XDG keys. */
inline const char* xdgKey(int i) {
  static const char* k[] = {"anim_cache_max_bytes",
    "session_cache_caps_enabled", "cache_bounds_announce"};
  return (i >= 0 && i < 3) ? k[i] : "";
}
inline bool defectsNotCopied() {
  SynchronizedLruMap<int, int> m(0); /* clamped, not evict-all */
  m.put(1, 10);
  HintState done;
  done.hasHints = done.wantSrgb = done.residentFullSrgb = true;
  done.residentVariantSrgb = true;
  bool pruned = pruneCompletedHints(done); /* no global gate */
  int64_t huge = estimateAnimBytes(
      std::numeric_limits<int64_t>::max() / 2, {}, {});
  auto plan = enterSimulatorPlan();
  return m.size() == 1 && !validCap(0) && pruned &&
         huge == std::numeric_limits<int64_t>::max() &&
         plan.clearPendingRegionRequests &&
         !plan.clearKnownNames &&
         pendingCapFor(SessionCache::KnownNames) == 8192;
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j &&
         defectsNotCopied();
}
} /* namespace linkpoint::boundedcaches */
