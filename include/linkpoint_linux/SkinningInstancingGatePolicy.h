/* SkinningInstancingGatePolicy — cycle 776.
 * Origin: Android 22b809a7 "gate Filament
 * shadow mapping, GPU skinning, and
 * instancing off on software OpenGL ES".
 * Shadow mapping landed Linux c774 and
 * offscreen passes c775; the genuine
 * remainder is hardware GPU skinning +
 * static instancing. On software GLES 3.0
 * (SwiftShader/emulator) GL_MAX_VERTEX_
 * UNIFORM_VECTORS is 256: Filament
 * SKINNING_OR_MORPHING shaders declare
 * BonesUniforms[256]+MorphingUniforms
 * [256] and abort linking; CONFIG_MAX_
 * INSTANCES uniform arrays likewise fail.
 * Android exact: hardwareGpuSkinning-
 * Supported / staticInstancingSupported
 * are false only on software GLES (non-
 * GLES never consults the classifier);
 * effectiveGpuSkinningEnabled = user
 * toggle && supported feeds avatar GPU
 * path, canUseOpaqueGpuSkinning, skin-
 * distance selection and the draw
 * signature; CPU skinning fallback
 * renders/animates identically. Static
 * instancing eligibility returns false
 * first when unsupported: prims render
 * individually. Linux gap grep-verified:
 * no skinning/instancing supported
 * policy (c589 eligibility, c429 opaque
 * rule exist ungated). Translated to
 * Linux parameters: Qt6 desktop, mouse+
 * keyboard, Filament Vulkan primary over
 * base linuxX64/linuxArm64 C ABI; GLES
 * fallback is where the gate bites.
 * Queued: ground-sit af0bbf05, stale-
 * swimming 11fbea72, PiP l10n 6313d525.
 *
 * D-C776-1 support: hardwareSkinning-
 *   Supported and staticInstancing-
 *   Supported share the c774 classifier
 *   shape: non-GLES (Vulkan lavapipe
 *   included) never consults it, software
 *   GLES unsupported, blank/unknown real.
 *   The 256 uniform-vector cap is the
 *   recorded cause, never a new knob.
 * D-C776-2 skinning: effectiveGpu-
 *   SkinningEnabled = user toggle &&
 *   supported; toggle never rewritten.
 *   Every consumer reads effective, never
 *   raw: avatar GPU-skin path, opaque
 *   GPU skinning (effective && material-
 *   Ready && !cpuSkinRequired && bones
 *   1..255 && allFacesRigged && !anyFace-
 *   RequiresCpu, Android exact), skin-
 *   distance active selection, draw-
 *   signature gpuSkinning term. Unsupported
 *   or user-off falls back to CPU skinning.
 * D-C776-3 instancing: eligible iff
 *   staticInstancingSupported && c589
 *   eligibility (avatar/non-prim-or-
 *   foliage, owner/attach, flexible,
 *   animesh, kinematics, water-hidden,
 *   texture-anim, media excluded).
 *   Unsupported otherwise-eligible prims
 *   render individually, distinct from
 *   ineligible-by-shape; no batch is
 *   formed, bounds pool untouched.
 * D-C776-4 consumer: Qt objectName + KEY
 *   only, reason non-GLES/real/software/
 *   user-off (software outranks user-off);
 *   polite AT-SPI, no focus steal, no
 *   English literals; counters per reason;
 *   teardown clears counters and refuses
 *   GPU skinning + instancing (CPU +
 *   individual fallback) until re-created.
 * Defects not copied: GPU skinning or
 * instancing on software GLES; raw toggle
 * read by any consumer; Vulkan gated;
 * blank=software; toggle rewritten;
 * bones 0/256 opaque; individual fallback
 * conflated with ineligible; English.
 */
#pragma once
#include <cstdint>
#include <string>
#include "linkpoint_linux/SoftwareShadowGatePolicy.h"
#include "linkpoint_linux/InstancedBatchBounds.h"

namespace linkpoint::skininst {

inline constexpr int kCycle = 776;
inline constexpr int kDecisions = 4;
inline constexpr int kUniformVectorCap = 256;
inline constexpr int kMaxOpaqueBones = 255;
inline constexpr const char* kStatusObjectName =
    "skinning_instancing_gate_status";
inline constexpr const char* kStatusKey =
    "shell.render.skinning_instancing_gate_status";
inline constexpr const char* kNonGlesKey =
    "skinning_instancing_non_gles_backend";
inline constexpr const char* kRealGlesKey =
    "skinning_instancing_real_gles";
inline constexpr const char* kSoftwareGlesKey =
    "skinning_instancing_software_gles_off";
inline constexpr const char* kUserOffKey =
    "skinning_instancing_user_skinning_off";

using Backend = softshadow::Backend;
enum class Reason : int {
  kNonGlesBackend = 0, kRealGles = 1,
  kSoftwareGles = 2, kUserOff = 3
};

/* D-C776-1: same support shape as c774. */
inline bool hardwareSkinningSupported(
    Backend backend, const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  return softshadow::shadowsSupported(backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
}
inline bool staticInstancingSupported(
    Backend backend, const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  return hardwareSkinningSupported(backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
}

inline Reason reasonFor(bool userToggle, Backend backend,
    const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  if (backend == Backend::kOpenGlEs &&
      softshadow::isSoftwareGlRenderer(gpuRenderer,
          buildFingerprint, deviceModel, hardware,
          product))
    return Reason::kSoftwareGles;
  if (!userToggle) return Reason::kUserOff;
  return backend != Backend::kOpenGlEs
      ? Reason::kNonGlesBackend : Reason::kRealGles;
}
inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kNonGlesBackend: return kNonGlesKey;
    case Reason::kRealGles: return kRealGlesKey;
    case Reason::kSoftwareGles:
      return kSoftwareGlesKey;
    case Reason::kUserOff: return kUserOffKey;
  }
  return kSoftwareGlesKey;
}

/* D-C776-2: effective skinning consumers. */
inline bool effectiveGpuSkinningEnabled(
    bool userToggle, bool supported) {
  return userToggle && supported;
}
inline bool canUseOpaqueGpuSkinning(
    bool userToggle, bool supported,
    bool materialReady, bool cpuSkinRequired,
    int32_t boneCount, bool allFacesRigged,
    bool anyFaceRequiresCpu) {
  return effectiveGpuSkinningEnabled(userToggle,
             supported) &&
         materialReady && !cpuSkinRequired &&
         boneCount >= 1 &&
         boneCount <= kMaxOpaqueBones &&
         allFacesRigged && !anyFaceRequiresCpu;
}

/* D-C776-3: gated instancing eligibility. */
inline bool eligibleForStaticInstancing(
    const instancedbatch::Candidate& c,
    bool supported) {
  if (!supported) return false;
  return instancedbatch::eligibleForStaticInstancing(c);
}

struct Plan {
  bool skinningSupported = false;
  bool instancingSupported = false;
  bool effectiveGpuSkinning = false;
  bool cpuSkinningFallback = true;
  bool avatarGpuPath = false;
  bool opaqueGpuSkinning = false;
  bool skinDistanceUsesGpu = false;
  bool signatureGpuTerm = false;
  bool instancingEligible = false;
  bool individualRenderables = true;
  Reason reason = Reason::kSoftwareGles;
  const char* key = kSoftwareGlesKey;
};

inline Plan plan(Backend backend,
                 const std::string& gpuRenderer,
                 bool userToggle,
                 const instancedbatch::Candidate& c =
                     instancedbatch::Candidate{},
                 bool materialReady = true,
                 bool cpuSkinRequired = false,
                 int32_t boneCount = 26,
                 bool allFacesRigged = true,
                 bool anyFaceRequiresCpu = false,
                 const std::string& buildFingerprint = "",
                 const std::string& deviceModel = "",
                 const std::string& hardware = "",
                 const std::string& product = "") {
  Plan p;
  p.skinningSupported = hardwareSkinningSupported(
      backend, gpuRenderer, buildFingerprint,
      deviceModel, hardware, product);
  p.instancingSupported = staticInstancingSupported(
      backend, gpuRenderer, buildFingerprint,
      deviceModel, hardware, product);
  p.reason = reasonFor(userToggle, backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
  p.effectiveGpuSkinning =
      effectiveGpuSkinningEnabled(userToggle,
                                  p.skinningSupported);
  p.cpuSkinningFallback = !p.effectiveGpuSkinning;
  p.avatarGpuPath = p.effectiveGpuSkinning;
  p.opaqueGpuSkinning = canUseOpaqueGpuSkinning(
      userToggle, p.skinningSupported, materialReady,
      cpuSkinRequired, boneCount, allFacesRigged,
      anyFaceRequiresCpu);
  p.skinDistanceUsesGpu = p.effectiveGpuSkinning;
  p.signatureGpuTerm = p.effectiveGpuSkinning;
  p.instancingEligible = eligibleForStaticInstancing(
      c, p.instancingSupported);
  p.individualRenderables = !p.instancingEligible;
  p.key = reasonKey(p.reason);
  return p;
}

inline bool skinningInstancingGateOk776() {
  auto soft = plan(Backend::kOpenGlEs,
                   "Google SwiftShader", true);
  auto vulkan = plan(Backend::kVulkan, "lavapipe",
                     true);
  return kCycle == 776 && kDecisions == 4 &&
         kUniformVectorCap == 256 &&
         !soft.skinningSupported &&
         !soft.instancingSupported &&
         !soft.effectiveGpuSkinning &&
         soft.cpuSkinningFallback &&
         !soft.opaqueGpuSkinning &&
         !soft.instancingEligible &&
         soft.individualRenderables &&
         vulkan.skinningSupported &&
         vulkan.instancingSupported &&
         vulkan.effectiveGpuSkinning &&
         vulkan.opaqueGpuSkinning &&
         vulkan.instancingEligible &&
         !vulkan.individualRenderables &&
         effectiveGpuSkinningEnabled(true, true) &&
         !effectiveGpuSkinningEnabled(true, false) &&
         !effectiveGpuSkinningEnabled(false, true);
}

class Policy {
 public:
  Plan resolve(Backend backend,
               const std::string& gpuRenderer,
               bool userToggle) {
    if (tornDown_) {
      Plan p; /* CPU + individual fallback */
      return p;
    }
    Plan p = plan(backend, gpuRenderer, userToggle);
    if (p.reason == Reason::kNonGlesBackend)
      ++nonGles_;
    else if (p.reason == Reason::kRealGles)
      ++realGles_;
    else if (p.reason == Reason::kSoftwareGles)
      ++software_;
    else
      ++userOff_;
    return p;
  }
  int64_t nonGles() const { return nonGles_; }
  int64_t realGles() const { return realGles_; }
  int64_t software() const { return software_; }
  int64_t userOff() const { return userOff_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    nonGles_ = realGles_ = software_ = userOff_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t nonGles_ = 0, realGles_ = 0;
  int64_t software_ = 0, userOff_ = 0;
};

}  // namespace linkpoint::skininst
