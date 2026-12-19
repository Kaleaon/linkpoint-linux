/* RawTextureHandoffPolicy — mirror cycle 770.
 * Origin: Android 3251ceca "retain raw texture
 * bytes across the inFlightRaw handoff"
 * (97c25f04..564b1029; the other commits are
 * Compose viewport test pins and Publish soak
 * diagnostics, Apple ad57e604 a test fix),
 * translated to Linux parameters: Qt6 desktop
 * over the base linuxX64/linuxArm64 C ABI.
 * No protocol behaviour invented: capability
 * URL, HTTP fetch, disk cache and decode all
 * stay in base; this is the shell-side
 * retention/coalescing decision + bounded ring
 * the Qt texture feed mirrors.
 *
 * D-C770-1 retain on download completion:
 *   when a raw download finishes, retain its
 *   bytes in the in-memory promotion ring
 *   BEFORE the job leaves the in-flight map,
 *   but only when there is no disk cache
 *   (with one, disk is the retention) and the
 *   request generation is still current (a
 *   grid-switch reset mid-download retains
 *   nothing stale). Failure/cancellation
 *   retains nothing. The ring is bounded at
 *   32 entries, access-ordered: inserting or
 *   reading refreshes recency, the eldest is
 *   evicted past the bound.
 * D-C770-2 join, never duplicate-fetch: a raw
 *   request resolves in exact order — retained
 *   ring hit, then disk cache, then join the
 *   in-flight download, only then start a new
 *   download. A decode path arriving after the
 *   download completed but before the first
 *   decode stored/dropped its copy therefore
 *   joins the retained bytes instead of
 *   issuing a duplicate HTTP fetch (the
 *   coalescing failure this fixes).
 * D-C770-3 drop rules: a completed full
 *   (non-partial) decode drops the retained
 *   entry, generation-current only; a partial
 *   preview decode keeps it for promotion to
 *   full. Reset (grid switch) clears the ring
 *   and bumps generation, so pre-reset bytes
 *   are never served or re-retained.
 * D-C770-4 consumer: Qt objectName + KEY only,
 *   polite AT-SPI announce, no focus steal;
 *   counters retained/joined/ring-hit/dropped/
 *   evicted; teardown clears ring + counters
 *   and refuses further retention (lookups
 *   miss honestly, base refetches).
 * Defects not copied: retention after the
 * in-flight entry is removed (the race);
 * retaining when a disk cache already holds
 * the bytes; stale-generation retention;
 * unbounded ring; duplicate fetch on a
 * retained hit; full decode leaving raw bytes
 * pinned; English status literals.
 */
#pragma once
#include <cstddef>
#include <cstdint>
#include <list>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace linkpoint::rawhandoff {

inline constexpr int kCycle = 770;
inline constexpr int kDecisions = 4;
inline constexpr std::size_t kMaxRingEntries = 32;
inline constexpr const char* kStatusObjectName =
    "raw_texture_handoff_status";
inline constexpr const char* kStatusKey =
    "shell.world.raw_texture_handoff_status";

/* D-C770-1: retain iff no disk cache and the
 * generation is still the request's own. */
inline bool shouldRetain(bool hasDiskCache,
                         int64_t requestGeneration,
                         int64_t currentGeneration) {
  return !hasDiskCache &&
         requestGeneration == currentGeneration;
}

enum class Source : int {
  kRing = 0,      /* retained raw bytes */
  kDisk = 1,      /* disk cache */
  kJoin = 2,      /* join in-flight download */
  kDownload = 3   /* start a new download */
};

/* D-C770-2: exact resolution order. */
inline Source resolve(bool ringHit, bool diskHit,
                      bool inFlight) {
  if (ringHit) return Source::kRing;
  if (diskHit) return Source::kDisk;
  if (inFlight) return Source::kJoin;
  return Source::kDownload;
}

inline bool duplicateFetch(Source s) {
  return s == Source::kDownload;
}

/* D-C770-3: full decode drops, preview keeps;
 * only in the current generation. */
inline bool shouldDropOnDecode(
    bool isPartialPreview, int64_t requestGeneration,
    int64_t currentGeneration) {
  return !isPartialPreview &&
         requestGeneration == currentGeneration;
}

/* Bounded access-ordered raw ring (D-C770-1).
 * Ids are texture UUID strings from base;
 * bytes are opaque codestream, never parsed. */
class Ring {
 public:
  /* Returns true if an eldest entry evicted. */
  bool put(const std::string& id,
           std::vector<uint8_t> bytes) {
    auto it = map_.find(id);
    if (it != map_.end()) {
      it->second.first = std::move(bytes);
      order_.splice(order_.end(), order_,
                    it->second.second);
      return false;
    }
    order_.push_back(id);
    auto oit = order_.end();
    --oit;
    map_.emplace(id, std::make_pair(
                         std::move(bytes), oit));
    if (map_.size() > kMaxRingEntries) {
      map_.erase(order_.front());
      order_.pop_front();
      return true;
    }
    return false;
  }
  /* Access refreshes recency (access-order). */
  const std::vector<uint8_t>* get(
      const std::string& id) {
    auto it = map_.find(id);
    if (it == map_.end()) return nullptr;
    order_.splice(order_.end(), order_,
                  it->second.second);
    return &it->second.first;
  }
  bool contains(const std::string& id) const {
    return map_.find(id) != map_.end();
  }
  bool erase(const std::string& id) {
    auto it = map_.find(id);
    if (it == map_.end()) return false;
    order_.erase(it->second.second);
    map_.erase(it);
    return true;
  }
  void clear() {
    map_.clear();
    order_.clear();
  }
  std::size_t size() const { return map_.size(); }
  std::string eldest() const {
    return order_.empty() ? std::string()
                          : order_.front();
  }

 private:
  std::list<std::string> order_; /* eldest first */
  std::unordered_map<
      std::string,
      std::pair<std::vector<uint8_t>,
                std::list<std::string>::iterator>>
      map_;
};

inline bool rawHandoffOk770() {
  return kCycle == 770 && kDecisions == 4 &&
         kMaxRingEntries == 32;
}

class Policy {
 public:
  /* Download completed: retain before the
   * in-flight entry is removed (D-C770-1). */
  bool onDownloadComplete(
      const std::string& id,
      std::vector<uint8_t> bytes, bool hasDiskCache,
      int64_t requestGeneration) {
    if (tornDown_ ||
        !shouldRetain(hasDiskCache, requestGeneration,
                      generation_))
      return false;
    if (ring_.put(id, std::move(bytes))) ++evicted_;
    ++retained_;
    return true;
  }
  Source resolveRequest(const std::string& id,
                        bool diskHit, bool inFlight) {
    Source s = resolve(ring_.contains(id), diskHit,
                       inFlight);
    if (!tornDown_) {
      if (s == Source::kRing) ++ringHits_;
      if (s == Source::kJoin) ++joined_;
    }
    return s;
  }
  const std::vector<uint8_t>* retainedBytes(
      const std::string& id) {
    return tornDown_ ? nullptr : ring_.get(id);
  }
  bool onDecodeComplete(const std::string& id,
                        bool isPartialPreview,
                        int64_t requestGeneration) {
    if (!shouldDropOnDecode(isPartialPreview,
                            requestGeneration,
                            generation_))
      return false;
    if (ring_.erase(id)) {
      ++dropped_;
      return true;
    }
    return false;
  }
  /* Grid switch: clear + generation bump. */
  void reset() {
    ring_.clear();
    ++generation_;
  }
  int64_t generation() const { return generation_; }
  std::size_t ringSize() const { return ring_.size(); }
  int64_t retained() const { return retained_; }
  int64_t joined() const { return joined_; }
  int64_t ringHits() const { return ringHits_; }
  int64_t dropped() const { return dropped_; }
  int64_t evicted() const { return evicted_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ring_.clear();
    retained_ = joined_ = ringHits_ = dropped_ =
        evicted_ = 0;
    tornDown_ = true;
  }

 private:
  Ring ring_;
  int64_t generation_ = 0;
  bool tornDown_ = false;
  int64_t retained_ = 0, joined_ = 0, ringHits_ = 0;
  int64_t dropped_ = 0, evicted_ = 0;
};

}  // namespace linkpoint::rawhandoff
