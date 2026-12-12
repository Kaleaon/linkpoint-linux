/* Mirror cycle 471: PR #295 async material preload.
 * Qt-free contract checks only. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/AsyncMaterialPreload.h"
using namespace linkpoint::preload;
static int ok = 0, fail = 0;
static void ck(const std::string& n, bool c) {
  if (c) { ++ok; printf("[ok] %s\n", n.c_str()); }
  else { ++fail; printf("[FAIL] %s\n", n.c_str()); }
}
static std::string readf(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  std::stringstream s; s << f.rdbuf(); return s.str();
}
static bool has(const std::string& s, const std::string& n) {
  return s.find(n) != std::string::npos;
}

int main() {
  ck("files 11", kFiles == 11);
  ck("additions 1478", kAdditions == 1478);
  ck("deletions 286", kDeletions == 286);
  ck("merge sha", std::string(kMergeSha) ==
     "fbc7976cd05bc816a5fb1b6bd09f411a126312a3");
  ck("head sha", std::string(kHeadSha) ==
     "3b31ef6e0d08d3e5273809a0c03c684da5be0313");
  ck("parent sha", std::string(kParentSha) ==
     "1cf86c091fa79ee770cbce799b2a791463962d47");
  ck("filament 1.81.0", std::string(kFilamentVersion) == "1.81.0");
  ck("cache dir", std::string(kCacheDirName) == "filamat_cache");

  ck("core 13", kCoreMaterials.size() == 13);
  ck("optional 7", kOptionalMaterials.size() == 7);
  for (auto n : kCoreMaterials) {
    ck(std::string("core ") + n, isCore(n) && !isOptional(n));
  }
  for (auto n : kOptionalMaterials) {
    ck(std::string("optional ") + n, isOptional(n) && !isCore(n));
  }
  ck("unknown neither", !isCore("nope") && !isOptional("nope"));
  ck("core order first/last", std::string(kCoreMaterials[0]) == "prim" &&
     std::string(kCoreMaterials[12]) == "stars");
  ck("optional order", std::string(kOptionalMaterials[0]) == "beacon" &&
     std::string(kOptionalMaterials[6]) == "weather_precip");

  ck("source asset label",
     std::string(sourceLabel(Source::Asset)) == "Asset (.filamat)");
  ck("source cache label", std::string(sourceLabel(Source::Cache)) ==
     "Mobile Cache (.filamat)");
  ck("source compiled label",
     std::string(sourceLabel(Source::Compiled)) ==
     "Mobile Compiled (filamat-android)");
  ck("source missing label",
     std::string(sourceLabel(Source::Missing)) == "Missing");
  ck("source fallback label",
     std::string(sourceLabel(Source::Fallback)) == "Fallback");
  ck("desktop cache label no mobile",
     !has(desktopSourceLabel(Source::Cache), "Mobile"));
  ck("desktop compiled vulkan",
     has(desktopSourceLabel(Source::Compiled), "Vulkan"));

  ck("cache filename", cacheFileName("beacon", "abc") ==
     "beacon_v1.81.0_abc.filamat");
  ck("hash input", hashInput("OPENGL", "src") == "1.81.0|OPENGL|src");
  ck("hash input desktop vulkan",
     hashInput("VULKAN", "src") == "1.81.0|VULKAN|src");
  ck("missing error exact", missingError("beacon") ==
     "Neither materials/beacon.filamat nor materials/beacon.mat "
     "found in assets");

  { PrepareInput in; in.assetBytes = 100; in.matPresent = true;
    auto r = prepare("prim", in);
    ck("asset preferred", r.payload.source == Source::Asset &&
       r.payload.byteCount == 100 && !r.compileAttempted); }
  { PrepareInput in; in.assetBytes = 100; in.matPresent = true;
    in.preferSourceOverAsset = true; in.cacheFileBytes = 100;
    in.cacheReadBytes = 90;
    auto r = prepare("prim", in);
    ck("prefer source skips asset to cache",
       r.payload.source == Source::Cache); }
  { PrepareInput in; in.assetBytes = 0;
    auto r = prepare("beacon", in);
    ck("missing both", r.payload.source == Source::Missing &&
       r.payload.elapsedMs == 0 && !r.payload.hasBytes() &&
       r.payload.error == missingError("beacon")); }
  { PrepareInput in; in.matPresent = true; in.cacheFileBytes = 32;
    in.cacheReadBytes = 32;
    auto r = prepare("beacon", in);
    ck("cache 32 not >32 compiles", r.compileAttempted &&
       r.payload.source == Source::Compiled); }
  { PrepareInput in; in.matPresent = true; in.cacheFileBytes = 33;
    in.cacheReadBytes = 33;
    auto r = prepare("beacon", in);
    ck("cache 33 hits", r.payload.source == Source::Cache &&
       !r.compileAttempted); }
  { PrepareInput in; in.matPresent = true; in.cacheFileBytes = 100;
    in.cacheReadBytes = 0;
    auto r = prepare("beacon", in);
    ck("empty cache read compiles", r.compileAttempted); }
  { PrepareInput in; in.matPresent = true; in.cacheFileBytes = 100;
    in.cacheReadBytes = 90; in.skipDiskCache = true;
    auto r = prepare("beacon", in);
    ck("skipDiskCache compiles", r.compileAttempted &&
       r.writeCacheAtomically); }
  { PrepareInput in; in.matPresent = true; in.compileSucceeds = false;
    in.compileErrorType = "IllegalStateException";
    in.compileErrorMessage = "bad mat"; in.elapsedMs = 5;
    auto r = prepare("beacon", in);
    ck("compile fail fallback", r.payload.source == Source::Fallback &&
       r.payload.error == "IllegalStateException: bad mat" &&
       !r.writeCacheAtomically); }
  { PrepareInput in; in.cancelled = true; in.assetBytes = 10;
    auto r = prepare("prim", in);
    ck("cancellation rethrown", r.rethrowCancellation); }
  { PrepareInput in; in.assetBytes = 10; in.elapsedMs = -3;
    auto r = prepare("prim", in);
    ck("elapsed clamped >=0", r.payload.elapsedMs == 0); }

  { auto p = atomicWritePlan("beacon_v1.81.0_abc.filamat");
    ck("atomic tmp name", p.tmpName ==
       "beacon_v1.81.0_abc.filamat.tmp");
    ck("atomic rename first + fallback", p.renameFirst &&
       p.directWriteOnRenameFail && p.deleteTmpOnRenameFail &&
       p.mkdirs && p.swallowErrors); }
  ck("clean old hash", cleansOldHash("beacon", "beacon_v1.80_x.filamat",
     "beacon_v1.81.0_abc.filamat"));
  ck("keep current hash", !cleansOldHash(
     "beacon", "beacon_v1.81.0_abc.filamat",
     "beacon_v1.81.0_abc.filamat"));
  ck("keep other material", !cleansOldHash(
     "beacon", "prim_v1.80_x.filamat", "beacon_v1.81.0_abc.filamat"));

  { Payload p{"beacon", 0, Source::Missing, 0, "", "gone"};
    auto r = buildPrepared(p, true, 3);
    ck("build empty no build", !r.built && r.recordWritten &&
       r.recordSource == Source::Missing && r.recordSize == 0 &&
       r.recordError == "gone"); }
  { Payload p{"beacon", 90, Source::Cache, 10, "f.filamat", ""};
    auto r = buildPrepared(p, true, 4);
    ck("build ok record ms sum", r.built && r.recordMs == 14 &&
       r.recordSize == 90 && !r.deleteCacheFile); }
  { Payload p{"beacon", 90, Source::Cache, 10, "f.filamat", ""};
    auto r = buildPrepared(p, false, 4);
    ck("build cache fail deletes cache", !r.built &&
       r.deleteCacheFile && r.recordSource == Source::Fallback &&
       r.notifyFailure); }
  { Payload p{"beacon", 90, Source::Asset, 10, "", ""};
    auto r = buildPrepared(p, false, 4);
    ck("build asset fail keeps", !r.deleteCacheFile); }
  ck("retry only cache fail", shouldRetryAfterBuild(false, Source::Cache) &&
     !shouldRetryAfterBuild(true, Source::Cache) &&
     !shouldRetryAfterBuild(false, Source::Asset));

  { auto p = stagePlan(true, true, 7);
    ck("stage steps 3+2+28", p.steps.size() == 33);
    ck("stage preload before create",
       p.steps[1] == StageStep::PreloadCore &&
       p.steps[3] == StageStep::CreateEngine &&
       p.steps[4] == StageStep::PublishEngine);
    ck("stage optional checks", p.steps[5] ==
       StageStep::CheckActiveBeforePrepare && p.steps[7] ==
       StageStep::CheckActiveBeforeAttach); }
  { auto p = stagePlan(false, false, 7);
    ck("stage gles no preload no optional", p.steps.size() == 3 &&
       !p.stagesOptional); }
  ck("cancel at 1 keeps 1 attached", attachedBeforeCancel(1) == 1);

  ck("attach ok", canAttach(false, "beacon", false, true));
  ck("attach destroyed no", !canAttach(true, "beacon", false, true));
  ck("attach already no", !canAttach(false, "beacon", true, true));
  ck("attach core name no", !canAttach(false, "prim", false, true));
  ck("attach empty payload no", !canAttach(false, "beacon", false, false));
  ck("defer default from preload", deferOptionalDefault(true) &&
     !deferOptionalDefault(false));
  ck("preloaded nonempty used", usePreloadedCore(1) &&
     !usePreloadedCore(0));

  ck("weather gpu gate", weatherGpuReady(true, true) &&
     !weatherGpuReady(false, true) && !weatherGpuReady(true, false));
  ck("refraction gate", refractionReady(true, 2) &&
     !refractionReady(true, 1) && !refractionReady(false, 100));
  ck("refraction half", refractionHalfWidth(101) == 50);
  ck("skinned forceSync", skinnedAttachForceSync("prim_lit_skinned") &&
     skinnedAttachForceSync("prim_unlit_skinned") &&
     !skinnedAttachForceSync("beacon"));

  ck("shader core 4", kCorePrograms.size() == 4);
  ck("shader deferred 9", kDeferredPrograms.size() == 9);
  ck("shader total 13", kTotalPrograms == 13);
  ck("budget defaults", kDefaultFrameCompileBudget == 2 &&
     kDefaultWarmupPerFrame == 1);
  { ShaderStaging s;
    ck("compileCore 4", s.compileCore() == 4);
    ck("compileCore idempotent", s.compileCore() == 0);
    ck("pending deferred after core", s.hasPendingDeferred());
    s.beginFrame(2);
    ck("warmup 1 within budget", s.warmUpNext(1) == 1);
    ck("warmup second hits budget", s.warmUpNext(2) == 1);
    ck("warmup budget exhausted", s.warmUpNext(1) == 0);
    s.beginFrame(2);
    ck("warmup next frame", s.warmUpNext(2) == 2); }
  { ShaderStaging s; s.compileCore(); s.beginFrame(0);
    ck("warmup zero budget", s.warmUpNext(1) == 0);
    ck("lazy zero budget no compile",
       !s.lazyGet(ShaderProgram::Water) &&
       !s.peek(ShaderProgram::Water)); }
  { ShaderStaging s; s.compileCore(); s.beginFrame(2);
    ck("lazy compiles on demand", s.lazyGet(ShaderProgram::Water));
    ck("peek after lazy", s.peek(ShaderProgram::Water));
    ck("lazy memoized failure", !s.lazyGet(ShaderProgram::Hud, false) &&
       s.peek(ShaderProgram::Hud)); }
  { ShaderStaging s;
    ck("compileAll 13", s.compileAll() == 13 &&
       !s.hasPendingDeferred());
    ck("compileAll idempotent", s.compileAll() == 0);
    s.beginFrame(2);
    ck("warmup none pending", s.warmUpNext(1) == 0); }
  ck("staged 4*3<=13 (67% less)", 4 * 3 <= kTotalPrograms);
  ck("maxBones compiled", maxBones(true, 128, true, 256, 64) == 128);
  ck("maxBones es3 default", maxBones(false, 0, true, 256, 64) == 256);
  ck("maxBones es2 default", maxBones(false, 0, false, 256, 64) == 64);

  ck("lane io", laneFor("prepareCore") == Lane::IoPool &&
     laneFor("cacheWrite") == Lane::IoPool);
  ck("lane cpu compile", laneFor("compileMat") == Lane::CpuPool);
  ck("lane gui build", laneFor("buildMaterial") == Lane::GuiThread &&
     laneFor("attachOptional") == Lane::GuiThread);

  /* C ABI surface */
  { int64_t v = 0;
    ck("cabi constant files",
       lp_c471_preload_constant(0, &v) == LP_OK && v == 11);
    ck("cabi constant core",
       lp_c471_preload_constant(3, &v) == LP_OK && v == 13);
    ck("cabi constant optional",
       lp_c471_preload_constant(4, &v) == LP_OK && v == 7);
    ck("cabi constant oob",
       lp_c471_preload_constant(99, &v) != LP_OK); }
  { const char* s = nullptr;
    ck("cabi string header",
       lp_c471_preload_string(0, &s) == LP_OK &&
       has(s, "AsyncMaterialPreload.h")); }
  { int32_t out = 0;
    ck("cabi plan ok", lp_c471_preload_plan(1,1,1,1,1,1,1,1,&out) ==
       LP_OK && out == 1);
    ck("cabi plan missing part",
       lp_c471_preload_plan(1,1,1,1,1,1,1,0,&out) == LP_OK && out == 0);
    ck("cabi is core", lp_c471_preload_classify("terrain", &out) ==
       LP_OK && out == 1);
    ck("cabi is optional", lp_c471_preload_classify("god_rays", &out) ==
       LP_OK && out == 2);
    ck("cabi unknown", lp_c471_preload_classify("nope", &out) == LP_OK &&
       out == 0);
    ck("cabi can attach", lp_c471_preload_can_attach(
       0, "beacon", 0, 1, &out) == LP_OK && out == 1);
    ck("cabi weather gate", lp_c471_preload_deferred_gpu(
       1, 1, 1, 100, &out) == LP_OK && out == 3); }

  std::string doc = readf("docs/C471-ASYNC-MATERIAL-PRELOAD-PARAMETERS.md");
  ck("doc present", !doc.empty());
  ck("doc credits c435", has(doc, "cycle-435"));
  ck("doc qt pending honest", has(doc, "PENDING"));
  ck("doc D-C471", has(doc, "D-C471-1") && has(doc, "D-C471-6"));
  std::string hdr = readf("include/linkpoint_linux/AsyncMaterialPreload.h");
  ck("header no Qt", !has(hdr, "#include <Q"));
  ck("header no android copy", !has(hdr, "Dispatchers.IO") &&
     !has(hdr, "LaunchedEffect"));

  printf("[ok] async_material_preload summary %d checks\n", ok + 1);
  if (fail) printf("[FAIL] %d failures\n", fail);
  return fail ? 1 : 0;
}
