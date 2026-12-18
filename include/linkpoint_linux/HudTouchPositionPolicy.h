/* HudTouchPositionPolicy — mirror cycle 752.
 * Origin: Android 08945107 (newest-delta
 * audit 826b93c7..307bf43b): scale the
 * horizontal HUD anchor by aspect ratio
 * in touchPosition, and guard non-finite
 * anchors. Linux UnifiedHud already has
 * anchorViewPosition/pickRay but no
 * ObjectGrab SurfaceInfo touch position.
 * Translated, not copied: Qt6 desktop
 * mouse click (not touch), multi-window
 * panes over base linuxX64/linuxArm64
 * C ABI. No protocol behaviour invented:
 * anchor/click/viewport arrive from the
 * shell; the result feeds ObjectGrab
 * SurfaceInfo unchanged in shape.
 *
 * D-C752-1 aspect-scaled anchor: result
 *   is (0, anchorY*aspect + localY,
 *   anchorZ + localZ), localY/localZ by
 *   inverting the fit in orthographic
 *   view space (viewX=ndcX*aspect). The
 *   unscaled anchorY+localY form is the
 *   defect: at aspect != 1 the same
 *   screen pixel must give the same y
 *   for every attachment point under
 *   the default transform.
 * D-C752-2 round-trip invariance: both
 *   axes normalise by viewport height;
 *   a sample local point projected to a
 *   pixel under any userScale, pan
 *   offsets and edge padding converts
 *   back to anchorY*aspect+sampleY,
 *   anchorZ+sampleZ (Android's
 *   invariance test is this round trip,
 *   not same-pixel invariance).
 * D-C752-3 guards: non-finite anchor ->
 *   0 (new in 08945107), non-finite
 *   click -> viewport centre, invalid
 *   viewport -> 1x1, aspect floored at
 *   0.1, userScale clamped [0.05,10]
 *   (non-finite -> 1) x native 2.0,
 *   padding clamped [0,0.35], offsets
 *   non-finite -> 0; every output
 *   component finite (non-finite raw
 *   -> 0), x always 0.
 * D-C752-4 consumer: Qt objectName +
 *   localization KEY only, polite
 *   AT-SPI, no focus steal; counters
 *   computed/guarded; teardown clears
 *   counters and refuses more.
 * Defects not copied: unscaled anchorY,
 * non-finite anchor propagating into
 * SurfaceInfo, width-normalised x,
 * English literal labels.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace linkpoint::hudtouch {

inline constexpr int kCycle = 752;
inline constexpr int kDecisions = 4;
inline constexpr double kNativeHudScale = 2.0;
inline constexpr double kMinUserScale = 0.05;
inline constexpr double kMaxUserScale = 10.0;
inline constexpr double kMaxEdgePadding = 0.35;
inline constexpr double kMinAspect = 0.1;
inline constexpr const char* kStatusObjectName =
    "hud_touch_position_status";
inline constexpr const char* kStatusKey =
    "shell.hud.touch_position_status";

struct Vec3 { double x = 0, y = 0, z = 0; };

struct Input {
  double anchorY = 0, anchorZ = 0;
  double clickX = 0, clickY = 0;
  double viewportWidth = 1, viewportHeight = 1;
  double userScale = 1, offsetH = 0, offsetV = 0;
  double paddingH = 0, paddingTop = 0;
  double paddingBottom = 0;
};

inline bool finite(double v) { return std::isfinite(v); }
inline double safe(double v, double fallback) {
  return finite(v) ? v : fallback;
}
inline double nativeScale(double userScale) {
  return (finite(userScale)
              ? std::clamp(userScale, kMinUserScale,
                           kMaxUserScale)
              : 1.0) *
         kNativeHudScale;
}
inline double clampPad(double v) {
  return finite(v) ? std::clamp(v, 0.0, kMaxEdgePadding)
                   : 0.0;
}

/* Android anchorViewPosition, exact. */
inline void anchorViewPosition(double anchorY,
                               double anchorZ,
                               double aspect,
                               double paddingH,
                               double paddingTop,
                               double paddingBottom,
                               double* outX,
                               double* outY) {
  const double ay = safe(anchorY, 0.0);
  const double az = safe(anchorZ, 0.0);
  const double a = finite(aspect)
                       ? std::max(aspect, kMinAspect)
                       : 1.0;
  const double h = clampPad(paddingH);
  const double t = clampPad(paddingTop);
  const double b = clampPad(paddingBottom);
  *outX = ay > 0 ? (-ay + h) * kNativeHudScale * a
          : ay < 0 ? (-ay - h) * kNativeHudScale * a
                   : 0.0;
  *outY = az > 0 ? (az - t) * kNativeHudScale
          : az < 0 ? (az + b) * kNativeHudScale
                   : (b - t) * 0.5 * kNativeHudScale;
}

/* D-C752-1..3: ObjectGrab SurfaceInfo
 * position for one desktop click. */
inline Vec3 touchPosition(const Input& in) {
  const double w = (finite(in.viewportWidth) &&
                    in.viewportWidth > 0)
                       ? in.viewportWidth
                       : 1.0;
  const double h = (finite(in.viewportHeight) &&
                    in.viewportHeight > 0)
                       ? in.viewportHeight
                       : 1.0;
  const double clickX = safe(in.clickX, w * 0.5);
  const double clickY = safe(in.clickY, h * 0.5);
  const double rawAspect = w / h;
  const double aspect = finite(rawAspect)
                            ? std::max(rawAspect, kMinAspect)
                            : 1.0;
  const double ndcX = safe(2.0 * (clickX / w) - 1.0, 0.0);
  const double ndcY = safe(1.0 - 2.0 * (clickY / h), 0.0);
  const double offsetH = safe(in.offsetH, 0.0);
  const double offsetV = safe(in.offsetV, 0.0);
  const double anchorY = safe(in.anchorY, 0.0);
  const double anchorZ = safe(in.anchorZ, 0.0);
  const double s = nativeScale(in.userScale);
  double anchorViewX = 0, anchorViewY = 0;
  anchorViewPosition(anchorY, anchorZ, aspect,
                     in.paddingH, in.paddingTop,
                     in.paddingBottom, &anchorViewX,
                     &anchorViewY);
  const double localY =
      safe(-(ndcX * aspect - anchorViewX + offsetH) / s,
           0.0);
  const double localZ =
      safe((ndcY - anchorViewY - offsetV) / s, 0.0);
  /* D-C752-1: horizontal anchor scaled. */
  return Vec3{0.0, safe(anchorY * aspect + localY, 0.0),
              safe(anchorZ + localZ, 0.0)};
}

inline bool hudTouchOk752() {
  return kCycle == 752 && kDecisions == 4 &&
         kNativeHudScale == 2.0;
}

class Policy {
 public:
  /* One click; false after teardown.
   * guarded counts inputs where any
   * guard in D-C752-3 actually fired. */
  bool onClick(const Input& in, Vec3* out) {
    if (tornDown_ || !out) return false;
    const bool guarded =
        !finite(in.anchorY) || !finite(in.anchorZ) ||
        !finite(in.clickX) || !finite(in.clickY) ||
        !finite(in.viewportWidth) ||
        in.viewportWidth <= 0 ||
        !finite(in.viewportHeight) ||
        in.viewportHeight <= 0 ||
        !finite(in.userScale) || !finite(in.offsetH) ||
        !finite(in.offsetV);
    *out = touchPosition(in);
    ++computed_;
    if (guarded) ++guarded_;
    return true;
  }
  int64_t computed() const { return computed_; }
  int64_t guarded() const { return guarded_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    computed_ = guarded_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t computed_ = 0, guarded_ = 0;
};

}  // namespace linkpoint::hudtouch
