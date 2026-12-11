/* pose_coordination_harness — mirror cycle 454.
 * Android PR #112 pose/rigged-skinning unification
 * (merge ea17f1bc) mirrored to Linux: PR #112's three
 * new FilamentSharedCoreTest cases as decision
 * vectors (poser self-only + dirty marking + frame-0,
 * MESH-only Animesh + JellyDoll tracking, delegation /
 * unified-helper / guard parity), plus reskin order,
 * distance gate, build kind, fallback clamp.
 * Tests the real PoseCoordination.h + C454 contract.
 * No Qt/Filament build claimed; no socket verb. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/PoseCoordination.h"
using namespace linkpoint::pose;
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got %lld want %lld\n", got, want);
    failures++; } }
static void cks(const char* n, const std::string& got,
                const char* want) {
  checks++; int ok = got == want;
  std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) { std::printf("      got [%s] want [%s]\n",
    got.c_str(), want); failures++; } }
static std::string slurp(const std::string& path) {
  std::ifstream in(path); std::stringstream ss;
  ss << in.rdbuf(); return ss.str(); }
static int has(const std::string& hay, const char* needle) {
  return hay.find(needle) != std::string::npos ? 1 : 0; }
int main() {
  /* C454 contract constants/strings */
  { const int64_t want[] = {5,412,630,506,157,3,0,0,5,4};
    for (int i = 0; i < 10; i++) { int64_t v = -1;
      ck("const rc", lp_c454_pose_constant(i, &v), LP_OK);
      ck("const val", v, want[i]); }
    int64_t v; ck("const bad", lp_c454_pose_constant(10, &v),
      LP_INVALID_ARGUMENT);
    ck("const null", lp_c454_pose_constant(0, nullptr),
      LP_INVALID_ARGUMENT);
    ck("const neg", lp_c454_pose_constant(-1, &v),
      LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    for (int i = 0; i < 12; i++) {
      ck("str rc", lp_c454_pose_string(i, &s), LP_OK);
      ck("str nonempty", s && s[0] ? 1 : 0, 1); }
    ck("str bad", lp_c454_pose_string(12, &s),
      LP_INVALID_ARGUMENT);
    lp_c454_pose_string(1, &s);
    cks("poser field", s, "selfPoserOverrides");
    lp_c454_pose_string(3, &s);
    cks("jelly guard", s, "if (st.jellyDolled) return");
    lp_c454_pose_string(4, &s);
    cks("mesh kind", s, "SculptKind.MESH"); }
  /* PR112 test 1: poser self-only + dirty + frame-0 */
  { PoseCoordinatorCore c;
    c.states().resize(2); /* self 50, other 51 */
    PoserOverrides ov{{"mHead", Quat{0.1f,0.2f,0.3f,0.9f}}};
    ck("poser change", c.setSelfPoserOverrides(ov) ? 1 : 0, 1);
    ck("dirty self", c.states()[0].overridesDirty ? 1 : 0, 1);
    ck("dirty other", c.states()[1].overridesDirty ? 1 : 0, 1);
    ck("self gets poser",
       (long long)c.poserOverridesFor(true).size(), 1);
    ck("other empty",
       (long long)c.poserOverridesFor(false).size(), 0);
    ck("self mHead", c.poserOverridesFor(true).count("mHead"), 1);
    /* stepping consumes dirty; equal re-assign no re-dirty */
    for (auto& st : c.states()) st.overridesDirty = false;
    ck("equal no change",
       c.setSelfPoserOverrides(ov) ? 1 : 0, 0);
    ck("equal no dirty", c.states()[0].overridesDirty ? 1 : 0, 0);
    /* changed map re-dirties every tracked state */
    PoserOverrides ov2{{"mHead", Quat{0.f,0.f,0.f,1.f}}};
    ck("poser change2", c.setSelfPoserOverrides(ov2) ? 1 : 0, 1);
    ck("redirty all", c.states()[1].overridesDirty ? 1 : 0, 1);
    /* clearing is a change too */
    for (auto& st : c.states()) st.overridesDirty = false;
    ck("clear changes",
       c.setSelfPoserOverrides(PoserOverrides{}) ? 1 : 0, 1);
    ck("clear dirties", c.states()[0].overridesDirty ? 1 : 0, 1);
    ck("clear self empty",
       (long long)c.poserOverridesFor(true).size(), 0);
    /* frame-0: overrides set before any state exists */
    PoseCoordinatorCore fresh;
    fresh.setSelfPoserOverrides(ov);
    ck("frame0 self posed",
       (long long)fresh.poserOverridesFor(true).size(), 1);
    ck("frame0 other empty",
       (long long)fresh.poserOverridesFor(false).size(), 0); }
  /* C ABI poser verdicts */
  { int32_t ch = -1, dirty = -1;
    ck("poser_set rc", lp_c454_poser_set(1, 2, &ch, &dirty), LP_OK);
    ck("poser_set changed", ch, 1); ck("poser_set dirty", dirty, 2);
    lp_c454_poser_set(0, 2, &ch, &dirty);
    ck("poser_set same", ch, 0); ck("poser_set clean", dirty, 0);
    lp_c454_poser_set(1, 0, &ch, &dirty);
    ck("poser_set none tracked", dirty, 0);
    ck("poser_set neg", lp_c454_poser_set(1, -1, &ch, &dirty),
       LP_INVALID_ARGUMENT);
    ck("poser_set null", lp_c454_poser_set(1, 1, nullptr, &dirty),
       LP_INVALID_ARGUMENT);
    int32_t ap = -1;
    lp_c454_poser_applies(1, &ap); ck("applies self", ap, 1);
    lp_c454_poser_applies(0, &ap); ck("applies other", ap, 0);
    ck("applies null", lp_c454_poser_applies(1, nullptr),
       LP_INVALID_ARGUMENT); }
  /* PR112 test 2: MESH-only Animesh, JellyDoll tracked */
  { int32_t tr = -1;
    lp_c454_animesh_tracked(1, &tr); ck("mesh animesh", tr, 1);
    lp_c454_animesh_tracked(0, &tr); ck("nonmesh animesh", tr, 0);
    ck("animesh null", lp_c454_animesh_tracked(1, nullptr),
       LP_INVALID_ARGUMENT);
    ck("hdr mesh", animeshTracked(true) ? 1 : 0, 1);
    ck("hdr nonmesh", animeshTracked(false) ? 1 : 0, 0); }
  /* Unified reskin decision, exact order */
  { auto dec = [](int skin,int ani,int state,int jelly,
                  long long applied,long long rev){
      int32_t d=-1;
      if (lp_c454_reskin_decision(skin,ani,state,jelly,
          applied,rev,&d)!=LP_OK) return -99;
      return (int)d; };
    ck("reskin ok attach", dec(1,0,1,0,1,2), 4);
    ck("reskin ok animesh", dec(1,1,1,0,1,2), 4);
    ck("skip no skin", dec(0,0,1,0,1,2), 0);
    ck("no skin beats jelly", dec(0,0,1,1,1,2), 0);
    ck("skip no state", dec(1,0,0,0,1,2), 1);
    ck("skip no animesh state", dec(1,1,0,0,1,2), 1);
    ck("skip jelly attach", dec(1,0,1,1,1,2), 2);
    ck("jelly beats revision", dec(1,0,1,1,2,2), 2);
    ck("animesh no jelly guard", dec(1,1,1,1,1,2), 4);
    ck("skip same revision", dec(1,0,1,0,2,2), 3);
    ck("skip same rev animesh", dec(1,1,1,0,7,7), 3);
    ck("revision zero reskin", dec(1,0,1,0,-1,0), 4);
    ck("reskin null", lp_c454_reskin_decision(1,0,1,0,1,2,nullptr),
       LP_INVALID_ARGUMENT); }
  /* Distance gate: GPU vs CPU limit, inclusive */
  { auto within = [](int gpu,double d2,double cpu,double g){
      int32_t w=-1;
      if (lp_c454_within_distance(gpu,d2,cpu,g,&w)!=LP_OK)
        return -99;
      return (int)w; };
    ck("cpu within", within(0, 90, 100, 400), 1);
    ck("cpu at limit", within(0, 100, 100, 400), 1);
    ck("cpu beyond", within(0, 101, 100, 400), 0);
    ck("gpu uses gpu limit", within(1, 300, 100, 400), 1);
    ck("gpu at limit", within(1, 400, 100, 400), 1);
    ck("gpu beyond", within(1, 401, 100, 400), 0);
    ck("zero dist", within(0, 0, 100, 400), 1);
    ck("neg dist invalid", within(0, -1, 100, 400), -99);
    ck("hdr distance",
       withinReskinDistance(true, 400, 100, 400) ? 1 : 0, 1); }
  /* Build kind + pose owner + fallback clamp */
  { auto kind = [](int dec,int skin,int rig,int gpu){
      int32_t k=-1;
      if (lp_c454_build_kind(dec,skin,rig,gpu,&k)!=LP_OK)
        return -99;
      return (int)k; };
    ck("missing asset", kind(0,1,1,1), 0);
    ck("rigged gpu", kind(1,1,1,1), 1);
    ck("rigged cpu", kind(1,1,1,0), 2);
    ck("skin no rigged face static", kind(1,1,0,1), 3);
    ck("no skin static", kind(1,0,1,1), 3);
    ck("plain static", kind(1,0,0,0), 3);
    ck("kind null", lp_c454_build_kind(1,1,1,1,nullptr),
       LP_INVALID_ARGUMENT);
    ck("owner animesh", poseOwnerId(true, 80, 50), 80);
    ck("owner attach", poseOwnerId(false, 81, 50), 50);
    ck("fallback animesh clamp hi",
       fallbackScaleZ(true, 5.f) == 3.f ? 1 : 0, 1);
    ck("fallback animesh clamp lo",
       fallbackScaleZ(true, 0.1f) == 0.5f ? 1 : 0, 1);
    ck("fallback animesh mid",
       fallbackScaleZ(true, 1.8f) == 1.8f ? 1 : 0, 1);
    ck("fallback attach unclamped",
       fallbackScaleZ(false, 5.f) == 5.f ? 1 : 0, 1);
    ck("prioritize self",
       prioritizeStreaming(true,true,999.f,50.f) ? 1 : 0, 1);
    ck("prioritize near",
       prioritizeStreaming(true,false,49.f,50.f) ? 1 : 0, 1);
    ck("prioritize at dist no",
       prioritizeStreaming(true,false,50.f,50.f) ? 1 : 0, 0);
    ck("prioritize off no",
       prioritizeStreaming(false,true,1.f,50.f) ? 1 : 0, 0); }
  /* Unification plan matrix */
  { auto plan = [](int a,int b,int c,int d,int e,int f){
      int32_t ok=-1;
      if (lp_c454_pose_plan(a,b,c,d,e,f,&ok)!=LP_OK) return -99;
      return (int)ok; };
    ck("plan ok", plan(1,0,1,1,1,1), 1);
    ck("plan duplicated state", plan(1,1,1,1,1,1), 0);
    ck("plan no single coordinator", plan(0,0,1,1,1,1), 0);
    ck("plan split helpers", plan(1,0,0,1,1,1), 0);
    ck("plan poser not self-only", plan(1,0,1,0,1,1), 0);
    ck("plan no jelly guard", plan(1,0,1,1,0,1), 0);
    ck("plan nonmesh tracked", plan(1,0,1,1,1,0), 0);
    ck("plan null",
       lp_c454_pose_plan(1,0,1,1,1,1,nullptr),
       LP_INVALID_ARGUMENT); }
  /* Linux audit pinned against real files */
  { std::string hdr = slurp(
      "include/linkpoint_linux/PoseCoordination.h");
    ck("header exists", hdr.empty() ? 0 : 1, 1);
    ck("header qt-free", has(hdr, "#include <Q"), 0);
    ck("header filament-free", has(hdr, "filament/"), 0);
    ck("header gl-free", has(hdr, "#include <GLES"), 0);
    ck("header jelly rule", has(hdr, "SkipJellyDoll"), 1);
    std::string cm = slurp("CMakeLists.txt");
    ck("cmake harness", has(cm, "pose_coordination_harness"), 1);
    ck("cmake header in app",
       has(cm, "include/linkpoint_linux/PoseCoordination.h"), 1);
    std::string doc = slurp(
      "docs/C454-POSE-RIGGED-UNIFY-PARAMETERS.md");
    ck("doc exists", doc.empty() ? 0 : 1, 1);
    ck("doc merge sha", has(doc, "ea17f1bc"), 1);
    ck("doc c429 credit", has(doc, "cycle 429"), 1);
    std::string main_cpp = slurp("src/main.cpp");
    ck("no renderer in main", has(main_cpp, "PoseCoordinator"), 0);
    std::string base_h = slurp("include/linkpoint_base.h");
    ck("abi declared", has(base_h, "lp_c454_reskin_decision"), 1);
    ck("c429 abi credited", has(base_h, "lp_gpu_skin_"), 1); }
  std::printf("pose_coordination_harness: %d checks, "
              "%d failures\n", checks, failures);
  return failures ? 1 : 0;
}
