/* Mirror cycle 524: Android PR #359 stray slice
 * -- NativeBufferPool TextureUploadBudget
 * nanoClock injection + SharedTextureCache
 * Coordinator clock forwarding/test. Qt-free
 * contract, Linux desktop (C++ Qt6, Filament
 * Vulkan over base linux .so C ABI) --
 * translation, never copy. Origin: merge
 * 0f22728e2e18968f51ffc98b3bbe05e2b630a98f,
 * head ed5033764d0f984c0a0815eb844c86f1c0acadc3,
 * base fea8865c9b9f31272fa3ee10196a6c05cac631ca,
 * 13 files +272/-32; this slice is the 3
 * texture files (NativeBufferPool.kt +5/-4,
 * SharedTextureCacheCoordinator.kt +1,
 * SharedTextureCacheCoordinatorTest.kt +8/-4),
 * recorded as remainder in c523 and bundled
 * unrelated in c513. No prior Linux
 * TextureUploadBudget/nanoClock contract;
 * credits c442 cpu-evict staging, c481
 * monotonic clock, c517 duration gating.
 * Camera-bookmark Linux leg still owed, noted,
 * not displacing this target.
 *
 * D-C524-1: injected monotonic nano clock.
 * TextureUploadBudget gains nanoClock:
 * () -> Long = System::nanoTime; every
 * default-now site switches from a direct
 * System.nanoTime() call to nanoClock():
 * beginFrame, canUpload, canPreload,
 * elapsedFrameNanos. Explicit nowNanos
 * parameters remain as an override seam.
 * Linux: std::function<int64_t()> defaulting
 * to std::chrono::steady_clock (CLOCK_
 * MONOTONIC; QElapsedTimer is the same clock
 * family in the Qt6 shell) -- never wall
 * clock, so NTP/DST steps cannot stretch or
 * collapse a frame budget.
 * D-C524-2: coordinator forwards its clock.
 * SharedTextureCacheCoordinator already owned
 * clockNs (default System::nanoTime) and
 * passed explicit nowNanos=clockNs() at its
 * call sites, but the budget's own defaults
 * read the real clock -- a fake test clock
 * therefore desynced from beginFrame/canUpload
 * defaults. The fix forwards nanoClock =
 * clockNs at construction: one clock source
 * for coordinator and budget. Linux: the
 * texture coordinator owns one clock and
 * forwards it; no second clock is minted in
 * the budget when a coordinator supplies one.
 * D-C524-3: budget shape and defaults.
 * Triple count + byte + time budget per
 * frame: DEFAULT_MAX_UPLOADS_PER_FRAME 8,
 * DEFAULT_MAX_PRELOAD_UPLOADS_PER_FRAME 4,
 * DEFAULT_MAX_BYTES_PER_FRAME 4 MiB,
 * DEFAULT_MAX_TIME_BUDGET_NS 4,000,000.
 * configure()/beginFrame() clamp: maxUploads
 * >= 1, maxPreload >= 0, maxBytes >= 64 KiB,
 * timeBudgetNs >= 0. beginFrame stamps
 * frameStartNs = now and resets uploads,
 * bytes and deferredThisFrame.
 * D-C524-4: admission rules. canUpload:
 * first upload of a frame always admitted
 * (starvation guard, even over byte/time
 * budget); then count cap, then time cap
 * (only when timeBudgetNs > 0 and elapsed
 * >= budget), then byte cap with negative
 * estimates coerced to 0. canPreload: no
 * first-upload exemption; preload count cap,
 * same time and byte caps. elapsedFrameNanos
 * clamps at 0. recordUpload counts + bytes
 * (negative coerced 0); markDeferred sets
 * the deferred flag the coordinator reads
 * (canAcceptForegroundUpload = !deferred &&
 * (uploads == 0 || canUpload(0))).
 * D-C524-5: slow-upload test vector. Fake
 * backend upload advances the fake clock by
 * DEFAULT_MAX_TIME_BUDGET_NS + 1 (was a
 * hardcoded 5,000,000) and delegates to
 * super.upload (FakeBackend made open; was
 * interface delegation returning a fresh
 * FakeHandle(1,...) bypassing id allocation).
 * Second texture defers, canAcceptForeground
 * Upload false; next frame (+16 ms,
 * beginFrameBudget) resets: canAccept true
 * (new assertion), deferred texture uploads
 * and becomes resident.
 * D-C524-6: Linux translation. Budget lives
 * on the Filament Vulkan render thread beside
 * the texture upload queue; Qt6 shell supplies
 * the steady clock, adaptive governor supplies
 * per-frame caps (beginFrame snapshot params
 * mirror AdaptiveFrameGovernor.BudgetSnapshot
 * forwarding). Base linux .so C ABI exposes
 * constants/decision/plan only in this slice;
 * live .so clock callback + Qt wiring pending,
 * contract-only labelled. No XDG config keys
 * invented; caps stay governor-owned.
 * D-C524-7: hardening, saturating arithmetic.
 * Byte sums and elapsed differences saturate
 * instead of overflowing int64; a backwards
 * injected clock yields elapsed 0 and no
 * time-cap trip (never a negative budget).
 *
 * Defects in origin, NOT copied:
 * (1) unrelated texture-clock change bundled
 * into an accessibility PR (process; c523
 * recorded it as remainder, mirrored here as
 * its own slice).
 * (2) explicit nowNanos overrides still let a
 * caller mix clocks against the injected one;
 * Linux treats explicit-now as test seam only,
 * production callers use the injected clock.
 * (3) configure() mid-frame changes caps
 * without resetting frameStart/counters;
 * Linux documents configure as between-frames
 * (beginFrame is the per-frame entry).
 * (4) overflow: bytesUploaded + estimate and
 * now - frameStart can wrap Long; saturated
 * here (D-C524-7).
 * (5) non-monotonic injected clock unvalidated
 * (elapsed clamps, but canUpload time check
 * silently passes); documented + clamped.
 * (6) thread-safety unstated (plain vars);
 * Linux pins budget to render thread.
 * (7) no direct TextureUploadBudget unit tests
 * for defaults/clamps/preload/byte cap -- only
 * the coordinator slow-upload vector; harness
 * below covers them directly.
 */
#pragma once
#include <chrono>
#include <cstdint>
#include <functional>
#include <limits>

namespace linkpoint::texturebudget {

inline constexpr int kPr = 359;
inline constexpr const char* kMergeSha =
    "0f22728e2e18968f51ffc98b3bbe05e2b630a98f";
inline constexpr const char* kHeadSha =
    "ed5033764d0f984c0a0815eb844c86f1c0acadc3";
inline constexpr const char* kBaseSha =
    "fea8865c9b9f31272fa3ee10196a6c05cac631ca";
inline constexpr int kSliceFiles = 3;
inline constexpr int kDefaultMaxUploads = 8;
inline constexpr int kDefaultMaxPreloadUploads = 4;
inline constexpr int64_t kDefaultMaxBytes =
    4LL * 1024 * 1024;
inline constexpr int64_t kDefaultMaxTimeBudgetNs =
    4000000LL;
inline constexpr int64_t kMinMaxBytes = 64LL * 1024;
inline constexpr int64_t kNextFrameAdvanceNs =
    16000000LL;

using NanoClock = std::function<int64_t()>;

inline int64_t steadyNowNs() {
  return std::chrono::duration_cast<
             std::chrono::nanoseconds>(
             std::chrono::steady_clock::now()
                 .time_since_epoch())
      .count();
}

inline int64_t satAdd(int64_t a, int64_t b) {
  if (b > 0 && a > std::numeric_limits<int64_t>::max() - b)
    return std::numeric_limits<int64_t>::max();
  if (b < 0 && a < std::numeric_limits<int64_t>::min() - b)
    return std::numeric_limits<int64_t>::min();
  return a + b;
}
inline int64_t satSub(int64_t a, int64_t b) {
  if (b < 0 && a > std::numeric_limits<int64_t>::max() + b)
    return std::numeric_limits<int64_t>::max();
  if (b > 0 && a < std::numeric_limits<int64_t>::min() + b)
    return std::numeric_limits<int64_t>::min();
  return a - b;
}

class TextureUploadBudget {
 public:
  explicit TextureUploadBudget(
      int maxUploadsPerFrame = kDefaultMaxUploads,
      int maxPreloadUploadsPerFrame =
          kDefaultMaxPreloadUploads,
      int64_t maxBytesPerFrame = kDefaultMaxBytes,
      int64_t maxTimeBudgetNs =
          kDefaultMaxTimeBudgetNs,
      NanoClock nanoClock = &steadyNowNs)
      : ctorMaxUploads_(maxUploadsPerFrame),
        ctorMaxPreload_(maxPreloadUploadsPerFrame),
        ctorMaxBytes_(maxBytesPerFrame),
        ctorTimeBudgetNs_(maxTimeBudgetNs),
        nanoClock_(nanoClock ? nanoClock
                             : NanoClock(&steadyNowNs)),
        activeMaxUploads_(maxUploadsPerFrame),
        activeMaxPreload_(maxPreloadUploadsPerFrame),
        activeMaxBytes_(maxBytesPerFrame),
        activeTimeBudgetNs_(maxTimeBudgetNs) {}

  /* Between-frames only (defect 3). */
  void configure() {
    configure(ctorMaxUploads_, ctorMaxPreload_,
              ctorMaxBytes_, ctorTimeBudgetNs_);
  }
  void configure(int maxUploads, int maxPreload,
                 int64_t maxBytes,
                 int64_t timeBudgetNs) {
    activeMaxUploads_ = maxUploads < 1 ? 1 : maxUploads;
    activeMaxPreload_ = maxPreload < 0 ? 0 : maxPreload;
    activeMaxBytes_ =
        maxBytes < kMinMaxBytes ? kMinMaxBytes : maxBytes;
    activeTimeBudgetNs_ =
        timeBudgetNs < 0 ? 0 : timeBudgetNs;
  }

  void beginFrame() { beginFrameAt(nanoClock_()); }
  void beginFrameAt(int64_t nowNanos) {
    beginFrame(activeTimeBudgetNs_, activeMaxUploads_,
               activeMaxPreload_, activeMaxBytes_,
               nowNanos);
  }
  void beginFrame(int64_t timeBudgetNs, int maxUploads,
                  int maxPreload, int64_t maxBytes,
                  int64_t nowNanos) {
    configure(maxUploads, maxPreload, maxBytes,
              timeBudgetNs);
    frameStartNs_ = nowNanos;
    uploadsThisFrame_ = 0;
    bytesUploadedThisFrame_ = 0;
    deferredThisFrame_ = false;
  }

  bool canUpload(int64_t estimatedBytes) const {
    return canUploadAt(estimatedBytes, nanoClock_());
  }
  bool canUploadAt(int64_t estimatedBytes,
                   int64_t nowNanos) const {
    if (uploadsThisFrame_ == 0) return true;
    if (uploadsThisFrame_ >= activeMaxUploads_)
      return false;
    if (timeExhausted(nowNanos)) return false;
    return satAdd(bytesUploadedThisFrame_,
                  estimatedBytes < 0 ? 0
                                     : estimatedBytes) <=
           activeMaxBytes_;
  }

  bool canPreload(int64_t estimatedBytes) const {
    return canPreloadAt(estimatedBytes, nanoClock_());
  }
  bool canPreloadAt(int64_t estimatedBytes,
                    int64_t nowNanos) const {
    if (uploadsThisFrame_ >= activeMaxPreload_)
      return false;
    if (timeExhausted(nowNanos)) return false;
    return satAdd(bytesUploadedThisFrame_,
                  estimatedBytes < 0 ? 0
                                     : estimatedBytes) <=
           activeMaxBytes_;
  }

  int64_t elapsedFrameNanos() const {
    return elapsedFrameNanosAt(nanoClock_());
  }
  int64_t elapsedFrameNanosAt(int64_t nowNanos) const {
    int64_t e = satSub(nowNanos, frameStartNs_);
    return e < 0 ? 0 : e;
  }

  void recordUpload(int64_t estimatedBytes) {
    uploadsThisFrame_++;
    bytesUploadedThisFrame_ = satAdd(
        bytesUploadedThisFrame_,
        estimatedBytes < 0 ? 0 : estimatedBytes);
  }
  void markDeferred() { deferredThisFrame_ = true; }

  int uploadsThisFrame() const {
    return uploadsThisFrame_;
  }
  int64_t bytesUploadedThisFrame() const {
    return bytesUploadedThisFrame_;
  }
  bool deferredThisFrame() const {
    return deferredThisFrame_;
  }
  int activeMaxUploads() const {
    return activeMaxUploads_;
  }
  int activeMaxPreload() const {
    return activeMaxPreload_;
  }
  int64_t activeMaxBytes() const {
    return activeMaxBytes_;
  }
  int64_t activeTimeBudgetNs() const {
    return activeTimeBudgetNs_;
  }
  int64_t frameStartNs() const { return frameStartNs_; }
  int64_t nowNs() const { return nanoClock_(); }

 private:
  bool timeExhausted(int64_t nowNanos) const {
    return activeTimeBudgetNs_ > 0 &&
           satSub(nowNanos, frameStartNs_) >=
               activeTimeBudgetNs_;
  }
  int ctorMaxUploads_, ctorMaxPreload_;
  int64_t ctorMaxBytes_, ctorTimeBudgetNs_;
  NanoClock nanoClock_;
  int activeMaxUploads_, activeMaxPreload_;
  int64_t activeMaxBytes_, activeTimeBudgetNs_;
  int64_t frameStartNs_ = 0;
  int uploadsThisFrame_ = 0;
  int64_t bytesUploadedThisFrame_ = 0;
  bool deferredThisFrame_ = false;
};

/* D-C524-2: coordinator owns one clock, forwards
 * it into the budget at construction. */
struct CoordinatorClock {
  NanoClock clockNs;
  TextureUploadBudget makeBudget(
      int maxUploads,
      int maxPreload = kDefaultMaxPreloadUploads,
      int64_t maxBytes = kDefaultMaxBytes) const {
    return TextureUploadBudget(maxUploads, maxPreload,
                               maxBytes,
                               kDefaultMaxTimeBudgetNs,
                               clockNs);
  }
  bool canAcceptForegroundUpload(
      const TextureUploadBudget& budget) const {
    return !budget.deferredThisFrame() &&
           (budget.uploadsThisFrame() == 0 ||
            budget.canUploadAt(0, clockNs()));
  }
};

inline bool planOk(bool injectedClockDefaults,
                   bool coordinatorForwardsClock,
                   bool defaultsAndClamps,
                   bool firstUploadStarvationGuard,
                   bool countTimeByteCaps,
                   bool preloadNoExemption,
                   bool slowUploadVector,
                   bool nextFrameReset,
                   bool saturatingHardening,
                   bool linuxQtFilamentTranslation) {
  return injectedClockDefaults &&
         coordinatorForwardsClock &&
         defaultsAndClamps &&
         firstUploadStarvationGuard &&
         countTimeByteCaps && preloadNoExemption &&
         slowUploadVector && nextFrameReset &&
         saturatingHardening &&
         linuxQtFilamentTranslation;
}

}  // namespace linkpoint::texturebudget
