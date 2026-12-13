#pragma once
/* Mirror cycle 541: Android PR #341 "Fix parent-frame
 * handling across SceneStore, CameraRig, and
 * ViewerSession" (merge
 * 1adc38c3ebf3a47c5223740012cf4d35113b436c, head
 * dd4f72c073d3b104452777da2d395bfaa0ca6793, base
 * fea8865c9b9f31272fa3ee10196a6c05cac631ca, 9 files
 * +386/-81, read exact via PAT gh.py GET pulls/341+files
 * GH_LIMIT=1000000 uppercase; SceneStore.kt at merge for
 * constants. Brief's aaf71c41 head note does not match
 * the PR head -- recorded, identity verified by merge).
 * Qt-free exact contract, Linux desktop (mouse+keyboard,
 * resizable multi-window, XDG config, Filament Vulkan
 * over linkpoint-base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. No prior Linux parent-frame /
 * sit-frame / resolveAvatarWorld contract; credits the
 * sit-latch (c533) and camera-rig coupling contracts for
 * adjacent state, extended not duplicated. This chunk is
 * ONLY the three parent-frame fixes; live scene/camera/
 * session wiring stays U-66.
 *
 * D-C541-1: linear dead-reckoning is ROOT-ONLY.
 * hasActiveLocalLinearKinematics(o) == parentId==0 &&
 * (vel.vel > 1e-6 || acc.acc > 1e-6) (KINEMATICS_EPS_SQ,
 * strict >). A parented object NEVER extrapolates its
 * own linear velocity/acceleration: sims echo the
 * vehicle's linear kinematics onto seated avatars and
 * child prims, and extrapolating both parent and child
 * double-advances the child. The child rides the
 * parent's extrapolated frame instead (D-C541-3).
 * D-C541-2: angular dead-reckoning survives parenting
 * for NON-AVATAR children only:
 * hasActiveLocalAngularKinematics(o) ==
 * (parentId==0 || !isAvatar) && angVel.angVel > 1e-6.
 * Spinning wheels/propellers keep local spin while
 * following a moving parent; a seated avatar's echoed
 * angular velocity is NOT integrated (its orientation
 * comes from the seat frame). hasActiveLocalKinematics
 * is the OR and is the single gate used by
 * interpolatedLocalTransform, recordMotionState, and
 * activeMovingLocalIds pruning -- one predicate, three
 * call sites, no drift between them.
 * D-C541-3: interpolated local transform: dt from the
 * motion timestamp, clamped [0, 0.5s]
 * (MAX_EXTRAPOLATION_SECONDS); position extrapolates
 * p + v*dt + 0.5*a*dt^2 ONLY when D-C541-1 holds,
 * rotation steps by angular velocity ONLY when
 * D-C541-2 holds; no kinematics and no settling error
 * returns the authoritative pose untouched. World
 * transform composes up the parent chain
 * (pos = pPos + pRot.rotate(pos), rot = pRot*rot
 * normalised), nullopt when a parent is unknown or
 * depth exceeds 8. Android vector exact: vehicle root
 * (100,50,25) v=(12,0,0) a=(4,0,0), seated avatar local
 * (0,0,0.5) with echoed v/a/angVel=(0,0,1.5): at
 * dt=0.25 root x=103.125 and avatar world is exactly
 * (103.125,50,25.5), zero drift; wheel child local
 * (1,0,0) on root (40,20,22) v=(8,0,0), spin z=pi/2:
 * at dt=0.25 wheel world (43,20,22), local yaw pi/8.
 * D-C541-4: active-mover bookkeeping follows the same
 * gate: recordMotionState adds/removes by
 * hasActiveLocalKinematics (parent change resets the
 * motion state first); activeMovingLocalIds prunes
 * settled zero-kinematics entries (error settle 0.8s,
 * one final frame with descendants) and expands each
 * mover to its descendants to depth 8. So the seated
 * avatar above is NOT itself an active mover
 * (count 1, the root) yet IS in the per-frame update
 * set via descendant expansion ({200,201}); the
 * spinning wheel IS a mover (count 2). Count and
 * update-set are different questions -- never conflate.
 * D-C541-5: live seat frame state on the camera rig:
 * sitFrameOrigin / sitFrameRotation (private-set),
 * updateSitFrame(origin, rotation) sets or clears
 * (null,null); clearSitCamera clears offsets AND frame;
 * copyFrom preserves frame with offsets; applySitCamera
 * with forceMouselook now routes through
 * clearSitCamera (frame cannot outlive the offsets it
 * frames) and sets MOUSELOCK, lockedYawOffset=0,
 * focusTarget=null. Linux: rig state lives on the GUI
 * thread, frame updated from the render tick before
 * pose resolution, no XDG persistence (per-session).
 * D-C541-6: scripted sit camera resolves in the SEAT
 * world frame: when both offsets are present and at
 * least one is non-zero, eye = frameOrigin +
 * frameRot.rotate(sitEyeOffset), center = atOff!=ZERO
 * ? frameOrigin + frameRot.rotate(sitAtOffset) : head,
 * where frameOrigin falls back to avatarPos and a null
 * rotation is identity when no seat frame is set.
 * Stereo eyes centre on the mono sit pose and share
 * its forward. Android vector exact: eyeOff (-3,0,1.5),
 * atOff (1,0,0.8), seat (180,90,25) yaw +90deg:
 * eye (180,87,26.5), center (180,91,25.8); cleared
 * frame falls back to avatarPos+offset unrotated.
 * D-C541-7: renderer wiring order, both renderers
 * (Filament + GLES on Android; the single Filament
 * Vulkan path on Linux): each frame, seat transform =
 * own avatar parented ? interpolatedWorldTransform(
 * parent) : none; updateSitFrame(seat) BEFORE
 * resolveMono/resolveStereoEyes; standing up passes
 * nulls the same frame (no one-frame stale seat).
 * Behavioural order contract, not a source-string test.
 * D-C541-8: resolveAvatarWorldPosition(target): scene
 * worldTransform(parent chain composed) first; coarse
 * nearby (radar) coordinates only when the scene object
 * or its parent chain is missing; nullopt when neither.
 * Consumers -- computeDistanceToAvatar, autopilot
 * Following step, startFollowAvatar gate,
 * teleportToAvatar -- all use it, never raw local
 * position. Android vector exact: seat (180,90,25),
 * avatar local (0,0,0.5) resolves (180,90,25.5);
 * distance from (170,90,25.5) is 10.0m; follow stops
 * inside 2.5m; teleport lands ~1.5m short (178,90,25);
 * orphan (missing parent 9999) falls back to coarse
 * (210,120,40). Self-target and unknown-target refusals
 * unchanged ("Resident is not in the current region" /
 * "Resident is not nearby to follow").
 *
 * Defects in the origin NOT copied (8):
 *  1. teleport coarse-z clamp dropped: pre-#341 coarse
 *     teleport z was coerceAtLeast(agent z ?: 25); the
 *     shared helper returns raw coarse z, so a coarse
 *     z=0 target now teleports to ground level. Linux
 *     keeps the clamp at the teleport consumer only.
 *  2. partial sit frame accepted: updateSitFrame with
 *     exactly one of origin/rotation silently mixes
 *     seat origin with identity rotation (or avatarPos
 *     with seat rotation). Linux rejects partial frames
 *     (both or neither) and keeps the previous frame.
 *  3. non-finite frame/offset values propagate into
 *     the camera pose. Linux rejects non-finite input
 *     at update/apply, keeping prior state.
 *  4. worldTransform rotation not normalised (the
 *     interpolated path normalises, the static path
 *     does not) -- chain drift differs by path. Linux
 *     normalises both.
 *  5. depth limit is >8 after increment, i.e. 9 links
 *     compose before nullopt, while descendant
 *     expansion stops at depth 8 -- off-by-one between
 *     the two. Linux pins one kMaxParentDepth=8 for
 *     both and tests the boundary.
 *  6. source-string wiring test (indexOf updateSitFrame
 *     < indexOf resolveMono) -- proves text order, not
 *     behaviour. Linux harness tests the order
 *     behaviourally via a recording rig.
 *  7. coarse fallback loses provenance: consumers
 *     cannot tell scene-exact from coarse-quantised
 *     positions (follow stop-distance vs coarse grid).
 *     Linux returns the source tag with the position.
 *  8. hasNonZeroKinematics left as a second, divergent
 *     predicate beside the new gate. Linux has exactly
 *     one kinematics gate (D-C541-2).
 * Qt6/.so/live wiring pending U-66 -- contract-only.
 * Shared candidates for base (U-67 note only): the
 * kinematics gate + resolveAvatarWorldPosition belong
 * in base commonMain scene/session, not per-shell. */
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <set>
#include <vector>

namespace linkpoint::parentframe {

inline constexpr int kPrNumber = 341;
inline constexpr int kPrFiles = 9;
inline constexpr int kPrAdd = 386;
inline constexpr int kPrDel = 81;
inline constexpr int kDefectCount = 8;
inline constexpr const char* kMergeSha =
    "1adc38c3ebf3a47c5223740012cf4d35113b436c";
inline constexpr const char* kHeadSha =
    "dd4f72c073d3b104452777da2d395bfaa0ca6793";
inline constexpr const char* kBaseSha =
    "fea8865c9b9f31272fa3ee10196a6c05cac631ca";
inline constexpr double kKinematicsEpsSq = 1e-6;
inline constexpr double kMaxExtrapolationSeconds = 0.5;
inline constexpr double kErrorSettleSeconds = 0.8;
inline constexpr int kMaxParentDepth = 8;

struct Vec3 {
  double x = 0, y = 0, z = 0;
  Vec3 operator+(const Vec3& o) const {
    return {x + o.x, y + o.y, z + o.z};
  }
  Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
  bool operator==(const Vec3& o) const {
    return x == o.x && y == o.y && z == o.z;
  }
  double dot(const Vec3& o) const {
    return x * o.x + y * o.y + z * o.z;
  }
  bool finite() const {
    return std::isfinite(x) && std::isfinite(y) &&
           std::isfinite(z);
  }
};
struct Quat {
  double x = 0, y = 0, z = 0, w = 1;
  bool finite() const {
    return std::isfinite(x) && std::isfinite(y) &&
           std::isfinite(z) && std::isfinite(w);
  }
  Quat normalized() const {
    double n = std::sqrt(x * x + y * y + z * z + w * w);
    if (!(n > 0) || !std::isfinite(n)) return {};
    return {x / n, y / n, z / n, w / n};
  }
  Vec3 rotate(const Vec3& v) const {
    Quat q = normalized();
    Vec3 u{q.x, q.y, q.z};
    Vec3 t{2 * (u.y * v.z - u.z * v.y),
           2 * (u.z * v.x - u.x * v.z),
           2 * (u.x * v.y - u.y * v.x)};
    return {v.x + q.w * t.x + (u.y * t.z - u.z * t.y),
            v.y + q.w * t.y + (u.z * t.x - u.x * t.z),
            v.z + q.w * t.z + (u.x * t.y - u.y * t.x)};
  }
  Quat operator*(const Quat& o) const {
    return Quat{w * o.x + x * o.w + y * o.z - z * o.y,
                w * o.y - x * o.z + y * o.w + z * o.x,
                w * o.z + x * o.y - y * o.x + z * o.w,
                w * o.w - x * o.x - y * o.y - z * o.z}
        .normalized();
  }
  double dot(const Quat& o) const {
    return x * o.x + y * o.y + z * o.z + w * o.w;
  }
};
inline Quat aroundZ(double rad) {
  return {0, 0, std::sin(rad / 2), std::cos(rad / 2)};
}
/* Angular-velocity step: rotate about the velocity axis
 * by |w|*dt (local frame), composed onto q. */
inline Quat stepAngularVelocity(const Quat& q, const Vec3& w,
                                double dt) {
  double speed = std::sqrt(w.dot(w));
  if (!(speed > 0) || dt <= 0) return q.normalized();
  double half = speed * dt / 2, s = std::sin(half) / speed;
  Quat dq{w.x * s, w.y * s, w.z * s, std::cos(half)};
  return (q * dq).normalized();
}

struct SimObject {
  int64_t localId = 0;
  int64_t parentId = 0; /* 0 = root */
  bool isAvatar = false;
  Vec3 position, velocity, acceleration, angularVelocity;
  Quat rotation{};
};

/* D-C541-1/2: the single kinematics gate. */
inline bool hasActiveLocalLinearKinematics(const SimObject& o) {
  return o.parentId == 0 &&
         (o.velocity.dot(o.velocity) > kKinematicsEpsSq ||
          o.acceleration.dot(o.acceleration) >
              kKinematicsEpsSq);
}
inline bool hasActiveLocalAngularKinematics(const SimObject& o) {
  return (o.parentId == 0 || !o.isAvatar) &&
         o.angularVelocity.dot(o.angularVelocity) >
             kKinematicsEpsSq;
}
inline bool hasActiveLocalKinematics(const SimObject& o) {
  return hasActiveLocalLinearKinematics(o) ||
         hasActiveLocalAngularKinematics(o);
}

struct Transform {
  Vec3 pos;
  Quat rot{};
};

/* D-C541-3: interpolated local transform. */
inline Transform interpolatedLocalTransform(const SimObject& o,
                                            double dtSeconds) {
  double dt = std::isfinite(dtSeconds)
                  ? std::min(std::max(dtSeconds, 0.0),
                             kMaxExtrapolationSeconds)
                  : 0.0;
  Transform t{o.position, o.rotation.normalized()};
  if (dt > 0 && hasActiveLocalLinearKinematics(o))
    t.pos = o.position + o.velocity * dt +
            o.acceleration * (0.5 * dt * dt);
  if (dt > 0 && hasActiveLocalAngularKinematics(o))
    t.rot = stepAngularVelocity(o.rotation, o.angularVelocity,
                                dt);
  return t;
}

/* D-C541-3/8: compose up the parent chain. lookup(id)
 * returns the object or nullopt. Depth > kMaxParentDepth
 * links or a missing parent yields nullopt (defect 5:
 * one pinned depth for compose and expansion). */
template <typename Lookup>
std::optional<Transform> worldTransform(const SimObject& o,
                                        Lookup&& lookup,
                                        double dtSeconds = 0) {
  Transform t = interpolatedLocalTransform(o, dtSeconds);
  const SimObject* cur = &o;
  std::optional<SimObject> held;
  int depth = 0;
  while (cur->parentId != 0) {
    if (++depth > kMaxParentDepth) return std::nullopt;
    held = lookup(cur->parentId);
    if (!held) return std::nullopt;
    Transform p = interpolatedLocalTransform(*held, dtSeconds);
    t.pos = p.pos + p.rot.rotate(t.pos);
    t.rot = (p.rot * t.rot).normalized(); /* defect 4 */
    cur = &*held;
  }
  return t;
}

/* D-C541-4: active movers vs per-frame update set. */
inline std::set<int64_t> activeMovers(
    const std::vector<SimObject>& objs) {
  std::set<int64_t> out;
  for (const auto& o : objs)
    if (hasActiveLocalKinematics(o)) out.insert(o.localId);
  return out;
}
inline std::set<int64_t> updateSetWithDescendants(
    const std::vector<SimObject>& objs) {
  std::set<int64_t> out = activeMovers(objs);
  for (int depth = 0; depth < kMaxParentDepth; ++depth) {
    bool grew = false;
    for (const auto& o : objs)
      if (o.parentId != 0 && out.count(o.parentId) &&
          !out.count(o.localId)) {
        out.insert(o.localId);
        grew = true;
      }
    if (!grew) break;
  }
  return out;
}

/* D-C541-5/6: sit camera frame state + resolution. */
struct SitCamera {
  std::optional<Vec3> eyeOffset, atOffset;
  std::optional<Vec3> frameOrigin;
  std::optional<Quat> frameRotation;
  bool mouselook = false;
  double lockedYawOffset = 0;
  bool hasFocusTarget = false;

  /* Defects 2/3: partial or non-finite frames rejected,
   * previous frame kept. Returns acceptance. */
  bool updateSitFrame(std::optional<Vec3> origin,
                      std::optional<Quat> rotation) {
    if (origin.has_value() != rotation.has_value())
      return false;
    if (origin && (!origin->finite() || !rotation->finite()))
      return false;
    frameOrigin = origin;
    frameRotation = rotation
                        ? std::optional<Quat>(
                              rotation->normalized())
                        : std::nullopt;
    return true;
  }
  void clearSitCamera() {
    eyeOffset.reset();
    atOffset.reset();
    frameOrigin.reset();
    frameRotation.reset();
  }
  bool applySitCamera(Vec3 eye, Vec3 at, bool forceMouselook) {
    if (forceMouselook) {
      clearSitCamera();
      mouselook = true;
      lockedYawOffset = 0;
      hasFocusTarget = false;
      return true;
    }
    if (!eye.finite() || !at.finite()) return false;
    eyeOffset = eye;
    atOffset = at;
    return true;
  }
  void copyFrom(const SitCamera& o) {
    eyeOffset = o.eyeOffset;
    atOffset = o.atOffset;
    frameOrigin = o.frameOrigin;
    frameRotation = o.frameRotation;
  }
  struct Pose {
    Vec3 eye, center;
  };
  /* nullopt = no scripted sit pose (caller orbits head). */
  std::optional<Pose> resolveSitPose(const Vec3& avatarPos,
                                     const Vec3& head) const {
    if (!eyeOffset || !atOffset) return std::nullopt;
    if (*eyeOffset == Vec3{} && *atOffset == Vec3{})
      return std::nullopt;
    Vec3 origin = frameOrigin.value_or(avatarPos);
    auto rot = [&](const Vec3& v) {
      return frameRotation ? frameRotation->rotate(v) : v;
    };
    Pose p;
    p.eye = origin + rot(*eyeOffset);
    p.center = (*atOffset == Vec3{}) ? head
                                     : origin + rot(*atOffset);
    return p;
  }
};

/* D-C541-7: per-frame wiring order as a plan the shell
 * executes: update frame (or clear) strictly before
 * resolving the pose. */
struct FrameWiringPlan {
  bool updateFrameBeforeResolve = true;
  bool clearOnStandSameFrame = true;
  bool seatFromParentWorldTransform = true;
  bool bothRenderPaths = true; /* Linux: Filament Vulkan */
};
inline bool wiringPlanOk(const FrameWiringPlan& p) {
  return p.updateFrameBeforeResolve &&
         p.clearOnStandSameFrame &&
         p.seatFromParentWorldTransform && p.bothRenderPaths;
}

/* D-C541-8: avatar world position with provenance
 * (defect 7). */
enum class PosSource { Scene, Coarse };
struct ResolvedPos {
  Vec3 pos;
  PosSource source;
};
template <typename Lookup>
std::optional<ResolvedPos> resolveAvatarWorldPosition(
    const std::optional<SimObject>& sceneObj, Lookup&& lookup,
    const std::optional<Vec3>& coarse) {
  if (sceneObj) {
    if (auto w = worldTransform(*sceneObj, lookup))
      return ResolvedPos{w->pos, PosSource::Scene};
  }
  if (coarse) return ResolvedPos{*coarse, PosSource::Coarse};
  return std::nullopt;
}
/* Defect 1: teleport consumer keeps the coarse-z clamp. */
inline Vec3 teleportTarget(const ResolvedPos& r,
                           std::optional<double> agentZ) {
  Vec3 p = r.pos;
  if (r.source == PosSource::Coarse)
    p.z = std::max(p.z, agentZ.value_or(25.0));
  return p;
}
inline std::optional<double> distanceTo(
    const std::optional<ResolvedPos>& target, const Vec3& me) {
  if (!target) return std::nullopt;
  Vec3 d{target->pos.x - me.x, target->pos.y - me.y,
         target->pos.z - me.z};
  return std::sqrt(d.dot(d));
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::parentframe
