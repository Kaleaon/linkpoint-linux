/* OffscreenPassGatePolicy — mirror cycle 775.
 * Origin: Android 29484160 "Publish #650:
 * gate offscreen passes off on software
 * OpenGL ES". With post-processing (#646),
 * GPU skinning (#648) and shadow mapping
 * (#649, Linux c774) already gated, the
 * multi-teleport soak still wedged at
 * teleport-cycle-1 on SwiftShader with no
 * logcat for ~117 s. The remaining multi-
 * pass renders were the offscreen passes
 * never gated: the reflections cubemap
 * rebuild with its GPU GGX prefilter
 * (dynamicSkyIbl defaults on, rebuilds on
 * teleport environment change), the local-
 * probe capture, the planar mirror pass,
 * and the custom water RefractionPass --
 * which still ran because shouldRun-
 * RefractionPass was fed the user
 * shadowDetail (2), not the effective
 * gated detail (0), so its analytic-water
 * fallback never engaged. Each is a full
 * extra scene render through the software
 * translator. Android fix, exact:
 * effectiveDynamicSkyIbl = dynamicSkyIbl
 * && postProcessingSupported gates the
 * reflections/GGX rebuild, local-probe
 * capture and ambiance, and environment
 * sync; mono and stereo refraction and
 * the planar mirror require
 * postProcessingSupported; every
 * shadowDetail fed to refraction/mirror
 * policy (moderate-load, shouldRun,
 * shouldRelease) is the effective gated
 * detail. Flat-colour skybox, ambient/
 * directional lighting and analytic water
 * -- the existing dynamicSkyIbl-off /
 * shadowDetail-0 fallbacks -- stand alone
 * on software renderers; Vulkan and real
 * GPUs keep every pass. The soak wedge
 * watchdog / bounded main-thread hop in
 * the same Android commit is test
 * diagnostics, not mirrored. Linux gap:
 * c774 shadow gate only, no effective-
 * DynamicSkyIbl / postProcessingSupported
 * / offscreen-pass policy. Translated to
 * Linux parameters: Qt6 desktop, mouse+
 * keyboard, Filament on Vulkan primary
 * over the base linuxX64/linuxArm64 C
 * ABI; the GLES fallback path is where
 * this gate bites, Vulkan never consults
 * it (Android exact). Renderer/build
 * strings arrive from the shell probe via
 * base; no protocol behaviour invented.
 * Queued next: instancing gate 22b809a7,
 * ground-sit af0bbf05, stale-swimming
 * 11fbea72, PiP l10n 6313d525.
 *
 * D-C775-1 support + effective toggle:
 *   postProcessingSupported iff backend
 *   is not OpenGL ES (Vulkan/other never
 *   consult the classifier, lavapipe-on-
 *   Vulkan included) or the GLES renderer
 *   is not software (c774 classifier exact:
 *   swiftshader/llvmpipe/lavapipe/android
 *   emulator renderer tokens, sdk_gphone/
 *   sdk_slim/emulator64/goldfish/ranchu
 *   build tokens, blank/unknown real).
 *   effectiveDynamicSkyIbl = user toggle
 *   && postProcessingSupported. The user
 *   toggle itself is never rewritten: it
 *   survives for a real GPU.
 * D-C775-2 dynamic-IBL consumers read the
 *   effective toggle, never the raw one:
 *   reflections rebuild + apply-ready
 *   (also power-policy rebuild allowance),
 *   GGX prefilter, local-probe capture
 *   (base policy allowance still required),
 *   local-probe target release when
 *   effective is off, local-probe ambiance
 *   apply (only on an ambiance update),
 *   environment-sync currentDynamicSkyIbl
 *   and stats dynamicSkyIbl both report
 *   the effective value.
 * D-C775-3 refraction + mirror require
 *   postProcessingSupported on top of
 *   their base policy allowance (mono
 *   also viewport size + water visible):
 *   mono refraction, stereo refraction
 *   and planar mirror never run on
 *   software GLES however the base policy
 *   votes. Every shadowDetail fed to
 *   refraction/mirror policy is the c774
 *   effective detail, never the picked
 *   one: moderateLoad = balanced tier ||
 *   effective <= 1, and the detail handed
 *   to shouldRun/shouldRelease is the
 *   effective detail verbatim. Fallbacks
 *   stand alone unsupported: flat-colour
 *   skybox, ambient/directional lighting,
 *   analytic water.
 * D-C775-4 consumer: Qt objectName + KEY
 *   only, reason distinguishes non-GLES
 *   bypass / real-GLES / software-GLES /
 *   user-off; polite AT-SPI announce, no
 *   focus steal, no English literals;
 *   counters per reason; teardown clears
 *   counters and refuses every offscreen
 *   pass (effective off, no refraction/
 *   mirror/probe/reflections) until
 *   re-created -- fail fallback-only,
 *   never fail wedged.
 * Defects not copied: offscreen passes on
 * software GLES; picked shadowDetail fed
 * to refraction/mirror past the c774
 * gate; raw dynamicSkyIbl read by any
 * consumer; Vulkan gated by the GLES
 * classifier; blank/unknown renderer
 * treated as software; user toggle
 * rewritten off; stats/env-sync reporting
 * the raw toggle; English literals.
 */
#pragma once
#include <cstdint>
#include <string>
#include "linkpoint_linux/SoftwareShadowGatePolicy.h"

namespace linkpoint::offscreen {

inline constexpr int kCycle = 775;
inline constexpr int kDecisions = 4;
inline constexpr int kOffscreenPassCount = 5;
inline constexpr const char* kStatusObjectName =
    "offscreen_pass_gate_status";
inline constexpr const char* kStatusKey =
    "shell.render.offscreen_pass_gate_status";
inline constexpr const char* kNonGlesKey =
    "offscreen_pass_non_gles_backend";
inline constexpr const char* kRealGlesKey =
    "offscreen_pass_real_gles";
inline constexpr const char* kSoftwareGlesKey =
    "offscreen_pass_software_gles_off";
inline constexpr const char* kUserOffKey =
    "offscreen_pass_user_ibl_off";

using Backend = softshadow::Backend;
enum class Reason : int {
  kNonGlesBackend = 0, kRealGles = 1,
  kSoftwareGles = 2, kUserOff = 3
};

/* D-C775-1: same support shape as c774. */
inline bool postProcessingSupported(
    Backend backend, const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  return softshadow::shadowsSupported(backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
}

inline bool effectiveDynamicSkyIbl(bool userToggle,
                                   bool supported) {
  return userToggle && supported;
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

/* D-C775-2: effective-toggle consumers. */
inline bool applyReadyReflections(bool effective,
                                  bool powerAllows) {
  return effective && powerAllows;
}
inline bool allowLocalProbe(bool effective,
                            bool baseAllows) {
  return effective && baseAllows;
}
inline bool releaseLocalProbeTargets(bool effective,
                                     bool baseRelease) {
  return !effective || baseRelease;
}
inline bool applyLocalProbeAmbiance(bool updated,
                                    bool effective) {
  return updated && effective;
}

/* D-C775-3: refraction/mirror + effective detail. */
inline bool moderateLoad(bool balancedTier,
                         int32_t effectiveDetail) {
  return balancedTier || effectiveDetail <= 1;
}
inline int32_t refractionShadowDetail(
    int32_t pickedDetail, bool shadowsSupported) {
  return softshadow::resolveEffectiveShadowDetail(
      pickedDetail, shadowsSupported);
}
inline bool runMonoRefraction(bool supported,
                              bool baseAllows,
                              bool hasViewport,
                              bool waterVisible) {
  return supported && baseAllows && hasViewport &&
         waterVisible;
}
inline bool runStereoRefraction(bool supported,
                                bool baseAllows) {
  return supported && baseAllows;
}
inline bool runPlanarMirror(bool supported,
                            bool baseAllows) {
  return supported && baseAllows;
}

struct Plan {
  bool supported = false;
  bool effectiveIbl = false;
  bool reflectionsRebuild = false;
  bool ggxPrefilter = false;
  bool localProbeCapture = false;
  bool releaseLocalProbe = true;
  bool localProbeAmbiance = false;
  bool envSyncIbl = false;
  bool statsIbl = false;
  bool monoRefraction = false;
  bool stereoRefraction = false;
  bool planarMirror = false;
  int32_t refractionDetail = 0;
  bool moderate = true;
  bool flatSkybox = true;
  bool ambientLighting = true;
  bool analyticWater = true;
  Reason reason = Reason::kSoftwareGles;
  const char* key = kSoftwareGlesKey;
};

inline Plan plan(Backend backend,
                 const std::string& gpuRenderer,
                 bool userToggle,
                 int32_t pickedShadowDetail,
                 bool powerAllowsRebuilds = true,
                 bool localProbeBaseAllows = true,
                 bool localProbeBaseRelease = false,
                 bool ambianceUpdated = false,
                 bool refractionBaseAllows = true,
                 bool hasViewport = true,
                 bool waterVisible = true,
                 bool planarBaseAllows = true,
                 bool balancedTier = false,
                 const std::string& buildFingerprint = "",
                 const std::string& deviceModel = "",
                 const std::string& hardware = "",
                 const std::string& product = "") {
  Plan p;
  p.supported = postProcessingSupported(backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
  p.reason = reasonFor(userToggle, backend,
      gpuRenderer, buildFingerprint, deviceModel,
      hardware, product);
  p.effectiveIbl =
      effectiveDynamicSkyIbl(userToggle, p.supported);
  p.reflectionsRebuild = applyReadyReflections(
      p.effectiveIbl, powerAllowsRebuilds);
  p.ggxPrefilter = p.reflectionsRebuild;
  p.localProbeCapture =
      allowLocalProbe(p.effectiveIbl,
                      localProbeBaseAllows);
  p.releaseLocalProbe = releaseLocalProbeTargets(
      p.effectiveIbl, localProbeBaseRelease);
  p.localProbeAmbiance = applyLocalProbeAmbiance(
      ambianceUpdated, p.effectiveIbl);
  p.envSyncIbl = p.effectiveIbl;
  p.statsIbl = p.effectiveIbl;
  p.monoRefraction = runMonoRefraction(p.supported,
      refractionBaseAllows, hasViewport, waterVisible);
  p.stereoRefraction = runStereoRefraction(
      p.supported, refractionBaseAllows);
  p.planarMirror =
      runPlanarMirror(p.supported, planarBaseAllows);
  /* Shadow support shares the classifier (c774). */
  p.refractionDetail = refractionShadowDetail(
      pickedShadowDetail, p.supported);
  p.moderate = moderateLoad(balancedTier,
                            p.refractionDetail);
  p.key = reasonKey(p.reason);
  return p;
}

inline bool offscreenPassGateOk775() {
  auto soft = plan(Backend::kOpenGlEs,
                   "Google SwiftShader", true, 2);
  auto vulkan = plan(Backend::kVulkan, "lavapipe",
                     true, 2);
  return kCycle == 775 && kDecisions == 4 &&
         !soft.supported && !soft.effectiveIbl &&
         !soft.reflectionsRebuild &&
         !soft.localProbeCapture &&
         !soft.monoRefraction &&
         !soft.stereoRefraction &&
         !soft.planarMirror &&
         soft.refractionDetail == 0 &&
         soft.analyticWater &&
         vulkan.supported && vulkan.effectiveIbl &&
         vulkan.monoRefraction &&
         vulkan.planarMirror &&
         vulkan.refractionDetail == 2 &&
         effectiveDynamicSkyIbl(true, true) &&
         !effectiveDynamicSkyIbl(true, false) &&
         !effectiveDynamicSkyIbl(false, true);
}

class Policy {
 public:
  Plan resolve(Backend backend,
               const std::string& gpuRenderer,
               bool userToggle,
               int32_t pickedShadowDetail) {
    if (tornDown_) {
      Plan p; /* fail fallback-only */
      return p;
    }
    Plan p = plan(backend, gpuRenderer, userToggle,
                  pickedShadowDetail);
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

}  // namespace linkpoint::offscreen
