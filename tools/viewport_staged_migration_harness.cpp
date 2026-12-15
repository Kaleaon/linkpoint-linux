/* Mirror cycle 614 harness: ViewportStagedMigration. */
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include "linkpoint_linux/ViewportStagedMigration.h"
#include "linkpoint_linux/ViewportHost.h"
#include "linkpoint_base.h"
using namespace linkpoint::viewportstaged;
static int ok = 0, fail = 0;
static void ck(const char* n, long long got, long long want) {
  if (got == want) { ok++; std::printf("  [ok] %s\n", n); }
  else { fail++; std::printf("  [FAIL] %s got=%lld want=%lld\n", n, got, want); }
}
static std::string slurp(const char* p) {
  std::ifstream in(p); std::stringstream ss; ss << in.rdbuf(); return ss.str();
}
int main() {
  ck("cycle", kCycle, 614);
  ck("files", kOriginFiles, 14);
  ck("additions", kOriginAdditions, 355);
  ck("deletions", kOriginDeletions, 93);
  ck("opt-in default off", kOptInDefault, 0);
  ck("opt-in key", std::string(kOptInKey) ==
     "linkpoint.experimentalFilamentEngine", 1);
  /* D-1 staged selection: all four combinations */
  { auto s = selectEngine(Tier::Full, false);
    ck("full no opt-in proven", (int)s.engine, (int)Engine::Proven);
    ck("full tier preserved", (int)s.tier, (int)Tier::Full);
    ck("no banner", s.banner, 0); }
  { auto s = selectEngine(Tier::Full, true);
    ck("full opt-in experimental", (int)s.engine,
       (int)Engine::ExperimentalFilament); }
  { auto s = selectEngine(Tier::Reduced, true);
    ck("reduced opt-in stays proven", (int)s.engine, (int)Engine::Proven);
    ck("reduced tier preserved", (int)s.tier, (int)Tier::Reduced); }
  { auto s = selectEngine(Tier::Reduced, false);
    ck("reduced proven", (int)s.engine, (int)Engine::Proven); }
  ck("parse true", parseOptIn("true"), 1);
  ck("parse 1", parseOptIn("1"), 1);
  ck("parse yes", parseOptIn("yes"), 1);
  ck("parse false", parseOptIn("false"), 0);
  ck("parse empty", parseOptIn(""), 0);
  ck("parse junk", parseOptIn("TRUE"), 0);
  /* D-2 fallback */
  { auto s = afterInitFailure(selectEngine(Tier::Full, true), true);
    ck("exp fail proven", (int)s.engine, (int)Engine::Proven);
    ck("exp fail reduced", (int)s.tier, (int)Tier::Reduced);
    ck("exp fail banner", s.banner, 1); }
  { auto s = afterInitFailure(selectEngine(Tier::Full, true), false);
    ck("exp+proven fail unavailable", (int)s.engine,
       (int)Engine::Unavailable);
    ck("unavailable shown", showUnavailable(s.engine), 1); }
  { auto s = afterInitFailure(selectEngine(Tier::Full, false), true);
    ck("proven fail unavailable", (int)s.engine,
       (int)Engine::Unavailable); }
  ck("proven not unavailable", showUnavailable(Engine::Proven), 0);
  ck("key opt-in toggle", selectionKeyChanged(Tier::Full, false,
     Tier::Full, true), 1);
  ck("key tier change", selectionKeyChanged(Tier::Full, false,
     Tier::Reduced, false), 1);
  ck("key same", selectionKeyChanged(Tier::Full, true,
     Tier::Full, true), 0);
  /* D-3 view effects: SSAO tiers exact */
  EffectsPlan lastGood;
  { auto p = configureViewEffects({0, 0, false}, lastGood);
    ck("ssao0 off", p.aoEnabled, 0); ck("aa0 none",
       p.fxaa || p.taa || p.msaa, 0);
    ck("aa0 samples", p.msaaSampleCount, 1); ck("ssr off", p.ssr, 0); }
  { auto p = configureViewEffects({1, 1, true}, lastGood);
    ck("ssao1 on", p.aoEnabled, 1);
    ck("ssao1 quality low", (int)p.aoQuality, (int)Quality::Low);
    ck("ssao1 lowpass low", (int)p.aoLowPass, (int)Quality::Low);
    ck("ssao1 up low", (int)p.aoUpsampling, (int)Quality::Low);
    ck("ssao1 res half", p.aoResolution == 0.5, 1);
    ck("aa1 fxaa only", p.fxaa && !p.taa && !p.msaa, 1);
    ck("ssr on", p.ssr, 1); }
  { auto p = configureViewEffects({2, 2, false}, lastGood);
    ck("ssao2 quality med", (int)p.aoQuality, (int)Quality::Medium);
    ck("ssao2 lowpass med", (int)p.aoLowPass, (int)Quality::Medium);
    ck("ssao2 up low", (int)p.aoUpsampling, (int)Quality::Low);
    ck("ssao2 res half", p.aoResolution == 0.5, 1);
    ck("aa2 taa only", !p.fxaa && p.taa && !p.msaa, 1); }
  { auto p = configureViewEffects({3, 3, true}, lastGood);
    ck("ssao3 quality high", (int)p.aoQuality, (int)Quality::High);
    ck("ssao3 lowpass high", (int)p.aoLowPass, (int)Quality::High);
    ck("ssao3 up high", (int)p.aoUpsampling, (int)Quality::High);
    ck("ssao3 res full", p.aoResolution == 1.0, 1);
    ck("aa3 msaa only", !p.fxaa && !p.taa && p.msaa, 1);
    ck("aa3 samples 4", p.msaaSampleCount, 4); }
  /* defects: out-of-range rejected whole, last-good retained */
  { auto good = configureViewEffects({2, 3, true}, lastGood);
    auto p = configureViewEffects({4, 0, false}, good);
    ck("ssao4 rejected not clamped", p.aoQuality == Quality::Medium &&
       p.msaa && p.ssr, 1);
    p = configureViewEffects({0, 4, false}, good);
    ck("aa4 rejected not all-off", p.msaa && p.aoEnabled, 1);
    p = configureViewEffects({-1, 0, false}, good);
    ck("ssao-1 rejected", p.msaa, 1);
    p = configureViewEffects({0, -1, false}, good);
    ck("aa-1 rejected", p.msaa, 1); }
  ck("effects valid max", effectsValid({3, 3, true}), 1);
  ck("effects invalid ssao", effectsValid({4, 0, false}), 0);
  ck("effects invalid aa", effectsValid({0, 4, false}), 0);
  /* c604 repair: AA mode 3 now valid in ViewportHost too */
  ck("c604 aa3 valid", linkpoint::viewporthost::graphicsValid(
     {1, false, 3}), 1);
  ck("c604 aa4 invalid", linkpoint::viewporthost::graphicsValid(
     {1, false, 4}), 0);
  /* D-4 MeshLod detail vectors (origin test shape) */
  ck("detail near large", selectDetail(2, meshRadius(4, 4, 4), 1.0), 3);
  ck("detail far small", selectDetail(100, meshRadius(.5, .5, .5), 1.0), 0);
  ck("detail tan boundary", selectDetail(4, 1, 1.0), 3);
  ck("detail rounding", selectDetail(29, 1, 1.0), 0);
  ck("detail factor", selectDetail(8, 1, 2.0), 3);
  ck("detail factor floor", selectDetail(1, 1, 0.0), 0);
  ck("detail zero radius", selectDetail(10, 0, 1.0), 0);
  ck("radius unit", meshRadius(2, 0, 0) == 1.0, 1);
  /* histogram: origin vectors + avatar/HUD/draw exclusion */
  { std::vector<LodObject> objs = {
      {false, false, 2, 0, 0, 4, 4, 4},
      {false, false, 100, 0, 0, .5, .5, .5},
      {false, false, 250, 0, 0, 2, 2, 2},
      {true, false, 3, 0, 0, .5, .5, 1.8},
      {false, true, 0, 0, 0, .5, .5, .5}};
    auto c = computeLodHistogram(objs, 0, 0, 0, 128, 1.0);
    ck("hist valid", c.valid, 1);
    ck("hist high", c.highLod, 1);
    ck("hist lowest", c.lowest, 1);
    ck("hist total", c.total(), 2);
    ck("hist excluded 3", c.excluded, 3); }
  { double nan = std::numeric_limits<double>::quiet_NaN();
    std::vector<LodObject> objs = {{false, false, nan, 0, 0, 4, 4, 4}};
    auto c = computeLodHistogram(objs, 0, 0, 0, 128, 1.0);
    ck("nan object excluded not high", c.highLod == 0 && c.excluded == 1, 1);
    ck("nan camera invalid",
       computeLodHistogram(objs, nan, 0, 0, 128, 1.0).valid, 0);
    ck("nan draw invalid",
       computeLodHistogram(objs, 0, 0, 0, nan, 1.0).valid, 0);
    ck("negative draw invalid",
       computeLodHistogram(objs, 0, 0, 0, -1, 1.0).valid, 0);
    ck("nan lodFactor invalid",
       computeLodHistogram(objs, 0, 0, 0, 128, nan).valid, 0);
    ck("empty hist", computeLodHistogram({}, 0, 0, 0, 128, 1.0).total(), 0); }
  /* D-5 camera tracker */
  { CameraTracker t;
    ck("camera default", t.x == 128 && t.y == 128 && t.z == 22, 1);
    ck("camera note", t.note(10, 20, 30) && t.z == 30, 1);
    double nan = std::numeric_limits<double>::quiet_NaN();
    ck("camera nan refused", !t.note(nan, 0, 0) && t.x == 10, 1);
    t.reset(); ck("camera reset", t.x == 128 && t.z == 22, 1); }
  /* D-6 ingest */
  ck("ingest none", (int)ingestKind(0), (int)Ingest::None);
  ck("ingest single", (int)ingestKind(1), (int)Ingest::Single);
  ck("ingest batch", (int)ingestKind(2), (int)Ingest::Batch);
  ck("ingest batch large", (int)ingestKind(500), (int)Ingest::Batch);
  { auto k = killedIds({1, 2, 3}, {2, 4});
    ck("killed diff", k == std::set<uint32_t>({1, 3}), 1);
    ck("killed none", killedIds({1}, {1, 2}).empty(), 1);
    ck("killed all", killedIds({1, 2}, {}).size(), 2); }
  { IngestState s; s.lastVersion = 7; s.ids = {1, 2};
    s.camera.note(1, 2, 3);
    ck("same version no ingest", s.shouldIngest(7), 0);
    ck("new version ingest", s.shouldIngest(8), 1);
    s.clear();
    ck("clear version -1", s.lastVersion, -1);
    ck("clear ids empty", (long long)s.ids.size(), 0);
    ck("clear camera reset", s.camera.z == 22, 1);
    ck("after clear ingest", s.shouldIngest(7), 1); }
  ck("hud predicate", isHudAttachment(false, true), 1);
  ck("avatar not hud", isHudAttachment(true, true), 0);
  ck("worn hud self", wornHud(true, true), 1);
  ck("worn hud other", wornHud(true, false), 0);
  /* D-7 unavailable host */
  { auto h = unavailableHost(true);
    ck("host title", std::string(h.title) == "3D Viewport Unavailable", 1);
    ck("host button shown", h.showButton, 1);
    ck("host accessible id",
       std::string(h.accessibleId) == "world_viewport_host", 1);
    ck("host no handler no button", unavailableHost(false).showButton, 0); }
  /* D-8 SDK gate */
  ck("sdk present ok", sdkGateOk(true), 1);
  ck("sdk absent fail-closed", sdkGateOk(false), 0);
  ck("sdk failure names tree",
     std::string(sdkGateFailure()).find("missing") != std::string::npos, 1);
  ck("defects not copied", defectsNotCopied(), 1);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("plan not ok", planOk(1,1,1,1,1,1,1,1,1,0), 0);
  /* ABI surface */
  { int64_t v = 0;
    ck("abi cycle", lp_c614_viewportstaged_constant(1, &v) == LP_OK && v == 614, 1);
    ck("abi origin pr", lp_c614_viewportstaged_constant(2, &v) == LP_OK && v == 216, 1);
    ck("abi bad index", lp_c614_viewportstaged_constant(99, &v) != LP_OK, 1);
    const char* s = nullptr;
    ck("abi string", lp_c614_viewportstaged_string(0, &s) == LP_OK &&
       std::string(s).find("ViewportStagedMigration") != std::string::npos, 1);
    int32_t d = 0;
    for (int i = 0; i < 4; ++i)
      ck("abi decision", lp_c614_viewportstaged_decision(i, &d) == LP_OK && d == 1, 1);
    ck("abi plan", lp_c614_viewportstaged_plan(1,1,1,1,1,1,1,1,1,1,&d) == LP_OK && d == 1, 1); }
  /* Qt entry wiring present (behaviour, not origin scrape) */
  { std::string main = slurp("src/main.cpp");
    /* c617: host + selection moved into the widget. */
    std::string widget =
        slurp("src/ViewportHostWidget.cpp") +
        slurp("include/linkpoint_linux/ViewportHostWidget.h");
    ck("main central viewport host",
       main.find("setCentralWidget(viewportHost)") !=
           std::string::npos &&
       widget.find("world_viewport_host") !=
           std::string::npos, 1);
    ck("main opt-in persisted",
       main.find("kOptInKey") != std::string::npos, 1);
    ck("main staged selection",
       widget.find("selectEngine") != std::string::npos, 1); }
  std::printf("viewport_staged_migration: %d ok, %d fail\n", ok, fail);
  return fail ? 1 : 0;
}
