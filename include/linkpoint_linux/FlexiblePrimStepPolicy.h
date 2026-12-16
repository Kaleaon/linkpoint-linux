/* FlexiblePrimStepPolicy.h — mirror cycle 665.
 * Origin: Android b985a099..e3f0b8d6, genuine delta
 * d3ba73cb SharedFlexiblePrimPolicy (cull, throttle,
 * and pool buffers for CPU flexible prim deformation)
 * plus flexiStepDivisor/maxFlexiDistanceMeters on the
 * governor snapshot and resolved effects budget.
 * Linux had no flexi step policy at all. This Qt-free
 * policy translates the contract into Linux desktop
 * parameters: one Filament/Vulkan viewport (GL
 * fallback shares the same gate, never a second
 * cadence), governor tier/thermal from c598
 * EffectsBudgets, power-saver as an explicit input
 * (UPower / power-profiles-daemon feed is shell
 * wiring, not faked here), per-renderer scratch pool
 * owned by the render thread. The base .so scene
 * feed that would call the gate per prim is U-66
 * pending — no live parity claimed. Qt6/moc compile
 * pending, labelled; arm64 CI pending. Never invent
 * protocol behaviour. */
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

#include "linkpoint_linux/EffectsBudgets.h"

namespace linkpoint::flexibleprimstep {

namespace eb = linkpoint::effectsbudgets;

inline constexpr int kCycle = 665;
inline constexpr int kDecisions = 4;
/* D-C665-1 cadence constants, exact Android values:
 * FULL every frame, BALANCED every 2nd, CONSERVE /
 * thermal-throttling every 3rd, power-saver every
 * 4th. Desktop translation: Android Battery Saver
 * is the power-saver profile input; a plugged-in
 * desktop simply never raises it. */
inline constexpr int kFullStepDivisor = 1;
inline constexpr int kBalancedStepDivisor = 2;
inline constexpr int kConserveStepDivisor = 3;
inline constexpr int kPowerSaverStepDivisor = 4;
/* D-C665-2 cull constants: 48 m cap (matches the
 * avatar-skin distance on the origin), 8 m near-
 * camera frustum guard, 0.5 m minimum frustum
 * radius. */
inline constexpr float kMaxFlexiDistanceMeters = 48.0f;
inline constexpr float kMaxFlexiDistanceSq =
    kMaxFlexiDistanceMeters * kMaxFlexiDistanceMeters;
inline constexpr float kNearCameraGuardMeters = 8.0f;
inline constexpr float kNearCameraGuardDistSq =
    kNearCameraGuardMeters * kNearCameraGuardMeters;
inline constexpr float kMinFrustumRadius = 0.5f;

inline int tierStepDivisor(eb::GovernorTier tier) {
  switch (tier) {
    case eb::GovernorTier::Balanced:
      return kBalancedStepDivisor;
    case eb::GovernorTier::Conserve:
      return kConserveStepDivisor;
    case eb::GovernorTier::Full:
    default:
      return kFullStepDivisor;
  }
}

/* Power-saver outranks thermal, thermal outranks
 * tier; the result is always the max, never a
 * downgrade of a stricter input. */
inline int resolveStepDivisor(eb::GovernorTier tier,
                              bool powerSaver,
                              eb::Thermal thermal) {
  int divisor = tierStepDivisor(tier);
  if (thermal == eb::Thermal::Throttling &&
      divisor < kConserveStepDivisor)
    divisor = kConserveStepDivisor;
  if (powerSaver && divisor < kPowerSaverStepDivisor)
    divisor = kPowerSaverStepDivisor;
  return divisor;
}

/* Resolved budget fields (Android ResolvedEffects-
 * Budget): the effective divisor is the max of the
 * governor snapshot's own divisor and the freshly
 * resolved one, so a stale snapshot can never
 * loosen cadence; max distance is the fixed cap. */
struct Budget {
  int flexiStepDivisor = kFullStepDivisor;
  float maxFlexiDistanceMeters =
      kMaxFlexiDistanceMeters;
};

inline Budget resolveBudget(int governorDivisor,
                            eb::GovernorTier tier,
                            bool powerSaver,
                            eb::Thermal thermal) {
  Budget b;
  const int resolved =
      resolveStepDivisor(tier, powerSaver, thermal);
  b.flexiStepDivisor = governorDivisor > resolved
                           ? governorDivisor
                           : resolved;
  if (b.flexiStepDivisor < 1) b.flexiStepDivisor = 1;
  return b;
}

struct Vec3 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
};

/* FlexibleParams subset the bend radius needs
 * (softness 0..3, gravity, wind, tension, force).
 * Drag does not enter the origin's radius and is
 * not invented here. */
struct FlexParams {
  int softness = 0;
  float gravity = 0.0f;
  float wind = 0.0f;
  float tension = 1.0f;
  Vec3 force{};
};

inline bool finiteVec(const Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) &&
         std::isfinite(v.z);
}
inline bool finiteFlex(const FlexParams& f) {
  return std::isfinite(f.gravity) &&
         std::isfinite(f.wind) &&
         std::isfinite(f.tension) &&
         finiteVec(f.force);
}

/* Conservative bounding-sphere radius: rest extents
 * plus maximum spine bend, exact origin formula
 * (softness clamped 0..3, tension floored 0.25,
 * scale floored 0.01, radius floored 0.5) so a prim
 * bending into the frustum does not pop. Non-finite
 * input yields the minimum radius only via the
 * caller's reject path — see shouldUpdate. */
inline float expandedBoundingRadius(Vec3 halfExtents,
                                    Vec3 scale,
                                    const FlexParams& flex) {
  const float baseRadius = std::sqrt(
      halfExtents.x * halfExtents.x +
      halfExtents.y * halfExtents.y +
      halfExtents.z * halfExtents.z);
  const int softness = flex.softness < 0
                           ? 0
                           : (flex.softness > 3
                                  ? 3
                                  : flex.softness);
  const float tension =
      flex.tension < 0.25f ? 0.25f : flex.tension;
  const float flexScale =
      ((softness + 1) * 0.08f) / tension;
  const float absWind = std::fabs(flex.wind);
  const float bendX =
      (absWind + std::fabs(flex.force.x)) * flexScale;
  const float bendY =
      (absWind + std::fabs(flex.force.y)) * flexScale;
  const float bendZ =
      (std::fabs(flex.gravity) * 0.45f +
       std::fabs(flex.force.z)) *
      flexScale * 0.5f;
  const float localBend = std::sqrt(
      bendX * bendX + bendY * bendY + bendZ * bendZ);
  float maxScale = std::fabs(scale.x);
  if (std::fabs(scale.y) > maxScale)
    maxScale = std::fabs(scale.y);
  if (std::fabs(scale.z) > maxScale)
    maxScale = std::fabs(scale.z);
  if (maxScale < 0.01f) maxScale = 0.01f;
  const float radius = baseRadius + localBend * maxScale;
  return radius < kMinFrustumRadius ? kMinFrustumRadius
                                    : radius;
}

/* D-C665-3 deterministic stagger: floorMod slots so
 * negative local ids / frame indices still spread
 * evenly; divisor clamped >= 1; divisor 1 always
 * steps. No per-object state map. */
inline int64_t floorMod(int64_t a, int64_t b) {
  const int64_t r = a % b;
  return r < 0 ? r + b : r;
}
inline bool shouldStepOnFrame(int64_t localId,
                              int64_t frameIndex,
                              int stepDivisor) {
  const int divisor = stepDivisor < 1 ? 1 : stepDivisor;
  if (divisor == 1) return true;
  return floorMod(localId, divisor) ==
         floorMod(frameIndex, divisor);
}

/* D-C665-2 verdicts, in gate order. Distinct
 * reasons so the consumer can count culls honestly
 * instead of one opaque false. */
enum class Verdict {
  Step,
  CulledDistance,
  CulledFrustum,
  DeferredCadence,
  RejectedInvalid,
};

/* frustumIntersects: nullopt = no culler this frame
 * (gate skips frustum); otherwise the caller's
 * sphere test against expandedBoundingRadius.
 * Order: invalid -> distance (48 m inclusive) ->
 * frustum (bypassed inside the 8 m near guard) ->
 * cadence. Origin defect NOT copied: NaN positions
 * passed every comparison there and deformed; here
 * non-finite center/camera/extents/scale/flex and
 * a negative/non-finite max distance reject. */
inline Verdict evaluate(int64_t localId, Vec3 center,
                        Vec3 halfExtents, Vec3 scale,
                        const FlexParams& flex, Vec3 camera,
                        std::optional<bool> frustumIntersects,
                        int64_t frameIndex, int stepDivisor,
                        float maxDistanceMeters =
                            kMaxFlexiDistanceMeters) {
  if (!finiteVec(center) || !finiteVec(camera) ||
      !finiteVec(halfExtents) || !finiteVec(scale) ||
      !finiteFlex(flex) ||
      !std::isfinite(maxDistanceMeters) ||
      maxDistanceMeters < 0.0f)
    return Verdict::RejectedInvalid;
  const float dx = center.x - camera.x;
  const float dy = center.y - camera.y;
  const float dz = center.z - camera.z;
  const float distSq = dx * dx + dy * dy + dz * dz;
  if (distSq > maxDistanceMeters * maxDistanceMeters)
    return Verdict::CulledDistance;
  if (frustumIntersects.has_value() &&
      distSq > kNearCameraGuardDistSq &&
      !frustumIntersects.value())
    return Verdict::CulledFrustum;
  if (!shouldStepOnFrame(localId, frameIndex, stepDivisor))
    return Verdict::DeferredCadence;
  return Verdict::Step;
}

inline bool shouldUpdate(int64_t localId, Vec3 center,
                         Vec3 halfExtents, Vec3 scale,
                         const FlexParams& flex, Vec3 camera,
                         std::optional<bool> frustumIntersects,
                         int64_t frameIndex, int stepDivisor,
                         float maxDistanceMeters =
                             kMaxFlexiDistanceMeters) {
  return evaluate(localId, center, halfExtents, scale,
                  flex, camera, frustumIntersects,
                  frameIndex, stepDivisor,
                  maxDistanceMeters) == Verdict::Step;
}

/* D-C665-4 scratch pool + consumer. Render-thread-
 * owned reusable buffers: positions/normals grow
 * together, never shrink, bounds is the fixed
 * 6-float min/max. ensureCapacity refuses overflow
 * instead of wrapping (origin multiplied unchecked).
 * One instance per renderer; never shared across
 * threads — the desktop shell has one viewport, so
 * one gate; a second window gets its own. */
struct ScratchBuffers {
  std::vector<float> positions;
  std::vector<float> normals;
  float boundsMinMax[6] = {0, 0, 0, 0, 0, 0};

  bool ensureCapacity(std::size_t vertexCount) {
    if (vertexCount >
        std::numeric_limits<std::size_t>::max() / 3)
      return false;
    const std::size_t needed = vertexCount * 3;
    if (positions.size() < needed) {
      positions.assign(needed, 0.0f);
      normals.assign(needed, 0.0f);
    }
    return true;
  }
  std::size_t capacityVertices() const {
    return positions.size() / 3;
  }
};

/* FrameGate: the consumer the viewport render loop
 * will drive once the base scene feed lands (U-66).
 * Owns budget, frame index, scratch pool, and
 * per-verdict counters for the render-stats HUD;
 * counters reset per frame on advanceFrame, totals
 * accumulate until resetTotals. */
struct FrameGate {
  Budget budget{};
  int64_t frameIndex = 0;
  ScratchBuffers scratch;
  uint64_t frameStepped = 0;
  uint64_t frameCulledDistance = 0;
  uint64_t frameCulledFrustum = 0;
  uint64_t frameDeferred = 0;
  uint64_t frameRejected = 0;
  uint64_t totalStepped = 0;
  uint64_t totalEvaluated = 0;

  void setBudget(const Budget& b) { budget = b; }
  void advanceFrame() {
    ++frameIndex;
    frameStepped = frameCulledDistance =
        frameCulledFrustum = frameDeferred =
            frameRejected = 0;
  }
  void resetTotals() {
    totalStepped = totalEvaluated = 0;
  }

  Verdict evaluatePrim(
      int64_t localId, Vec3 center, Vec3 halfExtents,
      Vec3 scale, const FlexParams& flex, Vec3 camera,
      std::optional<bool> frustumIntersects) {
    const Verdict v = evaluate(
        localId, center, halfExtents, scale, flex, camera,
        frustumIntersects, frameIndex,
        budget.flexiStepDivisor,
        budget.maxFlexiDistanceMeters);
    ++totalEvaluated;
    switch (v) {
      case Verdict::Step:
        ++frameStepped;
        ++totalStepped;
        break;
      case Verdict::CulledDistance:
        ++frameCulledDistance;
        break;
      case Verdict::CulledFrustum:
        ++frameCulledFrustum;
        break;
      case Verdict::DeferredCadence:
        ++frameDeferred;
        break;
      case Verdict::RejectedInvalid:
        ++frameRejected;
        break;
    }
    return v;
  }
};

inline bool flexiblePrimStepOk665() {
  return kCycle == 665 && kDecisions == 4 &&
         resolveStepDivisor(eb::GovernorTier::Full, false,
                            eb::Thermal::None) == 1 &&
         resolveStepDivisor(eb::GovernorTier::Balanced,
                            false, eb::Thermal::None) == 2 &&
         resolveStepDivisor(eb::GovernorTier::Conserve,
                            false, eb::Thermal::None) == 3 &&
         resolveStepDivisor(eb::GovernorTier::Full, true,
                            eb::Thermal::None) == 4 &&
         shouldStepOnFrame(-1, 3, 4) &&
         !shouldStepOnFrame(-1, 0, 4);
}

}  // namespace linkpoint::flexibleprimstep
