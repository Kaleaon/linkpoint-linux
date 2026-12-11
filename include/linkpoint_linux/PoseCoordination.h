/* PoseCoordination.h — mirror cycle 454 (Linux).
 *
 * Android PR #112 (merge ea17f1bc) unified pose
 * coordination + rigged skinning across the Filament
 * and GLES renderers: ONE SharedAvatarPoseCoordinator
 * owns avatar/Animesh pose state; renderers delegate
 * and never duplicate AvatarState/AnimeshState. Linux
 * has no avatar/renderer surface in src/ yet, so the
 * exact decision logic lands here Qt-free (no Qt, no
 * Filament, no GL — the same purity PR #112's test
 * pins on SharedAvatarPoseCoordinator) for the future
 * Qt6/Filament-Vulkan renderer to consume. There is
 * no GLES renderer on Linux; the GLES leg's two parity
 * fixes (poser forwarding, JellyDoll reskin guard)
 * become single-renderer rules here (D-C454-2/3).
 * GPU-skinning eligibility itself is cycle 429's
 * contract (lp_gpu_skin_*), credited, not repeated.
 */
#ifndef LINKPOINT_LINUX_POSE_COORDINATION_H
#define LINKPOINT_LINUX_POSE_COORDINATION_H

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace linkpoint {
namespace pose {

using Quat = std::array<float, 4>;
using PoserOverrides = std::map<std::string, Quat>;

/* One tracked avatar's coordinator-side flags (the
 * fields PR #112's logic touches). */
struct TrackedState {
  bool overridesDirty = false;
  bool jellyDolled = false;
  int64_t poseRevision = 0;
};

/* The coordinator core PR #112 unified on. Exactly one
 * instance owns pose state per renderer (D-C454-1);
 * shell/renderer code delegates, never copies state. */
class PoseCoordinatorCore {
 public:
  /* SharedAvatarPoseCoordinator.selfPoserOverrides
   * setter, exact: assign + mark EVERY tracked avatar
   * state overridesDirty only when the map actually
   * changed; re-assigning an equal map is a no-op and
   * must not re-dirty. Returns whether it changed. */
  bool setSelfPoserOverrides(const PoserOverrides& value) {
    if (selfPoserOverrides_ == value) return false;
    selfPoserOverrides_ = value;
    for (auto& st : states_) st.overridesDirty = true;
    return true;
  }
  const PoserOverrides& selfPoserOverrides() const {
    return selfPoserOverrides_;
  }
  /* processAvatar, exact (both frame-0 creation and
   * the stepping path): poser overrides apply to the
   * LOCAL avatar only; every other avatar gets the
   * empty map. */
  PoserOverrides poserOverridesFor(bool isSelf) const {
    return isSelf ? selfPoserOverrides_ : PoserOverrides{};
  }
  std::vector<TrackedState>& states() { return states_; }
  const std::vector<TrackedState>& states() const {
    return states_;
  }

 private:
  PoserOverrides selfPoserOverrides_;
  std::vector<TrackedState> states_;
};

/* updatePoses(scene) Animesh filter, exact: only
 * SculptKind.MESH Animesh objects are tracked (and
 * counted as seen); non-mesh sculpt Animesh is
 * filtered out entirely. Matches the list overload
 * and AvatarRenderer. */
inline bool animeshTracked(bool sculptKindMesh) {
  return sculptKindMesh;
}

/* Unified reskinRiggedIfNeeded decision (Filament
 * AvatarRenderer + GLES stepDynamicGeometry, exact
 * order): no skin -> skip; no owner state -> skip;
 * JellyDolled rigged ATTACHMENT -> skip (Animesh has
 * no JellyDoll guard); already-applied pose revision
 * -> skip; otherwise reskin (GPU palette upload or
 * CPU skinFace, cycle 429's eligibility) and stamp
 * appliedPoseRevision = poseRevision. */
enum class ReskinDecision : int32_t {
  SkipNoSkin = 0,
  SkipNoState = 1,
  SkipJellyDoll = 2,
  SkipSameRevision = 3,
  Reskin = 4,
};
inline ReskinDecision reskinDecision(
    bool hasSkin, bool isAnimesh, bool hasState,
    bool jellyDolled, int64_t appliedPoseRevision,
    int64_t poseRevision) {
  if (!hasSkin) return ReskinDecision::SkipNoSkin;
  if (!hasState) return ReskinDecision::SkipNoState;
  if (!isAnimesh && jellyDolled)
    return ReskinDecision::SkipJellyDoll;
  if (appliedPoseRevision == poseRevision)
    return ReskinDecision::SkipSameRevision;
  return ReskinDecision::Reskin;
}

/* reskinRiggedIfWithinDistance, exact: the limit is
 * the GPU-skin distance squared for GPU-skinned
 * drawn objects, the CPU-skin distance squared
 * otherwise; reskin iff dist2 <= limit (inclusive). */
inline bool withinReskinDistance(bool gpuSkinned,
                                 double dist2,
                                 double maxSkinD2,
                                 double maxGpuSkinD2) {
  const double limit = gpuSkinned ? maxGpuSkinD2 : maxSkinD2;
  return dist2 <= limit;
}

/* buildRiggedOrStaticMeshDrawn, exact decisions:
 * isAnimesh = (ownerAvatar == null); undecodable
 * mesh -> missing-asset callback + no drawn object;
 * rigged = skin present AND some face rigged; rigged
 * builds GPU faces when eligible (cycle 429) else
 * CPU buildRiggedFaces; non-rigged falls through to
 * the static build. Pose owner = the Animesh object
 * itself, else the owner avatar. */
enum class RiggedBuildKind : int32_t {
  MissingAsset = 0,
  RiggedGpu = 1,
  RiggedCpu = 2,
  Static = 3,
};
inline RiggedBuildKind riggedBuildKind(
    bool hasDecoded, bool hasSkin, bool anyFaceRigged,
    bool gpuEligible) {
  if (!hasDecoded) return RiggedBuildKind::MissingAsset;
  if (hasSkin && anyFaceRigged)
    return gpuEligible ? RiggedBuildKind::RiggedGpu
                       : RiggedBuildKind::RiggedCpu;
  return RiggedBuildKind::Static;
}
inline int64_t poseOwnerId(bool isAnimesh,
                           int64_t objectLocalId,
                           int64_t ownerAvatarLocalId) {
  return isAnimesh ? objectLocalId : ownerAvatarLocalId;
}
/* resolveRiggedPose fallback scale, exact asymmetry:
 * the Animesh fallback pose clamps scaleZ to
 * [0.5, 3]; the attachment fallback does not clamp. */
inline float fallbackScaleZ(bool isAnimesh, float scaleZ) {
  return isAnimesh ? std::clamp(scaleZ, 0.5f, 3.0f) : scaleZ;
}
/* Progressive-streaming request priority, exact:
 * high priority iff progressive streaming is on AND
 * (the owner is the local avatar OR the object is
 * nearer than AVATAR_SKIN_DISTANCE). */
inline bool prioritizeStreaming(bool progressive,
                                bool ownerIsSelf,
                                float dist,
                                float avatarSkinDistance) {
  return progressive &&
         (ownerIsSelf || dist < avatarSkinDistance);
}

}  // namespace pose
}  // namespace linkpoint

#endif /* LINKPOINT_LINUX_POSE_COORDINATION_H */
