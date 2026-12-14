/* layered_test_strategy_harness — mirror cycle 565, PR #573. */
#include <cstdio>
#include <cstring>
#include "linkpoint_base.h"
#include "linkpoint_linux/LayeredTestStrategy.h"
using namespace linkpoint::layeredtest;
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got %lld want %lld\n", got, want);
    failures++; } }
static void cks(const char* n, const char* got, const char* want) {
  checks++; int ok = got && std::strcmp(got, want) == 0;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) failures++; }
int main() {
  ck("pr", kPr, 573); ck("cycle", kCycle, 565);
  ck("files", kFiles, 17); ck("add", kAdditions, 4040);
  ck("del", kDeletions, 295); ck("sdk", kRobolectricSdk, 35);
  ck("api", kManagedApi, 34); ck("ci timeout", kCiTimeoutMin, 60);
  ck("unit timeout", kUnitTimeoutMin, 5);
  ck("heap", kUnitHeapGb, 2); ck("decisions", kDecisions, 8);
  cks("robolectric", kRobolectric, "4.14.1");
  cks("android-all", kAndroidAll, "15-robolectric-12650502-i7");
  cks("device", kManagedDevice, "pixel6Api34Atd");
  cks("context", kRequiredContext,
      "verify / Android App Instrumentation & JNI Tests");
  cks("platform", kLinuxPlatform, "offscreen");
  /* layers */
  ck("headless", (int)layerFor(false,false,false), 0);
  ck("compositor", (int)layerFor(true,false,false), 1);
  ck("native", (int)layerFor(true,true,false), 2);
  ck("live", (int)layerFor(false,false,true), 3);
  ck("live wins", (int)layerFor(true,true,true), 3);
  ck("hermetic L1", hermetic(Layer::HeadlessUi), 1);
  ck("hermetic L2", hermetic(Layer::Compositor), 1);
  ck("hermetic L3", hermetic(Layer::NativeSmoke), 1);
  ck("not hermetic L4", hermetic(Layer::LiveGate), 0);
  ck("pass", (int)verdict(true,true,false,true), 0);
  ck("fail", (int)verdict(true,false,false,true), 1);
  ck("silent skip fail", (int)verdict(false,true,false,true), 1);
  ck("preflight skip", (int)verdict(false,false,true,false), 2);
  ck("unavailable", (int)verdict(false,false,false,false), 3);
  ck("skip not pass", countsAsPass(Verdict::SkippedPreflight), 0);
  ck("unavail not pass", countsAsPass(Verdict::Unavailable), 0);
  ck("pass counts", countsAsPass(Verdict::Pass), 1);
  /* seam */
  ck("seam ok", seamOk({true,true,true,false}), 1);
  ck("seam prod must init", seamOk({true,false,true,false}), 0);
  ck("seam test must skip", seamOk({false,true,true,false}), 0);
  ck("seam services", seamOk({true,true,false,false}), 0);
  ck("seam no base so", seamOk({true,true,true,true}), 0);
  /* deps */
  ck("pin 4.14.1", isPinnedVersion("4.14.1"), 1);
  ck("pin android-all", isPinnedVersion(kAndroidAll), 1);
  ck("pin 1.6.1", isPinnedVersion("1.6.1"), 1);
  ck("pin 1.2.1", isPinnedVersion("1.2.1"), 1);
  ck("pin 1.6.2", isPinnedVersion("1.6.2"), 1);
  ck("latest rejected", isPinnedVersion("latest"), 0);
  ck("plus rejected", isPinnedVersion("+"), 0);
  ck("range rejected", isPinnedVersion("4.+"), 0);
  ck("empty rejected", isPinnedVersion(""), 0);
  ck("star rejected", isPinnedVersion("1.0*"), 0);
  ck("dep ok", depPlanOk({true,true,true,true,false}), 1);
  ck("dep download bad", depPlanOk({true,true,true,true,true}), 0);
  ck("dep offline req", depPlanOk({true,true,false,true,false}), 0);
  ck("dep checksum req", depPlanOk({true,true,true,false,false}), 0);
  ck("forks 8", parallelForks(8), 4);
  ck("forks 1", parallelForks(1), 1);
  ck("forks 0", parallelForks(0), 1);
  ck("forks 3", parallelForks(3), 1);
  /* deep links */
  auto l1 = routeLink("secondlife://Ahern/128/128/25");
  ck("slurl kind", (int)l1.kind, 0);
  cks("slurl loc", l1.startLocation.c_str(), "Ahern/128/128/25");
  ck("slurl persists", persistsStartLocation(l1.kind), 1);
  auto l2 = routeLink(
      "https://maps.secondlife.com/secondlife/Ahern/128/128/25");
  ck("maps kind", (int)l2.kind, 1);
  cks("maps loc", l2.startLocation.c_str(), "Ahern/128/128/25");
  ck("maps persists", persistsStartLocation(l2.kind), 1);
  ck("presence", (int)routeLink(
      "secondlife://app/presence/friends").kind, 2);
  ck("voice", (int)routeLink("secondlife://app/voice").kind, 3);
  ck("presence no persist", persistsStartLocation(
      LinkKind::PresenceFriends), 0);
  ck("voice no persist", persistsStartLocation(LinkKind::Voice), 0);
  ck("http rejected", (int)routeLink("http://x.test/").kind, 4);
  ck("file rejected", (int)routeLink("file:///etc/passwd").kind, 4);
  ck("empty rejected", (int)routeLink("").kind, 4);
  ck("bare sl rejected", (int)routeLink("secondlife://").kind, 4);
  ck("bare maps rejected", (int)routeLink(
      "https://maps.secondlife.com/secondlife/").kind, 4);
  ck("creds rejected", (int)routeLink(
      "secondlife://user:pass@Ahern/1/2/3").kind, 4);
  ck("control rejected", (int)routeLink(
      "secondlife://Ahern\n/1").kind, 4);
  ck("oversize rejected", (int)routeLink(
      "secondlife://" + std::string(3000, 'a')).kind, 4);
  ck("rejected no loc", routeLink("http://x/").startLocation
      .empty(), 1);
  /* login UI */
  LoginUi s; s.user = "Kal"; s.password = "secret";
  s.focusOnPassword = true;
  ck("masked default", s.passwordVisible, 0);
  ck("pack default", s.pack == "pipboy", 1);
  auto t = togglePassword(s);
  ck("toggle shows", t.passwordVisible, 1);
  ck("toggle back", togglePassword(t).passwordVisible, 0);
  ck("focus loss remasks", focusLost(t).passwordVisible, 0);
  ck("focus loss clears", focusLost(t).focusOnPassword, 0);
  auto w = switchPack(t, "swiss");
  ck("pack switched", w.pack == "swiss", 1);
  ck("pack keeps user", w.user == "Kal", 1);
  ck("pack keeps pw", w.password == "secret", 1);
  ck("pack keeps focus", w.focusOnPassword, 1);
  ck("pack no submit", w.submitted, 0);
  ck("semantics ok", loginSemanticsOk(w, true, true), 1);
  ck("semantics names req", loginSemanticsOk(w, false, true), 0);
  ck("semantics kbd req", loginSemanticsOk(w, true, false), 0);
  LoginUi sub = w; sub.submitted = true;
  ck("semantics no submit", loginSemanticsOk(sub, true, true), 0);
  /* components / XDG */
  ck("xdg shared", xdgSubdirOk("shared"), 1);
  ck("xdg updates", xdgSubdirOk("updates"), 1);
  ck("xdg bug", xdgSubdirOk("bug_reports"), 1);
  ck("xdg other", xdgSubdirOk("cache"), 0);
  ck("join ok", safeJoin("shared", "a.txt"), 1);
  ck("join traversal", safeJoin("shared", "../a"), 0);
  ck("join abs", safeJoin("shared", "/etc/passwd"), 0);
  ck("join subdir", safeJoin("shared", "x/y"), 0);
  ck("join empty", safeJoin("shared", ""), 0);
  ck("join bad sub", safeJoin("etc", "a"), 0);
  ck("components ok", componentsOk({1,1,1,1,1}), 1);
  ck("components desktop", componentsOk({0,1,1,1,1}), 0);
  ck("components dbus", componentsOk({1,0,1,1,1}), 0);
  ck("components units", componentsOk({1,1,0,1,1}), 0);
  /* native smoke */
  ck("astc block", blockBytes(TexFormat::Astc4x4), 16);
  ck("etc2eac block", blockBytes(TexFormat::Etc2EacRgba8), 16);
  ck("etc2rgb block", blockBytes(TexFormat::Etc2Rgb8), 8);
  ck("mip 4x4 astc", (long long)mipBytes(TexFormat::Astc4x4,4,4),
     16+16+16);
  ck("mip 1x1 rgb", (long long)mipBytes(TexFormat::Etc2Rgb8,1,1), 8);
  ck("mip 8x8 astc", (long long)mipBytes(TexFormat::Astc4x4,8,8),
     64+16+16+16);
  ck("mip bad w", (long long)mipBytes(TexFormat::Astc4x4,0,4), -1);
  ck("mip bad h", (long long)mipBytes(TexFormat::Astc4x4,4,-1), -1);
  ck("native pass", (int)nativeVerdict({1,1,1,1}), 0);
  ck("native symbols", (int)nativeVerdict({1,0,1,1}), 1);
  ck("native lifecycle", (int)nativeVerdict({1,1,0,1}), 1);
  ck("native unavail", (int)nativeVerdict({0,0,0,0}), 3);
  ck("native unavail not pass",
     countsAsPass(nativeVerdict({0,0,0,0})), 0);
  /* CI */
  CiGate g{true,true,true,true,true,true,60};
  ck("ci ok pr", ciGateOk(g, true), 1);
  ck("ci ok push", ciGateOk(g, false), 1);
  CiGate g2 = g; g2.cacheReadOnlyOnPr = false;
  ck("ci pr cache", ciGateOk(g2, true), 0);
  ck("ci push cache ok", ciGateOk(g2, false), 1);
  CiGate g3 = g; g3.timeoutMin = 30;
  ck("ci timeout pin", ciGateOk(g3, true), 0);
  CiGate g4 = g; g4.requiredContext = false;
  ck("ci context req", ciGateOk(g4, true), 0);
  CiGate g5 = g; g5.reportAlways = false;
  ck("ci report req", ciGateOk(g5, true), 0);
  CiGate g6 = g; g6.strictVerification = false;
  ck("ci strict req", ciGateOk(g6, true), 0);
  /* ABI */
  const int64_t want[] = {573,565,17,4040,295,35,34,60};
  for (int i = 0; i < 8; i++) { int64_t v = -1;
    ck("abi const rc", lp_c565_test_constant(i, &v), LP_OK);
    ck("abi const val", v, want[i]); }
  int64_t v; ck("abi const bad", lp_c565_test_constant(8, &v),
                LP_INVALID_ARGUMENT);
  ck("abi const null", lp_c565_test_constant(0, nullptr),
     LP_INVALID_ARGUMENT);
  const char* str = nullptr;
  ck("abi str0 rc", lp_c565_test_string(0, &str), LP_OK);
  cks("abi str0", str, "include/linkpoint_linux/LayeredTestStrategy.h");
  ck("abi str1 rc", lp_c565_test_string(1, &str), LP_OK);
  cks("abi str1", str, "layered_test_strategy_harness");
  ck("abi str2 rc", lp_c565_test_string(2, &str), LP_OK);
  cks("abi str2", str, "docs/C565-LAYERED-TEST-STRATEGY-PARAMETERS.md");
  ck("abi str3 rc", lp_c565_test_string(3, &str), LP_OK);
  cks("abi str3", str, "offscreen");
  ck("abi str bad", lp_c565_test_string(4, &str),
     LP_INVALID_ARGUMENT);
  for (int k = 0; k < 4; k++) { int32_t o = -1;
    ck("abi decision rc", lp_c565_test_decision(k, &o), LP_OK);
    ck("abi decision val", o, 1); }
  int32_t o; ck("abi decision bad", lp_c565_test_decision(4, &o),
                LP_INVALID_ARGUMENT);
  ck("abi plan rc", lp_c565_test_plan(1,1,1,1,1,1,1,1,1,1,&o), LP_OK);
  ck("abi plan val", o, 1);
  ck("abi plan false rc",
     lp_c565_test_plan(1,1,1,1,1,1,1,1,1,0,&o), LP_OK);
  ck("abi plan false", o, 0);
  ck("planOk", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("planOk false", planOk(1,1,1,1,1,1,1,1,1,0), 0);
  std::printf("%s: %d checks, %d failures\n",
              failures ? "FAIL" : "PASS", checks, failures);
  return failures ? 1 : 0;
}
