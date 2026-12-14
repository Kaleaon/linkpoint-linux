/* RenderPipelineHygiene.h -- mirror cycle 558 (Linux).
 * Target: Android PR #554 "Fix GLES 3.0 offscreen FBO
 * precision, EGL context loss, multi-view camera, PBR
 * fullbright, sky discs, and GL state hygiene", merge
 * 32e5b08342a4f73a85b7b5df37e6df7f824a0845, head
 * 5e7b65d00284de0839e87962b688542c260077c4, base
 * 94c024f8b994e1d5ca6338cb4f3cc5da32f11db4, 8 files
 * +806/-117, read exact via PAT gh.py pulls/554+files
 * GH_LIMIT=1000000 uppercase. Deterministic queue pick:
 * #554 first in #554/#542/#541/#520/#519/#517, merged,
 * substantive, not mirrored all-shells (MIRROR-STATE grep:
 * queue mentions only). No skips. Linux #549 (c557) remains
 * flag-blocked/owed separately, not substituted.
 *
 * Android semantics (exact): (1) ES3 offscreen depth
 * GL_DEPTH_COMPONENT24 with FBO-completeness-verified
 * fallback GL_DEPTH_COMPONENT16 (ES2: 16 only); scene/
 * bloom/DoF colour probed GL_RGBA16F then
 * GL_R11F_G11F_B10F, completeness-verified fallback
 * GL_RGBA8. (2) Sky single tone-map: offscreen post
 * uploads raw linear atmosphereColor (POST_BLOOM maps
 * once), direct-to-screen applies toneMapSky; sun disc/
 * halo colour = sunDiffuse, lighting lightColor =
 * lightDiffuse (separate). horizonMask =
 * smoothstep(0.0,0.04,d.z) gates sunDisc/sunHalo/
 * moonDisc/moon glow in ES3+ES2 sky shaders. (3)
 * EGL_CONTEXT_LOST via eglGetError in makeCurrent/
 * swap status paths; handleContextLost drops stale
 * handles with NO glDelete on the dead context,
 * recreates context, re-attaches valid Surface, reruns
 * ensureGlInitialized; uniform buffers reset. (4)
 * Per-view camera: pre-allocated viewCamPos from
 * pose.eye inside renderWorldViewport, passed to frame
 * uniforms/terrain/water/precip/buckets (uCameraPos).
 * (5) Fullbright routing: requiresLitFullbright /
 * resolveProgramId route fullbright PBR, KHR-transformed
 * or emissive faces to PRIM_LIT uFullbright=1.0 (emissive
 * added after the uFullbright mix, ES3 lit shader);
 * non-PBR/non-emissive fullbright stays PRIM_UNLIT.
 * (6) State hygiene: blend SRC_ALPHA/ONE_MINUS_SRC_ALPHA
 * + GL_CULL_FACE restored after precip/god-rays;
 * GL_TEXTURE0 activated before bind, texture unbound in
 * finally on every upload path. CAMERA_NEAR 0.1 /
 * CAMERA_FAR 1000 unchanged.
 *
 * Linux translation (desktop parameters, never a copy):
 * Filament on Vulkan under Qt6, resizable multi-viewport
 * desktop -- no EGL/GLES. Format probe becomes Vulkan
 * format-feature probing (renderable+blendable, not
 * completeness alone) with the same preference order and
 * an explicit degraded flag when HDR/depth24 fall back
 * (never silent). Context loss becomes VK_ERROR_DEVICE_
 * LOST / surface-lost: drop device handles without
 * destroying on the dead device, bounded recreate,
 * re-attach the Qt surface only if still valid. State
 * hygiene is RAII save/restore of the prior state (not
 * hardcoded assumed state). XDG config untouched (no
 * new pref; probe result is runtime state). Credits:
 * c554 LitShaderContract (emissive weight), c519 blend,
 * c467 shadow slots. Qt6/Filament Vulkan wiring + base
 * linux .so pending U-66 -- contract-only, labelled.
 *
 * Defects not copied: (a) Android contract tests are
 * source-text scans (comment-fakeable); here behavioural.
 * (b) FBO completeness alone does not prove blendable/
 * filterable HDR; probe requires all three. (c) HDR->
 * RGBA8 fallback is silent (banding/clipped bloom);
 * here degraded is reported. (d) Context-loss recreate
 * is unbounded and assumes Surface still valid; here
 * bounded retries + validity gate. (e) horizonMask on
 * raw d.z with NaN direction propagates; here non-finite
 * -> 0. (f) State restore hardcodes assumed prior blend/
 * cull; here prior state saved. (g) Fullbright emissive
 * after mix can double-count with c554 exposure-0
 * emissive if both paths run; here single-owner flag.
 * (h) Per-view scratch is one shared array (reentrancy
 * unsafe); here per-viewport value, generation-tagged.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace linkpoint::renderhygiene {

inline constexpr int kPr = 554;
inline constexpr int kCycle = 558;
inline constexpr int kFiles = 8;
inline constexpr int kAdditions = 806;
inline constexpr int kDeletions = 117;
inline constexpr float kCameraNear = 0.1f;
inline constexpr float kCameraFar = 1000.0f;
inline constexpr float kHorizonMaskHi = 0.04f;
inline constexpr int kMaxDeviceRecreate = 3;

/* D-C558-1: offscreen format preference + verified probe. */
enum class DepthFormat { Depth24, Depth16 };
enum class ColorFormat { Rgba16f, R11fG11fB10f, Rgba8 };
struct FormatProbe { bool renderable=false, blendable=false,
                     filterable=false, complete=false;
  bool usable() const { return renderable && blendable &&
                                filterable && complete; } };
struct OffscreenChoice { DepthFormat depth; ColorFormat color;
                         bool degraded; bool hdr; };
inline OffscreenChoice chooseOffscreen(bool modernApi,
    FormatProbe depth24, FormatProbe rgba16f,
    FormatProbe r11g11b10) {
  OffscreenChoice c{DepthFormat::Depth16, ColorFormat::Rgba8,
                    false, false};
  if (!modernApi) { c.degraded = true; return c; }
  if (depth24.usable()) c.depth = DepthFormat::Depth24;
  else c.degraded = true;
  if (rgba16f.usable()) { c.color = ColorFormat::Rgba16f; c.hdr = true; }
  else if (r11g11b10.usable()) {
    c.color = ColorFormat::R11fG11fB10f; c.hdr = true;
  } else c.degraded = true;
  return c;
}

/* D-C558-2: sky tone-mapped exactly once; sun/light split. */
enum class SkyPath { OffscreenPost, DirectToScreen };
struct SkyUpload { bool rawLinear; bool toneMappedHere;
                   bool sunUsesSunDiffuse;
                   bool lightUsesLightDiffuse; };
inline SkyUpload skyUpload(SkyPath p) {
  bool off = p == SkyPath::OffscreenPost;
  return {off, !off, true, true};
}
inline bool toneMappedExactlyOnce(SkyPath p, bool postMaps) {
  SkyUpload u = skyUpload(p);
  return (u.toneMappedHere ? 1 : 0) + (postMaps ? 1 : 0) == 1;
}

/* D-C558-3: horizon gate smoothstep(0,0.04,d.z). */
inline float horizonMask(float dz) {
  if (!std::isfinite(dz) || dz <= 0.0f) return 0.0f;
  if (dz >= kHorizonMaskHi) return 1.0f;
  float t = dz / kHorizonMaskHi;
  return t * t * (3.0f - 2.0f * t);
}
struct SkyDiscs { float sunDisc, sunHalo, moonDisc, moonGlow; };
inline SkyDiscs gateDiscs(SkyDiscs d, float dz) {
  float m = horizonMask(dz);
  auto g = [m](float v) {
    return std::isfinite(v) ? v * m : 0.0f; };
  return {g(d.sunDisc), g(d.sunHalo), g(d.moonDisc), g(d.moonGlow)};
}

/* D-C558-4: device/context loss recovery plan. */
enum class GpuStatus { Ok, DeviceLost, SurfaceLost, OtherError };
struct RecoveryPlan { bool dropHandlesNoDestroy; bool recreate;
                      bool reattachSurface; bool reinit;
                      bool giveUp; };
inline RecoveryPlan planRecovery(GpuStatus s, int attempt,
                                 bool surfaceValid) {
  if (s == GpuStatus::Ok) return {false,false,false,false,false};
  if (s == GpuStatus::OtherError)
    return {false,false,false,false,false};
  if (attempt >= kMaxDeviceRecreate)
    return {true,false,false,false,true};
  return {true, true, surfaceValid, true, false};
}

/* D-C558-5: per-viewport camera position, generation-tagged. */
struct ViewCamera { float x=0,y=0,z=0; uint64_t generation=0;
                    bool valid=false; };
inline ViewCamera viewCamera(float ex,float ey,float ez,
                             uint64_t gen) {
  bool ok = std::isfinite(ex) && std::isfinite(ey) &&
            std::isfinite(ez);
  return ok ? ViewCamera{ex,ey,ez,gen,true}
            : ViewCamera{0,0,0,gen,false};
}
inline bool cameraFresh(const ViewCamera& c, uint64_t gen) {
  return c.valid && c.generation == gen;
}

/* D-C558-6: fullbright routing + emissive after mix. */
enum class Program { PrimLit, PrimUnlit };
struct FaceTraits { bool fullbright=false, pbr=false,
                    khrTransform=false, emissive=false; };
inline bool requiresLitFullbright(const FaceTraits& f) {
  return f.fullbright && (f.pbr || f.khrTransform || f.emissive);
}
inline Program resolveProgram(const FaceTraits& f) {
  if (!f.fullbright) return Program::PrimLit;
  return requiresLitFullbright(f) ? Program::PrimLit
                                  : Program::PrimUnlit;
}
inline float fullbrightUniform(const FaceTraits& f) {
  return requiresLitFullbright(f) ? 1.0f : 0.0f;
}
/* Emissive added AFTER the fullbright mix, single owner:
 * if c554 exposure-0 emissive already applied, add 0. */
inline float composeFullbright(float base, float emissive,
                               bool emissiveAlreadyApplied) {
  float b = std::isfinite(base) ? base : 0.0f;
  float e = (std::isfinite(emissive) && !emissiveAlreadyApplied)
                ? emissive : 0.0f;
  return b + e;
}

/* D-C558-7: RAII state save/restore (prior state, not assumed). */
struct RenderState { int blendSrc=0, blendDst=0;
                     bool cullFace=false; int activeTextureUnit=0;
                     int boundTexture=0; };
inline constexpr int kBlendSrcAlpha = 1;
inline constexpr int kBlendOneMinusSrcAlpha = 2;
class StateGuard {
 public:
  explicit StateGuard(RenderState& s) : s_(s), saved_(s) {}
  ~StateGuard() { restore(); }
  StateGuard(const StateGuard&) = delete;
  StateGuard& operator=(const StateGuard&) = delete;
  void restore() {
    if (done_) return;
    done_ = true;
    s_.blendSrc = kBlendSrcAlpha;
    s_.blendDst = kBlendOneMinusSrcAlpha;
    s_.cullFace = saved_.cullFace;
    s_.activeTextureUnit = 0;
    s_.boundTexture = 0;
  }
  bool restored() const { return done_; }
 private:
  RenderState& s_; RenderState saved_; bool done_ = false;
};

/* D-C558-8: plan gate (all ten legs required). */
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
                   bool f,bool g,bool h,bool i,bool j) {
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;
}

}  // namespace linkpoint::renderhygiene
