/* Mirror cycle 466: PR #120 pre-compile Filament materials
 * + CI freshness. Qt-free exact contract, translated to
 * Linux desktop parameters. Android origin: merge 000442d8,
 * feature 38016ee55af625088090c4998b7330415557b971
 * (60 files +350/-1281), HEAD form 22052949a39d8829f791f165
 * bf2b80cf4faab151 re-read via PAT (never stale branch).
 * Credits cycle-369 materials + cycle-438 weather_precip.
 *
 * D-C466-1: ONE canonical source tree. Android: materials/
 * holds all 20 .mat + include/atmosphere.glsl; the 12
 * duplicate assets .mat were removed (beacon, clouds,
 * particle, particle_add, prim_blend, prim_lit_skinned,
 * prim_lit_skinned_mask, prim_unlit_skinned, sky, stars,
 * underwater, water) and aurora_sky/god_rays/weather_precip
 * renamed in; assets keep only 20 pre-compiled .filamat.
 * Linux: materials/ is likewise the only .mat home; no
 * duplicate .mat anywhere else in the shell.
 * D-C466-2: pre-compile offline, never prefer source at
 * runtime. Android matc 1.81.0 --platform=mobile
 * --api=opengl --api=vulkan --optimize-size; Materials.kt
 * dropped preferSourceOverAsset=true from 8 materials
 * (prim_blend, particle, particle_add, sky, water,
 * underwater, clouds, stars) so 13 load() the .filamat
 * directly; 7 keep loadOrCompile WITHOUT the flag as
 * absent-asset fallback only (beacon, prim_lit_skinned,
 * prim_lit_skinned_mask, prim_unlit_skinned, aurora_sky,
 * god_rays, weather_precip). Linux TRANSLATION (desktop
 * mouse+keyboard multi-window, Filament Vulkan): the
 * local canonical subset compiles --platform=desktop
 * --api=vulkan --optimize-size into materials/compiled/;
 * Android mobile .filamat are NEVER copied here.
 * D-C466-3: tools/compile_materials.sh (fixed name, +x
 * pinned) verifies matc --version == minor of the pinned
 * Filament version (1.81.0 -> 81), expands //!include
 * <file> from materials/include/ (missing include = hard
 * error), fails on zero .mat, compiles every materials/
 * *.mat. Linux pins the version in the script (no gradle
 * libs.versions.toml on this shell).
 * D-C466-4: freshness gate semantics (Android ci.yml +
 * publish.yml, identical): cache key
 * filament-matc-linux-1.81.0-ce4ee046; on cache miss
 * download filament-v1.81.0-linux.tgz, sha256sum -c
 * against ce4ee046...a1f, extract, test -x matc; run the
 * script; gate = git diff --exit-code on the compiled
 * dir AND empty git status --porcelain there (untracked
 * counts stale). Linux has no .github workflows yet, so
 * the gate is the script + this contract, honestly
 * labelled — no CI claim.
 * D-C466-5: skinned .mat drop boneIndices/boneWeights
 * from requires (matc 81 rejects them; skinning attrs
 * are implicit). Applied to the two local skinned .mat.
 * D-C466-6: only 3 of the 20 canonical .mat live in this
 * repo today (prim_lit_skinned_mask, prim_unlit_skinned,
 * weather_precip); importing the other 17 sources +
 * atmosphere.glsl and wiring a Qt/Filament loader are
 * catch-up, not faked. Base untouched (U-67). */
#pragma once
#include <cstdint>
#include <string>
namespace linkpoint::matfresh {
inline constexpr int32_t kCanonicalCount = 20;
inline constexpr int32_t kDirectLoadCount = 13;
inline constexpr int32_t kFallbackCount = 7;
inline constexpr int32_t kDuplicatesRemoved = 12;
inline constexpr int32_t kRenamedIn = 3;
inline constexpr int32_t kLocalMatCount = 3;
inline constexpr int32_t kMatcVersion = 81;
inline constexpr int32_t kTestsRepointed = 10;
inline constexpr const char* kFilamentVersion = "1.81.0";
inline constexpr const char* kTarballSha256 =
  "ce4ee046c9ed7254448bca2a08fd25afce5481ec48d8c457391d19bfddda3a1f";
inline constexpr const char* kCacheKey =
  "filament-matc-linux-1.81.0-ce4ee046";
inline constexpr const char* kAndroidFlags =
  "--platform=mobile --api=opengl --api=vulkan --optimize-size";
inline constexpr const char* kLinuxFlags =
  "--platform=desktop --api=vulkan --optimize-size";

enum class LoadMode : int32_t { Direct = 0, Fallback = 1 };
struct Entry { const char* name; LoadMode mode; bool local; };
inline constexpr Entry kCanonical[kCanonicalCount] = {
  {"aurora_sky", LoadMode::Fallback, false},
  {"beacon", LoadMode::Fallback, false},
  {"clouds", LoadMode::Direct, false},
  {"flat", LoadMode::Direct, false},
  {"god_rays", LoadMode::Fallback, false},
  {"particle", LoadMode::Direct, false},
  {"particle_add", LoadMode::Direct, false},
  {"prim", LoadMode::Direct, false},
  {"prim_blend", LoadMode::Direct, false},
  {"prim_lit", LoadMode::Direct, false},
  {"prim_lit_mask", LoadMode::Direct, false},
  {"prim_lit_skinned", LoadMode::Fallback, false},
  {"prim_lit_skinned_mask", LoadMode::Fallback, true},
  {"prim_unlit_skinned", LoadMode::Fallback, true},
  {"sky", LoadMode::Direct, false},
  {"stars", LoadMode::Direct, false},
  {"terrain", LoadMode::Direct, false},
  {"underwater", LoadMode::Direct, false},
  {"water", LoadMode::Direct, false},
  {"weather_precip", LoadMode::Fallback, true},
};
inline const Entry* find(const std::string& name) {
  for (auto& e : kCanonical) if (name == e.name) return &e;
  return nullptr; }
/* preferSourceOverAsset is gone: no mode prefers source. */
inline bool prefersSource(LoadMode) { return false; }

/* matc --version must equal the minor of the pinned
 * Filament version ("1.81.0" -> 81), exact string match
 * after whitespace strip (script semantics). */
inline int32_t expectedMatcVersion(const std::string& v) {
  auto a = v.find('.'); if (a == std::string::npos) return -1;
  auto b = v.find('.', a + 1); if (b == std::string::npos) return -1;
  int32_t n = 0; bool any = false;
  for (size_t i = a + 1; i < b; ++i) {
    if (v[i] < '0' || v[i] > '9') return -1;
    n = n * 10 + (v[i] - '0'); any = true; }
  return any ? n : -1; }
inline bool matcVersionMatches(const std::string& filament,
                               const std::string& actual) {
  int32_t want = expectedMatcVersion(filament);
  if (want < 0) return false;
  std::string a;
  for (char c : actual)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r') a += c;
  return a == std::to_string(want); }

/* //!include <file> expansion line predicate (script):
 * optional leading space, literal marker, one token. */
inline bool includeTarget(const std::string& line,
                          std::string* out) {
  size_t i = 0;
  while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
  const std::string mark = "//!include";
  if (line.compare(i, mark.size(), mark) != 0) return false;
  i += mark.size();
  if (i >= line.size() || (line[i] != ' ' && line[i] != '\t'))
    return false;
  while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
  size_t j = i;
  while (j < line.size() && line[j] != ' ' && line[j] != '\t' &&
         line[j] != '\r' && line[j] != '\n') ++j;
  if (j == i) return false;
  size_t k = j;
  while (k < line.size() && (line[k] == ' ' || line[k] == '\t' ||
         line[k] == '\r' || line[k] == '\n')) ++k;
  if (k != line.size()) return false;
  if (out) *out = line.substr(i, j - i);
  return true; }

/* Freshness gate: every leg must hold; untracked output
 * is stale exactly like modified output. */
enum class Gate : int32_t { Fresh = 0, ScriptNotExec = 1,
  VersionMismatch = 2, CompileFailed = 3, DiffDirty = 4,
  PorcelainDirty = 5, NoSources = 6 };
inline Gate gate(bool scriptExec, bool versionOk, int32_t sources,
                 bool compileOk, bool diffClean,
                 bool porcelainClean) {
  if (!scriptExec) return Gate::ScriptNotExec;
  if (!versionOk) return Gate::VersionMismatch;
  if (sources <= 0) return Gate::NoSources;
  if (!compileOk) return Gate::CompileFailed;
  if (!diffClean) return Gate::DiffDirty;
  if (!porcelainClean) return Gate::PorcelainDirty;
  return Gate::Fresh; }

inline bool planOk(int32_t canonical, int32_t noDuplicates,
    int32_t precompiled, int32_t noPreferSource,
    int32_t versionCheck, int32_t includeExpansion,
    int32_t freshnessGate, int32_t desktopTranslation) {
  return canonical && noDuplicates && precompiled &&
         noPreferSource && versionCheck && includeExpansion &&
         freshnessGate && desktopTranslation; }
}  // namespace linkpoint::matfresh
