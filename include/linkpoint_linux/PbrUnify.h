// Mirror cycle 570 (Linux): Android PR #527 PBR unify contract.
// Static and GPU-skinned faces share Filament's canonical core prim
// materials; the four duplicate *_skinned materials/caches retire.
// Linux parameters: desktop Vulkan Filament, Qt6 settings surface,
// XDG-backed prefs. Qt6 / base linux .so wiring is U-66 pending --
// contract-only, labelled. Credits: c466 materials/matc freshness,
// c519 LitTransparentBlend, c554 LitShaderContract (normal ordering,
// emissive weight 0), c429 GPU skinning, E-5 glow.
#pragma once
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::pbrunify {

inline constexpr int kPr = 527;
inline constexpr int kCycle = 570;
inline constexpr int kCanonicalCount = 5;
inline constexpr int kRetiredCount = 4;
inline constexpr int kIncludeCount = 8;
inline constexpr int kRemainingFilamat = 18;
inline constexpr int kRetiredPreload = 4;
inline constexpr int kApproxApkSavingKb = 845;
inline constexpr double kOpaqueAlphaThreshold = 0.99;
inline constexpr double kMaskThresholdDefault = 0.5;
inline constexpr int kMaxIncludeDepth = 8;

// D-C570-1: one canonical material set for static AND GPU-skinned.
enum class Material { PrimLit, PrimLitMask, PrimLitBlend, Prim,
                      PrimBlend, Retired, Unknown };
inline const char* materialName(Material m) {
  switch (m) {
    case Material::PrimLit: return "prim_lit";
    case Material::PrimLitMask: return "prim_lit_mask";
    case Material::PrimLitBlend: return "prim_lit_blend";
    case Material::Prim: return "prim";
    case Material::PrimBlend: return "prim_blend";
    case Material::Retired: return "retired";
    default: return "unknown";
  }
}
inline Material materialForName(const std::string& n) {
  if (n == "prim_lit") return Material::PrimLit;
  if (n == "prim_lit_mask") return Material::PrimLitMask;
  if (n == "prim_lit_blend") return Material::PrimLitBlend;
  if (n == "prim") return Material::Prim;
  if (n == "prim_blend") return Material::PrimBlend;
  if (n == "prim_lit_skinned" || n == "prim_lit_skinned_mask" ||
      n == "prim_lit_skinned_blend" || n == "prim_unlit_skinned")
    return Material::Retired;
  return Material::Unknown;
}
inline bool isCanonical(Material m) {
  return m != Material::Retired && m != Material::Unknown;
}
inline bool isLit(Material m) {
  return m == Material::PrimLit || m == Material::PrimLitMask ||
         m == Material::PrimLitBlend;
}
// Retired names map to their canonical replacement for migration
// diagnostics only; they are never loaded or preloaded again.
inline Material canonicalReplacement(const std::string& n) {
  if (n == "prim_lit_skinned") return Material::PrimLit;
  if (n == "prim_lit_skinned_mask") return Material::PrimLitMask;
  if (n == "prim_lit_skinned_blend") return Material::PrimLitBlend;
  if (n == "prim_unlit_skinned") return Material::PrimBlend;
  return materialForName(n);
}
inline bool preloadsMaterial(const std::string& n) {
  return isCanonical(materialForName(n));
}

// D-C570-2: skinning is a Filament variant, not a material.
// Default vertexDomain : object with NO variantFilter : [skinning]
// makes matc compile GPU skinning variants into every core material.
inline const char* vertexDomain() { return "object"; }
inline bool variantFilterExcludesSkinning() { return false; }
inline bool skinningVariantCompiled(Material m) {
  return isCanonical(m);
}
inline bool gpuSkinningDefaultEnabled() { return true; }
inline const char* gpuSkinningPrefKey() {
  return "gpu_skinning_enabled";  // XDG QSettings on Linux
}
inline const char* gpuSkinningCopy() {
  return "Hardware GPU bone skinning via Filament's skinning "
         "variant of core prim materials";
}
inline bool copyNamesRetiredMaterial(const std::string& s) {
  return s.find("_skinned") != std::string::npos;
}

// D-C570-3: face routing. Glowing MASK stays MASKED_LIT (uGlow now
// declared there); non-fullbright BLEND / semi-transparent routes
// BLEND_LIT unless the Battery Saver / CONSERVE tier disallows it.
enum class AlphaKind { Opaque, Mask, Blend, Hidden };
enum class Shader { OpaqueLit, MaskedLit, BlendLit, UnlitOpaque,
                    UnlitBlend };
inline const char* shaderName(Shader s) {
  switch (s) {
    case Shader::OpaqueLit: return "OPAQUE_LIT";
    case Shader::MaskedLit: return "MASKED_LIT";
    case Shader::BlendLit: return "BLEND_LIT";
    case Shader::UnlitOpaque: return "UNLIT_OPAQUE";
    default: return "UNLIT_BLEND";
  }
}
inline Material materialForShader(Shader s) {
  switch (s) {
    case Shader::OpaqueLit: return Material::PrimLit;
    case Shader::MaskedLit: return Material::PrimLitMask;
    case Shader::BlendLit: return Material::PrimLitBlend;
    case Shader::UnlitOpaque: return Material::Prim;
    default: return Material::PrimBlend;
  }
}
inline bool finiteIn01(double v) {
  return std::isfinite(v) && v >= 0.0 && v <= 1.0;
}
inline Shader selectShader(AlphaKind kind, bool fullbright,
                           double glow, bool hud, bool blendFlag,
                           double alpha, bool allowLitBlend) {
  (void)glow;  // glow no longer reroutes MASK (D-C570-4)
  if (hud) return blendFlag ? Shader::UnlitBlend
                            : Shader::UnlitOpaque;
  switch (kind) {
    case AlphaKind::Hidden: return Shader::MaskedLit;
    case AlphaKind::Mask:
      return fullbright ? Shader::UnlitBlend : Shader::MaskedLit;
    case AlphaKind::Blend:
      return (!fullbright && allowLitBlend) ? Shader::BlendLit
                                            : Shader::UnlitBlend;
    case AlphaKind::Opaque:
    default: {
      bool semi = blendFlag || !finiteIn01(alpha) ||
                  alpha < kOpaqueAlphaThreshold;
      if (fullbright)
        return semi ? Shader::UnlitBlend : Shader::UnlitOpaque;
      if (semi)
        return allowLitBlend ? Shader::BlendLit
                             : Shader::UnlitBlend;
      return Shader::OpaqueLit;
    }
  }
}

// D-C570-4: uGlow in all three lit materials, additive into
// emissive before assignment; blend premultiplies by alpha.
// Emissive weight stays 0.0 (c554, exposure-independent).
inline bool declaresUGlow(Material m) { return isLit(m); }
inline const char* glowAdditiveLine(Material m) {
  if (m == Material::PrimLitBlend)
    return "emissive += c.rgb * c.a * materialParams.uGlow;";
  if (isLit(m)) return "emissive += c.rgb * materialParams.uGlow;";
  return "";
}
inline const char* emissiveAssignLine() {
  return "material.emissive = vec4(emissive, 0.0);";
}
inline bool glowAdditivePrecedesAssign(const std::string& src,
                                       Material m) {
  auto a = src.find(glowAdditiveLine(m));
  auto b = src.find(emissiveAssignLine());
  return a != std::string::npos && b != std::string::npos && a < b;
}
inline double emissiveWeight() { return 0.0; }

// D-C570-5: cache keys. cutoff and glow are separate fields (the
// old cutoffOrGlow collided masked-cutoff with opaque-glow);
// doubleSided joins the unlit key; no skinned key classes remain.
struct LitKey {
  bool masked = false, blended = false, doubleSided = false;
  double cutoff = 0.0, glow = 0.0;
  int64_t textureNative = 0, isolationKey = 0;
  bool operator==(const LitKey& o) const {
    return masked == o.masked && blended == o.blended &&
           doubleSided == o.doubleSided && cutoff == o.cutoff &&
           glow == o.glow && textureNative == o.textureNative &&
           isolationKey == o.isolationKey;
  }
  bool operator!=(const LitKey& o) const { return !(*this == o); }
};
inline bool litKeyValid(const LitKey& k) {
  return finiteIn01(k.cutoff) && finiteIn01(k.glow) &&
         !(k.masked && k.blended);
}
struct UnlitKey {
  bool blend = false, doubleSided = false;
  int64_t textureNative = 0, isolationKey = 0;
  bool operator==(const UnlitKey& o) const {
    return blend == o.blend && doubleSided == o.doubleSided &&
           textureNative == o.textureNative &&
           isolationKey == o.isolationKey;
  }
  bool operator!=(const UnlitKey& o) const { return !(*this == o); }
};
inline bool skinnedKeyClassesRemain() { return false; }
inline bool skinnedCachesRemain() { return false; }

// D-C570-6: shared GLSL includes under materials/include/, expanded
// identically by compile_materials.sh and the runtime .mat fallback.
// Origin defects NOT copied: single-pass expansion (nested includes
// silently left), no cycle detection, "../" traversal accepted.
// Here: recursive, depth-capped, cycle-checked, traversal rejected.
inline const std::vector<std::string>& includeFiles() {
  static const std::vector<std::string> v = {
      "pbr_lit_params.glsl", "pbr_lit_helpers.glsl",
      "pbr_lit_base_sample.glsl", "pbr_lit_channels.glsl",
      "pbr_lit_normal_and_post.glsl", "pbr_water_fog_params.glsl",
      "pbr_water_fog_helpers.glsl", "pbr_water_fog.glsl"};
  return v;
}
inline bool includeNameSafe(const std::string& n) {
  if (n.empty() || n[0] == '/' || n.find("..") != std::string::npos)
    return false;
  for (char c : n)
    if (!(std::isalnum((unsigned char)c) || c == '_' || c == '.' ||
          c == '-' || c == '/'))
      return false;
  return true;
}
struct ExpandResult { bool ok = false; std::string text, error; };
inline ExpandResult expandIncludesRec(
    const std::string& src,
    const std::map<std::string, std::string>& files, int depth,
    std::set<std::string> stack) {
  ExpandResult r;
  if (depth > kMaxIncludeDepth) { r.error = "depth"; return r; }
  std::string out, line;
  auto flush = [&](const std::string& l, bool nl) -> bool {
    size_t b = l.find_first_not_of(" \t");
    std::string t = b == std::string::npos ? "" : l.substr(b);
    const std::string dir = "//!include ";
    if (t.rfind(dir, 0) == 0) {
      std::string name = t.substr(dir.size());
      while (!name.empty() &&
             (name.back() == ' ' || name.back() == '\t' ||
              name.back() == '\r'))
        name.pop_back();
      if (name.size() >= 2 && name.front() == '"' &&
          name.back() == '"')
        name = name.substr(1, name.size() - 2);
      if (!includeNameSafe(name)) { r.error = "unsafe"; return false; }
      if (stack.count(name)) { r.error = "cycle"; return false; }
      auto it = files.find(name);
      if (it == files.end()) { r.error = "missing"; return false; }
      auto sub = stack; sub.insert(name);
      auto inner = expandIncludesRec(it->second, files, depth + 1,
                                     sub);
      if (!inner.ok) { r.error = inner.error; return false; }
      out += inner.text;
      if (inner.text.empty() || inner.text.back() != '\n')
        out += '\n';
      out += '\n';
      return true;
    }
    out += l;
    if (nl) out += '\n';
    return true;
  };
  for (size_t i = 0; i <= src.size(); ++i) {
    if (i == src.size() || src[i] == '\n') {
      if (!flush(line, i < src.size())) return r;
      line.clear();
    } else line += src[i];
  }
  r.ok = true; r.text = out; return r;
}
inline ExpandResult expandIncludes(
    const std::string& src,
    const std::map<std::string, std::string>& files) {
  return expandIncludesRec(src, files, 0, {});
}

// D-C570-7: renderer unification. Skinned avatars/rigged meshes use
// canonical materials; uUvXform/uRotation unified (no
// usesLitSkinnedUvParams branch); refog/forEach broadcast reaches
// lit opaque + masked + blended; AVATAR_SKIN_PBR metallic=0
// fallback preserved for non-PBR rigged bodies/clothing.
inline bool usesLitSkinnedUvParamsBranch() { return false; }
inline bool refogBroadcasts(Material m) { return isLit(m); }
inline bool forEachLitInstance(Material m) { return isLit(m); }
inline double avatarSkinPbrMetallic(bool hasPbr) {
  return hasPbr ? -1.0 : 0.0;  // -1: use resolved metallic
}

// D-C570-8: diagnostics + bundle accounting. prim_lit_blend joins
// the UNLIT_WHITE_UNTEXTURED check without triggering
// UNLIT_ALPHA_BLEND; 18 .filamat remain, 4 optional preloads gone.
inline bool unlitWhiteCheckApplies(const std::string& shaderPath) {
  return shaderPath == "prim" || shaderPath == "prim_blend" ||
         shaderPath == "prim_lit" || shaderPath == "prim_lit_blend";
}
inline bool unlitAlphaBlendLabel(const std::string& shaderPath) {
  return shaderPath == "prim_blend";
}
inline bool unlitWhiteUntextured(const std::string& path,
                                 bool hasTexture, double r, double g,
                                 double b, double alpha) {
  return unlitWhiteCheckApplies(path) && !hasTexture &&
         finiteIn01(r) && finiteIn01(g) && finiteIn01(b) &&
         r > 0.90 && g > 0.90 && b > 0.90 &&
         std::isfinite(alpha) && alpha > 0.25;
}
inline const char* matcPin() { return "1.81.1"; }
inline bool linuxBundlesRecompiled() { return false; }  // U-66 owed

inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::pbrunify
