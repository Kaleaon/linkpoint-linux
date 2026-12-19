/* GpuMipmapGatePolicy — c786.
 * Origin: Android f664833e "Gate software
 * GLES GPU mipmaps and avoid
 * nDestroySwapChain wedge on flush
 * timeout" (newest genuine in
 * 709373c2..45c37a6b; cubemap GGX
 * 526f6474, null-capability poisoning
 * 30bf10fb/91fa4cf4, MCP clipboard l10n
 * cb329cc4/6d34010d queued; Apple
 * splits platform). Android exact:
 * isGpuMipmapGenerationSupportedOnOpen-
 * GlEs delegates to the same software-
 * GLES classifier as c774; WorldRenderer
 * resolves gpuMipmapGenerationSupported
 * once at construction (non-GLES never
 * consults it) and passes
 * allowGpuMipmapGeneration into
 * GpuTextures, where supportsSrgb8A8-/
 * Rgb565/Rgba8Mipmaps each become
 * resolveGpuMipmapSupport(allow,
 * probeFormatMipmappable(format)) =
 * allow && probe. Software GLES stalls/
 * wedges Filament's backend thread on
 * glGenerateMipmap(GL_TEXTURE_2D_ARRAY)
 * for SRGB8_A8 terrain detail arrays
 * (and heavy uncompressed chains) in
 * multi-teleport soaks; gated off,
 * uncompressed 2D and 2D-array textures
 * clamp to levels=1 without invoking
 * Texture.generateMipmaps, while pre-
 * generated CPU chains for compressed
 * textures are kept. Vulkan and real
 * GLES GPUs keep full GPU generation.
 * Linux gap grep-verified: c508 mip
 * upload plan has no software gate.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, Filament
 * Vulkan primary over base linuxX64/
 * linuxArm64 C ABI; GLES fallback is
 * where the gate bites. The flush-
 * timeout swapchain wedge half is
 * Android surface lifecycle — not
 * mirrored (no Linux contract).
 *
 * D-C786-1 support: gpuMipmapGeneration-
 *   Supported shares the c774 classifier
 *   shape: non-GLES (Vulkan lavapipe
 *   included) never consults it, software
 *   GLES unsupported, blank/unknown real.
 *   Resolved once at construction.
 * D-C786-2 format resolution: each of
 *   SRGB8_A8 / RGB565 / RGBA8 support =
 *   allow && formatMipmappable probe;
 *   a failed probe is false, never
 *   assumed; gate off overrides a true
 *   probe for every format identically.
 * D-C786-3 upload plan: uncompressed
 *   2D / 2D-array levels = full chain
 *   iff resolved support, else clamped
 *   to 1; generateGpuMipmaps and
 *   GEN_MIPMAPPABLE usage iff levels>1
 *   via GPU generation. Compressed
 *   textures keep their CPU chain levels
 *   verbatim under the gate and never
 *   generateMipmaps (c508). Invalid
 *   dims / chain refuse, never coerce.
 * D-C786-4 consumer: Qt objectName + KEY
 *   only, reason non-GLES/real/software/
 *   format-not-mipmappable (software
 *   outranks probe); polite AT-SPI, no
 *   focus steal, no English literals;
 *   counters per reason; teardown
 *   clears counters and refuses GPU
 *   generation (levels=1) until
 *   re-created.
 * Defects not copied: generateMipmaps
 * on software GLES; probe trusted past
 * gate; compressed CPU chain stripped
 * by gate; Vulkan gated; blank=
 * software; GEN_MIPMAPPABLE at levels
 * 1; English literals.
 */
#pragma once
#include <cstdint>
#include <string>
#include "linkpoint_linux/SoftwareShadowGatePolicy.h"

namespace linkpoint::gpumip {

inline constexpr int kCycle = 786;
inline constexpr int kDecisions = 4;
inline constexpr int kFormatCount = 3;
inline constexpr const char* kStatusObjectName =
    "gpu_mipmap_gate_status";
inline constexpr const char* kStatusKey =
    "shell.render.gpu_mipmap_gate_status";
inline constexpr const char* kNonGlesKey =
    "gpu_mipmap_non_gles_backend";
inline constexpr const char* kRealGlesKey =
    "gpu_mipmap_real_gles";
inline constexpr const char* kSoftwareGlesKey =
    "gpu_mipmap_software_gles_single_level";
inline constexpr const char* kNotMipmappableKey =
    "gpu_mipmap_format_not_mipmappable";

using Backend = softshadow::Backend;
enum class Reason : int {
  kNonGlesBackend = 0, kRealGles = 1,
  kSoftwareGles = 2, kNotMipmappable = 3
};
enum class Format : int {
  kSrgb8A8 = 0, kRgb565 = 1, kRgba8 = 2
};

/* D-C786-1: same support shape as c774. */
inline bool gpuMipmapGenerationSupported(
    Backend backend, const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  return softshadow::shadowsSupported(backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
}

/* D-C786-2: exact Android resolution. */
inline bool resolveGpuMipmapSupport(
    bool allowGpuMipmapGeneration,
    bool formatMipmappable) {
  return allowGpuMipmapGeneration &&
         formatMipmappable;
}

inline Reason reasonFor(bool allow,
                        bool formatMipmappable,
                        Backend backend,
                        const std::string& gpuRenderer,
                        const std::string& fp = "",
                        const std::string& model = "",
                        const std::string& hw = "",
                        const std::string& product = "") {
  if (!allow) return Reason::kSoftwareGles;
  if (!formatMipmappable)
    return Reason::kNotMipmappable;
  (void)gpuRenderer; (void)fp; (void)model;
  (void)hw; (void)product;
  return backend != Backend::kOpenGlEs
      ? Reason::kNonGlesBackend : Reason::kRealGles;
}
inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kNonGlesBackend: return kNonGlesKey;
    case Reason::kRealGles: return kRealGlesKey;
    case Reason::kSoftwareGles:
      return kSoftwareGlesKey;
    case Reason::kNotMipmappable:
      return kNotMipmappableKey;
  }
  return kSoftwareGlesKey;
}

/* Full chain: floor(log2(max(w,h))) + 1. */
inline int fullChainLevels(int w, int h) {
  if (w <= 0 || h <= 0) return 0;
  int m = w > h ? w : h, levels = 1;
  while (m > 1) { m >>= 1; ++levels; }
  return levels;
}

struct Plan {
  bool valid = false;
  bool supported = false;
  int levels = 1;
  bool generateGpuMipmaps = false;
  bool genMipmappableUsage = false;
  Reason reason = Reason::kSoftwareGles;
  const char* key = kSoftwareGlesKey;
};

/* D-C786-3: uncompressed 2D / 2D-array. */
inline Plan planUncompressed(
    Backend backend, const std::string& gpuRenderer,
    bool formatMipmappable, int w, int h,
    bool arrayTexture = false,
    const std::string& fp = "",
    const std::string& model = "",
    const std::string& hw = "",
    const std::string& product = "") {
  Plan p;
  const int chain = fullChainLevels(w, h);
  if (chain == 0) return p;
  (void)arrayTexture; /* gate bites identically */
  const bool allow = gpuMipmapGenerationSupported(
      backend, gpuRenderer, fp, model, hw, product);
  p.valid = true;
  p.supported =
      resolveGpuMipmapSupport(allow, formatMipmappable);
  p.levels = p.supported ? chain : 1;
  p.generateGpuMipmaps = p.supported && p.levels > 1;
  p.genMipmappableUsage = p.generateGpuMipmaps;
  p.reason = reasonFor(allow, formatMipmappable,
                       backend, gpuRenderer);
  p.key = reasonKey(p.reason);
  return p;
}

/* D-C786-3: compressed CPU chain kept verbatim. */
inline Plan planCompressed(
    Backend backend, const std::string& gpuRenderer,
    int cpuChainLevels) {
  Plan p;
  if (cpuChainLevels <= 0) return p;
  p.valid = true;
  p.supported = gpuMipmapGenerationSupported(
      backend, gpuRenderer);
  p.levels = cpuChainLevels;
  p.generateGpuMipmaps = false;
  p.genMipmappableUsage = false;
  p.reason = reasonFor(p.supported, true, backend,
                       gpuRenderer);
  p.key = reasonKey(p.reason);
  return p;
}

inline bool gpuMipmapGateOk786() {
  auto soft = planUncompressed(
      Backend::kOpenGlEs, "Google SwiftShader",
      true, 512, 512, true);
  auto vulkan = planUncompressed(
      Backend::kVulkan, "lavapipe", true, 512, 256);
  auto comp = planCompressed(
      Backend::kOpenGlEs, "llvmpipe", 10);
  return kCycle == 786 && kDecisions == 4 &&
         kFormatCount == 3 &&
         soft.valid && !soft.supported &&
         soft.levels == 1 &&
         !soft.generateGpuMipmaps &&
         !soft.genMipmappableUsage &&
         vulkan.supported && vulkan.levels == 10 &&
         vulkan.generateGpuMipmaps &&
         comp.valid && comp.levels == 10 &&
         !comp.generateGpuMipmaps &&
         !resolveGpuMipmapSupport(false, true) &&
         !resolveGpuMipmapSupport(true, false) &&
         resolveGpuMipmapSupport(true, true) &&
         fullChainLevels(1, 1) == 1 &&
         fullChainLevels(0, 8) == 0;
}

class Policy {
 public:
  Plan resolveUncompressed(
      Backend backend, const std::string& gpuRenderer,
      bool formatMipmappable, int w, int h,
      bool arrayTexture = false) {
    if (tornDown_) {
      Plan p; /* single level, no generation */
      p.valid = fullChainLevels(w, h) > 0;
      return p;
    }
    Plan p = planUncompressed(backend, gpuRenderer,
        formatMipmappable, w, h, arrayTexture);
    if (p.valid) {
      if (p.reason == Reason::kNonGlesBackend)
        ++nonGles_;
      else if (p.reason == Reason::kRealGles)
        ++realGles_;
      else if (p.reason == Reason::kSoftwareGles)
        ++software_;
      else
        ++notMipmappable_;
    }
    return p;
  }
  int64_t nonGles() const { return nonGles_; }
  int64_t realGles() const { return realGles_; }
  int64_t software() const { return software_; }
  int64_t notMipmappable() const {
    return notMipmappable_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    nonGles_ = realGles_ = software_ =
        notMipmappable_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t nonGles_ = 0, realGles_ = 0;
  int64_t software_ = 0, notMipmappable_ = 0;
};

}  // namespace linkpoint::gpumip
