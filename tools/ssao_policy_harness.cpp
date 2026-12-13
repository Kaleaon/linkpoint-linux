/* Mirror cycle 514 harness: PR #386 SSAO slice. */
#include "linkpoint_linux/SsaoPolicy.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::ssao;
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
  ck("pref/codec keys", std::strcmp(kPrefKey, "ssao_quality") == 0 &&
     std::strcmp(kCodecKey, "ssao") == 0);
  ck("default medium", kDefault == Quality::Medium);
  /* D-C514-1 enum */
  ck("keys", std::strcmp(key(Quality::Off), "off") == 0 &&
     std::strcmp(key(Quality::Low), "low") == 0 &&
     std::strcmp(key(Quality::Medium), "medium") == 0 &&
     std::strcmp(key(Quality::High), "high") == 0);
  ck("labels", std::strcmp(label(Quality::Medium), "Medium") == 0 &&
     std::strcmp(shortLabel(Quality::Medium), "Med") == 0 &&
     std::strcmp(shortLabel(Quality::High), "High") == 0);
  ck("ordinals", (int)Quality::Off == 0 && (int)Quality::High == 3);
  for (Quality q : {Quality::Off, Quality::Low, Quality::Medium,
                    Quality::High})
    ck("byKey roundtrip", byKey(key(q)) == q);
  ck("byKey case-insensitive", byKey("HIGH") == Quality::High &&
     byKey("Low") == Quality::Low);
  ck("byKey trims (defect a)", byKey("  high ") == Quality::High);
  ck("byKey unknown default", byKey("ultra") == kDefault);
  ck("byKey empty default", byKey("") == kDefault);
  ck("byKey null default", byKeyOrNull(nullptr) == kDefault);
  /* D-C514-2 preset ladder */
  ck("preset 0 off", presetQuality(0) == Quality::Off);
  ck("preset 1 low", presetQuality(1) == Quality::Low);
  ck("preset 2 medium", presetQuality(2) == Quality::Medium);
  ck("preset 3 medium", presetQuality(3) == Quality::Medium);
  ck("preset 4 high", presetQuality(4) == Quality::High);
  ck("preset 5 high", presetQuality(5) == Quality::High);
  ck("preset 6 high", presetQuality(6) == Quality::High);
  ck("preset clamp low", presetQuality(-3) == Quality::Off);
  ck("preset clamp high", presetQuality(99) == Quality::High);
  ck("exact match kept", !breaksExactMatch(2, Quality::Medium));
  ck("custom ssao breaks exact", breaksExactMatch(2, Quality::High));
  ck("nearest penalty 0", nearestPenalty(2, Quality::Medium) == 0);
  ck("nearest penalty 0.4/step",
     std::fabs(nearestPenalty(2, Quality::High) - 0.4) < 1e-9 &&
     std::fabs(nearestPenalty(0, Quality::High) - 1.2) < 1e-9);
  /* D-C514-3 resolve */
  { auto p = resolve(Quality::Off, false, false);
    ck("off disabled", !p.enabled && p.effective == Quality::Off);
    ck("off fields", feq(p.resolution, 0.5f) && feq(p.radius, 0.30f) &&
       feq(p.intensity, 0.0f) && feq(p.bilateralThreshold, 0.05f));
    ck("off filament level low", p.filamentQualityLevel == 0); }
  { auto p = resolve(Quality::Low, false, false);
    ck("low profile", p.enabled && feq(p.resolution, 0.5f) &&
       feq(p.radius, 0.30f) && feq(p.intensity, 0.85f) &&
       feq(p.bilateralThreshold, 0.08f) && p.filamentQualityLevel == 0); }
  { auto p = resolve(Quality::Medium, false, false);
    ck("medium profile", p.enabled && feq(p.resolution, 0.5f) &&
       feq(p.radius, 0.35f) && feq(p.intensity, 1.0f) &&
       feq(p.bilateralThreshold, 0.05f) && p.filamentQualityLevel == 1); }
  { auto p = resolve(Quality::High, false, false);
    ck("high full-res profile", p.enabled && feq(p.resolution, 1.0f) &&
       feq(p.radius, 0.40f) && feq(p.intensity, 1.15f) &&
       feq(p.bilateralThreshold, 0.04f) && p.filamentQualityLevel == 2); }
  { auto p = resolve(Quality::High, true, false);
    ck("battery saver forces off", !p.enabled &&
       p.effective == Quality::Off && feq(p.intensity, 0.0f)); }
  { auto p = resolve(Quality::High, false, true);
    ck("thermal forces off", !p.enabled &&
       p.effective == Quality::Off); }
  { auto p = resolve(Quality::Low, true, true);
    ck("both guards off", !p.enabled); }
  for (Quality q : {Quality::Off, Quality::Low, Quality::Medium,
                    Quality::High})
    ck("ssao never forces post",
       !resolve(q, false, false).requiresPostProcessing);
  ck("profile equality", resolve(Quality::Low, false, false) ==
     resolve(Quality::Low, false, false) &&
     !(resolve(Quality::Low, false, false) ==
       resolve(Quality::High, false, false)));
  /* D-C514-4 guards/UI */
  ck("chips enabled filament", chipsEnabled(true, false, false));
  ck("chips off battery", !chipsEnabled(true, true, false));
  ck("chips off thermal (defect b)", !chipsEnabled(true, false, true));
  ck("chips off non-filament", !chipsEnabled(false, false, false));
  ck("summary normal", summary(true, false, false) == Summary::Normal);
  ck("summary battery",
     summary(true, true, false) == Summary::BatterySaver);
  ck("summary thermal", summary(true, false, true) == Summary::Thermal);
  ck("summary unsupported first",
     summary(false, true, true) == Summary::Unsupported);
  ck("summary battery before thermal",
     summary(true, true, true) == Summary::BatterySaver);
  /* D-C514-5 codec */
  { auto d = decodeCodec(true, "high");
    ck("codec explicit", d.quality == Quality::High && !d.needsReview); }
  { auto d = decodeCodec(false, "");
    ck("codec legacy default+flag (defect d)",
       d.quality == Quality::Medium && d.needsReview); }
  { auto d = decodeCodec(true, "bogus");
    ck("codec unknown default", d.quality == kDefault && !d.needsReview); }
  /* D-C514-6 dirty sync */
  { SyncState s;
    ck("initial dirty", s.dirty && s.current == kDefault);
    ck("set same no dirty change", !s.set(Quality::Medium));
    ck("set new dirties", s.set(Quality::High) && s.dirty);
    auto p = resolve(Quality::High, false, false);
    ck("should sync dirty", s.shouldSync(p));
    s.markApplied(p);
    ck("applied clears dirty", !s.dirty && !s.shouldSync(p));
    ck("changed profile resyncs",
       s.shouldSync(resolve(Quality::Low, false, false)));
    s.markDirty();
    ck("saver/glow markDirty", s.shouldSync(p)); }
  { auto o = optionsFor(resolve(Quality::High, false, false));
    ck("options enabled fields", o.enabled && feq(o.resolution, 1.0f) &&
       feq(o.radius, 0.40f) && o.qualityLevel == 2); }
  { auto o = optionsFor(resolve(Quality::High, true, false));
    ck("options disabled zeroes stale (defect e)", !o.enabled &&
       o.resolution == 0 && o.radius == 0 && o.intensity == 0 &&
       o.bilateralThreshold == 0); }
  /* D-C514-7 Linux translation */
  ck("object names", objectName(Quality::Off) == "settings_ssao_off" &&
     objectName(Quality::Medium) == "settings_ssao_medium");
  ck("string keys 6", stringKeys().size() == 6);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan rejects missing remainder", !planOk(1,1,1,1,1,1,1,1,0,1));
  /* C ABI */
  { int64_t v = 0;
    ck("abi constant pr", lp_c514_ssao_constant(0, &v) == LP_OK && v == 386);
    ck("abi constant bad", lp_c514_ssao_constant(99, &v) != LP_OK);
    ck("abi constant null", lp_c514_ssao_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c514_ssao_string(0, &s) == LP_OK &&
       std::strstr(s, "SsaoPolicy.h") != nullptr);
    ck("abi string bad", lp_c514_ssao_string(99, &s) != LP_OK); }
  { int32_t out = -1;
    ck("abi decision high", lp_c514_ssao_decision(3, 0, 0, &out) == LP_OK &&
       out == 1);
    ck("abi decision throttled", lp_c514_ssao_decision(3, 1, 0, &out) == LP_OK &&
       out == 0);
    ck("abi decision bad quality", lp_c514_ssao_decision(9, 0, 0, &out) != LP_OK); }
  { int32_t out = -1;
    ck("abi plan", lp_c514_ssao_plan(1,1,1,1,1,1,1,1,1,1,&out) == LP_OK &&
       out == 1);
    ck("abi plan reject", lp_c514_ssao_plan(1,1,1,1,1,1,1,1,1,0,&out) == LP_OK &&
       out == 0); }
  printf("%s ssao_policy_harness\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
