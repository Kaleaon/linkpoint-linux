/* filament_handle_lifecycle_harness — c628.
 * Android PR #549 Filament handle lifecycles +
 * FOV-on-resize over FilamentHandleLifecycle.h
 * plus the C628 contract. Qt-free; Qt6/Filament
 * Vulkan wiring + base linux .so U-66 pending. */
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/FilamentHandleLifecycle.h"
using namespace linkpoint::filamentlifecycle;
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got %lld want %lld\n", got, want);
    failures++; } }
static void ckd(const char* n, double got, double want) {
  checks++; int ok = std::fabs(got - want) < 1e-9;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got %f want %f\n", got, want);
    failures++; } }
static std::string slurp(const std::string& p) {
  std::ifstream in(p); std::stringstream ss;
  ss << in.rdbuf(); return ss.str(); }
static int has(const std::string& h, const char* n) {
  return h.find(n) != std::string::npos ? 1 : 0; }
static int idxOf(const std::vector<std::string>& v,
                 const char* s) {
  for (size_t i = 0; i < v.size(); i++)
    if (v[i] == s) return (int)i;
  return -1; }
int main() {
  /* C628 contract */
  { const int64_t want[] = {1, 628, 549, 6, 7, 374, 62};
    for (int i = 0; i < 7; i++) { int64_t v = -1;
      ck("const rc", lp_c628_filamentlifecycle_constant(i, &v), LP_OK);
      ck("const val", v, want[i]); }
    int64_t v;
    ck("const bad", lp_c628_filamentlifecycle_constant(7, &v),
       LP_INVALID_ARGUMENT);
    ck("const null", lp_c628_filamentlifecycle_constant(0, nullptr),
       LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    ck("str0 rc", lp_c628_filamentlifecycle_string(0, &s), LP_OK);
    ck("str0", std::string(s) ==
       "include/linkpoint_linux/FilamentHandleLifecycle.h", 1);
    ck("str1 rc", lp_c628_filamentlifecycle_string(1, &s), LP_OK);
    ck("str1", std::string(s) ==
       "filament_handle_lifecycle_harness", 1);
    ck("str3 rc", lp_c628_filamentlifecycle_string(3, &s), LP_OK);
    ck("str3 merge", std::string(s) == kMergeSha, 1);
    ck("str bad", lp_c628_filamentlifecycle_string(4, &s),
       LP_INVALID_ARGUMENT);
    for (int k = 0; k < 4; k++) { int32_t out = -1;
      ck("decision rc", lp_c628_filamentlifecycle_decision(k, &out),
         LP_OK);
      ck("decision val", out, 1); }
    int32_t out;
    ck("decision bad", lp_c628_filamentlifecycle_decision(4, &out),
       LP_INVALID_ARGUMENT);
    ck("plan rc", lp_c628_filamentlifecycle_plan(
         1,1,1,1,1,1,1,1,1,1,&out), LP_OK);
    ck("plan all", out, 1);
    ck("plan rc2", lp_c628_filamentlifecycle_plan(
         1,1,1,1,0,1,1,1,1,1,&out), LP_OK);
    ck("plan gap", out, 0); }
  ck("ok aggregate", filamentLifecycle628Ok(), 1);
  ck("pr", kPr, 549);
  ckd("default fov", kDefaultFovDegrees, 60.0);

  /* D-C628-1/2 skybox single owner + attach gate */
  { SkyboxOwner s; s.init(1);
    ck("active flat", s.activeSkybox, 1);
    ck("scene flat", s.sceneSkybox, 1);
    ck("flat color target", s.flatColorTarget(), 1);
    ck("attach allowed", s.attachAllowed(), 1);
    s.installCubemap(2, 20, true);
    ck("active cubemap", s.activeSkybox, 2);
    ck("scene cubemap", s.sceneSkybox, 2);
    ck("old flat destroyed", s.wasDestroyed(1), 1);
    ck("cubemap installed", s.cubemapInstalled, 1);
    ck("no flat color on cubemap", s.flatColorTarget(), 0);
    ck("cubemap texture owned", s.texture, 20);
    ck("cubemap texture not destroyed",
       s.wasDestroyed(20), 0);
    ck("attach before destroy old",
       idxOf(s.order, "attach:active") >= 0 &&
       idxOf(s.order, "destroy:old-skybox") >
       idxOf(s.order, "attach:active"), 1);
    s.installCubemap(5, 21, true);
    ck("old texture retired", s.retiredTexture, 20);
    ck("retired not yet destroyed", s.wasDestroyed(20), 0);
    s.destroyRetired();
    ck("retired flushed", s.wasDestroyed(20), 1);
    ck("retired cleared", s.retiredTexture, 0);
    ck("new texture kept", s.texture, 21);
    ck("scene not dangling", s.sceneDangling(), 0); }
  { SkyboxOwner s; s.init(1); s.enterStudio(9);
    ck("studio overrides", s.studioOverrides(), 1);
    ck("attach gated", s.attachAllowed(), 0);
    s.installCubemap(2, 20, s.attachAllowed());
    ck("owner transferred", s.activeSkybox, 2);
    ck("scene keeps studio", s.sceneSkybox, 9);
    ck("old destroyed under studio", s.wasDestroyed(1), 1);
    ck("skip recorded",
       idxOf(s.order, "attach:skipped-studio") >= 0, 1);
    s.uninstallToFlat(3, s.attachAllowed());
    ck("uninstall owner flat", s.activeSkybox, 3);
    ck("scene still studio", s.sceneSkybox, 9);
    ck("cubemap destroyed", s.wasDestroyed(2), 1);
    ck("uninstall texture retired (defect5)",
       s.wasDestroyed(20), 0);
    ck("not installed", s.cubemapInstalled, 0);
    ck("flat color target again", s.flatColorTarget(), 3);
    s.leaveStudio();
    ck("scene restored active", s.sceneSkybox, 3);
    ck("studio destroyed", s.wasDestroyed(9), 1);
    ck("restore before studio destroy",
       idxOf(s.order, "destroy:studio-skybox") >
       (int)s.order.size() - 3, 1);
    ck("scene not dangling2", s.sceneDangling(), 0); }
  { SkyboxOwner s; s.init(1); s.enterStudio(9);
    s.destroyAll();
    ck("teardown scene null", s.sceneSkybox, 0);
    ck("teardown studio destroyed", s.wasDestroyed(9), 1);
    ck("teardown active destroyed", s.wasDestroyed(1), 1);
    ck("null before studio destroy",
       idxOf(s.order, "attach:null") <
       idxOf(s.order, "destroy:studio-skybox"), 1); }

  /* D-C628-4 refraction detach-first */
  { RefractionTarget r; r.create(3, 4, 5);
    ck("view attached", r.viewRenderTarget, 3);
    r.destroyTarget();
    ck("empty after destroy", r.empty(), 1);
    ck("detach first",
       idxOf(r.order, "detach:view") <
       idxOf(r.order, "destroy:rt"), 1);
    ck("rt before color",
       idxOf(r.order, "destroy:rt") <
       idxOf(r.order, "destroy:color"), 1);
    ck("color before depth",
       idxOf(r.order, "destroy:color") <
       idxOf(r.order, "destroy:depth"), 1);
    size_t n = r.order.size();
    r.destroyTarget();  // idempotent
    ck("idempotent empty", r.empty(), 1);
    ck("idempotent no extra destroys",
       (long long)r.order.size(), (long long)n + 1);
    r.resize(6, 7, 8);
    ck("resize view new", r.viewRenderTarget, 6);
    ck("resize color new", r.colorTexture, 7); }

  /* D-C628-5 buffer swap-before-destroy */
  { BufferPair p; p.vb = p.boundVb = 10;
    p.ib = p.boundIb = 11; p.positionsVersion = 1;
    ck("rebuild ok",
       p.rebuild(12, 13, 2, true, FailStage::None), 1);
    ck("adopted vb", p.vb, 12);
    ck("bound vb", p.boundVb, 12);
    ck("bound valid", p.boundValid(), 1);
    ck("old vb destroyed", p.wasDestroyed(10), 1);
    ck("old ib destroyed", p.wasDestroyed(11), 1);
    ck("new not destroyed", p.wasDestroyed(12), 0);
    ck("positions adopted", p.positionsVersion, 2);
    ck("rebind before old destroy",
       idxOf(p.order, "rebind:new") <
       idxOf(p.order, "destroy:old-vb"), 1); }
  for (auto fail : {FailStage::AllocVb, FailStage::AllocIb,
                    FailStage::Upload, FailStage::Rebind}) {
    BufferPair p; p.vb = p.boundVb = 10;
    p.ib = p.boundIb = 11; p.positionsVersion = 1;
    ck("failure returns false",
       p.rebuild(12, 13, 2, true, fail), 0);
    ck("old vb kept", p.vb, 10);
    ck("old bound kept", p.boundVb, 10);
    ck("old not destroyed", p.wasDestroyed(10), 0);
    ck("old ib not destroyed", p.wasDestroyed(11), 0);
    ck("positions kept", p.positionsVersion, 1);
    ck("bound still valid", p.boundValid(), 1);
    if (fail != FailStage::AllocVb)
      ck("new vb cleaned", p.wasDestroyed(12), 1);
    if (fail == FailStage::Upload ||
        fail == FailStage::Rebind)
      ck("new ib cleaned", p.wasDestroyed(13), 1); }
  { BufferPair p; p.vb = p.boundVb = 10;
    p.ib = p.boundIb = 11; p.positionsVersion = 1;
    ck("no instance defers",
       p.rebuild(12, 13, 2, false, FailStage::None), 0);
    ck("pending retry", p.pendingRetry, 1);
    ck("defer keeps vb", p.vb, 10);
    ck("defer keeps positions (defect1)",
       p.positionsVersion, 1);
    ck("defer destroys nothing",
       (long long)p.destroyed.size(), 0);
    ck("retry succeeds",
       p.rebuild(12, 13, 2, true, FailStage::None), 1);
    ck("pending cleared", p.pendingRetry, 0); }

  /* D-C628-6 FOV preserved on resize */
  { CameraProjection c; c.fovDegrees = 85.0;
    ckd("resize keeps custom fov",
        c.surfaceChanged(1920, 1080), 85.0);
    ckd("lastApplied synced", c.lastAppliedFov, 85.0);
    ck("no doFrame reapply", c.doFrameNeedsReapply(), 0);
    ckd("aspect", c.aspect, 1920.0 / 1080.0);
    ckd("second resize keeps fov",
        c.surfaceChanged(800, 600), 85.0);
    c.fovDegrees = 70.0;
    ck("changed fov needs reapply",
       c.doFrameNeedsReapply(), 1);
    ckd("resize applies new fov",
        c.surfaceChanged(1024, 768), 70.0);
    ck("synced again", c.doFrameNeedsReapply(), 0); }
  { CameraProjection c;
    ckd("default resize fov", c.surfaceChanged(640, 480), 60.0);
    ckd("zero width ignored", c.surfaceChanged(0, 480), -1.0);
    ckd("zero height ignored", c.surfaceChanged(640, 0), -1.0);
    ckd("negative ignored", c.surfaceChanged(-5, 480), -1.0);
    ck("viewport kept", c.viewportWidth, 640);
    c.fovDegrees = std::numeric_limits<double>::quiet_NaN();
    ckd("nan fov sanitized", c.surfaceChanged(640, 480), 60.0);
    c.fovDegrees = 500.0;
    ckd("huge fov clamped", c.surfaceChanged(640, 480), 150.0);
    c.fovDegrees = 1.0;
    ckd("tiny fov clamped", c.surfaceChanged(640, 480), 10.0);
    ckd("sanitize inf", sanitizeFov(
        std::numeric_limits<double>::infinity()), 60.0); }

  /* Docs/header pins */
  std::string hdr = slurp(
      "include/linkpoint_linux/FilamentHandleLifecycle.h");
  std::string doc = slurp(
      "docs/C628-FILAMENT-HANDLE-LIFECYCLE-PARAMETERS.md");
  ck("hdr merge sha", has(hdr, "0a17ce48"), 1);
  ck("hdr U-66", has(hdr, "U-66"), 1);
  ck("hdr defects", has(hdr, "NOT copied"), 1);
  ck("doc Qt6", has(doc, "Qt6"), 1);
  ck("doc Vulkan", has(doc, "Vulkan"), 1);
  ck("doc pending", has(doc, "pending"), 1);

  std::printf("%s: %d checks, %d failures\n",
              failures ? "FAIL" : "PASS", checks, failures);
  return failures ? 1 : 0;
}
