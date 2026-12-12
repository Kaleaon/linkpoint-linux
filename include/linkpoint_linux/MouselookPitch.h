/* Mirror cycle 504: Android PR #324 mouselook pitch.
 * Qt-free exact contract, Linux desktop (mouse/keyboard,
 * multi-window, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never copy.
 * Android delta 8707335d..30a0456e = 10 commits/31 files
 * (#324, #358 overlay semantics, #362 phototools dismiss,
 * #375 shell CSUB registry, #384 voice FGS); slice chosen
 * PR #324 merge fad2e07f, feature
 * b81f166e5b22724d9d080a19e2242627731d46e1 "Normalize
 * camera pitch input and MOUSELOOK transitions in
 * CameraRig", 4 files (CameraRig.kt +62/-50, 3 tests
 * +220/-9), read exact via PAT (gh.py GET compare +
 * commits/b81f166e + contents CameraRig.kt at 30a0456e,
 * GH_LIMIT=1000000, uppercase). #375/#384 are large
 * Android-shell/service slices, queued, not this chunk.
 * Credits cycle-415 CameraRig coupling: the C415 stub
 * resolvers are updated in place to these semantics,
 * not duplicated. Camera-bookmark Linux leg still owed
 * separately (applyBookmark raw-restore noted D-C504-5);
 * bookmark surface itself is NOT landed here.
 *
 * Sign convention (the bug #324 fixes): orbit-family
 * pitch is camera elevation (positive = eye above,
 * looking down, look.z = -sin(pitch)); MOUSELOOK pitch
 * is look elevation (positive = looking up,
 * look.z = +sin(pitch)). Same stored sign therefore
 * meant opposite look directions across the boundary,
 * and every helper hand-negated (or forgot to).
 *
 * D-C504-1: mode setter owns conversion, exactly once.
 * On any mode change: leaving MOUSELOOK pitch =
 * clamp(-pitch, -0.45, 1.42); entering MOUSELOOK pitch =
 * clamp(-pitch, -1.2, 1.2); non-mouselook<->non-mouselook
 * and same-mode sets leave pitch untouched. Zoom, pan,
 * focusOn, enterMovementFollow, enterCameraOnlyOrbit/
 * Pan, toggleMouselook, cycleMode all route through the
 * setter and no longer hand-negate (double-negation was
 * the regression risk). Zoom-out accumulator resets on
 * any real mode change (pre-existing, kept).
 * D-C504-2: orbit() pitch input is look-direction
 * normalized: signedDelta = MOUSELOOK ? deltaPitch :
 * -deltaPitch, so orbit(0,+0.2) tilts the look up
 * (look.z increases) in ALL four modes. Clamp after:
 * min -1.42 in MOUSELOOK else -0.45, max 1.42 always.
 * Callers passing orbit-elevation deltas invert meaning
 * (SceneDiagnosticsTest updated 0.2+0.1 -> 0.1).
 * D-C504-3: drag is mode-uniform: handleTouchDrag now
 * always orbit(-dx*0.006, -dy*0.004) outside FREE_PAN
 * (was mode-dependent sign); drag up (dy<0) tilts look
 * up in ORBIT/FOCUS/MOUSELOOK. FREE_PAN still pans
 * (scale clamp(distance*0.0022, 0.006, 0.09), pan
 * (-dx*scale, +dy*scale)); zero drag is a no-op.
 * Linux: Qt mouse-drag deltas feed the same resolver;
 * no touch parameter is copied.
 * D-C504-4: captureCustomAngle negates in MOUSELOOK:
 * captured pitchRad = clamp(ML ? -pitch : pitch,
 * -0.45, 1.42), so snapToCustomAngle (always ORBIT/
 * FOCUS, raw pitch assign) restores the same look
 * direction. decouplesAvatar = !couplesAvatarHeading
 * unchanged (MOUSELOOK captures coupled).
 * D-C504-5: raw restore bypasses conversion, by design:
 * copyFrom and applyBookmark assign _mode + pitch raw
 * (bookmark pitch is stored in its own mode's sign,
 * unclamped upstream -- defect 5), so restoring a
 * mouselook bookmark never flips. snapToPreset/
 * snapToCustomAngle/resetToDefault assign pitch raw
 * after the mode set, overwriting any conversion.
 * D-C504-6: applySitCamera(forceMouselook) preserves
 * look direction and is idempotent: entering via the
 * setter converts, then pitch clamps to [-1.2,1.2];
 * already-MOUSELOOK re-apply only re-clamps, never
 * re-negates. Non-forced sit offsets set ORBIT (setter
 * converts out of mouselook); zero offsets clear only.
 * D-C504-7: Linux desktop translation. Qt shell: mouse
 * drag (left-drag orbit / mouselook look, wheel zoom
 * through the existing C415 resolver), keyboard mode
 * cycle/toggle keys call the same transition resolver
 * -- no shell-side sign flips anywhere; pitch is never
 * persisted except via capture/bookmark raw forms;
 * multi-window: conversion is per-rig state, each
 * viewport owns its rig. Contract-only: Qt/Filament/
 * base .so wiring pending, labelled as such.
 *
 * Defects/gaps recorded, NOT copied (9):
 * 1. pitch is a public var with no finite guard; NaN/
 *    Inf pitch or orbit delta propagates (coerceIn
 *    passes NaN). Linux sanitizes non-finite to 0.
 * 2. Asymmetric clamps lose information: orbit 1.4 ->
 *    ML -1.2 -> orbit 1.2; ML 0.9 -> orbit -0.45.
 *    Round-trip identity holds only inside the overlap.
 * 3. Entry clamp +/-1.2 vs orbit clamp [-1.42,1.42]
 *    inconsistent: orbit() can exceed the entry bound
 *    immediately after entering.
 * 4. Same-mode set is a no-op, so an out-of-range
 *    pitch (raw bookmark) is never re-clamped by
 *    re-selecting the mode.
 * 5. applyBookmark restores pitch unclamped and
 *    unvalidated (any float, incl. NaN from codec).
 * 6. captureCustomAngle from MOUSELOOK restores into
 *    ORBIT: look direction kept, mode/distance context
 *    silently changed; decouples=false hides this.
 * 7. FREE_PAN excluded from drag-consistency tests;
 *    pan drag sign convention unpinned upstream.
 * 8. Direct pitch writes elsewhere (PhototoolsDrawer
 *    sliders) bypass conversion semantics entirely;
 *    only mode writes are normalized.
 * 9. PR carries formatting/import churn across 4 files
 *    obscuring the semantic diff; Linux records the
 *    semantics only.
 */
#ifndef LINKPOINT_LINUX_MOUSELOOK_PITCH_H
#define LINKPOINT_LINUX_MOUSELOOK_PITCH_H

#include <cmath>
#include <cstdint>

namespace linkpoint {
namespace mlpitch {

inline constexpr const char* kAndroidCommit =
    "b81f166e5b22724d9d080a19e2242627731d46e1";
inline constexpr int32_t kSliceFiles = 4;
inline constexpr int32_t kDeltaCommits = 10;
inline constexpr int32_t kDeltaFiles = 31;
inline constexpr float kOrbitPitchMin = -0.45f;
inline constexpr float kPitchMax = 1.42f;
inline constexpr float kMouselookPitchMin = -1.42f;
inline constexpr float kEnterMouselookLimit = 1.2f;
inline constexpr float kDragYawPerPx = 0.006f;
inline constexpr float kDragPitchPerPx = 0.004f;
inline constexpr int32_t kDefectCount = 9;

/* Values match LpCameraRigMode (cycle 415). */
enum class Mode : int32_t {
  Orbit = 0, Mouselook = 1, Focus = 2, FreePan = 3,
};

inline float sanitize(float v) {
  return std::isfinite(v) ? v : 0.0f; /* defect 1 */
}
inline float clampf(float v, float lo, float hi) {
  v = sanitize(v);
  return v < lo ? lo : (v > hi ? hi : v);
}
inline bool isMouselook(Mode m) { return m == Mode::Mouselook; }

/* D-C504-1: the one conversion site. */
inline float convertOnModeChange(Mode prev, Mode next,
                                 float pitch) {
  pitch = sanitize(pitch);
  if (prev == next) return pitch;
  if (isMouselook(prev))
    return clampf(-pitch, kOrbitPitchMin, kPitchMax);
  if (isMouselook(next))
    return clampf(-pitch, -kEnterMouselookLimit,
                  kEnterMouselookLimit);
  return pitch;
}

/* D-C504-2: look-normalized orbit pitch. */
inline float orbitPitch(Mode mode, float pitch,
                        float deltaPitch) {
  const float signedDelta =
      isMouselook(mode) ? sanitize(deltaPitch)
                        : -sanitize(deltaPitch);
  const float lo = isMouselook(mode) ? kMouselookPitchMin
                                     : kOrbitPitchMin;
  return clampf(sanitize(pitch) + signedDelta, lo,
                kPitchMax);
}

/* D-C504-3: uniform drag pitch delta. */
inline float dragPitchDelta(float deltaYPx) {
  return -sanitize(deltaYPx) * kDragPitchPerPx;
}
inline float dragYawDelta(float deltaXPx) {
  return -sanitize(deltaXPx) * kDragYawPerPx;
}
inline float dragOrbitPitch(Mode mode, float pitch,
                            float deltaYPx) {
  return orbitPitch(mode, pitch, dragPitchDelta(deltaYPx));
}

/* Look-direction z component sign carrier (unnormalized
 * sin): orbit-family looks down at positive pitch,
 * mouselook looks up. */
inline float lookDirectionZ(Mode mode, float pitch) {
  const float s = std::sin(sanitize(pitch));
  return isMouselook(mode) ? s : -s;
}

/* D-C504-4: capture into orbit-sign snap angle. */
inline float captureOrbitPitch(Mode mode, float pitch) {
  const float orbitPitchValue =
      isMouselook(mode) ? -sanitize(pitch) : sanitize(pitch);
  return clampf(orbitPitchValue, kOrbitPitchMin, kPitchMax);
}
inline bool captureDecouples(Mode mode) {
  return mode == Mode::Focus || mode == Mode::FreePan;
}

/* D-C504-5: bookmark/copy raw restore, no conversion.
 * Linux still sanitizes non-finite (defect 5) but does
 * not clamp or negate: stored sign is mode-local. */
inline float rawRestorePitch(float pitch) {
  return sanitize(pitch);
}

/* D-C504-6: forced-mouselook sit camera, idempotent. */
inline float forceMouselookPitch(Mode prev, float pitch) {
  const float converted =
      convertOnModeChange(prev, Mode::Mouselook, pitch);
  return clampf(converted, -kEnterMouselookLimit,
                kEnterMouselookLimit);
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace mlpitch
}  // namespace linkpoint
#endif
