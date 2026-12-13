/* Mirror cycle 515 harness: PR #386 AA slice. */
#include "linkpoint_linux/AntiAliasingPolicy.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::aa;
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
     std::strcmp(kPrefKey, "anti_aliasing_mode") == 0 &&
     std::strcmp(kCodecKey, "aa") == 0);
  ck("default fxaa", kDefault == Mode::Fxaa);
  ck("taa feedback 0.04", feq(kTaaFeedback, 0.04f));
  /* D-C515-1 enum */
  ck("keys", std::strcmp(key(Mode::None), "none") == 0 &&
     std::strcmp(key(Mode::Fxaa), "fxaa") == 0 &&
     std::strcmp(key(Mode::Taa), "taa") == 0 &&
     std::strcmp(key(Mode::Msaa4x), "msaa_4x") == 0);
  ck("labels", std::strcmp(label(Mode::None), "None") == 0 &&
     std::strcmp(label(Mode::Fxaa), "FXAA") == 0 &&
     std::strcmp(label(Mode::Taa), "TAA") == 0 &&
     std::strcmp(label(Mode::Msaa4x), "MSAA 4x") == 0);
  ck("ordinals", (int)Mode::None == 0 && (int)Mode::Fxaa == 1 &&
     (int)Mode::Taa == 2 && (int)Mode::Msaa4x == 3);
  for (Mode m : {Mode::None, Mode::Fxaa, Mode::Taa, Mode::Msaa4x})
    ck("byKey roundtrip", byKey(key(m)) == m);
  ck("byKey case-insensitive", byKey("TAA") == Mode::Taa &&
     byKey("Msaa_4X") == Mode::Msaa4x);
  ck("byKey trims (defect a)", byKey("  taa ") == Mode::Taa);
  ck("byKey unknown default", byKey("smaa") == kDefault);
  ck("byKey empty default", byKey("") == kDefault);
  ck("byKey null default", byKeyOrNull(nullptr) == kDefault);
  /* D-C515-2 preset ladder FXAA x4 then TAA x3 */
  for (int lvl = 0; lvl < 4; lvl++)
    ck("preset fxaa tier", presetMode(lvl) == Mode::Fxaa);
  for (int lvl = 4; lvl < 7; lvl++)
    ck("preset taa tier", presetMode(lvl) == Mode::Taa);
  ck("preset clamp low", presetMode(-3) == Mode::Fxaa);
  ck("preset clamp high", presetMode(99) == Mode::Taa);
  ck("exact match kept", !breaksExactMatch(2, Mode::Fxaa) &&
     !breaksExactMatch(6, Mode::Taa));
  ck("custom aa breaks exact", breaksExactMatch(2, Mode::Taa) &&
     breaksExactMatch(6, Mode::Msaa4x));
  ck("nearest penalty 0", nearestPenalty(2, Mode::Fxaa) == 0);
  ck("nearest penalty 0.4/step",
     std::fabs(nearestPenalty(2, Mode::Taa) - 0.4) < 1e-9 &&
     std::fabs(nearestPenalty(6, Mode::None) - 0.8) < 1e-9);
  /* D-C515-3 resolve unthrottled */
  { auto p = resolve(Mode::None, false, false);
    ck("none profile", p.effective == Mode::None && !p.fxaa &&
       !p.taa && p.msaaSamples == 1 && !p.requiresPostProcessing); }
  { auto p = resolve(Mode::Fxaa, false, false);
    ck("fxaa profile", p.effective == Mode::Fxaa && p.fxaa &&
       !p.taa && p.msaaSamples == 1 && feq(p.taaFeedback, 0.0f) &&
       !p.requiresPostProcessing && !p.throttled); }
  { auto p = resolve(Mode::Taa, false, false);
    ck("taa profile", p.effective == Mode::Taa && p.taa && !p.fxaa &&
       p.msaaSamples == 1 && feq(p.taaFeedback, 0.04f) &&
       p.requiresPostProcessing); }
  { auto p = resolve(Mode::Msaa4x, false, false);
    ck("msaa profile", p.effective == Mode::Msaa4x && !p.fxaa &&
       !p.taa && p.msaaSamples == 4 && !p.requiresPostProcessing); }
  /* D-C515-3 throttle: TAA off, MSAA 1, FXAA stays;
   * battery and thermal coherent (identical profiles). */
  for (int guard = 0; guard < 2; guard++) {
    bool bat = guard == 0;
    auto taa = resolve(Mode::Taa, bat, !bat);
    ck("throttled taa off no fxaa sub", taa.effective == Mode::None &&
       !taa.taa && !taa.fxaa && taa.msaaSamples == 1 &&
       feq(taa.taaFeedback, 0.0f) && !taa.requiresPostProcessing &&
       taa.throttled);
    auto msaa = resolve(Mode::Msaa4x, bat, !bat);
    ck("throttled msaa 1 sample", msaa.effective == Mode::None &&
       msaa.msaaSamples == 1 && !msaa.fxaa && !msaa.taa);
    auto fxaa = resolve(Mode::Fxaa, bat, !bat);
    ck("throttled fxaa stays", fxaa.effective == Mode::Fxaa &&
       fxaa.fxaa && fxaa.msaaSamples == 1);
    auto none = resolve(Mode::None, bat, !bat);
    ck("throttled none stays", none.effective == Mode::None &&
       !none.fxaa && none.msaaSamples == 1);
  }
  ck("battery thermal coherent",
     resolve(Mode::Taa, true, false) ==
         resolve(Mode::Taa, false, true) &&
     resolve(Mode::Msaa4x, true, false) ==
         resolve(Mode::Msaa4x, false, true) &&
     resolve(Mode::Fxaa, true, false) ==
         resolve(Mode::Fxaa, false, true));
  ck("both guards throttled",
     resolve(Mode::Taa, true, true).effective == Mode::None);
  for (Mode m : {Mode::None, Mode::Fxaa, Mode::Taa, Mode::Msaa4x})
    for (int g = 0; g < 4; g++)
      ck("no dead fallback ever",
         !resolve(m, g & 1, g & 2).fallbackApplied);
  ck("post iff effective taa",
     resolve(Mode::Taa, false, false).requiresPostProcessing &&
     !resolve(Mode::Taa, true, false).requiresPostProcessing);
  ck("profile equality", resolve(Mode::Fxaa, false, false) ==
     resolve(Mode::Fxaa, false, false) &&
     !(resolve(Mode::Fxaa, false, false) ==
       resolve(Mode::Taa, false, false)));
  /* D-C515-4 guards/UI */
  ck("chips enabled filament", chipsEnabled(true, false, false));
  ck("chips stay enabled battery (fxaa stays)",
     chipsEnabled(true, true, false));
  ck("chips stay enabled thermal (coherent)",
     chipsEnabled(true, false, true));
  ck("chips off non-filament", !chipsEnabled(false, false, false));
  ck("summary normal", summary(true, false, false) == Summary::Normal);
  ck("summary battery",
     summary(true, true, false) == Summary::BatterySaver);
  ck("summary thermal", summary(true, false, true) == Summary::Thermal);
  ck("summary unsupported first",
     summary(false, true, true) == Summary::Unsupported);
  ck("summary battery before thermal",
     summary(true, true, true) == Summary::BatterySaver);
  /* D-C515-5 codec */
  { auto d = decodeCodec(true, "taa");
    ck("codec explicit", d.mode == Mode::Taa && !d.needsReview); }
  { auto d = decodeCodec(false, "");
    ck("codec legacy default+flag (defect d)",
       d.mode == Mode::Fxaa && d.needsReview); }
  { auto d = decodeCodec(true, "bogus");
    ck("codec unknown default", d.mode == kDefault && !d.needsReview); }
  /* D-C515-6 dirty sync */
  { SyncState s;
    ck("initial dirty", s.dirty && s.current == kDefault);
    ck("set same no dirty change", !s.set(Mode::Fxaa));
    ck("set new dirties", s.set(Mode::Taa) && s.dirty);
    auto p = resolve(Mode::Taa, false, false);
    ck("should sync dirty", s.shouldSync(p));
    s.markApplied(p);
    ck("applied clears dirty", !s.dirty && !s.shouldSync(p));
    ck("throttle change resyncs",
       s.shouldSync(resolve(Mode::Taa, true, false)));
    s.markDirty();
    ck("guard/glow markDirty", s.shouldSync(p)); }
  { auto o = optionsFor(resolve(Mode::Taa, false, false));
    ck("options taa fields", o.taa && !o.fxaa && o.msaaSamples == 1 &&
       feq(o.taaFeedback, 0.04f) && o.postProcessing); }
  { auto o = optionsFor(resolve(Mode::Msaa4x, true, false));
    ck("options throttled zeroes stale (defect e)", !o.fxaa &&
       !o.taa && o.msaaSamples == 1 && o.taaFeedback == 0 &&
       !o.postProcessing); }
  { auto o = optionsFor(resolve(Mode::Fxaa, true, false));
    ck("options fxaa under throttle", o.fxaa && o.msaaSamples == 1); }
  /* D-C515-7 Linux translation */
  ck("object names", objectName(Mode::Fxaa) == "settings_aa_fxaa" &&
     objectName(Mode::Msaa4x) == "settings_aa_msaa_4x");
  ck("string keys 6", stringKeys().size() == 6);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan rejects dead fallback", !planOk(1,1,1,1,1,1,1,1,1,0));
  ck("plan rejects missing ssr remainder",
     !planOk(1,1,1,1,1,1,1,1,0,1));
  /* C ABI */
  { int64_t v = 0;
    ck("abi constant pr", lp_c515_aa_constant(0, &v) == LP_OK && v == 386);
    ck("abi constant default fxaa",
       lp_c515_aa_constant(1, &v) == LP_OK && v == 1);
    ck("abi constant bad", lp_c515_aa_constant(99, &v) != LP_OK);
    ck("abi constant null", lp_c515_aa_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c515_aa_string(0, &s) == LP_OK &&
       std::strstr(s, "AntiAliasingPolicy.h") != nullptr);
    ck("abi string bad", lp_c515_aa_string(99, &s) != LP_OK); }
  { int32_t out = -1;
    ck("abi decision taa", lp_c515_aa_decision(2, 0, 0, &out) == LP_OK &&
       out == 2);
    ck("abi decision taa throttled off",
       lp_c515_aa_decision(2, 1, 0, &out) == LP_OK && out == 0);
    ck("abi decision msaa thermal off",
       lp_c515_aa_decision(3, 0, 1, &out) == LP_OK && out == 0);
    ck("abi decision fxaa throttled stays",
       lp_c515_aa_decision(1, 1, 1, &out) == LP_OK && out == 1);
    ck("abi decision bad mode", lp_c515_aa_decision(9, 0, 0, &out) != LP_OK); }
  { int32_t out = -1;
    ck("abi plan", lp_c515_aa_plan(1,1,1,1,1,1,1,1,1,1,&out) == LP_OK &&
       out == 1);
    ck("abi plan reject", lp_c515_aa_plan(1,1,1,1,1,1,1,1,1,0,&out) == LP_OK &&
       out == 0); }
  printf("%s anti_aliasing_policy_harness\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
