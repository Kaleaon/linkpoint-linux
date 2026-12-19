/* ShaderVariantWarmupGatePolicy — c782.
 * Origin: Android 949629da "Gate Filament
 * shader variant warmup on software
 * OpenGL ES renderers" (newest genuine in
 * 6008154d..de592ab7; rest soak-test/
 * merge, Apple PiP/resampler queued).
 * Android exact: isShaderVariantWarmup-
 * SupportedOnOpenGlEs delegates to the
 * same software-GLES classifier as c774;
 * WorldRenderer resolves shaderVariant-
 * WarmupSupported once at construction
 * (non-GLES never consults it) and both
 * warmCoreMaterialVariants and
 * warmOptionalMaterialVariant return
 * early when unsupported or destroyed —
 * no eager Material.compile(HIGH,...)
 * queue of 180+ GLSL variants (SKINNING/
 * SHADOW_RECEIVER variants exceed the
 * 256 vertex-uniform cap / wedge the
 * translator); exact active variants
 * compile lazily on draw instead. Where
 * warmup does run, variantMaskFor strips
 * SHADOW_RECEIVER+VSM when allowShadows
 * is false and SKINNING when
 * allowSkinning is false, vsmEnabled is
 * itself gated by shadowsSupported at
 * both call sites, and allowShadows/
 * allowSkinning carry shadowsSupported/
 * gpuSkinningSupported (c774/c776).
 * Linux gap grep-verified: no variant-
 * warmup policy. Translated to Linux
 * parameters: Qt6 desktop, mouse+
 * keyboard, Filament Vulkan primary over
 * base linuxX64/linuxArm64 C ABI; GLES
 * fallback is where the gate bites.
 *
 * D-C782-1 support: shaderVariantWarmup-
 *   Supported shares the c774 classifier
 *   shape: non-GLES (Vulkan lavapipe
 *   included) never consults it, software
 *   GLES unsupported, blank/unknown real.
 *   Resolved once at construction; the
 *   180+ variant flood / 256 cap are the
 *   recorded cause, never new knobs.
 * D-C782-2 scheduling: core and optional
 *   warmup schedule iff supported and not
 *   destroyed; unsupported/destroyed
 *   schedule zero and fall back to lazy
 *   on-draw compile of exact active
 *   variants (never a partial queue).
 * D-C782-3 masks: variantMaskFor exact
 *   Android name classes (lit-skinned,
 *   prim_lit_blend_2pass no VSM, lit-
 *   static, unlit-skinned, unlit-base 0,
 *   unlit-fog, else scene) over Filament
 *   UserVariantFilterBit values; SSR bit
 *   iff ssrEnabled on lit classes, VSM
 *   bit iff vsmEnabled && allowShadows;
 *   !allowShadows strips SHADOW_RECEIVER
 *   +VSM, !allowSkinning strips SKINNING,
 *   other bits preserved verbatim.
 * D-C782-4 consumer: Qt objectName + KEY
 *   only, reason non-GLES/real/software/
 *   destroyed (destroyed outranks
 *   software); polite AT-SPI, no focus
 *   steal, no English literals; counters
 *   per reason; teardown clears counters
 *   and refuses all warmup (lazy only)
 *   until re-created.
 * Defects not copied: eager HIGH compile
 * flood on software GLES; warmup after
 * destroy; shadow/VSM/skinning variants
 * warmed past their gates; vsmEnabled
 * read raw; Vulkan gated; blank=
 * software; partial queue; English.
 */
#pragma once
#include <cstdint>
#include <string>
#include "linkpoint_linux/SoftwareShadowGatePolicy.h"

namespace linkpoint::shaderwarm {

inline constexpr int kCycle = 782;
inline constexpr int kDecisions = 4;
inline constexpr int kVariantFloodFloor = 180;
inline constexpr int kUniformVectorCap = 256;
/* Filament MaterialEnums.h UserVariantFilterBit. */
inline constexpr int32_t kBitDirectional = 0x01;
inline constexpr int32_t kBitDynamic = 0x02;
inline constexpr int32_t kBitShadowReceiver = 0x04;
inline constexpr int32_t kBitSkinning = 0x08;
inline constexpr int32_t kBitFog = 0x10;
inline constexpr int32_t kBitVsm = 0x20;
inline constexpr int32_t kBitSsr = 0x40;
inline constexpr int32_t kSceneMask =
    kBitDirectional | kBitDynamic |
    kBitShadowReceiver | kBitFog;
inline constexpr int32_t kSkinnedSceneMask =
    kSceneMask | kBitSkinning;
inline constexpr int32_t kUnlitBaseMask = 0;
inline constexpr int32_t kUnlitFogMask = kBitFog;
inline constexpr int32_t kUnlitSkinnedMask =
    kBitFog | kBitSkinning;
inline constexpr const char* kStatusObjectName =
    "shader_variant_warmup_gate_status";
inline constexpr const char* kStatusKey =
    "shell.render.shader_variant_warmup_gate_status";
inline constexpr const char* kNonGlesKey =
    "shader_warmup_non_gles_backend";
inline constexpr const char* kRealGlesKey =
    "shader_warmup_real_gles";
inline constexpr const char* kSoftwareGlesKey =
    "shader_warmup_software_gles_lazy";
inline constexpr const char* kDestroyedKey =
    "shader_warmup_destroyed";

using Backend = softshadow::Backend;
enum class Reason : int {
  kNonGlesBackend = 0, kRealGles = 1,
  kSoftwareGles = 2, kDestroyed = 3
};

/* D-C782-1: same support shape as c774. */
inline bool shaderVariantWarmupSupported(
    Backend backend, const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  return softshadow::shadowsSupported(backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
}

inline Reason reasonFor(bool destroyed, Backend backend,
    const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  if (destroyed) return Reason::kDestroyed;
  if (backend == Backend::kOpenGlEs &&
      softshadow::isSoftwareGlRenderer(gpuRenderer,
          buildFingerprint, deviceModel, hardware,
          product))
    return Reason::kSoftwareGles;
  return backend != Backend::kOpenGlEs
      ? Reason::kNonGlesBackend : Reason::kRealGles;
}
inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kNonGlesBackend: return kNonGlesKey;
    case Reason::kRealGles: return kRealGlesKey;
    case Reason::kSoftwareGles:
      return kSoftwareGlesKey;
    case Reason::kDestroyed: return kDestroyedKey;
  }
  return kSoftwareGlesKey;
}

/* D-C782-2: scheduling gate, both sites. */
inline bool mayScheduleWarmup(bool destroyed,
                              bool supported) {
  return !destroyed && supported;
}

/* D-C782-3: exact Android variantMaskFor. */
inline int32_t variantMaskFor(
    const std::string& name, bool ssrEnabled = false,
    bool vsmEnabled = false, bool allowShadows = true,
    bool allowSkinning = true) {
  const int32_t ssrBit = ssrEnabled ? kBitSsr : 0;
  const int32_t vsmBit =
      (vsmEnabled && allowShadows) ? kBitVsm : 0;
  int32_t baseMask;
  if (name == "prim_lit" || name == "prim_lit_mask" ||
      name == "prim_lit_blend")
    baseMask = kSkinnedSceneMask | ssrBit | vsmBit;
  else if (name == "prim_lit_blend_2pass")
    baseMask = kSkinnedSceneMask | ssrBit;
  else if (name == "terrain" ||
           name == "prim_mirror" ||
           name == "water_lit")
    baseMask = kSceneMask | ssrBit | vsmBit;
  else if (name == "prim" || name == "prim_mask" ||
           name == "prim_blend" ||
           name == "prim_blend_2pass" ||
           name == "avatar_silhouette")
    baseMask = kUnlitSkinnedMask;
  else if (name == "sky" || name == "clouds" ||
           name == "stars" || name == "aurora_sky" ||
           name == "god_rays" ||
           name == "underwater" ||
           name == "probe_ggx_prefilter")
    baseMask = kUnlitBaseMask;
  else if (name == "water" ||
           name == "weather_precip" ||
           name == "beacon" || name == "particle" ||
           name == "particle_add" || name == "flat")
    baseMask = kUnlitFogMask;
  else
    baseMask = kSceneMask | ssrBit | vsmBit;
  int32_t filteredMask = baseMask;
  if (!allowShadows)
    filteredMask &= ~(kBitShadowReceiver | kBitVsm);
  if (!allowSkinning)
    filteredMask &= ~kBitSkinning;
  return filteredMask;
}

struct Plan {
  bool supported = false;
  bool scheduleCore = false;
  bool scheduleOptional = false;
  bool lazyOnDrawOnly = true;
  bool effectiveVsm = false;
  int32_t litMask = 0;
  Reason reason = Reason::kSoftwareGles;
  const char* key = kSoftwareGlesKey;
};

inline Plan plan(Backend backend,
                 const std::string& gpuRenderer,
                 bool destroyed = false,
                 bool ssrEnabled = false,
                 bool vsmPicked = false,
                 bool shadowsSupported = true,
                 bool gpuSkinningSupported = true,
                 const std::string& buildFingerprint = "",
                 const std::string& deviceModel = "",
                 const std::string& hardware = "",
                 const std::string& product = "") {
  Plan p;
  p.supported = shaderVariantWarmupSupported(
      backend, gpuRenderer, buildFingerprint,
      deviceModel, hardware, product);
  p.reason = reasonFor(destroyed, backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
  p.scheduleCore =
      mayScheduleWarmup(destroyed, p.supported);
  p.scheduleOptional = p.scheduleCore;
  p.lazyOnDrawOnly = !p.scheduleCore;
  /* Call sites gate vsmEnabled by shadowsSupported. */
  p.effectiveVsm = shadowsSupported && vsmPicked;
  p.litMask = variantMaskFor("prim_lit", ssrEnabled,
      p.effectiveVsm, shadowsSupported,
      gpuSkinningSupported);
  p.key = reasonKey(p.reason);
  return p;
}

inline bool shaderVariantWarmupGateOk782() {
  auto soft = plan(Backend::kOpenGlEs,
                   "Google SwiftShader");
  auto vulkan = plan(Backend::kVulkan, "lavapipe");
  const int32_t neither = variantMaskFor(
      "prim_lit", false, true, false, false);
  return kCycle == 782 && kDecisions == 4 &&
         kVariantFloodFloor == 180 &&
         !soft.supported && !soft.scheduleCore &&
         !soft.scheduleOptional &&
         soft.lazyOnDrawOnly &&
         vulkan.supported && vulkan.scheduleCore &&
         vulkan.scheduleOptional &&
         !vulkan.lazyOnDrawOnly &&
         neither == (kBitDirectional | kBitDynamic |
                     kBitFog) &&
         variantMaskFor("prim", false, false, false,
                        false) == kBitFog &&
         variantMaskFor("sky", true, true, true,
                        true) == 0 &&
         !mayScheduleWarmup(true, true) &&
         !mayScheduleWarmup(false, false) &&
         mayScheduleWarmup(false, true);
}

class Policy {
 public:
  Plan resolve(Backend backend,
               const std::string& gpuRenderer,
               bool destroyed = false) {
    if (tornDown_) {
      Plan p; /* lazy on-draw only */
      return p;
    }
    Plan p = plan(backend, gpuRenderer, destroyed);
    if (p.reason == Reason::kNonGlesBackend)
      ++nonGles_;
    else if (p.reason == Reason::kRealGles)
      ++realGles_;
    else if (p.reason == Reason::kSoftwareGles)
      ++software_;
    else
      ++destroyed_;
    return p;
  }
  int64_t nonGles() const { return nonGles_; }
  int64_t realGles() const { return realGles_; }
  int64_t software() const { return software_; }
  int64_t destroyed() const { return destroyed_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    nonGles_ = realGles_ = software_ = destroyed_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t nonGles_ = 0, realGles_ = 0;
  int64_t software_ = 0, destroyed_ = 0;
};

}  // namespace linkpoint::shaderwarm
