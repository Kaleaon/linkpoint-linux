#pragma once
/* Mirror cycle 471 (Linux): Android PR #295 async material
 * preloading + staged renderer initialization.
 * Qt-free policy contract; desktop translation D-C471-1..6 in
 * docs/C471-ASYNC-MATERIAL-PRELOAD-PARAMETERS.md.
 * Credits cycle-435 predictive preload (texture/mesh warming,
 * 2/frame) — this is material payload staging, not duplicated. */
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::preload {

inline constexpr int kFiles = 11;
inline constexpr int kAdditions = 1478;
inline constexpr int kDeletions = 286;
inline constexpr const char* kMergeSha =
    "fbc7976cd05bc816a5fb1b6bd09f411a126312a3";
inline constexpr const char* kHeadSha =
    "3b31ef6e0d08d3e5273809a0c03c684da5be0313";
inline constexpr const char* kParentSha =
    "1cf86c091fa79ee770cbce799b2a791463962d47";
inline constexpr const char* kFilamentVersion = "1.81.0";
inline constexpr const char* kCacheDirName = "filamat_cache";
inline constexpr int64_t kMinCacheBytesExclusive = 32;

inline constexpr std::array<const char*, 13> kCoreMaterials = {
    "prim", "prim_blend", "prim_lit", "prim_lit_mask", "particle",
    "particle_add", "flat", "terrain", "sky", "water", "underwater",
    "clouds", "stars"};
inline constexpr std::array<const char*, 7> kOptionalMaterials = {
    "beacon", "prim_lit_skinned", "prim_lit_skinned_mask",
    "prim_unlit_skinned", "aurora_sky", "god_rays", "weather_precip"};

inline bool isCore(const std::string& n) {
  return std::find(kCoreMaterials.begin(), kCoreMaterials.end(), n) !=
         kCoreMaterials.end();
}
inline bool isOptional(const std::string& n) {
  return std::find(kOptionalMaterials.begin(), kOptionalMaterials.end(),
                   n) != kOptionalMaterials.end();
}

enum class Source { Asset, Cache, Compiled, Missing, Fallback };
inline const char* sourceLabel(Source s) {
  switch (s) {
    case Source::Asset: return "Asset (.filamat)";
    case Source::Cache: return "Mobile Cache (.filamat)";
    case Source::Compiled: return "Mobile Compiled (filamat-android)";
    case Source::Missing: return "Missing";
    case Source::Fallback: return "Fallback";
  }
  return "Missing";
}
/* D-C471-3: desktop labels never claim mobile compilation. */
inline const char* desktopSourceLabel(Source s) {
  switch (s) {
    case Source::Asset: return "Bundled (.filamat)";
    case Source::Cache: return "Desktop Cache (.filamat)";
    case Source::Compiled: return "Desktop Compiled (matc Vulkan)";
    case Source::Missing: return "Missing";
    case Source::Fallback: return "Fallback";
  }
  return "Missing";
}

struct Payload {
  std::string name;
  int64_t byteCount = 0; /* 0 == null/empty bytes */
  Source source = Source::Missing;
  int64_t elapsedMs = 0;
  std::string cacheFilePath;
  std::string error;
  bool hasBytes() const { return byteCount > 0; }
};

inline std::string cacheFileName(const std::string& name,
                                 const std::string& hash) {
  return name + "_v" + kFilamentVersion + "_" + hash + ".filamat";
}
inline std::string hashInput(const std::string& targetApi,
                             const std::string& matSource) {
  return std::string(kFilamentVersion) + "|" + targetApi + "|" + matSource;
}
inline std::string missingError(const std::string& name) {
  return "Neither materials/" + name + ".filamat nor materials/" + name +
         ".mat found in assets";
}

struct PrepareInput {
  bool preferSourceOverAsset = false;
  bool skipDiskCache = false;
  int64_t assetBytes = 0;
  bool matPresent = false;
  int64_t cacheFileBytes = 0;
  int64_t cacheReadBytes = 0;
  bool compileSucceeds = true;
  bool cancelled = false;
  std::string compileErrorType = "Error";
  std::string compileErrorMessage;
  int64_t elapsedMs = 0;
};
struct PrepareResult {
  Payload payload;
  bool rethrowCancellation = false;
  bool writeCacheAtomically = false;
  bool compileAttempted = false;
};
/* Exact prepareMaterialPayloadWithProvider ordering. */
inline PrepareResult prepare(const std::string& name,
                             const PrepareInput& in) {
  PrepareResult r;
  r.payload.name = name;
  r.payload.elapsedMs = std::max<int64_t>(0, in.elapsedMs);
  if (in.cancelled) { r.rethrowCancellation = true; return r; }
  if (!in.preferSourceOverAsset && in.assetBytes > 0) {
    r.payload.byteCount = in.assetBytes;
    r.payload.source = Source::Asset;
    return r;
  }
  if (!in.matPresent) {
    r.payload.source = Source::Missing;
    r.payload.elapsedMs = 0;
    r.payload.error = missingError(name);
    return r;
  }
  if (!in.skipDiskCache &&
      in.cacheFileBytes > kMinCacheBytesExclusive &&
      in.cacheReadBytes > 0) {
    r.payload.byteCount = in.cacheReadBytes;
    r.payload.source = Source::Cache;
    r.payload.cacheFilePath = cacheFileName(name, "hash");
    return r;
  }
  r.compileAttempted = true;
  if (!in.compileSucceeds) {
    r.payload.source = Source::Fallback;
    r.payload.error = in.compileErrorType + ": " + in.compileErrorMessage;
    return r;
  }
  r.payload.byteCount = 1;
  r.payload.source = Source::Compiled;
  r.payload.cacheFilePath = cacheFileName(name, "hash");
  r.writeCacheAtomically = true;
  return r;
}

struct AtomicWritePlan {
  bool mkdirs = true;
  std::string tmpName;
  bool renameFirst = true;
  bool directWriteOnRenameFail = true;
  bool deleteTmpOnRenameFail = true;
  bool swallowErrors = true;
};
inline AtomicWritePlan atomicWritePlan(const std::string& cacheFile) {
  AtomicWritePlan p;
  p.tmpName = cacheFile + ".tmp";
  return p;
}
inline bool cleansOldHash(const std::string& name,
                          const std::string& file,
                          const std::string& current) {
  return file.rfind(name + "_v", 0) == 0 && file != current;
}

struct BuildResult {
  bool built = false;
  bool recordWritten = true;
  Source recordSource = Source::Missing;
  int64_t recordSize = 0;
  int64_t recordMs = 0;
  std::string recordError;
  bool deleteCacheFile = false;
  bool notifyFailure = false;
};
/* buildPreparedMaterial: main/GUI thread only (D-C471-1). */
inline BuildResult buildPrepared(const Payload& p, bool buildSucceeds,
                                 int64_t buildMs) {
  BuildResult r;
  if (!p.hasBytes()) {
    r.recordSource = p.source;
    r.recordMs = p.elapsedMs;
    r.recordError = p.error;
    return r;
  }
  r.recordMs = p.elapsedMs + buildMs;
  if (buildSucceeds) {
    r.built = true;
    r.recordSource = p.source;
    r.recordSize = p.byteCount;
    return r;
  }
  r.recordSource = Source::Fallback;
  r.notifyFailure = true;
  r.deleteCacheFile =
      p.source == Source::Cache && !p.cacheFilePath.empty();
  return r;
}
/* loadOrCompile corrupted-cache retry: exactly once, skipDiskCache. */
inline bool shouldRetryAfterBuild(bool built, Source s) {
  return !built && s == Source::Cache;
}

/* Staged coordinator (StagedMaterialPreloader exact order). */
enum class StageStep {
  CheckActive, PreloadCore, CheckActive2, CreateEngine, PublishEngine,
  CheckActiveBeforePrepare, PrepareOptional, CheckActiveBeforeAttach,
  AttachOptional
};
struct StagePlan {
  std::vector<StageStep> steps;
  bool stagesOptional = false;
};
inline StagePlan stagePlan(bool needsCorePreload, bool isFilamentRenderer,
                           size_t optionalCount) {
  StagePlan p;
  if (needsCorePreload) {
    p.steps.push_back(StageStep::CheckActive);
    p.steps.push_back(StageStep::PreloadCore);
  }
  p.steps.push_back(StageStep::CheckActive2);
  p.steps.push_back(StageStep::CreateEngine);
  p.steps.push_back(StageStep::PublishEngine);
  p.stagesOptional = isFilamentRenderer;
  if (p.stagesOptional)
    for (size_t i = 0; i < optionalCount; ++i) {
      p.steps.push_back(StageStep::CheckActiveBeforePrepare);
      p.steps.push_back(StageStep::PrepareOptional);
      p.steps.push_back(StageStep::CheckActiveBeforeAttach);
      p.steps.push_back(StageStep::AttachOptional);
    }
  return p;
}
/* Cancellation before prepare/attach stops remaining optionals;
 * already-attached stay attached (Android test vector). */
inline size_t attachedBeforeCancel(size_t cancelAtIndex) {
  return cancelAtIndex;
}

/* Materials.attachOptionalMaterial guards. */
inline bool canAttach(bool destroyed, const std::string& name,
                      bool alreadyLoaded, bool payloadHasBytes) {
  return !destroyed && isOptional(name) && !alreadyLoaded &&
         payloadHasBytes;
}
/* deferOptionalMaterials defaults to preloadedCorePayloads != null. */
inline bool deferOptionalDefault(bool hasPreloadedCore) {
  return hasPreloadedCore;
}
/* Preloaded core load: nonempty bytes bypass asset read; record
 * elapsed = prepare elapsed + build ms. */
inline bool usePreloadedCore(int64_t bytes) { return bytes > 0; }

/* Deferred GPU allocations. */
inline bool weatherGpuReady(bool precipActive, bool materialPresent) {
  return precipActive && materialPresent;
}
inline bool refractionReady(bool stereoPreview, int viewportWidth) {
  return stereoPreview && viewportWidth >= 2;
}
inline int refractionHalfWidth(int viewportWidth) {
  return viewportWidth / 2;
}
/* Skinned attach re-syncs with forceSync; beacon upgrades fallback. */
inline bool skinnedAttachForceSync(const std::string& name) {
  return name == "prim_lit_skinned" ||
         name == "prim_lit_skinned_mask" ||
         name == "prim_unlit_skinned";
}

/* GLES staged shader library (exact; Linux Vulkan analogue D-C471-5,
 * never wired as GLES on desktop). */
enum class ShaderProgram {
  Sky, Terrain, PrimLit, PrimUnlit, Water, RiggedMesh, Hud, Particle,
  ShadowDepth, ShadowRigged, PostBloom, GodRays, WeatherPrecip
};
inline constexpr std::array<ShaderProgram, 4> kCorePrograms = {
    ShaderProgram::Sky, ShaderProgram::Terrain, ShaderProgram::PrimLit,
    ShaderProgram::PrimUnlit};
inline constexpr std::array<ShaderProgram, 9> kDeferredPrograms = {
    ShaderProgram::Water, ShaderProgram::RiggedMesh, ShaderProgram::Hud,
    ShaderProgram::Particle, ShaderProgram::ShadowDepth,
    ShaderProgram::ShadowRigged, ShaderProgram::PostBloom,
    ShaderProgram::GodRays, ShaderProgram::WeatherPrecip};
inline constexpr int kDefaultFrameCompileBudget = 2;
inline constexpr int kDefaultWarmupPerFrame = 1;
inline constexpr int kTotalPrograms = 13;

struct ShaderStaging {
  std::vector<ShaderProgram> attempted;
  int frameBudget = INT32_MAX;
  int compilesThisFrame = 0;
  bool isAttempted(ShaderProgram p) const {
    return std::find(attempted.begin(), attempted.end(), p) !=
           attempted.end();
  }
  bool hasPendingDeferred() const {
    for (auto p : kDeferredPrograms)
      if (!isAttempted(p)) return true;
    return false;
  }
  int compileCore() {
    int n = 0;
    for (auto p : kCorePrograms)
      if (!isAttempted(p)) { attempted.push_back(p); ++n; }
    return n;
  }
  int compileAll() {
    int n = 0;
    for (auto p : kCorePrograms)
      if (!isAttempted(p)) { attempted.push_back(p); ++n; }
    for (auto p : kDeferredPrograms)
      if (!isAttempted(p)) { attempted.push_back(p); ++n; }
    return n;
  }
  void beginFrame(int maxCompiles = kDefaultFrameCompileBudget) {
    frameBudget = std::max(0, maxCompiles);
    compilesThisFrame = 0;
  }
  int warmUpNext(int maxPrograms = kDefaultWarmupPerFrame) {
    if (!hasPendingDeferred() || maxPrograms <= 0) return 0;
    int limit = std::min(maxPrograms,
                         std::max(0, frameBudget - compilesThisFrame));
    if (limit <= 0) return 0;
    int n = 0;
    for (auto p : kDeferredPrograms) {
      if (n >= limit) break;
      if (!isAttempted(p)) {
        attempted.push_back(p);
        ++compilesThisFrame;
        ++n;
      }
    }
    return n;
  }
  /* Lazy get: compiles only if unattempted and budget remains;
   * failure is memoized via attempted (no retry storm). */
  bool lazyGet(ShaderProgram p, bool compileSucceeds = true) {
    if (isAttempted(p)) return compileSucceeds;
    if (compilesThisFrame >= frameBudget) return false;
    attempted.push_back(p);
    ++compilesThisFrame;
    return compileSucceeds;
  }
  bool peek(ShaderProgram p) const { return isAttempted(p); }
};
/* maxBones without forcing rigged compile: compiled value else
 * ES3/ES2 catalog default (injected; values not in PR diff). */
inline int maxBones(bool riggedCompiled, int compiledBones, bool preferEs3,
                    int es3Default, int es2Default) {
  if (riggedCompiled) return compiledBones;
  return preferEs3 ? es3Default : es2Default;
}

/* Threading contract: IO pool = asset/cache, CPU pool = compile,
 * GUI thread = Filament build/attach. */
enum class Lane { IoPool, CpuPool, GuiThread };
inline Lane laneFor(const std::string& op) {
  if (op == "prepareCore" || op == "assetRead" || op == "cacheWrite")
    return Lane::IoPool;
  if (op == "compileMat") return Lane::CpuPool;
  return Lane::GuiThread; /* build/attach/createEngine */
}

inline bool planOk(int core, int optional, int prepare, int staged,
                   int attach, int deferredGpu, int shaderStaging,
                   int desktop) {
  return core && optional && prepare && staged && attach &&
         deferredGpu && shaderStaging && desktop;
}

}  // namespace linkpoint::preload
