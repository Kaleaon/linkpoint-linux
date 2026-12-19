/* SoftwareGlSurfacePacingPolicy — cycle 779,
 * cap revised cycle 781.
 * Origin: Android 23437bc7 "software-GL
 * surface cap" (Publish #661, queued) +
 * a72f57c7 "pace software-GL rendering
 * at 24 FPS" (Publish #662 soak, newest
 * genuine delta 3c09740b..325a6ca6;
 * other commits CI/merge/i18n/shape-
 * persisted, Apple group-notice wiring).
 * Android exact: software OpenGL ES
 * (SwiftShader/llvmpipe/emulator, proxied
 * by !postProcessingSupported) rasterises
 * every pixel on CPU; full 1080x2400
 * surface + display-refresh pacing
 * saturated host until watchdog heartbeat
 * stopped. Cap surface long edge 720 px
 * (holder.setFixedSize, compositor
 * upscales, follow-up surfaceChanged
 * carries capped size, viewport deferred)
 * and feed FrameRateCap.FPS_24 (existing
 * lowest user cap) to frame pacing.
 * Vulkan/real GPUs keep native surface
 * and user cap. Linux gap grep-verified:
 * c775 offscreen / c776 skinning gates
 * existed, no surface cap or 24 FPS pace.
 * Translated: Qt6 desktop mouse+keyboard
 * resizable window over base
 * linuxX64/linuxArm64 C ABI
 * (lp_c779_softgl_*); llvmpipe is the
 * Linux software rasteriser. No protocol
 * behaviour invented.
 * Queued: Notecard CRLF db9c8a25, stale-
 * swimming 11fbea72, PiP l10n 6313d525,
 * shape-persisted 325a6ca6.
 * Cycle 781: Android 2832a7d3 (exact audit:
 * 1 file, 1 line) lowered
 * SOFTWARE_GL_MAX_SURFACE_DIMENSION
 * 720 -> 480 after Publish #663 soak wedged
 * at teleport-cycle-1 despite 720 cap +
 * 24 FPS pacing, watchdog heartbeat stopped,
 * host CPU saturated by SwiftShader;
 * softer image instead of frozen. Nothing
 * else changed: gate, proportional scale,
 * compositor upscale, pacing unchanged.
 * D-C781-1 cap480 supersedes D-C779-2
 *   threshold: software && max(w,h) > 480
 *   => long edge 480, short proportional
 *   truncated min 1, upscale, deferred.
 * D-C781-2 boundary: <=480 native (480x320
 *   native; 481 capped; old 720x480 now
 *   capped to 480x320). Invalid refuse.
 * D-C781-3 unchanged: software gate
 *   (!postProcessingSupported), hardware/
 *   Vulkan native + user cap, 24 FPS
 *   ceiling, lower user cap stays.
 * D-C781-4 consumer: capped key _480,
 *   pending follow-up must match 480-capped
 *   size, counters/teardown as D-C779-4,
 *   Qt KEY-only polite AT-SPI.
 *
 * D-C779-1 gate: software GL iff
 *   post-processing unsupported (Android
 *   proxy, verbatim); supported => native
 *   surface + user cap untouched, even
 *   at 4K / uncapped.
 * D-C779-2 surface cap (threshold
 *   superseded by D-C781-1): software &&
 *   max(w,h) > 480 => long edge 480,
 *   short edge proportional truncated,
 *   min 1 px, compositor upscales,
 *   viewport deferred until follow-up
 *   capped size arrives. <=480 native.
 *   Invalid dims (<=0) refuse, no
 *   viewport, no fixed size.
 * D-C779-3 pacing: software => 24 FPS
 *   ceiling; a lower user cap stays
 *   lower (never raise pacing above the
 *   user/battery choice — Android's cap
 *   enum bottoms at 24, Linux need not);
 *   uncapped (<=0) becomes 24. Hardware
 *   keeps user cap incl. uncapped.
 * D-C779-4 consumer: combined plan,
 *   capped/paced/native counters, Qt
 *   KEY-only polite AT-SPI keys (no
 *   English literals), teardown refuses
 *   and clears pending fixed size.
 * Defects not copied: full-res CPU
 * raster starving watchdog; display-
 * refresh pacing on software GL; cap
 * applied to Vulkan/real GPU; viewport
 * set to uncapped size before follow-up;
 * pacing raised above lower user cap;
 * zero/negative surface accepted;
 * English literals.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::softgl {

inline constexpr int kCycle = 779;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxSurfaceDimension = 480;
inline constexpr int kCapCycle = 781;
inline constexpr int kCapDecisions = 4;
inline constexpr int kSupersededMaxSurfaceDimension = 720;
inline constexpr int kSoftwareFpsCap = 24;
inline constexpr const char* kStatusObjectName =
    "software_gl_surface_pacing_status";
inline constexpr const char* kStatusKey =
    "shell.render.software_gl_surface_pacing_status";
inline constexpr const char* kCappedKey =
    "software_gl_surface_capped_480";
inline constexpr const char* kPacedKey =
    "software_gl_frame_paced_24";
inline constexpr const char* kNativeKey =
    "software_gl_native_surface";
inline constexpr const char* kRefusedKey =
    "software_gl_surface_refused";

enum class Reason { kCapped, kPaced, kNative, kRefused };

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kCapped: return kCappedKey;
    case Reason::kPaced: return kPacedKey;
    case Reason::kNative: return kNativeKey;
    case Reason::kRefused: return kRefusedKey;
  }
  return kRefusedKey;
}

/* D-C779-1 */
inline bool isSoftwareGl(bool postProcessingSupported) {
  return !postProcessingSupported;
}

struct SurfacePlan {
  bool valid = false;
  bool capped = false;
  bool compositorUpscales = false;
  bool viewportDeferred = false;
  int fixedWidth = 0;
  int fixedHeight = 0;
  int viewportWidth = 0;
  int viewportHeight = 0;
  Reason reason = Reason::kRefused;
};

/* D-C779-2 */
inline SurfacePlan planSurface(bool postProcessingSupported,
                               int width, int height) {
  SurfacePlan p;
  if (width <= 0 || height <= 0) return p;
  p.valid = true;
  const int longest = width > height ? width : height;
  if (isSoftwareGl(postProcessingSupported) &&
      longest > kMaxSurfaceDimension) {
    p.capped = true;
    p.compositorUpscales = true;
    p.viewportDeferred = true;
    /* Truncating proportional scale, min 1 (Android). */
    auto scaled = [](int dim, int longestDim) {
      int64_t v = static_cast<int64_t>(dim) *
                  kMaxSurfaceDimension / longestDim;
      return v < 1 ? 1 : static_cast<int>(v);
    };
    p.fixedWidth = scaled(width, longest);
    p.fixedHeight = scaled(height, longest);
    p.reason = Reason::kCapped;
    return p;
  }
  p.viewportWidth = width;
  p.viewportHeight = height;
  p.reason = Reason::kNative;
  return p;
}

/* Follow-up capped size: viewport now settable. */
inline SurfacePlan acceptFollowUp(int width, int height) {
  SurfacePlan p;
  if (width <= 0 || height <= 0) return p;
  p.valid = true;
  p.viewportWidth = width;
  p.viewportHeight = height;
  p.reason = Reason::kNative;
  return p;
}

/* D-C779-3: userCapFps <= 0 means uncapped. */
inline int effectiveFpsCap(bool postProcessingSupported,
                           int userCapFps) {
  if (!isSoftwareGl(postProcessingSupported))
    return userCapFps;
  if (userCapFps <= 0) return kSoftwareFpsCap;
  return userCapFps < kSoftwareFpsCap ? userCapFps
                                      : kSoftwareFpsCap;
}

inline int64_t frameIntervalNs(int fpsCap) {
  if (fpsCap <= 0) return 0;
  return 1000000000LL / fpsCap;
}

struct Plan {
  SurfacePlan surface;
  int fpsCap = 0;
  int64_t intervalNs = 0;
  bool paced = false;
};

inline Plan plan(bool postProcessingSupported, int width,
                 int height, int userCapFps) {
  Plan p;
  p.surface = planSurface(postProcessingSupported, width,
                          height);
  p.fpsCap = effectiveFpsCap(postProcessingSupported,
                             userCapFps);
  p.intervalNs = frameIntervalNs(p.fpsCap);
  p.paced = isSoftwareGl(postProcessingSupported) &&
            p.surface.valid;
  return p;
}

inline bool softwareGlSurfacePacingOk779() {
  auto cap = plan(false, 1080, 2400, 60);
  auto hw = plan(true, 3840, 2160, 0);
  auto small = plan(false, 480, 320, 15);
  auto bad = plan(false, 0, 480, 60);
  return kCycle == 779 && kDecisions == 4 &&
         cap.surface.capped &&
         cap.surface.fixedWidth == 216 &&
         cap.surface.fixedHeight == 480 &&
         cap.surface.viewportDeferred &&
         cap.fpsCap == 24 && cap.paced &&
         !hw.surface.capped &&
         hw.surface.viewportWidth == 3840 &&
         hw.fpsCap == 0 && !hw.paced &&
         !small.surface.capped &&
         small.fpsCap == 15 &&
         !bad.surface.valid && !bad.paced;
}

inline bool softwareGlSurfacePacingOk781() {
  auto cap = plan(false, 1080, 2400, 60);
  auto old = planSurface(false, 720, 480);
  auto edge = planSurface(false, 480, 320);
  auto over = planSurface(false, 481, 100);
  auto hw = plan(true, 3840, 2160, 0);
  return kCapCycle == 781 && kCapDecisions == 4 &&
         kMaxSurfaceDimension == 480 &&
         cap.surface.fixedWidth == 216 &&
         cap.surface.fixedHeight == 480 &&
         cap.fpsCap == 24 && cap.paced &&
         old.capped && old.fixedWidth == 480 &&
         old.fixedHeight == 320 &&
         !edge.capped && edge.viewportWidth == 480 &&
         over.capped && over.fixedWidth == 480 &&
         !hw.surface.capped && hw.fpsCap == 0;
}

/* D-C779-4 */
class Policy {
 public:
  Plan apply(bool postProcessingSupported, int width,
             int height, int userCapFps) {
    if (tornDown_) return Plan{};
    Plan p = plan(postProcessingSupported, width, height,
                  userCapFps);
    if (!p.surface.valid) { ++refused_; return p; }
    if (p.surface.capped) {
      ++capped_;
      pendingFixedWidth_ = p.surface.fixedWidth;
      pendingFixedHeight_ = p.surface.fixedHeight;
    } else {
      ++native_;
      pendingFixedWidth_ = pendingFixedHeight_ = 0;
    }
    if (p.paced) ++paced_;
    return p;
  }
  /* Follow-up must match pending fixed size. */
  bool acceptFollowUpSize(int width, int height) {
    if (tornDown_ || pendingFixedWidth_ == 0) return false;
    if (width != pendingFixedWidth_ ||
        height != pendingFixedHeight_) return false;
    pendingFixedWidth_ = pendingFixedHeight_ = 0;
    return acceptFollowUp(width, height).valid;
  }
  int64_t capped() const { return capped_; }
  int64_t paced() const { return paced_; }
  int64_t native() const { return native_; }
  int64_t refused() const { return refused_; }
  int pendingFixedWidth() const { return pendingFixedWidth_; }
  int pendingFixedHeight() const {
    return pendingFixedHeight_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    capped_ = paced_ = native_ = refused_ = 0;
    pendingFixedWidth_ = pendingFixedHeight_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t capped_ = 0, paced_ = 0, native_ = 0, refused_ = 0;
  int pendingFixedWidth_ = 0, pendingFixedHeight_ = 0;
};

}  // namespace linkpoint::softgl
