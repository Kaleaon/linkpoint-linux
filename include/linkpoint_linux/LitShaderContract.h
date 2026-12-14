/* LitShaderContract.h -- mirror cycle 554 (Linux).
 * Target: Android PR #546 "Fix normal map ordering and use
 * exposure-independent emissive in lit shaders", merge
 * 7fc0b2a0f9e8a061bcbe2a160845a2e65a76fff3, head
 * ec0104f0cd5dbb212d136758d407b14de4cc7756, base
 * 671827d3ae528b39da0315f4abba740feb7fc3d4, 14 files
 * +167/-45, read exact via PAT gh.py pulls/546+files
 * GH_LIMIT=1000000 uppercase. Deterministic queue pick:
 * #546 is first in #546/#549/#554/#542/#541/#520/#519/#517,
 * merged, substantive, not mirrored all-shells in a prior
 * cycle (MIRROR-STATE grep: queue mentions only; #568 c552
 * and #574 c553 done). No skips.
 *
 * Android semantics (exact): all six lit PBR Filament
 * shaders -- static prim_lit / prim_lit_mask /
 * prim_lit_blend and GPU-skinned prim_lit_skinned /
 * prim_lit_skinned_mask / prim_lit_skinned_blend -- now
 * (1) compute the TextureEntry UV, then assign
 * material.normal strictly BEFORE prepareMaterial(material)
 * (Filament transforms tangent-space material.normal to
 * world shading_normal inside prepareMaterial; a later
 * assignment is ignored by directional + IBL lighting),
 * gated > 0.5 (static materialParams.uUseNormalMap /
 * sampler materialParams_uNormalMap; skinned
 * materialParams.useNormalMap / materialParams_normalMap),
 * sampled at khrUv(uv, uKhrNormalXform, uKhrNormalRotation),
 * decoded normalize(rgb * 2.0 - 1.0), linear (never
 * srgbToLinear); without the map material.normal stays the
 * geometric normal. (2) material.emissive =
 * vec4(emissive, 0.0) (was 1.0): exposure weight 0 makes
 * normalized glTF emissive + TextureEntry glow independent
 * of Sunny-16 camera exposure so it can reach the 1.0
 * bloom threshold; camera exposure / light calibration
 * untouched. Glow additive precedes the assignment:
 * opaque+masked emissive += c.rgb * glow, blended
 * emissive += c.rgb * c.a * glow (static uGlow, skinned
 * glowStrength). All six .filamat recompiled (Android
 * matc 1.81.1 mobile GLES+Vulkan). LitShaderContractTest
 * guards gate<normal<prepare, no normal after prepare,
 * linear normal lines, emissive 0.0 not 1.0;
 * GlowFaceMaterialTest anchor updated 1.0 -> 0.0.
 *
 * Linux gap + translation (desktop parameters, never a
 * copy): this shell carries ONE of the six sources,
 * materials/prim_lit_skinned_mask.mat (c466), and it had
 * the exact defect -- prepareMaterial first, normal last,
 * emissive weight 1.0. This cycle fixes that source in
 * place (TE UV first, gated normal, then prepareMaterial,
 * emissive weight 0.0; Linux shader has no KHR normal
 * transform parameters yet, so the sample stays at the TE
 * uv -- recorded remainder, not invented) and recompiles
 * the desktop-Vulkan .filamat with pinned matc 1.81.0 via
 * tools/compile_materials.sh (never Android mobile
 * bundles). The six-shader table below is the contract
 * every future imported lit source must satisfy before
 * its .filamat is committed; validateSource() is the
 * source gate. Credits: c466 materials/matc freshness,
 * c519 LitTransparentBlend (blend routing/glow), c467
 * GltfPbrShadow (slots), E-5 glow ABI. No Qt/XDG surface;
 * Qt6/Filament loader + base linux .so + live render
 * pending U-66 -- shader source + contract, labelled.
 * Remainder: other five lit sources + KHR normal
 * transform parameters + loader wiring (catch-up).
 *
 * Defects not copied: (a) Android test substring scans are
 * fooled by comments and check only the first normal
 * assignment (here: comments stripped, every assignment
 * counted, exactly one allowed, all before prepare);
 * (b) emissive substring check passes with a second 1.0
 * assignment elsewhere in comments/other branch (here:
 * exactly one emissive assignment, weight parsed);
 * (c) normal-line srgb check misses a multi-line sample
 * (here: the whole gated block is scanned); (d) decode
 * normalize() of a flat (0.5,0.5,0.5) texel is undefined
 * (here: degenerate/non-finite -> geometric fallback,
 * flagged); (e) glow/emissive NaN propagates to bloom
 * (here: non-finite inputs sanitized to 0, flagged);
 * (f) gate is > 0.5 float with no NaN rule (here: NaN
 * gate = map off); (g) no guard that glow additive
 * precedes assignment in skinned/blend variants (here:
 * checked for all six); (h) .filamat freshness trusted
 * to CI script only (here: matc recompile + diff gate
 * recorded in docs/C554). */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
namespace linkpoint::litshader {
inline constexpr int kPr = 546;
inline constexpr int kCycle = 554;
inline constexpr int kShaderCount = 6;
inline constexpr int kLinuxPresentCount = 1;
inline constexpr float kGateThreshold = 0.5f;
inline constexpr float kEmissiveExposureWeight = 0.0f;
inline constexpr float kOldEmissiveWeight = 1.0f;
inline constexpr float kBloomThreshold = 1.0f;

enum class Blend { Opaque, Masked, Blended };
struct Spec {
  const char* file;
  bool skinned;
  Blend blend;
  const char* gate;     /* exact gate expression */
  const char* sampler;  /* exact sampler identifier */
  const char* glow;     /* exact glow additive token */
  bool glowAlpha;       /* blended: c.rgb * c.a * glow */
  bool linuxPresent;    /* source carried in this repo */
};
inline constexpr Spec kSpecs[kShaderCount] = {
  {"prim_lit.mat", false, Blend::Opaque,
   "materialParams.uUseNormalMap > 0.5",
   "materialParams_uNormalMap",
   "emissive += c.rgb * materialParams.uGlow;", false, false},
  {"prim_lit_mask.mat", false, Blend::Masked,
   "materialParams.uUseNormalMap > 0.5",
   "materialParams_uNormalMap",
   "emissive += c.rgb * materialParams.uGlow;", false, false},
  {"prim_lit_blend.mat", false, Blend::Blended,
   "materialParams.uUseNormalMap > 0.5",
   "materialParams_uNormalMap",
   "emissive += c.rgb * c.a * materialParams.uGlow;", true, false},
  {"prim_lit_skinned.mat", true, Blend::Opaque,
   "materialParams.useNormalMap > 0.5",
   "materialParams_normalMap",
   "emissive += c.rgb * materialParams.glowStrength;", false, false},
  {"prim_lit_skinned_mask.mat", true, Blend::Masked,
   "materialParams.useNormalMap > 0.5",
   "materialParams_normalMap",
   "emissive += c.rgb * materialParams.glowStrength;", false, true},
  {"prim_lit_skinned_blend.mat", true, Blend::Blended,
   "materialParams.useNormalMap > 0.5",
   "materialParams_normalMap",
   "emissive += c.rgb * c.a * materialParams.glowStrength;",
   true, false},
};
inline const Spec* specByFile(const char* f) {
  if (!f) return nullptr;
  for (const auto& s : kSpecs)
    if (std::strcmp(s.file, f) == 0) return &s;
  return nullptr;
}
/* Gate rule: strictly > 0.5; NaN = off (defect f). */
inline bool normalMapOn(float v) {
  return std::isfinite(v) && v > kGateThreshold;
}

struct Vec3 { float x, y, z; };
struct DecodedNormal { Vec3 n; bool valid; };
/* normalize(rgb*2-1); degenerate/non-finite -> geometric
 * tangent-space fallback (0,0,1), valid=false (defect d). */
inline DecodedNormal decodeNormal(Vec3 rgb) {
  if (!std::isfinite(rgb.x) || !std::isfinite(rgb.y) ||
      !std::isfinite(rgb.z))
    return {{0.f, 0.f, 1.f}, false};
  Vec3 d{rgb.x * 2.f - 1.f, rgb.y * 2.f - 1.f, rgb.z * 2.f - 1.f};
  float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
  if (!(len > 1e-6f)) return {{0.f, 0.f, 1.f}, false};
  return {{d.x / len, d.y / len, d.z / len}, true};
}
struct EmissiveOut { Vec3 rgb; float weight; bool sanitized; };
/* factor (x decoded map when used) + glow additive;
 * weight always 0.0. Non-finite -> 0, flagged (defect e). */
inline EmissiveOut composeEmissive(Vec3 factor, bool useMap,
    Vec3 mapLinear, Vec3 baseRgb, float baseA, float glow,
    bool glowAlpha) {
  bool bad = false;
  auto san = [&bad](float v) {
    if (!std::isfinite(v)) { bad = true; return 0.f; }
    return v;
  };
  Vec3 e{san(factor.x), san(factor.y), san(factor.z)};
  if (useMap) {
    e.x *= san(mapLinear.x); e.y *= san(mapLinear.y);
    e.z *= san(mapLinear.z);
  }
  float g = san(glow) * (glowAlpha ? san(baseA) : 1.f);
  e.x += san(baseRgb.x) * g;
  e.y += san(baseRgb.y) * g;
  e.z += san(baseRgb.z) * g;
  return {e, kEmissiveExposureWeight, bad};
}

/* ---- source gate (defects a/b/c/g) ---- */
enum Issue : uint32_t {
  kOk = 0,
  kNoMaterialFn = 1u << 0,
  kNoGate = 1u << 1,
  kNoNormalAssign = 1u << 2,
  kNormalAfterPrepare = 1u << 3,
  kMultipleNormalAssign = 1u << 4,
  kNoPrepare = 1u << 5,
  kNormalSrgb = 1u << 6,
  kEmissiveWeight = 1u << 7,   /* missing 0.0 or any 1.0 */
  kMultipleEmissiveAssign = 1u << 8,
  kGlowAfterAssign = 1u << 9,
  kNoGlow = 1u << 10,
  kGateAfterNormal = 1u << 11,
};
inline std::string stripComments(const std::string& src) {
  std::string out;
  out.reserve(src.size());
  for (size_t i = 0; i < src.size();) {
    if (src.compare(i, 2, "//") == 0) {
      while (i < src.size() && src[i] != '\n') i++;
    } else if (src.compare(i, 2, "/*") == 0) {
      size_t e = src.find("*/", i + 2);
      i = (e == std::string::npos) ? src.size() : e + 2;
      out += ' ';
    } else {
      out += src[i++];
    }
  }
  return out;
}
inline size_t countOccur(const std::string& s, const char* needle) {
  size_t n = 0, pos = 0, len = std::strlen(needle);
  while ((pos = s.find(needle, pos)) != std::string::npos) {
    n++; pos += len;
  }
  return n;
}
inline uint32_t validateSource(const std::string& raw, const Spec& spec) {
  std::string src = stripComments(raw);
  uint32_t issues = kOk;
  size_t fn = src.find("void material(inout MaterialInputs material)");
  if (fn == std::string::npos) return kNoMaterialFn;
  std::string body = src.substr(fn);
  std::string gate = std::string("if (") + spec.gate + ")";
  size_t gateAt = body.find(gate);
  if (gateAt == std::string::npos) issues |= kNoGate;
  size_t prepAt = body.find("prepareMaterial(material);");
  if (prepAt == std::string::npos) issues |= kNoPrepare;
  size_t normals = countOccur(body, "material.normal =");
  size_t normalAt = body.find("material.normal =");
  if (normals == 0) issues |= kNoNormalAssign;
  if (normals > 1) issues |= kMultipleNormalAssign;
  if (normals >= 1 && prepAt != std::string::npos &&
      normalAt > prepAt)
    issues |= kNormalAfterPrepare;
  if (normals >= 1 && gateAt != std::string::npos &&
      gateAt > normalAt)
    issues |= kGateAfterNormal;
  /* Whole gated block scanned for srgb decode (defect c):
   * from gate to prepareMaterial (or 400 chars). */
  if (gateAt != std::string::npos) {
    size_t end = (prepAt != std::string::npos && prepAt > gateAt)
        ? prepAt : gateAt + 400;
    if (end > body.size()) end = body.size();
    std::string block = body.substr(gateAt, end - gateAt);
    if (block.find(spec.sampler) != std::string::npos &&
        block.find("srgbToLinear") != std::string::npos)
      issues |= kNormalSrgb;
  }
  size_t emissives = countOccur(body, "material.emissive =");
  if (emissives > 1) issues |= kMultipleEmissiveAssign;
  if (body.find("material.emissive = vec4(emissive, 0.0);") ==
          std::string::npos ||
      body.find("material.emissive = vec4(emissive, 1.0);") !=
          std::string::npos)
    issues |= kEmissiveWeight;
  size_t glowAt = body.find(spec.glow);
  size_t assignAt = body.find("material.emissive =");
  if (glowAt == std::string::npos) issues |= kNoGlow;
  else if (assignAt != std::string::npos && glowAt > assignAt)
    issues |= kGlowAfterAssign;
  return issues;
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::litshader
