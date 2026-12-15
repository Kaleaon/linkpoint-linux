/* Mirror cycle 604 harness: ViewportHost. */
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include "linkpoint_linux/ViewportHost.h"
#include "linkpoint_base.h"
using namespace linkpoint::viewporthost;
static int ok = 0, fail = 0;
static void ck(const char* n, long long got, long long want) {
  if (got == want) { ok++; std::printf("  [ok] %s\n", n); }
  else { fail++; std::printf("  [FAIL] %s got=%lld want=%lld\n", n, got, want); }
}
int main() {
  ck("cycle", kCycle, 604);
  ck("origin files", kOriginFiles, 20);
  ck("origin +1249", kOriginAdditions, 1249);
  ck("origin -3700", kOriginDeletions, 3700);
  ck("origin sha len", (long long)std::string(kOriginSha).size(), 40);
  ck("head sha len", (long long)std::string(kHeadSha).size(), 40);
  ck("base sha len", (long long)std::string(kBaseSha).size(), 40);
  ck("terrain cells cap", kTerrainMaxCells, 64);
  ck("prim cache cap", kPrimCacheCapacity, 256);
  ck("tex uploads frame", kTextureUploadsPerFrame, 4);
  ck("tex resident cap", kTextureResidentCap, 192);
  /* D-1 one host */
  ck("unified allowed", stackAllowed(Stack::UnifiedHost), 1);
  ck("legacy world refused", stackAllowed(Stack::LegacyWorldViewport), 0);
  ck("legacy metal refused", stackAllowed(Stack::LegacyFilamentMetal), 0);
  ck("legacy docked refused", stackAllowed(Stack::LegacyDockedFilament), 0);
  { HostKey a{Backend::FilamentVulkan, 1};
    ck("same key reuse", shouldRecreate(a, a), 0);
    ck("backend switch recreates",
       shouldRecreate(a, {Backend::GlFallback, 1}), 1);
    ck("window switch recreates",
       shouldRecreate(a, {Backend::FilamentVulkan, 2}), 1);
    SessionViewState s{1, 2, 3, 42};
    SessionViewState t = surviveRecreate(s);
    ck("camera survives", t.camX == 1 && t.camY == 2 && t.camZ == 3, 1);
    ck("selection survives", (long long)t.selectedLocalId, 42);
  }
  /* D-2 terrain + water */
  { TerrainKey a{123, 4096};
    ck("same terrain no rebuild", terrainRebuild(a, a), 0);
    ck("fingerprint change rebuilds", terrainRebuild(a, {124, 4096}), 1);
    ck("size change rebuilds", terrainRebuild(a, {123, 1024}), 1);
    ck("cells clamp high", clampCells(256), 64);
    ck("cells clamp low", clampCells(0), 1);
    ck("cells inside", clampCells(32), 32);
    ck("water finite", waterHeightUsable(20.0), 1);
    ck("water nan refused",
       waterHeightUsable(std::numeric_limits<double>::quiet_NaN()), 0);
    ck("water inf refused",
       waterHeightUsable(std::numeric_limits<double>::infinity()), 0);
    ck("water applies", applyWaterHeight(20.0, 21.5) == 21.5, 1);
    ck("water keeps last good",
       applyWaterHeight(20.0,
           std::numeric_limits<double>::quiet_NaN()) == 20.0, 1);
  }
  /* D-3 prim cache */
  ck("prim hit", (int)primAdmit(true, 256, 256), 0);
  ck("prim admit new", (int)primAdmit(false, 10, 10), 1);
  ck("prim admit evicting", (int)primAdmit(false, 256, 200), 2);
  ck("prim refused pinned", (int)primAdmit(false, 256, 256), 3);
  ck("prim evictable zero", primEvictable(0), 1);
  ck("prim pinned not evictable", primEvictable(2), 0);
  /* D-4 textures */
  ck("uploads none", uploadsThisFrame(0), 0);
  ck("uploads under", uploadsThisFrame(3), 3);
  ck("uploads capped", uploadsThisFrame(99), 4);
  ck("uploads negative", uploadsThisFrame(-5), 0);
  ck("evict unbound first", textureEvictSafe(false, true), 1);
  ck("evict bound refused", textureEvictSafe(true, true), 0);
  ck("evict no unbind refused", textureEvictSafe(false, false), 0);
  ck("resident at cap", textureResidentOk(192), 1);
  ck("resident over cap", textureResidentOk(193), 0);
  ck("resident negative", textureResidentOk(-1), 0);
  /* D-5 scene store */
  { SceneSync s{3, 100};
    SceneSync r = regionChanged(s);
    ck("region clears", r.objects, 0);
    ck("region bumps gen", r.generation, 4);
    ck("logout clears", loggedOut(s).objects, 0);
    ck("current gen accepted", acceptUpdate(r, 4), 1);
    ck("stale gen ignored", acceptUpdate(r, 3), 0);
    ck("kill removes", afterKill(100, 5), 95);
    ck("kill floors zero", afterKill(2, 5), 0);
  }
  /* D-6 LOD histogram */
  ck("lod near", lodBucket(0), 0);
  ck("lod mid", lodBucket(20), 1);
  ck("lod far", lodBucket(64), 2);
  ck("lod horizon", lodBucket(500), 3);
  ck("lod negative invalid", lodBucket(-1), -1);
  ck("lod nan invalid",
     lodBucket(std::numeric_limits<double>::quiet_NaN()), -1);
  { int b[4] = {10, 20, 30, 40};
    ck("histogram sums", histogramConsistent(b, 5, 105), 1);
    ck("histogram mismatch", histogramConsistent(b, 5, 100), 0);
    int neg[4] = {-1, 0, 0, 0};
    ck("histogram negative", histogramConsistent(neg, 1, 0), 0);
  }
  /* D-7 graphics settings */
  { GraphicsSettings g{1, false, 1};
    ck("graphics valid", graphicsValid(g), 1);
    ck("graphics ssao oob", graphicsValid({4, false, 1}), 0);
    ck("graphics aa3 msaa valid (c614)", graphicsValid({1, false, 3}), 1);
    ck("graphics aa oob", graphicsValid({1, false, 4}), 0);
    ck("graphics unchanged noop", graphicsChanged(g, g), 0);
    ck("graphics ssr change", graphicsChanged(g, {1, true, 1}), 1);
    ck("graphics applies", applyGraphics(g, {3, true, 2}).ssaoQuality, 3);
    ck("graphics keeps last good",
       applyGraphics(g, {9, true, 2}).ssaoQuality, 1);
  }
  ck("defects not copied", defectsNotCopied(), 1);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("plan fail closed", planOk(1,1,1,1,1,1,1,1,1,0), 0);
  /* ABI */
  { int64_t v = 0; const char* str = nullptr; int32_t d = 0;
    ck("abi const cycle", lp_c604_viewporthost_constant(1, &v) == LP_OK && v == 604, 1);
    ck("abi const null", lp_c604_viewporthost_constant(0, nullptr) != LP_OK, 1);
    ck("abi const oob", lp_c604_viewporthost_constant(99, &v) != LP_OK, 1);
    ck("abi string", lp_c604_viewporthost_string(1, &str) == LP_OK && std::string(str) == "viewport_host_harness", 1);
    ck("abi string oob", lp_c604_viewporthost_string(99, &str) != LP_OK, 1);
    for (int i = 0; i < 4; i++) ck("abi decision", lp_c604_viewporthost_decision(i, &d) == LP_OK && d == 1, 1);
    ck("abi decision oob", lp_c604_viewporthost_decision(99, &d) != LP_OK, 1);
    ck("abi plan", lp_c604_viewporthost_plan(1,1,1,1,1,1,1,1,1,1,&d) == LP_OK && d == 1, 1);
    ck("abi plan fail", lp_c604_viewporthost_plan(1,1,1,1,1,1,1,1,1,0,&d) == LP_OK && d == 0, 1);
  }
  std::printf("viewport_host: %d [ok], %d [FAIL]\n", ok, fail);
  return fail ? 1 : 0;
}
