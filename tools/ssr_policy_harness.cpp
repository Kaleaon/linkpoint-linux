/* Mirror cycle 516 harness: PR #386 SSR slice. */
#include "linkpoint_linux/SsrPolicy.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::ssr;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool feq(float a, float b) { return std::fabs(a - b) < 1e-6f; }
int main() {
  ck("pr 386", kPr == 386);
  ck("merge sha len", std::strlen(kMergeSha) == 40);
  ck("head sha len", std::strlen(kHeadSha) == 40);
  ck("pref/codec keys",
     std::strcmp(kPrefKey, "ssr_enabled") == 0 &&
     std::strcmp(kCodecKey, "ssr") == 0);
  ck("default off", kDefault == false);
  ck("params exact", feq(kThickness, 0.10f) &&
     feq(kBias, 0.01f) && feq(kMaxDistance, 3.0f) &&
     feq(kStride, 2.0f));
  ck("nearest penalty const 0.6",
     std::fabs(kNearestPenalty - 0.6) < 1e-9);
  /* D-C516-2 preset ladder off x4 then on x3 */
  for (int lvl = 0; lvl < 4; lvl++)
    ck("preset ssr off tier", presetEnabled(lvl) == false);
  for (int lvl = 4; lvl < 7; lvl++)
    ck("preset ssr on tier", presetEnabled(lvl) == true);
  ck("preset clamp low", presetEnabled(-3) == false);
  ck("preset clamp high", presetEnabled(99) == true);
  ck("exact match kept", !breaksExactMatch(2, false) &&
     !breaksExactMatch(6, true));
  ck("custom ssr breaks exact", breaksExactMatch(2, true) &&
     breaksExactMatch(6, false));
  ck("nearest penalty 0", nearestPenalty(2, false) == 0 &&
     nearestPenalty(6, true) == 0);
  ck("nearest penalty 0.6 mismatch",
     std::fabs(nearestPenalty(2, true) - 0.6) < 1e-9 &&
     std::fabs(nearestPenalty(6, false) - 0.6) < 1e-9);
  /* D-C516-3 resolve */
  { auto p = resolve(true, true, false, false);
    ck("on+ibl effective", p.effective && p.stored &&
       p.dynamicSkyIbl && !p.throttled &&
       p.requiresPostProcessing);
    ck("on params", feq(p.thickness, 0.10f) &&
       feq(p.bias, 0.01f) && feq(p.maxDistance, 3.0f) &&
       feq(p.stride, 2.0f)); }
  { auto p = resolve(false, true, false, false);
    ck("stored off stays off", !p.effective &&
       !p.requiresPostProcessing); }
  { auto p = resolve(true, false, false, false);
    ck("ibl gate holds ssr", !p.effective && p.stored &&
       !p.requiresPostProcessing && !p.throttled); }
  { auto p = resolve(false, false, false, false);
    ck("off no ibl", !p.effective &&
       !p.requiresPostProcessing); }
  for (int guard = 0; guard < 2; guard++) {
    bool bat = guard == 0;
    auto p = resolve(true, true, bat, !bat);
    ck("throttled ssr held", !p.effective && p.stored &&
       p.throttled && !p.requiresPostProcessing);
    auto q = resolve(true, false, bat, !bat);
    ck("throttled no ibl held", !q.effective &&
       !q.requiresPostProcessing);
  }
  ck("battery thermal coherent",
     resolve(true, true, true, false) ==
         resolve(true, true, false, true) &&
     resolve(false, true, true, false) ==
         resolve(false, true, false, true));
  ck("both guards throttled",
     !resolve(true, true, true, true).effective);
  ck("profile params pinned when off (defect e source)",
     feq(resolve(false, true, false, false).thickness,
         0.10f));
  ck("post iff effective ssr",
     resolve(true, true, false, false)
             .requiresPostProcessing &&
     !resolve(true, false, false, false)
              .requiresPostProcessing &&
     !resolve(true, true, true, false)
              .requiresPostProcessing);
  ck("combined post taa term",
     combinedRequiresPost(true,
                          resolve(false, true, false, false)));
  ck("combined post ssr term",
     combinedRequiresPost(false,
                          resolve(true, true, false, false)));
  ck("combined post neither",
     !combinedRequiresPost(false,
                           resolve(true, false, false, false)));
  ck("combined post both",
     combinedRequiresPost(true,
                          resolve(true, true, false, false)));
  ck("profile equality",
     resolve(true, true, false, false) ==
         resolve(true, true, false, false) &&
     !(resolve(true, true, false, false) ==
       resolve(true, false, false, false)));
  /* D-C516-4 guards/UI: checked unmasked, editable */
  ck("toggle enabled filament",
     toggleEnabled(true, false, false, true));
  ck("toggle enabled battery (defect b)",
     toggleEnabled(true, true, false, true));
  ck("toggle enabled thermal (coherent)",
     toggleEnabled(true, false, true, true));
  ck("toggle enabled no ibl (defect b)",
     toggleEnabled(true, false, false, false));
  ck("toggle off non-filament",
     !toggleEnabled(false, false, false, true));
  ck("checked is stored on", checked(true));
  ck("checked is stored off", !checked(false));
  ck("summary on",
     summary(true, false, false, true, true) == Summary::On);
  ck("summary off",
     summary(true, false, false, true, false) == Summary::Off);
  ck("summary needs ibl",
     summary(true, false, false, false, true) ==
         Summary::NeedsIbl);
  ck("summary needs ibl stored off",
     summary(true, false, false, false, false) ==
         Summary::NeedsIbl);
  ck("summary battery",
     summary(true, true, false, true, true) ==
         Summary::BatterySaver);
  ck("summary thermal (defect a)",
     summary(true, false, true, true, true) ==
         Summary::Thermal);
  ck("summary battery before thermal",
     summary(true, true, true, true, true) ==
         Summary::BatterySaver);
  ck("summary battery before needs ibl",
     summary(true, true, false, false, true) ==
         Summary::BatterySaver);
  ck("summary thermal before needs ibl",
     summary(true, false, true, false, true) ==
         Summary::Thermal);
  ck("summary unsupported first",
     summary(false, true, true, false, true) ==
         Summary::Unsupported);
  /* D-C516-5 codec */
  { auto d = decodeCodec(true, true);
    ck("codec explicit on", d.enabled && !d.needsReview); }
  { auto d = decodeCodec(true, false);
    ck("codec explicit off", !d.enabled && !d.needsReview); }
  { auto d = decodeCodec(false, true);
    ck("codec legacy default+flag (defect d)",
       !d.enabled && d.needsReview); }
  /* D-C516-6 dirty sync */
  { SyncState s;
    ck("initial dirty", s.dirty && s.current == false);
    ck("set same no dirty change", !s.set(false));
    ck("set new dirties", s.set(true) && s.dirty);
    auto p = resolve(true, true, false, false);
    ck("should sync dirty", s.shouldSync(p));
    s.markApplied(p);
    ck("applied clears dirty", !s.dirty && !s.shouldSync(p));
    ck("ibl change resyncs",
       s.shouldSync(resolve(true, false, false, false)));
    ck("throttle change resyncs",
       s.shouldSync(resolve(true, true, true, false)));
    s.markDirty();
    ck("guard/ibl/glow markDirty", s.shouldSync(p)); }
  { auto o = optionsFor(resolve(true, true, false, false));
    ck("options on fields", o.enabled &&
       feq(o.thickness, 0.10f) && feq(o.bias, 0.01f) &&
       feq(o.maxDistance, 3.0f) && feq(o.stride, 2.0f) &&
       o.postProcessing); }
  { auto o = optionsFor(resolve(true, false, false, false));
    ck("options held zeroes stale (defect e)", !o.enabled &&
       o.thickness == 0 && o.bias == 0 &&
       o.maxDistance == 0 && o.stride == 0 &&
       !o.postProcessing); }
  { auto o = optionsFor(resolve(true, true, false, true));
    ck("options throttled zeroes stale", !o.enabled &&
       o.thickness == 0 && !o.postProcessing); }
  /* D-C516-6 glow/post plan */
  { auto plan = resolvePost(false, false, false,
                            GradeCurve::Neutral, true);
    ck("post ssr only linear neutral", plan.needsPost &&
       plan.toneMapper == ToneMapper::Linear &&
       plan.qualityDirtyAfterGlow); }
  { auto plan = resolvePost(false, false, false,
                            GradeCurve::Aces, true);
    ck("post ssr only ignores inactive curve (defect h)",
       plan.needsPost &&
       plan.toneMapper == ToneMapper::Linear); }
  { auto plan = resolvePost(false, false, true,
                            GradeCurve::Aces, true);
    ck("post grade aces kept", plan.needsPost &&
       plan.toneMapper == ToneMapper::Aces); }
  { auto plan = resolvePost(false, false, true,
                            GradeCurve::Filmic, false);
    ck("post grade filmic", plan.needsPost &&
       plan.toneMapper == ToneMapper::Filmic); }
  { auto plan = resolvePost(false, false, true,
                            GradeCurve::Neutral, false);
    ck("post grade neutral linear", plan.needsPost &&
       plan.toneMapper == ToneMapper::Linear); }
  { auto plan = resolvePost(true, true, false,
                            GradeCurve::Neutral, false);
    ck("post bloom", plan.needsPost &&
       plan.toneMapper == ToneMapper::Linear); }
  { auto plan = resolvePost(true, false, false,
                            GradeCurve::Neutral, false);
    ck("bloom without post chain no post", !plan.needsPost &&
       plan.toneMapper == ToneMapper::None &&
       !plan.qualityDirtyAfterGlow); }
  { auto plan = resolvePost(false, false, false,
                            GradeCurve::Neutral, false);
    ck("no post at all", !plan.needsPost &&
       plan.toneMapper == ToneMapper::None); }
  /* D-C516-7 Linux translation */
  ck("object name", objectName() == "settings_ssr_toggle");
  ck("phototools object name",
     phototoolsObjectName() == "phototools_ssr_switch");
  ck("string keys 9", stringKeys().size() == 9);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan rejects masked checked",
     !planOk(1,1,1,1,1,1,1,1,0,1));
  ck("plan rejects inexact post plan",
     !planOk(1,1,1,1,1,1,1,1,1,0));
  /* C ABI */
  { int64_t v = -1;
    ck("abi constant pr", lp_c516_ssr_constant(0, &v) == LP_OK && v == 386);
    ck("abi constant default off",
       lp_c516_ssr_constant(1, &v) == LP_OK && v == 0);
    ck("abi constant bad", lp_c516_ssr_constant(99, &v) != LP_OK);
    ck("abi constant null", lp_c516_ssr_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c516_ssr_string(0, &s) == LP_OK &&
       std::strstr(s, "SsrPolicy.h") != nullptr);
    ck("abi string bad", lp_c516_ssr_string(99, &s) != LP_OK); }
  { int32_t out = -1;
    ck("abi decision on+ibl",
       lp_c516_ssr_decision(1, 1, 0, 0, &out) == LP_OK && out == 1);
    ck("abi decision no ibl held",
       lp_c516_ssr_decision(1, 0, 0, 0, &out) == LP_OK && out == 0);
    ck("abi decision battery held",
       lp_c516_ssr_decision(1, 1, 1, 0, &out) == LP_OK && out == 0);
    ck("abi decision thermal held",
       lp_c516_ssr_decision(1, 1, 0, 1, &out) == LP_OK && out == 0);
    ck("abi decision stored off",
       lp_c516_ssr_decision(0, 1, 0, 0, &out) == LP_OK && out == 0);
    ck("abi decision bad stored",
       lp_c516_ssr_decision(9, 1, 0, 0, &out) != LP_OK); }
  { int32_t out = -1;
    ck("abi plan", lp_c516_ssr_plan(1,1,1,1,1,1,1,1,1,1,&out) == LP_OK &&
       out == 1);
    ck("abi plan reject", lp_c516_ssr_plan(1,1,1,1,1,1,1,1,1,0,&out) == LP_OK &&
       out == 0); }
  printf("%s ssr_policy_harness\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
