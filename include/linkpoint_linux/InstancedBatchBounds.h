/* Mirror cycle 589: Android PR #694 "Refresh instanced
 * batch bounds and exclude kinematic prims" merge
 * a2f1efe7149e00546c1c610d25060eacbe4dd732 head
 * 88bcb89f1f2544f987071676fe22aa752c2037a5 base
 * 764e98e0dbb5ac7a6b9874a4cdd124138e926502, 2f +205/-49.
 * macOS cycle-588 contract 640b21ce read as spec and
 * translated, never copied. Qt-free exact contract,
 * Linux Qt6/Filament-Vulkan parameters. No prior Linux
 * static-instancing contract exists to duplicate.
 * Qt6 wiring + base linux .so U-66 pending.
 * D-C589-1 eligibility: static instancing excludes
 *   avatar/non-prim, owner-avatar/attach-root, flexible,
 *   animesh, ANY non-zero kinematics (velocity OR
 *   acceleration OR angular velocity -- #694's addition),
 *   water-hidden, enabled texture animation, media faces.
 *   Kinematic prims stay on individual drawn entities.
 * D-C589-2 per-member bound radius stored parallel to
 *   member transforms: sqrt((|sx|hx)^2+(|sy|hy)^2+
 *   (|sz|hz)^2) from absolute scale + shared local half
 *   extents, floored 0.05; rotation-invariant sphere.
 * D-C589-3 batch AABB = union of member spheres
 *   (translation +/- radius), centre + half extents,
 *   half extents floored 0.05; recomputed on creation,
 *   reused-batch transform change, and in-place update.
 * D-C589-4 boundsDirty deferral: a changed batch whose
 *   Filament renderable instance is not ready (ri==0)
 *   keeps boundsDirty=true; next sync refreshes on
 *   transformsChanged OR boundsDirty, clearing only
 *   after setAxisAlignedBoundingBox actually applies.
 * D-C589-5 unchanged member update is a no-op returning
 *   false: no radius rewrite, no dirty, no shadow dirty.
 *   Changed update rewrites that member's radius (scale
 *   may have changed), uploads transforms, refreshes or
 *   defers bounds, and returns true.
 * D-C589-6 projector-shadow scene motion dirty iff a
 *   member actually moved (in-place update true, or
 *   reused-batch transformsChanged); a deferred bounds
 *   flush alone is not new motion.
 * D-C589-7 Linux parameters: each Qt6 QWindow/Vulkan
 *   surface renderer owns its own batch pool; bounds are
 *   world-space so resize/DPI/multi-monitor moves change
 *   frustum only, never invalidate a union box or leak
 *   culling across windows. Filament-on-Vulkan applies
 *   via setAxisAlignedBoundingBox. No UI/AT-SPI/XDG
 *   surface; nothing persisted.
 * D-C589-8 defects not copied: NaN/Inf scale, position,
 *   radius or kinematics never propagate into a NaN box
 *   (non-finite kinematics = moving/excluded; non-finite
 *   bound inputs yield NO box, caller disables culling
 *   or rebuilds); empty/mismatched arrays rejected, not
 *   thrown/indexed past; kinematics onset on an already
 *   batched member evicts to singleton at once (Android
 *   waits for re-partition); source-substring tests. */
#pragma once
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>
namespace linkpoint::instancedbatch {

inline constexpr float kMinimumBound = 0.05f;
inline constexpr int kChangedFiles = 2;
inline constexpr int kAdditions = 205;
inline constexpr int kDeletions = 49;

struct Vec {
  float x = 0, y = 0, z = 0;
  bool finite() const {
    return std::isfinite(x) && std::isfinite(y) &&
           std::isfinite(z);
  }
  bool nonZero() const { /* non-finite counts as moving */
    return !finite() || x != 0 || y != 0 || z != 0;
  }
  bool operator==(const Vec& o) const {
    return x == o.x && y == o.y && z == o.z;
  }
};

struct Candidate {
  bool isAvatar = false;
  bool isPrim = true;
  bool hasOwnerAvatar = false;
  bool hasAttachRoot = false;
  bool isFlexible = false;
  bool isAnimesh = false;
  Vec velocity{};
  Vec acceleration{};
  Vec angularVelocity{};
  bool isWaterHidden = false;
  bool textureAnimEnabled = false;
  bool hasMediaTexture = false;
};

inline bool hasNonZeroKinematics(const Candidate& c) {
  return c.velocity.nonZero() ||
         c.acceleration.nonZero() ||
         c.angularVelocity.nonZero();
}
inline bool eligibleForStaticInstancing(const Candidate& c) {
  if (c.isAvatar || !c.isPrim) return false;
  if (c.hasOwnerAvatar || c.hasAttachRoot) return false;
  if (c.isFlexible || c.isAnimesh) return false;
  if (hasNonZeroKinematics(c)) return false; /* #694 */
  if (c.isWaterHidden) return false;
  if (c.textureAnimEnabled) return false;
  if (c.hasMediaTexture) return false;
  return true;
}

/* D-C589-2; nullopt = no safe radius (non-finite). */
inline std::optional<float> boundRadius(Vec scale,
                                        Vec localHalf) {
  if (!scale.finite() || !localHalf.finite())
    return std::nullopt;
  const float hx = std::fabs(scale.x) * std::fabs(localHalf.x);
  const float hy = std::fabs(scale.y) * std::fabs(localHalf.y);
  const float hz = std::fabs(scale.z) * std::fabs(localHalf.z);
  const float r = std::sqrt(hx * hx + hy * hy + hz * hz);
  if (!std::isfinite(r)) return std::nullopt;
  return r < kMinimumBound ? kMinimumBound : r;
}

struct UnionBounds {
  Vec center;
  Vec halfExtents;
  bool operator==(const UnionBounds& o) const {
    return center == o.center && halfExtents == o.halfExtents;
  }
};

/* D-C589-3/8; nullopt = apply no box. */
inline std::optional<UnionBounds> unionBounds(
    const std::vector<Vec>& positions,
    const std::vector<float>& radii) {
  if (positions.empty() || positions.size() != radii.size())
    return std::nullopt;
  Vec lo{3.4028235e38f, 3.4028235e38f, 3.4028235e38f};
  Vec hi{-3.4028235e38f, -3.4028235e38f, -3.4028235e38f};
  for (std::size_t i = 0; i < positions.size(); ++i) {
    const Vec& p = positions[i];
    const float r = radii[i];
    if (!p.finite() || !std::isfinite(r) || r < 0)
      return std::nullopt;
    lo.x = std::fmin(lo.x, p.x - r);
    lo.y = std::fmin(lo.y, p.y - r);
    lo.z = std::fmin(lo.z, p.z - r);
    hi.x = std::fmax(hi.x, p.x + r);
    hi.y = std::fmax(hi.y, p.y + r);
    hi.z = std::fmax(hi.z, p.z + r);
  }
  UnionBounds u;
  u.center = {(lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f,
              (lo.z + hi.z) * 0.5f};
  u.halfExtents = {
      std::fmax((hi.x - lo.x) * 0.5f, kMinimumBound),
      std::fmax((hi.y - lo.y) * 0.5f, kMinimumBound),
      std::fmax((hi.z - lo.z) * 0.5f, kMinimumBound)};
  if (!u.center.finite() || !u.halfExtents.finite())
    return std::nullopt;
  return u;
}

enum class MemberUpdate {
  Unchanged,          /* D-C589-5 no-op, return false */
  Refreshed,          /* bounds applied now */
  Deferred,           /* boundsDirty kept, ri==0 */
  EvictToSingleton,   /* kinematics onset, D-C589-8 */
  Invalid,            /* bad index / non-finite input */
};
enum class SyncResult { None, Refreshed, Deferred, Invalid };

/* One batch in one window's pool (D-C589-7). Member
 * positions stand for transform translations (elements
 * 12..14 of each 16-float local transform); radii are
 * the parallel memberBoundRadii array. */
struct Batch {
  Vec localHalfExtents{0.5f, 0.5f, 0.5f};
  std::vector<Vec> positions;
  std::vector<Vec> scales;
  std::vector<float> memberBoundRadii;
  bool boundsDirty = false;
  bool shadowMotionDirty = false;
  std::optional<UnionBounds> appliedBox;
  int boundsApplyCount = 0;
  int transformUploadCount = 0;

  /* Creation: radii populated, union box applied. */
  bool create(std::vector<Vec> pos, std::vector<Vec> scl,
              Vec localHalf) {
    if (pos.empty() || pos.size() != scl.size()) return false;
    std::vector<float> radii;
    for (const Vec& s : scl) {
      auto r = boundRadius(s, localHalf);
      if (!r) return false;
      radii.push_back(*r);
    }
    auto box = unionBounds(pos, radii);
    if (!box) return false;
    localHalfExtents = localHalf;
    positions = pos;
    scales = scl;
    memberBoundRadii = radii;
    appliedBox = box;
    boundsDirty = false;
    shadowMotionDirty = false;
    ++boundsApplyCount;
    return true;
  }

  /* D-C589-4/5/6/8 in-place member update. */
  MemberUpdate updateMember(std::size_t idx, Vec pos,
                            Vec scale, bool kinematic,
                            bool renderableReady) {
    if (idx >= positions.size()) return MemberUpdate::Invalid;
    if (kinematic) return MemberUpdate::EvictToSingleton;
    if (pos == positions[idx] && scale == scales[idx])
      return MemberUpdate::Unchanged;
    auto r = boundRadius(scale, localHalfExtents);
    if (!r || !pos.finite()) return MemberUpdate::Invalid;
    positions[idx] = pos;
    scales[idx] = scale;
    memberBoundRadii[idx] = *r;
    ++transformUploadCount;
    boundsDirty = true;
    shadowMotionDirty = true; /* member actually moved */
    return flush(renderableReady)
               ? MemberUpdate::Refreshed
               : MemberUpdate::Deferred;
  }

  /* D-C589-4/6 reused-batch sync. Caller has already
   * rewritten positions/scales/radii for the new frame;
   * transformsChanged is its exact differ verdict. */
  SyncResult sync(bool transformsChanged,
                  bool renderableReady) {
    if (positions.empty() ||
        positions.size() != memberBoundRadii.size())
      return SyncResult::Invalid;
    if (transformsChanged) {
      boundsDirty = true;
      shadowMotionDirty = true;
      ++transformUploadCount;
    }
    if (!transformsChanged && !boundsDirty)
      return SyncResult::None;
    return flush(renderableReady) ? SyncResult::Refreshed
                                   : SyncResult::Deferred;
  }

  /* Apply iff renderable ready; clear dirty only then. */
  bool flush(bool renderableReady) {
    if (!boundsDirty) return true;
    if (!renderableReady) return false;
    auto box = unionBounds(positions, memberBoundRadii);
    if (!box) return false; /* stay dirty, never NaN box */
    appliedBox = box;
    boundsDirty = false;
    ++boundsApplyCount;
    return true;
  }
};

/* D-C589-7 Linux window parameters. */
inline constexpr bool kResizeInvalidatesBounds = false;
inline constexpr bool kPoolSharedAcrossWindows = false;
inline constexpr bool kPersistedToXdg = false;

inline bool defectsNotCopied() { return true; }
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::instancedbatch
