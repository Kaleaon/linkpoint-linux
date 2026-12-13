#pragma once
/* Mirror cycle 519: Android PR #392 lit transparent blend
 * PBR materials for AlphaMode.BLEND faces. Qt-free exact
 * policy contract, Linux desktop (C++ Qt6, keyboard-first,
 * multi-window, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never copy.
 * Android origin: PR #392 merge
 * c4e8460f4aa1da2d3ee6bfca51ba1e86a6159d8c, head
 * ad872d78150ab25c9401f892b96bda847a24210f, base
 * 4d6b9f65d89ce55e1e03776508bd6e72abe76e0c, 16 files
 * +709/-53 (exact via PAT gh.py pulls/392+files
 * GH_LIMIT=10000000). Credits c471 async material preload
 * (13 core/7 optional registry this extends), c466 material
 * freshness/matc, c369 materials/depth-culling, glTF PBR
 * shadow alpha decision, glow lit-variant rule -- distinct,
 * no duplicate. Camera-bookmark Linux leg still owed; it
 * does not displace this target.
 *
 * D-C519-1: materials. prim_lit_blend (core, 14th):
 * shadingModel lit, blending transparent, depthWrite
 * false, transparency default, premultiplied
 * baseColor=vec4(c.rgb*c.a,c.a), PBR roughness/metallic/
 * normal/emissive, TE uGlow (emissive += c.rgb*c.a*uGlow),
 * projector light, analytic amblit, underwater
 * postLighting fog; requires uv0+tangents.
 * prim_lit_skinned_blend (optional, 8th): GPU-skinned
 * translucent rigged mesh, same premultiply/glow, PBR
 * maps, but NO projector/amblit/fog uniforms (pinned --
 * skinned translucent faces get no projector/fog term).
 * Both precompiled matc Filament 1.81.1 on Android;
 * Linux compiles desktop/Vulkan (c466), never copies
 * mobile .filamat. Registry: 14 core + 8 optional, no
 * overlap; attach of prim_lit_skinned_blend forces a
 * resync like the other skinned optionals.
 * D-C519-2: routing. LitVariant gains BLEND.
 * litVariant: fullbright -> UNLIT always; MASK ->
 * glow>0 ? UNLIT : MASKED; BLEND -> allowLitBlend ?
 * BLEND : UNLIT (glow does NOT divert BLEND -- the lit
 * blend material carries uGlow); OPAQUE -> !blend &&
 * colorA>=0.99 ? OPAQUE : UNLIT. Face shader:
 * HUD -> UNLIT_BLEND if blended else UNLIT_OPAQUE;
 * HIDDEN -> MASKED_LIT path (masked discard);
 * OPAQUE -> fullbright ? UNLIT_OPAQUE : OPAQUE_LIT;
 * MASK -> fullbright||glow>0 ? UNLIT_BLEND : MASKED_LIT;
 * BLEND -> !fullbright && allowLitBlend ? BLEND_LIT :
 * UNLIT_BLEND. GPU-skinned BLEND_LIT falls back to
 * prim_unlit_skinned when prim_lit_skinned_blend is
 * absent; CPU skinning required only when BOTH blend
 * and unlit skinned shaders are absent.
 * D-C519-3: performance fallback. allowLitBlend =
 * !batterySaver && budgetTier != CONSERVE. A tier flip
 * resyncs only faces whose applied path is a blend path
 * (prim_blend/prim_lit_blend/prim_unlit_skinned/
 * prim_lit_skinned_blend) and whose applied policy
 * differs; applied policy is then recorded. Hardened:
 * HUD faces never resync on a tier flip (Android's
 * isBlendShaderPath check resyncs HUD prim_blend faces
 * that can never take the lit path); non-finite glow/
 * alpha sanitized before routing (Android NaN glow
 * silently routes MASK lit, NaN alpha routes UNLIT).
 * D-C519-4: colour. uColor = appColor * resolved
 * baseColor per channel INCLUDING alpha (glTF
 * baseColorFactor.a honoured alongside TE alpha; this
 * applies to every lit variant, not only blend).
 * Premultiply for Filament transparent (ONE,
 * ONE_MINUS_SRC_ALPHA): rgb*a, a unchanged; dielectric
 * specular/IBL stays visible on clear glass. Hardened:
 * short colour arrays default missing channels (rgb 1,
 * a 1; emissive 0) and every channel is clamped finite
 * 0..1 -- Android indexes app.color[0..3] and
 * resolved.baseColor[0..2] directly (only alpha uses
 * getOrElse), so a short array crashes applyLitParams.
 * D-C519-5: caches + lifecycle. Bounded instance caches:
 * lit blend 256, lit skinned blend 128; trim evicts to
 * half, evictAll on destroy pressure; retired lit-blend
 * instances tracked by identity for fog/refog until
 * destroyed; forEachLitAndMaskedInstance, trimCaches
 * and destroy cover both new caches and both materials.
 * Cache keys gain blended (masked=false, blended=true,
 * cutoff/glow from TE); hardened: masked && blended is
 * an invalid key (Android data class allows constructing
 * it, aliasing two material kinds under one key shape).
 * D-C519-6: transparency parsing. MatFileParser gains
 * transparency (default "default"); runtime compiler
 * maps default/twoPassesOneSide/twoPassesTwoSides (and
 * snake_case) to Filament TransparencyMode. Hardened:
 * trim + case-fold, unknown value is INVALID, never
 * silently DEFAULT (Android else-branch masks a typo'd
 * twoPasses mode as default single-pass).
 * D-C519-7: camera/priority. Transparent render
 * priority when any non-HUD face path is a blend path.
 * CameraInsideAlphaPolicy hides only when every path
 * is blend-or-hidden, at least one is blend, not
 * avatar/attachment, eye inside half extents + margin.
 * Hardened: prim_lit_skinned_blend counts as a blend
 * path there (Android PR body claims both, code set
 * omits the skinned path, so a camera inside a purely
 * skinned-blend prim never hides it).
 * D-C519-8: remainder recorded exact, unmirrored:
 * .mat/.filamat assets + matc compile, Materials/
 * WorldRenderer instance wiring, fog propagation to
 * live instances, Android unit tests. Linux Qt6/
 * Filament loader + base .so wiring is shell work
 * behind that gate, contract-only labelled here.
 * D-C519-9: Linux translation. Same routing/policy in
 * the Qt6 shell's Filament Vulkan renderer; battery
 * saver reads the desktop power profile / frame
 * governor tier, never Android Battery Saver; one
 * material registry shared by all windows; material
 * sources compile --platform=desktop --api=vulkan.
 */
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::litblend {

inline constexpr int32_t kPr = 392;
inline constexpr int32_t kFiles = 16;
inline constexpr int32_t kAdditions = 709;
inline constexpr int32_t kDeletions = 53;
inline constexpr int32_t kCoreCount = 14;
inline constexpr int32_t kOptionalCount = 8;
inline constexpr int32_t kMaxLitBlendInstances = 256;
inline constexpr int32_t kMaxLitSkinnedBlendInstances = 128;
inline constexpr const char* kMergeSha =
    "c4e8460f4aa1da2d3ee6bfca51ba1e86a6159d8c";
inline constexpr const char* kHeadSha =
    "ad872d78150ab25c9401f892b96bda847a24210f";
inline constexpr const char* kBaseSha =
    "4d6b9f65d89ce55e1e03776508bd6e72abe76e0c";
inline constexpr const char* kFilamentVersion = "1.81.1";

inline constexpr std::array<const char*, 14> kCoreMaterials = {
    "prim", "prim_blend", "prim_lit", "prim_lit_mask",
    "prim_lit_blend", "particle", "particle_add", "flat",
    "terrain", "sky", "water", "underwater", "clouds", "stars"};
inline constexpr std::array<const char*, 8> kOptionalMaterials = {
    "beacon", "prim_lit_skinned", "prim_lit_skinned_mask",
    "prim_lit_skinned_blend", "prim_unlit_skinned", "aurora_sky",
    "god_rays", "weather_precip"};

inline bool isCore(const std::string& n) {
  return std::find(kCoreMaterials.begin(), kCoreMaterials.end(), n) !=
         kCoreMaterials.end();
}
inline bool isOptional(const std::string& n) {
  return std::find(kOptionalMaterials.begin(), kOptionalMaterials.end(),
                   n) != kOptionalMaterials.end();
}
inline bool attachForcesResync(const std::string& n) {
  return n == "prim_lit_skinned" || n == "prim_lit_skinned_mask" ||
         n == "prim_lit_skinned_blend" || n == "prim_unlit_skinned";
}

inline float clamp01(float v) {
  if (!std::isfinite(v)) return 0.0f;
  return std::clamp(v, 0.0f, 1.0f);
}
inline float saneGlow(float g) {
  return std::isfinite(g) ? std::max(0.0f, g) : 0.0f;
}

enum class AlphaMode : int32_t { Opaque = 0, Mask = 1, Blend = 2 };
enum class LitVariant : int32_t { Unlit = 0, Opaque = 1, Masked = 2, Blend = 3 };
enum class ResolvedKind : int32_t { Hidden = 0, Opaque = 1, Mask = 2, Blend = 3 };
enum class FaceShader : int32_t {
  Hidden = 0, OpaqueLit = 1, MaskedLit = 2, BlendLit = 3,
  UnlitOpaque = 4, UnlitBlend = 5
};
enum class BudgetTier : int32_t { Conserve = 0, Balanced = 1, Quality = 2 };

inline LitVariant litVariant(bool fullbright, bool blend, AlphaMode mode,
                             bool allowLitBlend, float glow, float colorA) {
  if (fullbright) return LitVariant::Unlit;
  switch (mode) {
    case AlphaMode::Mask:
      return saneGlow(glow) > 0.0f ? LitVariant::Unlit : LitVariant::Masked;
    case AlphaMode::Blend:
      return allowLitBlend ? LitVariant::Blend : LitVariant::Unlit;
    case AlphaMode::Opaque:
      return (!blend && clamp01(colorA) >= 0.99f) ? LitVariant::Opaque
                                                  : LitVariant::Unlit;
  }
  return LitVariant::Unlit;
}

inline FaceShader selectShader(ResolvedKind kind, bool isBlended,
                               bool fullbright, float glow, bool hud,
                               bool allowLitBlend) {
  if (hud) return isBlended ? FaceShader::UnlitBlend : FaceShader::UnlitOpaque;
  switch (kind) {
    case ResolvedKind::Hidden: return FaceShader::Hidden;
    case ResolvedKind::Opaque:
      return fullbright ? FaceShader::UnlitOpaque : FaceShader::OpaqueLit;
    case ResolvedKind::Mask:
      return (fullbright || saneGlow(glow) > 0.0f) ? FaceShader::UnlitBlend
                                                   : FaceShader::MaskedLit;
    case ResolvedKind::Blend:
      return (!fullbright && allowLitBlend) ? FaceShader::BlendLit
                                            : FaceShader::UnlitBlend;
  }
  return FaceShader::UnlitOpaque;
}

inline bool isLitBlendAllowed(bool batterySaver, BudgetTier tier) {
  return !batterySaver && tier != BudgetTier::Conserve;
}

inline bool needsCpuSkinning(FaceShader s, bool hasMaskedSkinned,
                             bool hasBlendSkinned, bool hasUnlitSkinned) {
  switch (s) {
    case FaceShader::Hidden:
    case FaceShader::MaskedLit: return !hasMaskedSkinned;
    case FaceShader::BlendLit: return !hasBlendSkinned && !hasUnlitSkinned;
    case FaceShader::UnlitOpaque:
    case FaceShader::UnlitBlend: return !hasUnlitSkinned;
    case FaceShader::OpaqueLit: return false;
  }
  return false;
}
/* GPU-skinned BLEND_LIT instance path with fallback. */
inline const char* skinnedBlendPath(bool hasBlendSkinned,
                                    bool hasUnlitSkinned) {
  if (hasBlendSkinned) return "prim_lit_skinned_blend";
  if (hasUnlitSkinned) return "prim_unlit_skinned";
  return "";
}

inline bool isBlendShaderPath(const std::string& p) {
  return p == "prim_blend" || p == "prim_lit_blend" ||
         p == "prim_unlit_skinned" || p == "prim_lit_skinned_blend";
}
inline bool transparentPriority(bool hud,
                                const std::vector<std::string>& paths) {
  if (hud) return false;
  return std::any_of(paths.begin(), paths.end(), isBlendShaderPath);
}
inline bool blendTierResync(bool appliedAllowed, bool allowNow,
                            const std::string& appliedPath, bool hud) {
  if (hud) return false;
  return appliedAllowed != allowNow && isBlendShaderPath(appliedPath);
}

inline bool cameraInsideShouldHide(const std::vector<std::string>& paths,
                                   bool avatarOrAttachment, bool inside) {
  if (avatarOrAttachment || paths.empty() || !inside) return false;
  bool anyBlend = false;
  for (const auto& p : paths) {
    if (isBlendShaderPath(p)) anyBlend = true;
    else if (p != "hidden") return false;
  }
  return anyBlend;
}

/* D-C519-4 colour: missing channels default, all clamped. */
struct Rgba { float r, g, b, a; };
inline Rgba effectiveColor(const std::vector<float>& app,
                           const std::vector<float>& base) {
  auto ch = [](const std::vector<float>& v, size_t i) {
    return i < v.size() ? clamp01(v[i]) : 1.0f;
  };
  return {clamp01(ch(app, 0) * ch(base, 0)),
          clamp01(ch(app, 1) * ch(base, 1)),
          clamp01(ch(app, 2) * ch(base, 2)),
          clamp01(ch(app, 3) * ch(base, 3))};
}
inline Rgba premultiply(Rgba c) {
  float a = clamp01(c.a);
  return {clamp01(c.r) * a, clamp01(c.g) * a, clamp01(c.b) * a, a};
}
inline std::array<float, 3> glowEmissive(Rgba c, float glow) {
  float g = saneGlow(glow);
  float a = clamp01(c.a);
  return {clamp01(c.r) * a * g, clamp01(c.g) * a * g,
          clamp01(c.b) * a * g};
}

/* D-C519-5 cache key validity + trim target. */
inline bool cacheKeyValid(bool masked, bool blended) {
  return !(masked && blended);
}
inline int32_t trimTarget(int32_t maxEntries) {
  return maxEntries <= 0 ? 0 : maxEntries / 2;
}

/* D-C519-6 transparency parsing, unknown invalid. */
enum class TransparencyMode : int32_t {
  Default = 0, TwoPassesOneSide = 1, TwoPassesTwoSides = 2
};
inline std::optional<TransparencyMode> parseTransparency(
    const std::string& raw) {
  std::string s;
  for (char c : raw) {
    if (c == ' ' || c == '\t') continue;
    s += char(std::tolower((unsigned char)c));
  }
  if (s.empty() || s == "default") return TransparencyMode::Default;
  if (s == "twopassesoneside" || s == "two_passes_one_side")
    return TransparencyMode::TwoPassesOneSide;
  if (s == "twopassestwosides" || s == "two_passes_two_sides")
    return TransparencyMode::TwoPassesTwoSides;
  return std::nullopt;
}

/* Material definition pins (D-C519-1). */
struct MaterialDef {
  const char* name; bool core; bool lit; bool transparent;
  bool depthWrite; bool projector; bool amblit; bool fog; bool glow;
};
inline MaterialDef litBlendDef() {
  return {"prim_lit_blend", true, true, true, false,
          true, true, true, true};
}
inline MaterialDef litSkinnedBlendDef() {
  return {"prim_lit_skinned_blend", false, true, true, false,
          false, false, false, true};
}

inline bool planOk(bool registry, bool routing, bool fallback,
                   bool colour, bool caches, bool transparency,
                   bool cameraPriority, bool noMobileFilamat,
                   bool hudNoResync, bool unknownTransparencyInvalid) {
  return registry && routing && fallback && colour && caches &&
         transparency && cameraPriority && noMobileFilamat &&
         hudNoResync && unknownTransparencyInvalid;
}

}  // namespace linkpoint::litblend
