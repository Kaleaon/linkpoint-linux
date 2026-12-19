/* SoftwareShadowGatePolicy — mirror cycle 774.
 * Origin: Android b0a1c1b5 "Publish #649:
 * gate Filament shadow mapping off on
 * software OpenGL ES". With post-processing
 * (#646) and GPU skinning (#648) already
 * gated off, the multi-teleport soak hung
 * at teleport-cycle-3 on SwiftShader with
 * no logcat for 114 s: shadow mapping was
 * the remaining multi-pass feature (default
 * detail 2 = 3-cascade CSM, 1536-class maps,
 * screen-space contact shadows, spot maps
 * at detail >= 2, projector pass), every
 * caster drawn into each cascade through
 * Filament's built-in depth material and
 * every lit material carrying the shadow-
 * sampling variant, re-compiled as the
 * frame governor stepped down. Android:
 * RenderBackendProbe.isShadowsSupported-
 * OnOpenGlEs delegates to the FXAA software
 * classifier; WorldRenderer resolves
 * shadowsSupported once at construction
 * (non-GLES always supported), derives
 * effectiveShadowDetail (0 unsupported,
 * picked verbatim supported), view
 * shadowing from the effective detail,
 * shadow type pinned PCF, spot detail from
 * the effective detail, and no renderable
 * casts or receives shadows unsupported.
 * Linux gap: c467 shadow gate (ES3-class +
 * detail>=1 + !powerSaver) has no software-
 * renderer classifier, no effective-detail
 * hard-off, and cast/receive ungated by
 * renderer. Translated to Linux parameters:
 * Qt6 desktop, mouse+keyboard, Filament on
 * Vulkan primary over the base linuxX64/
 * linuxArm64 C ABI; the GLES fallback path
 * is where this gate bites, Vulkan never
 * consults it (Android exact). Renderer /
 * build-identity strings arrive from the
 * shell probe via base; no protocol
 * behaviour invented. Queued next: ground-
 * sit teleport queue af0bbf05, stale-
 * swimming 11fbea72, PiP l10n 6313d525.
 *
 * D-C774-1 classifier exact (Android
 *   SOFTWARE_GL_RENDERER_TOKENS +
 *   EMULATOR_BUILD_TOKENS): software iff
 *   lowercased GL_RENDERER contains
 *   swiftshader / llvmpipe / lavapipe /
 *   "android emulator", or lowercased build
 *   identity (fingerprint+model+hardware+
 *   product, space-joined) contains
 *   sdk_gphone / sdk_slim / emulator64 /
 *   goldfish / ranchu. Case-insensitive
 *   substring, never equality; unknown or
 *   blank inputs are NOT software, so real
 *   GPUs keep shadows. Renderer tokens are
 *   read only from the renderer string and
 *   build tokens only from build identity:
 *   a model named "swiftshader" alone does
 *   not trip it, nor a renderer "ranchu".
 * D-C774-2 support + effective detail:
 *   shadowsSupported iff backend is not
 *   OpenGL ES (Vulkan/other never consult
 *   the classifier, lavapipe-on-Vulkan
 *   included) or the GLES renderer is not
 *   software. Resolved once at construction
 *   in the shell. resolveEffectiveShadow-
 *   Detail(picked, supported) = picked
 *   verbatim when supported (0 stays 0, 2
 *   and 3 pass through, Android test pins),
 *   else 0 whatever was picked. The picked
 *   detail itself is never rewritten: the
 *   user's setting survives for a real GPU.
 * D-C774-3 every shadow consumer reads the
 *   gate, none reads the picked detail:
 *   view shadowing iff effective detail
 *   >= 1 (c467 sunShadowsEnabled); shadow
 *   type pinned PCF, never PCSS; spot
 *   detail 0 when budget disallows spot
 *   shadows / GPU overloaded / battery
 *   saver, else the effective detail (so
 *   software GLES spot = 0 too); cast iff
 *   supported + not HUD + wanted; receive
 *   iff supported + not HUD (split/blend
 *   receive iff supported). Unsupported
 *   therefore compiles no depth or shadow-
 *   sampling variant and rasterizes no
 *   cascade/contact/spot/projector pass;
 *   the scene renders unshadowed, never
 *   half-shadowed. HUD prims never cast or
 *   receive on any renderer.
 * D-C774-4 consumer: Qt objectName + KEY
 *   only, reason distinguishes non-GLES
 *   bypass / real-GLES / software-GLES;
 *   polite AT-SPI announce, no focus steal,
 *   no English literals; counters per
 *   reason; teardown clears counters and
 *   refuses shadows (unsupported, effective
 *   0, no cast/receive) until re-created —
 *   fail unshadowed, never fail wedged.
 * Defects not copied: shadows left on
 * software GLES; picked detail read by any
 * consumer past the gate; Vulkan gated by
 * the GLES classifier; blank/unknown
 * renderer treated as software; cast or
 * receive surviving unsupported; HUD
 * casting/receiving; PCSS on software;
 * user setting rewritten to 0; English
 * literals.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::softshadow {

inline constexpr int kCycle = 774;
inline constexpr int kDecisions = 4;
inline constexpr int kDefaultShadowDetail = 2;
inline constexpr int kRendererTokenCount = 4;
inline constexpr int kBuildTokenCount = 5;
inline constexpr const char* kRendererTokens[] = {
    "swiftshader", "llvmpipe", "lavapipe",
    "android emulator"};
inline constexpr const char* kBuildTokens[] = {
    "sdk_gphone", "sdk_slim", "emulator64",
    "goldfish", "ranchu"};
inline constexpr const char* kStatusObjectName =
    "software_shadow_gate_status";
inline constexpr const char* kStatusKey =
    "shell.render.software_shadow_gate_status";
inline constexpr const char* kNonGlesKey =
    "software_shadow_non_gles_backend";
inline constexpr const char* kRealGlesKey =
    "software_shadow_real_gles";
inline constexpr const char* kSoftwareGlesKey =
    "software_shadow_software_gles_off";

enum class Backend : int {
  kVulkan = 0, kOpenGlEs = 1, kOther = 2
};
enum class Reason : int {
  kNonGlesBackend = 0, kRealGles = 1,
  kSoftwareGles = 2
};

inline std::string lower(const std::string& s) {
  std::string r = s;
  for (char& c : r)
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
  return r;
}

/* D-C774-1: Android classifier, exact tokens. */
inline bool isSoftwareGlRenderer(
    const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  const std::string renderer = lower(gpuRenderer);
  for (const char* t : kRendererTokens)
    if (renderer.find(t) != std::string::npos)
      return true;
  const std::string identity = lower(
      buildFingerprint + " " + deviceModel + " " +
      hardware + " " + product);
  for (const char* t : kBuildTokens)
    if (identity.find(t) != std::string::npos)
      return true;
  return false;
}

/* D-C774-2: non-GLES never consults the gate. */
inline bool shadowsSupported(
    Backend backend, const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  if (backend != Backend::kOpenGlEs) return true;
  return !isSoftwareGlRenderer(gpuRenderer,
      buildFingerprint, deviceModel, hardware,
      product);
}

inline Reason reasonFor(
    Backend backend, const std::string& gpuRenderer,
    const std::string& buildFingerprint = "",
    const std::string& deviceModel = "",
    const std::string& hardware = "",
    const std::string& product = "") {
  if (backend != Backend::kOpenGlEs)
    return Reason::kNonGlesBackend;
  return isSoftwareGlRenderer(gpuRenderer,
             buildFingerprint, deviceModel,
             hardware, product)
      ? Reason::kSoftwareGles
      : Reason::kRealGles;
}

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kNonGlesBackend: return kNonGlesKey;
    case Reason::kRealGles: return kRealGlesKey;
    case Reason::kSoftwareGles:
      return kSoftwareGlesKey;
  }
  return kSoftwareGlesKey;
}

inline int32_t resolveEffectiveShadowDetail(
    int32_t picked, bool supported) {
  return supported ? picked : 0;
}

inline bool sunShadowsEnabled(int32_t effective) {
  return effective >= 1; /* c467 exact */
}

/* D-C774-3: spot detail from effective detail. */
inline int32_t spotShadowDetail(
    int32_t picked, bool supported,
    bool budgetAllowsSpot, bool gpuOverloaded,
    bool batterySaver) {
  if (!budgetAllowsSpot || gpuOverloaded ||
      batterySaver)
    return 0;
  return resolveEffectiveShadowDetail(picked,
                                      supported);
}

inline bool castShadows(bool supported, bool hud,
                        bool wanted) {
  return supported && !hud && wanted;
}
inline bool receiveShadows(bool supported,
                           bool hud) {
  return supported && !hud;
}
inline bool receiveShadowsSplit(bool supported) {
  return supported;
}

struct Plan {
  bool supported = false;
  int32_t effectiveDetail = 0;
  bool viewShadowing = false;
  bool shadowTypePcf = true; /* never PCSS */
  int32_t spotDetail = 0;
  bool cast = false;
  bool receive = false;
  Reason reason = Reason::kSoftwareGles;
  const char* key = kSoftwareGlesKey;
};

inline Plan plan(Backend backend,
                 const std::string& gpuRenderer,
                 int32_t pickedDetail, bool hud,
                 bool castWanted,
                 bool budgetAllowsSpot = true,
                 bool gpuOverloaded = false,
                 bool batterySaver = false,
                 const std::string& buildFingerprint = "",
                 const std::string& deviceModel = "",
                 const std::string& hardware = "",
                 const std::string& product = "") {
  Plan p;
  p.reason = reasonFor(backend, gpuRenderer,
      buildFingerprint, deviceModel, hardware,
      product);
  p.supported = p.reason != Reason::kSoftwareGles;
  p.effectiveDetail = resolveEffectiveShadowDetail(
      pickedDetail, p.supported);
  p.viewShadowing =
      sunShadowsEnabled(p.effectiveDetail);
  p.spotDetail = spotShadowDetail(pickedDetail,
      p.supported, budgetAllowsSpot, gpuOverloaded,
      batterySaver);
  p.cast = castShadows(p.supported, hud, castWanted);
  p.receive = receiveShadows(p.supported, hud);
  p.key = reasonKey(p.reason);
  return p;
}

inline bool softwareShadowGateOk774() {
  return kCycle == 774 && kDecisions == 4 &&
         resolveEffectiveShadowDetail(2, false) == 0 &&
         resolveEffectiveShadowDetail(3, false) == 0 &&
         resolveEffectiveShadowDetail(2, true) == 2 &&
         resolveEffectiveShadowDetail(0, true) == 0 &&
         shadowsSupported(Backend::kVulkan,
                          "lavapipe") &&
         !shadowsSupported(Backend::kOpenGlEs,
             "Android Emulator OpenGL ES Translator "
             "(Google SwiftShader)") &&
         shadowsSupported(Backend::kOpenGlEs, "");
}

class Policy {
 public:
  Plan resolve(Backend backend,
               const std::string& gpuRenderer,
               int32_t pickedDetail, bool hud,
               bool castWanted) {
    if (tornDown_) {
      Plan p; /* fail unshadowed */
      return p;
    }
    Plan p = plan(backend, gpuRenderer,
                  pickedDetail, hud, castWanted);
    if (p.reason == Reason::kNonGlesBackend)
      ++nonGles_;
    else if (p.reason == Reason::kRealGles)
      ++realGles_;
    else
      ++software_;
    return p;
  }
  int64_t nonGles() const { return nonGles_; }
  int64_t realGles() const { return realGles_; }
  int64_t software() const { return software_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    nonGles_ = realGles_ = software_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t nonGles_ = 0, realGles_ = 0;
  int64_t software_ = 0;
};

}  // namespace linkpoint::softshadow
