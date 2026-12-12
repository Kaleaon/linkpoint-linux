/* Mirror cycle 467: PR #121 glTF 2.0 PBR + Sun/Moon PCF
 * shadows (Android GLES). Qt-free exact contract,
 * translated to Linux desktop parameters. Android origin:
 * merge 08aa6ce93ec6a4066e2900e8476d6347047603fb, feature
 * 738da60bec156a6c8f8e36a5c28d9eff4d0ab29c, 8 files
 * +1100/-77, read exact via PAT. Credits cycle-466 Linux
 * material freshness (desktop-Vulkan .filamat, canonical
 * materials/) — PBR params below feed those materials;
 * no GLES GLSL is copied into this shell.
 *
 * D-C467-1: backend translation. Android GLES 3.0 gets a
 * SINGLE-map PCF Sun/Moon shadow + glTF PBR in-shader;
 * Android Filament keeps "4-cascade PCF directional
 * Sun/Moon shadow maps" + projectors. Linux desktop
 * (mouse+keyboard, multi-window, Filament Vulkan) is the
 * Filament row: 4 cascades + spot projectors enabled,
 * PBR via Filament material parameters (c466 desktop
 * .filamat), never a hand-rolled GLES shader port. The
 * single-map numbers below are the fallback contract if
 * a GLES-class backend is ever selected, labelled so.
 * D-C467-2: per-face glTF resolution exact: materialIds
 * (NULL_ID skipped) + scene overrides -> ResolvedPbr;
 * materialFetcher wired in both probe paths, peekMaterial
 * into predictive preload (was { null }); pending fetch
 * (peek null + no failure) marks pending textures;
 * diagnostics report pbrAlphaMode (was null). 4 slots:
 * base color / normal / ORM / emissive, avatar-appearance
 * resolved, jelly faces load no slot textures and zero
 * emissive. Defaults: metallic 0, roughness 0.85,
 * emissive 0, doubleSided false, tex ids 0.
 * D-C467-3: alpha exact: baseColor multiplies face rgba,
 * alpha = clamp(rawAlpha * baseColor.a, 0, 1); OPAQUE ->
 * not transparent, cutoff 0, effective alpha forced 1;
 * MASK -> not transparent, cutoff = alphaCutoff; BLEND ->
 * transparent, cutoff 0. Non-PBR path unchanged (BoM mask
 * cutoff 0.5). Cull: opaque pass culls unless doubleSided;
 * transparent pass never culls; shadow pass culls unless
 * doubleSided, terrain never culls. Back-face normal flip
 * (gl_FrontFacing) on lit PBR.
 * D-C467-4: PBR shading params exact (values, not GLSL):
 * ORM r=occlusion g=roughness b=metallic, each multiplied
 * by its factor; roughness clamp [0.04,1], metallic
 * [0,1]; F0 = mix(0.04, albedo, metallic); GGX a=r^2,
 * a2=max(a*a,1e-4), D=a2/max(pi*denom^2,1e-4),
 * k=(r+1)^2/8, spec=(D*G*F)/max(4*NdotV*NdotL,0.001),
 * kD=(1-F)*(1-metallic); direct radiance x2.2 (sun scaled
 * by shadow, points by att*2.2, att=(1-d/radius)^2);
 * env: ambEnv=ambient*mix(0.68,1.18,hemi)*ao,
 * Fenv=F0+(max(1-r,F0)-F0)*(1-ndv)^5,
 * envSpec=Fenv*mix(ambient,fog,0.45)*(1-0.7r)*ao;
 * sRGB->linear piecewise (0.04045 / 12.92 / 0.055/1.055
 * ^2.4), out gamma 1/2.2. KHR_texture_transform per slot:
 * uv' = R(rot)*(uv*scale)+offset, identity (0,0,1,1)/
 * rot (1,0) when absent. Derivative cotangent frame
 * (dFdx/dFdy) keeps 32 B static / 64 B rigged strides.
 * D-C467-5: shadow map exact: gate = ES3-class backend
 * AND sunShadowsEnabled(detail>=1) AND !powerSaver
 * (Android batterySaver; desktop flag default off) AND
 * depth program present AND light len>=1e-4 AND
 * dirZ>0.03. Size: baseDim=clamp(max(vw,vh),512,2048),
 * target=clamp(blurHappySize(baseDim,scale),256,2048),
 * blurHappySize(x,s)=((int)(x*s+16)) & ~15. Ortho
 * halfExtent 48 m, lightDist 96, near 2, far 240,
 * up=(0,1,0) iff |dirZ|>0.96 else (0,0,1), light-view
 * translation snapped to texelWorld=96/size. Depth
 * DEPTH_COMPONENT24, fallback 16 on GL error; NEAREST,
 * CLAMP_TO_EDGE, compare NONE; depth-only FBO, clear 1,
 * polygon offset (2,4), LESS, color mask off; terrain +
 * opaque static/rigged once per frame before scene/post/
 * stereo; resources freed in destroy(). Desktop tier:
 * same size formula per cascade map (Filament CSM),
 * detail 2 adds projectors (Filament row only).
 * D-C467-6: PCF exact: 4 taps at (+-0.5t,+-0.5t),
 * t=1/size (0.001 if size 0), bias=max(B*(1-ndl),0.35B),
 * B=0.0025, strength 0.68, edge fade
 * 1-smoothstep(0.85,1,max(|x-.5|,|y-.5|)*2),
 * factor=mix(1,lit/4,0.68*fade); outside [0,1]^3 or
 * disabled -> 1. Units: base 0 normal 1 MR 2 emissive 3
 * shadow 4 (prim/rigged) / 5 (terrain). Programs 10->12
 * (+SHADOW_DEPTH aPosition, +SHADOW_RIGGED
 * aPosition/aJoints/aWeights, skin joints clamp
 * aJoints+0.5, wSum>1e-5 else identity). ES2 fallback:
 * base color + emissiveFactor + unshadowed Blinn-Phong
 * (spec pow48*(0.16+0.12ndl), rim pow3*0.11), no dFdx,
 * no shadow sampler. Capability gating exact below.
 * Base untouched (U-67). */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
namespace linkpoint::pbrshadow {
inline constexpr int32_t kFiles = 8;
inline constexpr int32_t kAdditions = 1100;
inline constexpr int32_t kDeletions = 77;
inline constexpr int32_t kProgramsBefore = 10;
inline constexpr int32_t kProgramsAfter = 12;
inline constexpr int32_t kSlots = 4;
inline constexpr int32_t kPcfTaps = 4;
inline constexpr int32_t kCascadesFilament = 4;
inline constexpr int32_t kCascadesGles = 1;
inline constexpr int32_t kStaticStride = 32;
inline constexpr int32_t kRiggedStride = 64;
inline constexpr float kDefaultMetallic = 0.0f;
inline constexpr float kDefaultRoughness = 0.85f;
inline constexpr float kRoughnessMin = 0.04f;
inline constexpr float kF0Dielectric = 0.04f;
inline constexpr float kDirectScale = 2.2f;
inline constexpr float kShadowBias = 0.0025f;
inline constexpr float kShadowStrength = 0.68f;
inline constexpr float kHalfExtent = 48.0f;
inline constexpr float kLightDist = 96.0f;
inline constexpr float kShadowNear = 2.0f;
inline constexpr float kShadowFar = 240.0f;  // 96*2.5
inline constexpr float kPolygonOffsetFactor = 2.0f;
inline constexpr float kPolygonOffsetUnits = 4.0f;
inline constexpr const char* kMergeSha =
  "08aa6ce93ec6a4066e2900e8476d6347047603fb";
inline constexpr const char* kFeatureSha =
  "738da60bec156a6c8f8e36a5c28d9eff4d0ab29c";
inline constexpr const char* kFilamentSummary =
  "4-cascade PCF directional Sun/Moon shadow maps";
inline constexpr const char* kGlesSummary =
  "Single-map PCF directional Sun/Moon shadows on OpenGL ES 3.0";
inline constexpr const char* kGles2Summary =
  "Requires OpenGL ES 3.0+ (unavailable on OpenGL ES 2.0)";
inline constexpr const char* kProjectorsGles =
  "Spot projector shadow maps require the Filament PBR engine";
inline constexpr const char* kProjectorsFilament =
  "Directional CSM + contact shadows + spot projectors";

inline float clampf(float v, float lo, float hi) {
  return std::min(hi, std::max(lo, v)); }
inline float clampMetallic(float v) { return clampf(v, 0.0f, 1.0f); }
inline float clampRoughness(float v) {
  return clampf(v, kRoughnessMin, 1.0f); }
/* ORM: r occlusion, g roughness, b metallic, times factors. */
struct Orm { float ao, roughness, metallic; };
inline Orm resolveOrm(float r, float g, float b,
                      float roughFactor, float metalFactor) {
  return {r, clampRoughness(g * roughFactor),
          clampMetallic(b * metalFactor)}; }
inline float srgbToLinear(float c) {
  return c <= 0.04045f ? c / 12.92f
                       : std::pow((c + 0.055f) / 1.055f, 2.4f); }
struct Vec2 { float x, y; };
/* KHR_texture_transform: R(rot)*(uv*scale)+offset. */
inline Vec2 khrUv(Vec2 uv, float offU, float offV, float scaleU,
                  float scaleV, float rotCos, float rotSin) {
  float x = uv.x * scaleU, y = uv.y * scaleV;
  return {x * rotCos - y * rotSin + offU,
          x * rotSin + y * rotCos + offV}; }
inline float f0(float albedo, float metallic) {
  return kF0Dielectric + (albedo - kF0Dielectric) * metallic; }
inline float ggxD(float roughness, float ndoth) {
  float a = roughness * roughness;
  float a2 = std::max(a * a, 0.0001f);
  float denom = ndoth * ndoth * (a2 - 1.0f) + 1.0f;
  return a2 / std::max(3.14159265f * denom * denom, 0.0001f); }
inline float geomK(float roughness) {
  float t = roughness + 1.0f; return t * t * 0.125f; }
inline float geomG(float roughness, float ndotv, float ndotl) {
  float k = geomK(roughness);
  return (ndotv / (ndotv * (1.0f - k) + k)) *
         (ndotl / (ndotl * (1.0f - k) + k)); }
inline float fresnel(float f0v, float hdotv) {
  return f0v + (1.0f - f0v) * std::pow(1.0f - hdotv, 5.0f); }

enum class AlphaMode : int32_t { Opaque = 0, Mask = 1, Blend = 2 };
struct AlphaDecision { bool transparent; float cutoff;
                       float effectiveAlpha; };
inline AlphaDecision alphaDecision(AlphaMode mode, float alpha,
                                   float alphaCutoff) {
  switch (mode) {
    case AlphaMode::Opaque: return {false, 0.0f, 1.0f};
    case AlphaMode::Mask: return {false, alphaCutoff, alpha};
    case AlphaMode::Blend: return {true, 0.0f, alpha};
  }
  return {false, 0.0f, alpha}; }
inline float faceAlpha(float rawAlpha, float baseColorA) {
  return clampf(rawAlpha * baseColorA, 0.0f, 1.0f); }
inline bool wantCull(bool transparentPass, bool doubleSided) {
  return !transparentPass && !doubleSided; }
inline bool shadowWantCull(bool doubleSided) { return !doubleSided; }

/* Shadow sizing / gating exact. */
inline int32_t blurHappySize(int32_t x, float scale) {
  return int32_t(x * scale + 16.0f) & ~15; }
inline int32_t shadowMapSize(int32_t vw, int32_t vh, float scale) {
  int32_t base = std::min(2048, std::max(512, std::max(vw, vh)));
  return std::min(2048, std::max(256, blurHappySize(base, scale))); }
inline bool sunShadowsEnabled(int32_t detail) { return detail >= 1; }
inline bool shadowGate(bool es3Class, int32_t detail, bool powerSaver,
                       bool depthProgram, float lightLen,
                       float dirZ) {
  if (!es3Class || !sunShadowsEnabled(detail) || powerSaver)
    return false;
  if (!depthProgram) return false;
  if (lightLen < 1e-4f || dirZ <= 0.03f) return false;
  return true; }
inline float texelSize(int32_t size) {
  return size > 0 ? 1.0f / float(size) : 0.001f; }
inline float pcfBias(float bias, float ndl) {
  return std::max(bias * (1.0f - ndl), bias * 0.35f); }
inline float smoothstep(float e0, float e1, float x) {
  float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t); }
inline float edgeFade(float projX, float projY) {
  float edge = std::max(std::fabs(projX - 0.5f),
                        std::fabs(projY - 0.5f)) * 2.0f;
  return 1.0f - smoothstep(0.85f, 1.0f, edge); }
/* 4-tap PCF over caller-sampled depths at (+-0.5t,+-0.5t). */
inline float pcfFactor(bool active, float projX, float projY,
                       float projZ, float ndl,
                       const float depths[kPcfTaps]) {
  if (!active) return 1.0f;
  if (projX < 0.0f || projX > 1.0f || projY < 0.0f ||
      projY > 1.0f || projZ < 0.0f || projZ > 1.0f)
    return 1.0f;
  float bias = pcfBias(kShadowBias, ndl);
  float lit = 0.0f;
  for (int i = 0; i < kPcfTaps; ++i)
    lit += (projZ - bias <= depths[i]) ? 1.0f : 0.0f;
  float mixv = kShadowStrength * edgeFade(projX, projY);
  return 1.0f + (lit * 0.25f - 1.0f) * mixv; }
inline float texelWorld(int32_t size) {
  return (kHalfExtent * 2.0f) / float(std::max(1, size)); }
inline float snapTexel(float v, int32_t size) {
  float tw = texelWorld(size);
  return std::floor(v / tw) * tw; }

/* Capability gating exact; Linux Vulkan = Filament row. */
enum class Backend : int32_t { Filament = 0, Gles3 = 1, Gles2 = 2 };
struct Capability { bool isGles, isGles2Only, sunMoon, projectors;
                    const char* sunMoonSummary;
                    const char* projectorsSummary;
                    const char* sunMoonBadge;
                    const char* projectorsBadge; };
inline Capability capability(Backend b) {
  bool gles = b != Backend::Filament;
  bool es2 = b == Backend::Gles2;
  return {gles, es2, !es2, !gles,
          es2 ? kGles2Summary : gles ? kGlesSummary : kFilamentSummary,
          gles ? kProjectorsGles : kProjectorsFilament,
          es2 ? "ES 3.0+" : nullptr,
          gles ? "Filament only" : nullptr}; }
inline int32_t effectiveDetail(Backend b, int32_t raw) {
  Capability c = capability(b);
  if (!c.sunMoon) return 0;
  if (!c.projectors && raw >= 2) return 1;
  return std::min(2, std::max(0, raw)); }
inline bool optionEnabled(Backend b, int32_t v) {
  Capability c = capability(b);
  return v == 0 ? true : v == 1 ? c.sunMoon : c.projectors; }
inline bool resolutionSliderVisible(Backend b, int32_t raw) {
  return effectiveDetail(b, raw) >= 1 && capability(b).sunMoon; }

/* Texture units exact. */
inline int32_t textureUnit(const std::string& slot) {
  if (slot == "base") return 0;
  if (slot == "normal") return 1;
  if (slot == "mr") return 2;
  if (slot == "emissive") return 3;
  if (slot == "shadow") return 4;
  if (slot == "terrainShadow") return 5;
  return -1; }

inline bool planOk(int32_t filamentRow, int32_t pbrParams,
    int32_t alphaCull, int32_t shadingParams, int32_t shadowMap,
    int32_t pcf, int32_t capabilityGate, int32_t noGlesCopy) {
  return filamentRow && pbrParams && alphaCull && shadingParams &&
         shadowMap && pcf && capabilityGate && noGlesCopy; }
}  // namespace linkpoint::pbrshadow
