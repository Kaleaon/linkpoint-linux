/* Mirror cycle 556 harness: design D627 Appendix C.8
 * head-tracked spatial-audio status contract (delta over
 * c552). Behavioural, no sockets, Qt-free. */
#include "linkpoint_linux/HeadTrackedSpatialAudio.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
using namespace linkpoint::headspatial;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b, double e = 1e-4) {
  return std::fabs(a - b) <= e;
}
static bool endsWith(const char* s, const char* suf) {
  std::size_t a = std::strlen(s), b = std::strlen(suf);
  return a >= b && std::strcmp(s + a - b, suf) == 0;
}
static SpatializerStatus all() {
  SpatializerStatus s;
  s.supportedByOs = s.isAvailable = s.isEnabled =
      s.isHeadTrackerAvailable =
          s.canSpatializeMultichannel =
              s.userPreferenceEnabled = true;
  return s;
}
int main() {
  ck("design 627", kDesignD627 == 627);
  ck("cycle 556", kStatusCycle == 556);
  ck("crossfade one mix block", kCrossfadeFrames == 960);
  ck("voice never rerouted const", !kVoiceRerouted);
  ck("chip tag", std::strcmp(kRouteChipTag,
     "sound_head_tracked_spatial_route_chip") == 0);
  ck("region tag", std::strcmp(kStatusRegionTag,
     "sound_head_tracked_spatial_status") == 0);
  ck("suffix exact", std::strcmp(kObjectOnlySuffix,
     "Object sounds only \xe2\x80\x94 voice is not "
     "rerouted") == 0);

  /* six-gate derived AND: each gate required */
  auto a = all();
  auto d = spatialAudioStatus(a);
  ck("all gates active", d.active);
  ck("active summary", d.summary == Summary::Active);
  ck("active chip 5.1", d.chip == RouteChip::Spatializer51);
  ck("active chip text", std::strcmp(d.chipText,
     "5.1 SPATIALIZER") == 0);
  ck("derived voice separate", !d.voiceRerouted);
  bool* gates[6] = {&a.supportedByOs, &a.isAvailable,
      &a.isEnabled, &a.isHeadTrackerAvailable,
      &a.canSpatializeMultichannel,
      &a.userPreferenceEnabled};
  const char* names[6] = {"gate os", "gate available",
      "gate system-enabled", "gate head tracker",
      "gate multichannel", "gate preference"};
  for (int i = 0; i < 6; i++) {
    *gates[i] = false;
    auto dd = spatialAudioStatus(a);
    ck(names[i], !dd.active &&
       dd.chip == RouteChip::StereoFallback &&
       std::strcmp(dd.chipText, "STEREO FALLBACK") == 0);
    *gates[i] = true;
  }
  ck("gates restored active", spatialAudioStatus(a).active);

  /* precedence: unsupported > off-earbuds-ready > off >
   * active > system-off > waiting (8 cases) */
  SpatializerStatus s;
  ck("prec unsupported first",
     spatialAudioStatus(s).summary ==
         Summary::Unsupported);
  s.isHeadTrackerAvailable = true;  // still unsupported OS
  ck("prec unsupported beats tracker",
     spatialAudioStatus(s).summary ==
         Summary::Unsupported);
  s.supportedByOs = true;
  s.userPreferenceEnabled = false;
  ck("prec off earbuds ready",
     spatialAudioStatus(s).summary ==
         Summary::DisabledTrackerReady);
  s.isHeadTrackerAvailable = false;
  ck("prec off", spatialAudioStatus(s).summary ==
         Summary::Disabled);
  s.userPreferenceEnabled = true;
  s.isAvailable = true;  // enabled false, tracker false
  ck("prec system-off",
     spatialAudioStatus(s).summary ==
         Summary::SystemDisabled);
  s.isEnabled = true;
  ck("prec waiting", spatialAudioStatus(s).summary ==
         Summary::WaitingForTracker);
  s.isHeadTrackerAvailable = true;
  s.canSpatializeMultichannel = false;
  ck("prec waiting no multichannel",
     spatialAudioStatus(s).summary ==
         Summary::WaitingForTracker);
  s.canSpatializeMultichannel = true;
  ck("prec active last gate",
     spatialAudioStatus(s).summary == Summary::Active);
  /* pref-off masks system-off in headline (c552 defect 7
   * noted; flags stay exposed on the status struct) */
  s.userPreferenceEnabled = false;
  s.isEnabled = false;
  auto masked = spatialAudioStatus(s);
  ck("prec off masks system-off headline",
     masked.summary == Summary::DisabledTrackerReady &&
     !s.isEnabled);

  /* every summary ends with object-only scope copy */
  Summary all6[6] = {Summary::Unsupported,
      Summary::DisabledTrackerReady, Summary::Disabled,
      Summary::Active, Summary::SystemDisabled,
      Summary::WaitingForTracker};
  const char* sn[6] = {"suffix unsupported",
      "suffix off-ready", "suffix off", "suffix active",
      "suffix system-off", "suffix waiting"};
  for (int i = 0; i < 6; i++)
    ck(sn[i], endsWith(summaryText(all6[i]),
                       kObjectOnlySuffix));
  ck("no Android copy on Linux",
     !std::strstr(summaryText(Summary::Unsupported),
                  "Android") &&
     !std::strstr(summaryText(Summary::SystemDisabled),
                  "Android"));
  ck("active keeps 5.1 wording",
     std::strstr(summaryText(Summary::Active),
                 "5.1 OS Spatializer") != nullptr);

  /* polite atomic live region equivalent */
  StatusAnnouncer ann;
  ck("region pre-existing", ann.regionPreExisting);
  ck("region polite", ann.polite);
  ck("region atomic", ann.atomic);
  ck("region never assertive", !ann.assertive);
  auto waiting = all();
  waiting.isHeadTrackerAvailable = false;
  ck("baseline not announced",
     !ann.observe(spatialAudioStatus(waiting)));
  ck("duplicate suppressed",
     !ann.observe(spatialAudioStatus(waiting)));
  ck("change announced once",
     ann.observe(spatialAudioStatus(all())) &&
     ann.announced == 1);
  ck("same active suppressed",
     !ann.observe(spatialAudioStatus(all())));
  auto off = all();
  off.userPreferenceEnabled = false;
  ck("toggle off announced",
     ann.observe(spatialAudioStatus(off)) &&
     ann.announced == 2);

  /* crossfade not restart on hot-swap */
  auto hs = beginHotSwap(RouteChip::StereoFallback,
                         RouteChip::Spatializer51);
  ck("hotswap frames", hs.framesTotal == kCrossfadeFrames);
  ck("hotswap no voice restart", !hs.voicesRestarted);
  ck("hotswap positions preserved", hs.positionsPreserved);
  ck("hotswap starts blend 0", near(hs.blend(), 0));
  ck("hotswap advance half", hs.advance(480) &&
     near(hs.blend(), 0.5) && !hs.complete());
  ck("hotswap negative rejected", !hs.advance(-1));
  ck("hotswap completes", hs.advance(9999) &&
     hs.complete() && near(hs.blend(), 1));
  auto noop = beginHotSwap(RouteChip::Spatializer51,
                           RouteChip::Spatializer51);
  ck("same route noop", noop.framesTotal == 0 &&
     noop.complete() && near(noop.blend(), 1));
  auto stereo = stereoGains51(0.8f, 0.6f);
  ck("stereo in 5.1 frame", near(stereo[kChFL], 0.8) &&
     near(stereo[kChFR], 0.6) && near(stereo[kChFC], 0) &&
     near(stereo[kChLFE], 0));
  auto nanStereo = stereoGains51(
      std::numeric_limits<float>::quiet_NaN(), 2.f);
  ck("stereo nan/clamp", near(nanStereo[kChFL], 0) &&
     near(nanStereo[kChFR], 1));
  ChannelSpatialState front;
  front.valid = true;
  front.relativeForward = 10;
  front.distanceMeters = 10;
  front.attenuation = 1;
  auto g51 = computeGains51(front);
  auto at0 = crossfadeGains(stereo, g51, 0.f);
  auto at1 = crossfadeGains(stereo, g51, 1.f);
  auto mid = crossfadeGains(stereo, g51, 0.5f);
  ck("crossfade t0 = from", near(at0[kChFL], 0.8) &&
     near(at0[kChFC], 0));
  ck("crossfade t1 = to", near(at1[kChFC], g51[kChFC]) &&
     near(at1[kChFL], g51[kChFL]));
  ck("crossfade midpoint", near(mid[kChFC],
     g51[kChFC] * 0.5));
  ck("crossfade t clamped hi",
     near(crossfadeGains(stereo, g51, 5.f)[kChFC],
          g51[kChFC]));
  ck("crossfade nan t = from",
     near(crossfadeGains(stereo, g51,
          std::numeric_limits<float>::quiet_NaN())
              [kChFL], 0.8));
  bool mono = true;
  float prev = -1;
  for (int i = 0; i <= 10; i++) {
    float v = crossfadeGains(stereo, g51, i / 10.f)[kChFC];
    if (v < prev - 1e-6f) mono = false;
    prev = v;
  }
  ck("crossfade monotonic", mono);

  ck("plan ok", d627PlanOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan needs chip", !d627PlanOk(1,1,0,1,1,1,1,1,1,1));
  ck("plan needs crossfade",
     !d627PlanOk(1,1,1,1,1,0,1,1,1,1));
  ck("plan needs voice separate",
     !d627PlanOk(1,1,1,1,1,1,0,1,1,1));

  /* ABI */
  std::int64_t v = 0;
  ck("abi design", lp_c556_spatialstatus_constant(0, &v) ==
     LP_OK && v == 627);
  ck("abi cycle", lp_c556_spatialstatus_constant(1, &v) ==
     LP_OK && v == 556);
  ck("abi crossfade", lp_c556_spatialstatus_constant(2, &v) ==
     LP_OK && v == 960);
  ck("abi bad", lp_c556_spatialstatus_constant(99, &v) !=
     LP_OK);
  const char* str = nullptr;
  ck("abi string header",
     lp_c556_spatialstatus_string(0, &str) == LP_OK &&
     std::strstr(str, "HeadTrackedSpatialAudio.h"));
  ck("abi string chip",
     lp_c556_spatialstatus_string(3, &str) == LP_OK &&
     std::strcmp(str, "5.1 SPATIALIZER") == 0);
  std::int32_t dd = 0;
  ck("abi decision derived",
     lp_c556_spatialstatus_decision(0, &dd) == LP_OK &&
     dd == 1);
  ck("abi decision precedence",
     lp_c556_spatialstatus_decision(1, &dd) == LP_OK &&
     dd == 1);
  ck("abi decision announcer",
     lp_c556_spatialstatus_decision(2, &dd) == LP_OK &&
     dd == 1);
  ck("abi decision crossfade",
     lp_c556_spatialstatus_decision(3, &dd) == LP_OK &&
     dd == 1);
  ck("abi plan", lp_c556_spatialstatus_plan(
     1,1,1,1,1,1,1,1,1,1,&dd) == LP_OK && dd == 1);
  ck("abi plan rejects", lp_c556_spatialstatus_plan(
     1,1,1,1,1,0,1,1,1,1,&dd) == LP_OK && dd == 0);

  printf("%s spatial_audio_status: %d [FAIL]\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
