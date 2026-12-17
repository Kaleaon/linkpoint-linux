/* MediaVramPolicy.h -- mirror cycle 693 (Linux).
 * Target: newest Android f43db517..3bbd333c, genuine
 * slice 61f9a66e / PR #1369 "Enforce media VRAM
 * accounting, tier caps, and foreground trim"
 * (DeviceTier.kt, ViewerSession.kt media frame queue,
 * SharedTextureCacheCoordinator.kt). Linux had ObjectMedia
 * fetch/playback + HUD sheet (c688) but no tier media caps,
 * frame-queue byte budget, media VRAM eviction accounting,
 * or trim policy. Rest of burst stays queued.
 *
 * Linux translation (Qt6 desktop, mouse/keyboard,
 * multi-window): media textures are Filament/Vulkan
 * resources shared across windows; bound = visible in any
 * window. Trim is driven by desktop memory pressure /
 * window-minimise, never by killing bound media in the
 * foreground. Diagnostics in a docked panel, Alt+M focus,
 * AT-SPI status. Qt6/moc + base .so media feed pending
 * U-66 -- contract only, not claimed.
 *
 * D-C693-1 tier caps, D-C693-2 frame queue byte budget,
 * D-C693-3 VRAM accounting/eviction, D-C693-4 trim+consumer.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace linkpoint::mediavram {

inline constexpr int kCycle = 693;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kMaxInactiveMs = 30000;
inline constexpr const char* kDockObjectName = "media_vram_dock";
inline constexpr const char* kLabelKey = "media.vram.title";
inline constexpr const char* kStatusKey = "shell.media.vram_status";
inline constexpr const char* kFocusShortcut = "Alt+M";

enum class Tier { Constrained, Standard, HighEnd };
enum class Trim { Moderate, Normal, Aggressive };

/* D-C693-1: Android DeviceTierDefaults verbatim caps. */
inline int maxMediaDimension(Tier t) {
  switch (t) {
    case Tier::Constrained: return 256;
    case Tier::Standard: return 1024;
    case Tier::HighEnd: return 2048;
  }
  return 1024;
}
inline int64_t frameQueueMaxBytes(Tier t) {
  switch (t) {
    case Tier::Constrained: return 4LL * 1024 * 1024;
    case Tier::Standard: return 16LL * 1024 * 1024;
    case Tier::HighEnd: return 32LL * 1024 * 1024;
  }
  return 16LL * 1024 * 1024;
}
/* Backend cap coerced into [1, tier cap]; target dims
 * coerced into [1, effective cap] (never upscale). */
inline int effectiveCap(Tier t, int backendMax) {
  return std::clamp(backendMax, 1, maxMediaDimension(t));
}
inline int clampDim(int dim, int cap) {
  return std::clamp(dim, 1, std::max(1, cap));
}
inline int64_t estimateBytes(int w, int h, int variants) {
  if (w <= 0 || h <= 0 || variants <= 0) return 0;
  return int64_t(w) * h * 4 * variants;
}
/* Dirty rect must fit the (possibly clamped) texture and
 * the RGBA payload must cover it. Overflow-safe. */
inline bool subRectFits(int texW, int texH, int dx, int dy,
                        int dw, int dh, int64_t rgbaBytes) {
  return texW > 0 && texH > 0 && dx >= 0 && dy >= 0 &&
         dw > 0 && dh > 0 &&
         int64_t(dx) + dw <= texW && int64_t(dy) + dh <= texH &&
         rgbaBytes >= int64_t(dw) * dh * 4;
}

/* D-C693-2: decoded-frame queue bounded by count AND RGBA
 * bytes, drop-oldest. A frame larger than the whole budget
 * is refused without disturbing queued frames. Tier shrink
 * drops oldest until within the new budget. */
struct Frame { std::string id; int64_t bytes = 0; int tag = 0; };
class FrameQueue {
 public:
  FrameQueue(Tier t, size_t maxCount)
      : budget_(frameQueueMaxBytes(t)), maxCount_(maxCount) {}
  void setBudget(int64_t b) {
    budget_ = std::max<int64_t>(1, b);
    while (!q_.empty() && bytes_ > budget_) dropOldest();
  }
  void setTier(Tier t) { setBudget(frameQueueMaxBytes(t)); }
  bool submit(Frame f) {
    if (f.bytes <= 0 || f.bytes > budget_) { ++refused_; return false; }
    while (q_.size() >= maxCount_ ||
           (!q_.empty() && bytes_ + f.bytes > budget_))
      dropOldest();
    bytes_ += f.bytes;
    q_.push_back(std::move(f));
    ++accepted_;
    return true;
  }
  std::vector<Frame> drain() {
    std::vector<Frame> out(q_.begin(), q_.end());
    q_.clear(); bytes_ = 0;
    return out;
  }
  void clear() { q_.clear(); bytes_ = 0; }
  int64_t bytesUsed() const { return bytes_; }
  int64_t budget() const { return budget_; }
  size_t size() const { return q_.size(); }
  int dropped() const { return dropped_; }
  int refused() const { return refused_; }
  int accepted() const { return accepted_; }
 private:
  void dropOldest() {
    bytes_ = std::max<int64_t>(0, bytes_ - q_.front().bytes);
    q_.pop_front(); ++dropped_;
  }
  std::deque<Frame> q_;
  int64_t bytes_ = 0, budget_;
  size_t maxCount_;
  int dropped_ = 0, refused_ = 0, accepted_ = 0;
};

/* D-C693-3: media VRAM accounting. Replacement evicts only
 * the positive delta (estimated new - old, floored at 0)
 * BEFORE creation, protecting the entry being replaced and
 * bound/active ids from self-eviction; if actual bytes
 * exceed the estimate, the excess is evicted after.
 * Eviction candidates: unbound, unprotected, oldest
 * last-used first, until within budget. */
struct Entry {
  std::string id; int64_t bytes = 0; int64_t lastUsedMs = 0;
  bool bound = false;
};
inline int64_t replacementDelta(int64_t estNew, int64_t oldBytes) {
  return std::max<int64_t>(0, estNew - oldBytes);
}
inline std::vector<std::string> evictPlan(
    std::vector<Entry> entries, int64_t totalBytes,
    int64_t incomingBytes, int64_t budgetBytes,
    const std::string& protectedId) {
  std::vector<std::string> out;
  if (totalBytes + incomingBytes <= budgetBytes) return out;
  std::sort(entries.begin(), entries.end(),
            [](const Entry& a, const Entry& b) {
              return a.lastUsedMs < b.lastUsedMs;
            });
  for (const auto& e : entries) {
    if (totalBytes + incomingBytes <= budgetBytes) break;
    if (e.bound || e.id == protectedId) continue;
    out.push_back(e.id);
    totalBytes -= e.bytes;
  }
  return out;
}

/* D-C693-4: trim targets + prune selection. Aggressive
 * foreground (protectActive): unbound media pruned at once
 * regardless of idle age, bound kept. Aggressive
 * background: all media. Moderate/Normal: only media idle
 * strictly over kMaxInactiveMs, bound refreshed not pruned.
 * Then evict (D-C693-3) down to the trim target. */
inline int64_t trimTarget(Trim t, int64_t budgetBytes) {
  if (budgetBytes <= 0) return 0;
  switch (t) {
    case Trim::Moderate: return budgetBytes * 3 / 4;
    case Trim::Normal: return budgetBytes / 2;
    case Trim::Aggressive: return 0;
  }
  return budgetBytes;
}
inline std::vector<std::string> prunePlan(
    const std::vector<Entry>& entries, Trim t,
    bool protectActive, int64_t nowMs) {
  std::vector<std::string> out;
  for (const auto& e : entries) {
    if (t == Trim::Aggressive) {
      if (!protectActive || !e.bound) out.push_back(e.id);
    } else if (!e.bound && nowMs - e.lastUsedMs > kMaxInactiveMs) {
      out.push_back(e.id);
    }
  }
  return out;
}

class Consumer {
 public:
  explicit Consumer(Tier t = Tier::Standard, size_t maxFrames = 64)
      : tier_(t), queue_(t, maxFrames) {}
  bool submit(Frame f) { return queue_.submit(std::move(f)); }
  void setTier(Tier t) { tier_ = t; queue_.setTier(t); }
  Tier tier() const { return tier_; }
  FrameQueue& queue() { return queue_; }
  void upsert(Entry e) {
    for (auto& x : entries_)
      if (x.id == e.id) { x = std::move(e); return; }
    entries_.push_back(std::move(e));
  }
  int64_t totalBytes() const {
    int64_t s = 0; for (auto& e : entries_) s += e.bytes; return s;
  }
  /* Returns ids pruned+evicted; removes them. */
  std::vector<std::string> trim(Trim t, bool protectActive,
                                int64_t nowMs, int64_t budgetBytes) {
    auto gone = prunePlan(entries_, t, protectActive, nowMs);
    remove(gone);
    auto ev = evictPlan(entries_, totalBytes(), 0,
                        trimTarget(t, budgetBytes), "");
    remove(ev);
    gone.insert(gone.end(), ev.begin(), ev.end());
    trimmed_ += int(gone.size());
    return gone;
  }
  std::string status() const {
    return std::string(kStatusKey) + ":" +
           std::to_string(totalBytes()) + "/" +
           std::to_string(queue_.bytesUsed());
  }
  int trimmed() const { return trimmed_; }
  size_t entries() const { return entries_.size(); }
  void teardown() { entries_.clear(); queue_.clear(); }
 private:
  void remove(const std::vector<std::string>& ids) {
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(),
        [&](const Entry& e) {
          return std::find(ids.begin(), ids.end(), e.id) != ids.end();
        }), entries_.end());
  }
  Tier tier_;
  FrameQueue queue_;
  std::vector<Entry> entries_;
  int trimmed_ = 0;
};

inline bool mediaVramOk693() {
  Consumer c(Tier::Constrained);
  return maxMediaDimension(Tier::HighEnd) == 2048 &&
         c.queue().budget() == frameQueueMaxBytes(Tier::Constrained) &&
         subRectFits(256, 256, 0, 0, 16, 16, 1024);
}

}  // namespace linkpoint::mediavram
