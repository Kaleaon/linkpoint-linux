/* SitCameraTransitions.h -- mirror cycle 549 (Linux).
 * Target: Android PR #403 "Clear sit camera on mode,
 * preset, custom angle, and bookmark transitions",
 * merge dfc728a056209ccd0f0655f4356333503387ab37, head
 * 5b657651155cdb7504b6589c9b59d7c0c5cc7109, base
 * aaf71c4159af414b2926d3260ed380963ca9763c, 2 files
 * +160/-0 (CameraRig.kt +9, CameraRigCouplingTest.kt
 * +151), read exact via PAT gh.py compare
 * aaf71c41...518cac30 + pulls/403 (GH_LIMIT=1000000,
 * uppercase) and CameraRig.kt at merge (blob
 * 035c4007d0ddd15c3075c180e16abe90cadf0df8).
 * Identification: Android aaf71c41->518cac30 since
 * c548 is five CI merges (#396/#397/#400/#401/#402)
 * plus #403, the only substantive app change; base
 * ecf69357->be4b4163 is a shared-core PR wave, which
 * belongs in base commonMain (U-67), not duplicated
 * per shell -- so #403 is the mirror target, not the
 * #279 fallback.
 *
 * Android semantics (exact): clearSitCamera() (nulls
 * sitEyeOffset, sitAtOffset, sitFrameOrigin,
 * sitFrameRotation) is now the FIRST statement of
 * nine transitions that previously left a scripted
 * sit camera armed to resurrect on return to ORBIT:
 * focusOn, enterMovementFollow, enterCameraOnlyOrbit,
 * enterCameraOnlyPan, toggleMouselook, cycleMode,
 * snapToPreset, snapToCustomAngle, applyBookmark.
 * (orbit() and resetToDefault() already cleared.)
 * Transition bodies unchanged: focusOn -> FOCUS,
 * target set, distance coerceIn(1.2,48) then RLVa
 * clamp; enterMovementFollow -> ORBIT, focus/free/
 * locked cleared, yaw=wrap(avatarYaw);
 * enterCameraOnlyOrbit -> FOCUS, focus/free cleared;
 * enterCameraOnlyPan clears sit even when already
 * FREE_PAN (then a no-op for mode/focus/free);
 * toggleMouselook resets zoom accum, exit -> ORBIT
 * distance atLeast(4.5) then clamp, enter ->
 * MOUSELOOK yaw=wrap(avatarYaw) when given;
 * cycleMode order ORBIT->FOCUS->FREE_PAN->MOUSELOOK
 * ->ORBIT (not enum order), focus/free cleared every
 * step, locked cleared except FOCUS/FREE_PAN steps
 * leave it, yaw applied only on ORBIT/MOUSELOOK
 * steps; snapToPreset/snapToCustomAngle reset zoom
 * accum, focus/free cleared, decoupled -> FOCUS
 * locked=0 else ORBIT locked=yawOffset (preset raw,
 * custom wrapped), yaw=wrap(avatarYaw+yawOffset),
 * pitch coerceIn(-0.45,1.42), distance
 * coerceIn(1.2,64) then clamp; applyBookmark resets
 * zoom accum, raw mode, focus only in FOCUS, free
 * only in FREE_PAN, locked=0, yaw wrapped, pitch
 * raw, distance/FoV clamped, roll via setter.
 * Mode setter pitch flip: leaving MOUSELOOK pitch=
 * coerce(-pitch,-0.45,1.42), entering MOUSELOOK
 * pitch=coerce(-pitch,-1.2,1.2); same-mode no flip.
 * Presets exact: BEHIND 0/0.32/7.5 coupled, SHOULDER
 * 0.24/0.18/3.2 coupled, FRONT pi/0.14/3.8
 * decoupled, LEFT pi/2/0.18/4.6 decoupled, RIGHT
 * -pi/2/0.18/4.6 decoupled, OVERHEAD 0/1.15/12
 * coupled. resolveMono ORBIT uses sit pose only
 * when both offsets present and at least one
 * non-zero, else orbitPoseAround(head); Android
 * test vector: avatar (128,128,25) eye 1.62, eyeOff
 * (0,10,4), atOff (0,2,1), seat (140,132,26) yaw
 * +90deg -- every transition above clears all four
 * sit fields and the ORBIT pose then equals a fresh
 * rig with the same mode/yaw/pitch/distance/FoV/
 * roll/focus/free.
 *
 * Credits: c541 ParentFrame SitCamera (reused, not
 * duplicated), c504 mouselook pitch, c525 camera
 * bookmark, c415 camera-rig coupling, c533 sit
 * latch. Linux translation (Qt6 desktop parameters,
 * never a copy): rig on the GUI thread of the owner
 * window; transitions bound to menu/toolbar actions
 * and keys (mouse+keyboard, resizable multi-window:
 * each window's rig clears only its own sit camera);
 * mode announced once via AT-SPI from the owner;
 * no XDG persistence of sit state (per-session,
 * simulator-supplied). Contract only: Qt6 wiring,
 * base linux .so and live grid pending U-66.
 *
 * Defects in the origin NOT copied (8):
 *  1. direct mode= assignment does not clear sit
 *     camera, so a seated rig assigned FOCUS then
 *     ORBIT resurrects the scripted pose (the new
 *     test itself uses direct assignment to return).
 *     Linux setMode() (user path) clears first;
 *     only applySitCamera/copyFrom use the internal
 *     bypass, so their own offsets survive.
 *  2. applyBookmark assigns _mode and pitch raw,
 *     bypassing the pitch flip/clamp (c504 note):
 *     an out-of-range bookmark pitch reaches
 *     resolveMono unclamped. Linux clamps pitch to
 *     the destination mode's range, no flip (the
 *     stored pitch is already in that mode's
 *     convention).
 *  3. clear-first is non-atomic: a transition with
 *     a non-finite target/yaw/angle/bookmark field
 *     still destroys the sit camera, then writes
 *     NaN into focus/yaw/distance. Linux validates
 *     first and rejects atomically (returns false,
 *     sit camera and rig untouched).
 *  4. updateSitFrame after a transition repopulates
 *     frame origin/rotation with no offsets; inert
 *     alone, but a later applySitCamera (which does
 *     not clear the old frame on the non-force path)
 *     pairs new offsets with the stale seat frame
 *     until the next tick. Linux: frame updates are
 *     accepted only while sit offsets are armed, and
 *     applySitCamera clears any prior frame first.
 *  5. enterCameraOnlyPan already-FREE_PAN keeps a
 *     stale focusTarget from an earlier mode (only
 *     the mode-change branch clears it). Linux
 *     clears focusTarget on every pan entry while
 *     preserving freeOffset (the pan position).
 *  6. cycleMode FOCUS/FREE_PAN steps leave
 *     lockedYawOffset armed for a later coupled
 *     mode. Linux clears locked on every cycle step
 *     (ORBIT/MOUSELOOK steps already did).
 *  7. snapToPreset lockedYawOffset is the raw
 *     preset offset while snapToCustomAngle wraps
 *     it -- two conventions for one field. Linux
 *     wraps both (identical for shipped presets).
 *  8. focusOn distance cap 48 vs rig MAX 64 is
 *     undocumented and the RLVa clamp can then
 *     raise it back toward 64 via effectiveMin.
 *     Linux pins 48 as kFocusMaxDistance and the
 *     clamp order (focus cap first, RLVa second)
 *     in tests instead of leaving it implicit.
 * Shared candidate for base (U-67 note only): the
 * transition/clear table belongs in base CameraRig
 * commonMain, not per-shell. */
#pragma once
#include "linkpoint_linux/ParentFrame.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::sitcamtrans {

using parentframe::Quat;
using parentframe::Vec3;

inline constexpr int32_t kPrNumber = 403;
inline constexpr int32_t kPrFiles = 2;
inline constexpr int32_t kPrAdd = 160;
inline constexpr int32_t kPrDel = 0;
inline constexpr int32_t kDefectCount = 8;
inline constexpr int32_t kTransitionCount = 9;
inline constexpr const char* kMergeSha =
    "dfc728a056209ccd0f0655f4356333503387ab37";
inline constexpr const char* kHeadSha =
    "5b657651155cdb7504b6589c9b59d7c0c5cc7109";
inline constexpr const char* kBaseSha =
    "aaf71c4159af414b2926d3260ed380963ca9763c";
inline constexpr double kMinDistance = 1.2;
inline constexpr double kMaxDistance = 64.0;
inline constexpr double kFocusMaxDistance = 48.0;
inline constexpr double kDefaultDistance = 7.5;
inline constexpr double kDefaultPitch = 0.32;
inline constexpr double kDefaultFocusDistance = 4.5;
inline constexpr double kMouselookExitMinDistance = 4.5;
inline constexpr double kMinFov = 10.0;
inline constexpr double kMaxFov = 150.0;
inline constexpr double kPi = 3.141592653589793;

inline double clampd(double v, double lo, double hi) {
  return std::min(std::max(v, lo), hi);
}
/* Android wrapAngle: identity inside (-pi, pi],
 * non-finite -> 0 (callers validate before use). */
inline double wrapAngle(double r) {
  if (!std::isfinite(r)) return 0.0;
  if (r > -kPi && r <= kPi) return r;
  double a = std::fmod(r + kPi, 2.0 * kPi);
  if (a < 0) a += 2.0 * kPi;
  return a - kPi;
}

enum class Mode { Orbit, Mouselook, Focus, FreePan };
inline bool couplesAvatarHeading(Mode m) {
  return m == Mode::Orbit || m == Mode::Mouselook;
}
inline const char* modeLabel(Mode m) {
  switch (m) {
    case Mode::Orbit: return "Follow";
    case Mode::Mouselook: return "Mouselook";
    case Mode::Focus: return "Free Orbit";
    case Mode::FreePan: return "Camera Pan";
  }
  return "";
}

struct SnapAngle {
  double yawOffsetRad = 0, pitchRad = 0;
  double distanceMeters = 0;
  bool decouplesAvatar = false;
  bool finite() const {
    return std::isfinite(yawOffsetRad) &&
           std::isfinite(pitchRad) &&
           std::isfinite(distanceMeters);
  }
};
enum class Preset { Behind, Shoulder, Front, Left, Right,
                    Overhead };
inline SnapAngle presetAngle(Preset p) {
  switch (p) {
    case Preset::Behind:
      return {0, kDefaultPitch, kDefaultDistance, false};
    case Preset::Shoulder: return {0.24, 0.18, 3.2, false};
    case Preset::Front: return {kPi, 0.14, 3.8, true};
    case Preset::Left: return {kPi / 2, 0.18, 4.6, true};
    case Preset::Right: return {-kPi / 2, 0.18, 4.6, true};
    case Preset::Overhead: return {0, 1.15, 12.0, false};
  }
  return {};
}
struct Bookmark {
  std::string id, name;
  double yaw = 0, pitch = 0, distance = 0;
  double fovDegrees = 60;
  Mode mode = Mode::Orbit;
  std::optional<Vec3> focusTarget;
  Vec3 freeOffset{};
  double rollDegrees = 0;
  bool finite() const {
    return std::isfinite(yaw) && std::isfinite(pitch) &&
           std::isfinite(distance) &&
           std::isfinite(fovDegrees) &&
           std::isfinite(rollDegrees) && freeOffset.finite() &&
           (!focusTarget || focusTarget->finite());
  }
};

struct Rig {
  Mode mode = Mode::Orbit;
  double yaw = 0, pitch = kDefaultPitch;
  double distance = kDefaultDistance;
  double fovDegrees = 60, rollDegrees = 0;
  std::optional<Vec3> focusTarget;
  Vec3 freeOffset{};
  double lockedYawOffset = 0;
  double mouselookZoomOutAccum = 0;
  std::optional<double> minDistanceLimit, maxDistanceLimit;
  parentframe::SitCamera sit;

  bool sitArmed() const {
    return sit.eyeOffset.has_value() &&
           sit.atOffset.has_value();
  }
  bool sitCleared() const {
    return !sit.eyeOffset && !sit.atOffset &&
           !sit.frameOrigin && !sit.frameRotation;
  }
  void clearSitCamera() { sit.clearSitCamera(); }

  double effectiveMaxDistance() const {
    return maxDistanceLimit
               ? clampd(*maxDistanceLimit, 0, kMaxDistance)
               : kMaxDistance;
  }
  double effectiveMinDistance() const {
    double hi = effectiveMaxDistance();
    double lo = minDistanceLimit
                    ? clampd(*minDistanceLimit, 0, kMaxDistance)
                    : kMinDistance;
    return std::min(lo, hi);
  }
  void clampDistance() {
    distance = clampd(distance, effectiveMinDistance(),
                      effectiveMaxDistance());
  }

  /* Internal mode change with Android pitch flip;
   * does not clear sit (applySitCamera/copyFrom). */
  void setModeInternal(Mode v) {
    if (mode == v) return;
    mouselookZoomOutAccum = 0;
    Mode prev = mode;
    mode = v;
    if (prev == Mode::Mouselook)
      pitch = clampd(-pitch, -0.45, 1.42);
    else if (v == Mode::Mouselook)
      pitch = clampd(-pitch, -1.2, 1.2);
  }
  /* Defect 1: user-path direct assignment clears. */
  void setMode(Mode v) {
    clearSitCamera();
    setModeInternal(v);
  }

  /* Defect 4: frame only while offsets armed. */
  bool updateSitFrame(std::optional<Vec3> origin,
                      std::optional<Quat> rotation) {
    if (!sitArmed() && (origin || rotation)) return false;
    return sit.updateSitFrame(origin, rotation);
  }
  bool applySitCamera(Vec3 eye, Vec3 at, bool forceMouselook) {
    if (!eye.finite() || !at.finite()) return false;
    if (forceMouselook) {
      clearSitCamera();
      setModeInternal(Mode::Mouselook);
      lockedYawOffset = 0;
      focusTarget.reset();
      freeOffset = Vec3{};
      pitch = clampd(pitch, -1.2, 1.2);
    } else if (!(eye == Vec3{}) || !(at == Vec3{})) {
      clearSitCamera(); /* defect 4: no stale frame */
      sit.eyeOffset = eye;
      sit.atOffset = at;
      setModeInternal(Mode::Orbit);
      focusTarget.reset();
      freeOffset = Vec3{};
      lockedYawOffset = 0;
    } else {
      clearSitCamera();
    }
    return true;
  }
  void copyFrom(const Rig& o) {
    mode = o.mode; yaw = o.yaw; pitch = o.pitch;
    distance = o.distance; fovDegrees = o.fovDegrees;
    rollDegrees = o.rollDegrees;
    focusTarget = o.focusTarget; freeOffset = o.freeOffset;
    lockedYawOffset = o.lockedYawOffset;
    minDistanceLimit = o.minDistanceLimit;
    maxDistanceLimit = o.maxDistanceLimit;
    mouselookZoomOutAccum = 0;
    sit = o.sit;
  }

  /* The nine PR #403 transitions. Each clears sit
   * first (after defect-3 validation). */
  bool focusOn(Vec3 target,
               double focusDistance = kDefaultFocusDistance) {
    if (!target.finite() || !std::isfinite(focusDistance))
      return false;
    clearSitCamera();
    setModeInternal(Mode::Focus);
    focusTarget = target;
    distance = clampd(focusDistance, kMinDistance,
                      kFocusMaxDistance);
    clampDistance();
    return true;
  }
  bool enterMovementFollow(double avatarYaw) {
    if (!std::isfinite(avatarYaw)) return false;
    clearSitCamera();
    setModeInternal(Mode::Orbit);
    focusTarget.reset();
    freeOffset = Vec3{};
    lockedYawOffset = 0;
    yaw = wrapAngle(avatarYaw);
    return true;
  }
  bool enterCameraOnlyOrbit() {
    clearSitCamera();
    setModeInternal(Mode::Focus);
    focusTarget.reset();
    freeOffset = Vec3{};
    return true;
  }
  bool enterCameraOnlyPan() {
    clearSitCamera(); /* even when already FreePan */
    if (mode != Mode::FreePan) {
      setModeInternal(Mode::FreePan);
      freeOffset = Vec3{};
    }
    focusTarget.reset(); /* defect 5 */
    return true;
  }
  bool toggleMouselook(std::optional<double> avatarYaw = {}) {
    if (avatarYaw && !std::isfinite(*avatarYaw)) return false;
    clearSitCamera();
    mouselookZoomOutAccum = 0;
    if (mode == Mode::Mouselook) {
      setModeInternal(Mode::Orbit);
      lockedYawOffset = 0;
      focusTarget.reset();
      freeOffset = Vec3{};
      distance = std::max(distance, kMouselookExitMinDistance);
      clampDistance();
    } else {
      setModeInternal(Mode::Mouselook);
      lockedYawOffset = 0;
      focusTarget.reset();
      freeOffset = Vec3{};
      if (avatarYaw) yaw = wrapAngle(*avatarYaw);
    }
    return true;
  }
  bool cycleMode(std::optional<double> avatarYaw = {}) {
    if (avatarYaw && !std::isfinite(*avatarYaw)) return false;
    clearSitCamera();
    Mode next = mode == Mode::Orbit     ? Mode::Focus
                : mode == Mode::Focus   ? Mode::FreePan
                : mode == Mode::FreePan ? Mode::Mouselook
                                        : Mode::Orbit;
    setModeInternal(next);
    focusTarget.reset();
    freeOffset = Vec3{};
    lockedYawOffset = 0; /* defect 6: every step */
    if ((next == Mode::Orbit || next == Mode::Mouselook) &&
        avatarYaw)
      yaw = wrapAngle(*avatarYaw);
    return true;
  }
  bool snapToAngle(const SnapAngle& a, double avatarYaw) {
    if (!a.finite() || !std::isfinite(avatarYaw)) return false;
    clearSitCamera();
    mouselookZoomOutAccum = 0;
    focusTarget.reset();
    freeOffset = Vec3{};
    if (a.decouplesAvatar) {
      setModeInternal(Mode::Focus);
      lockedYawOffset = 0;
    } else {
      setModeInternal(Mode::Orbit);
      lockedYawOffset = wrapAngle(a.yawOffsetRad); /* def. 7 */
    }
    yaw = wrapAngle(avatarYaw + a.yawOffsetRad);
    pitch = clampd(a.pitchRad, -0.45, 1.42);
    distance = clampd(a.distanceMeters, kMinDistance,
                      kMaxDistance);
    clampDistance();
    return true;
  }
  bool snapToPreset(Preset p, double avatarYaw) {
    return snapToAngle(presetAngle(p), avatarYaw);
  }
  bool snapToCustomAngle(const SnapAngle& a, double avatarYaw) {
    return snapToAngle(a, avatarYaw);
  }
  bool applyBookmark(const Bookmark& b) {
    if (!b.finite()) return false;
    clearSitCamera();
    mouselookZoomOutAccum = 0;
    mode = b.mode; /* raw mode, pitch clamped (defect 2) */
    focusTarget = b.mode == Mode::Focus ? b.focusTarget
                                        : std::nullopt;
    freeOffset = b.mode == Mode::FreePan ? b.freeOffset
                                         : Vec3{};
    lockedYawOffset = 0;
    yaw = wrapAngle(b.yaw);
    pitch = b.mode == Mode::Mouselook
                ? clampd(b.pitch, -1.2, 1.2)
                : clampd(b.pitch, -0.45, 1.42);
    distance = clampd(b.distance, kMinDistance, kMaxDistance);
    clampDistance();
    fovDegrees = clampd(b.fovDegrees, kMinFov, kMaxFov);
    rollDegrees = clampd(b.rollDegrees, -180, 180);
    return true;
  }

  struct Pose { Vec3 eye, center; double fovYDegrees; };
  Pose orbitPoseAround(Vec3 anchor) const {
    double horiz = distance * std::cos(pitch);
    Vec3 eye{anchor.x - std::cos(yaw) * horiz,
             anchor.y - std::sin(yaw) * horiz,
             anchor.z + distance * std::sin(pitch)};
    return {eye, anchor, fovDegrees};
  }
  Pose resolveMono(Vec3 avatarPos, double eyeHeight = 1.62) {
    clampDistance();
    Vec3 head{avatarPos.x, avatarPos.y, avatarPos.z + eyeHeight};
    switch (mode) {
      case Mode::Mouselook: {
        double cp = std::cos(pitch);
        Vec3 dir{std::cos(yaw) * cp, std::sin(yaw) * cp,
                 std::sin(pitch)};
        return {head, head + dir, fovDegrees};
      }
      case Mode::Focus:
        return orbitPoseAround(focusTarget.value_or(head));
      case Mode::FreePan:
        return orbitPoseAround(head + freeOffset);
      case Mode::Orbit:
        if (auto p = sit.resolveSitPose(avatarPos, head))
          return {p->eye, p->center, fovDegrees};
        return orbitPoseAround(head);
    }
    return orbitPoseAround(head);
  }
};

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::sitcamtrans
