/* Mirror cycle 552 harness: PR #568 head-tracked spatial
 * audio. Behavioural, no sockets. */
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
static ChannelSpatialState at(float r, float f, float u,
                              float att = 1.f) {
  Listener l;  // origin, fwd +Y, up +Z, right +X
  return channelSpatialState(l, {r, f, u}, att);
}
int main() {
  /* constants */
  ck("pr 568", kPr == 568);
  ck("cycle 552", kCycle == 552);
  ck("48kHz", kSampleRateHz == 48000);
  ck("6 channels", kChannelCount == 6);
  ck("channel order", kChFL == 0 && kChFR == 1 &&
     kChFC == 2 && kChLFE == 3 && kChBL == 4 && kChBR == 5);
  ck("max voices 8", kMaxVoices == 8);
  ck("mix 960/20ms", kMixFrames == 960);
  ck("idle 25 blocks", kIdleBlocks == 25);
  ck("cache 16 sounds", kMaxCachedSounds == 16);
  ck("cache 16MiB", kMaxPcmCacheBytes == 16LL*1024*1024);
  ck("decoded cap 35s", kMaxDecodedSamples == 48000*35);
  ck("codec timeout 10ms", kCodecTimeoutUs == 10000);
  ck("omni 1/sqrt5", near(kOmniGain, 0.4472136, 1e-6));
  ck("default enabled", kDefaultEnabled);
  ck("pref key", std::strcmp(kPrefKey,
     "head_tracked_spatial_audio") == 0);
  ck("switch tag", std::strcmp(kSwitchTag,
     "sound_head_tracked_spatial_switch") == 0);
  ck("title", std::strcmp(kTitle,
     "Head-Tracked Spatial Audio") == 0);

  /* channelSpatialState basis (SL Z-up, fwd +Y) */
  auto front = at(0, 10, 0);
  ck("front valid", front.valid);
  ck("front forward 10", near(front.relativeForward, 10));
  ck("front right 0", near(front.relativeRight, 0));
  ck("front up 0", near(front.relativeUp, 0));
  ck("front distance derived", near(front.distanceMeters, 10));
  auto right = at(10, 0, 0);
  ck("right +10", near(right.relativeRight, 10) &&
     near(right.relativeForward, 0));
  auto behind = at(0, -10, 0);
  ck("behind forward -10", near(behind.relativeForward, -10));
  auto above = at(0, 0, 5);
  ck("above up 5", near(above.relativeUp, 5));
  ck("attenuation clamp hi", near(at(0,1,0,2.f).attenuation, 1));
  ck("attenuation clamp lo", near(at(0,1,0,-1.f).attenuation, 0));
  ck("world pos kept", near(front.worldPosition.y, 10));
  Listener turned; turned.forward = {1, 0, 0};  // facing +X
  auto t = channelSpatialState(turned, {10, 0, 0}, 1.f);
  ck("turned fwd", near(t.relativeForward, 10) &&
     near(t.relativeRight, 0));
  auto t2 = channelSpatialState(turned, {0, 10, 0}, 1.f);
  ck("turned left", near(t2.relativeRight, -10));
  float nan = std::numeric_limits<float>::quiet_NaN();
  ck("nan source rejected", !at(nan, 1, 0).valid);
  ck("nan attenuation rejected", !at(0, 1, 0, nan).valid);
  ck("nan gains silent",
     computeGains51(at(nan, 1, 0))[kChFC] == 0.f);

  /* 5.1 VBAP gains */
  auto gFront = computeGains51(at(0, 10, 0));
  ck("front FC 1", near(gFront[kChFC], 1));
  ck("front FL/FR 0", near(gFront[kChFL], 0) &&
     near(gFront[kChFR], 0));
  ck("front LFE 0", gFront[kChLFE] == 0.f);
  ck("front backs 0", near(gFront[kChBL], 0) &&
     near(gFront[kChBR], 0));
  float s30 = std::sin(0.5235988f), c30 = std::cos(0.5235988f);
  auto gFR = computeGains51(at(10*s30, 10*c30, 0));
  ck("FR speaker FR 1", near(gFR[kChFR], 1, 1e-3));
  auto gFL = computeGains51(at(-10*s30, 10*c30, 0));
  ck("FL speaker FL 1", near(gFL[kChFL], 1, 1e-3));
  auto gBack = computeGains51(at(0, -10, 0));
  ck("back BL=BR", near(gBack[kChBL], gBack[kChBR], 1e-5));
  ck("back pair const power",
     near(gBack[kChBL]*gBack[kChBL] +
          gBack[kChBR]*gBack[kChBR], 1, 1e-4));
  auto gRight = computeGains51(at(10, 0, 0));
  ck("right FR+BR only", gRight[kChFR] > 0 &&
     gRight[kChBR] > 0 && near(gRight[kChFC], 0) &&
     near(gRight[kChFL], 0));
  ck("right const power",
     near(gRight[kChFR]*gRight[kChFR] +
          gRight[kChBR]*gRight[kChBR], 1, 1e-4));
  auto gZero = computeGains51(at(0, 10, 0, 0.f));
  ck("zero gain silent", gZero[kChFC] == 0.f &&
     gZero[kChFL] == 0.f);
  auto gHalf = computeGains51(at(0, 10, 0, 0.5f));
  ck("attenuation scales", near(gHalf[kChFC], 0.5));
  auto gCentre = computeGains51(at(0, 0, 0));
  ck("centre omni five", near(gCentre[kChFL], kOmniGain) &&
     near(gCentre[kChFC], kOmniGain) &&
     near(gCentre[kChBR], kOmniGain) &&
     gCentre[kChLFE] == 0.f);
  auto gNear = computeGains51(at(0, 0.5f, 0));
  ck("near blend half omni",
     near(gNear[kChFC], 0.5 + 0.5*kOmniGain, 1e-4) &&
     near(gNear[kChFL], 0.5*kOmniGain, 1e-4));
  auto gOver = computeGains51(at(0, 0, 5));
  ck("overhead 3D distance directional-omni ring",
     near(gOver[kChFC], kOmniGain) &&
     near(gOver[kChBL], kOmniGain));

  /* status six-gate + summary precedence */
  SpatializerStatus all{true, true, true, true, true, true};
  ck("all gates active", all.isActive());
  ck("default pref on", SpatializerStatus{}.userPreferenceEnabled);
  ck("default inactive", !SpatializerStatus{}.isActive());
  for (int i = 0; i < 6; i++) {
    SpatializerStatus s = all;
    bool* f[6] = {&s.supportedByOs, &s.isAvailable,
        &s.isEnabled, &s.isHeadTrackerAvailable,
        &s.canSpatializeMultichannel,
        &s.userPreferenceEnabled};
    *f[i] = false;
    ck("each gate required", !s.isActive());
  }
  ck("summary unsupported first",
     summaryFor(SpatializerStatus{}, false) ==
         Summary::Unsupported);
  SpatializerStatus sup; sup.supportedByOs = true;
  sup.isHeadTrackerAvailable = true;
  ck("summary disabled tracker ready",
     summaryFor(sup, false) == Summary::DisabledTrackerReady);
  sup.isHeadTrackerAvailable = false;
  ck("summary disabled",
     summaryFor(sup, false) == Summary::Disabled);
  ck("summary active", summaryFor(all, true) == Summary::Active);
  SpatializerStatus sys = all; sys.isEnabled = false;
  ck("summary system disabled",
     summaryFor(sys, true) == Summary::SystemDisabled);
  ck("summary waiting",
     summaryFor(sup, true) == Summary::WaitingForTracker);
  ck("summary text active", std::strstr(
     summaryText(Summary::Active), "5.1 OS Spatializer"));
  ck("summary text stereo fallback", std::strstr(
     summaryText(Summary::Disabled), "constant-power stereo"));
  ck("spatial engine iff active", useSpatialEngine(all) &&
     !useSpatialEngine(sys));

  /* dispatch + engine bounds + plan */
  auto dNew = dispatchOrder(true);
  ck("dispatch new Play/Spatial/Pose",
     dNew[0] == BackendOp::Play &&
     dNew[1] == BackendOp::Spatial &&
     dNew[2] == BackendOp::SourcePose);
  auto dOld = dispatchOrder(false);
  ck("dispatch existing Volume/Spatial/Pose",
     dOld[0] == BackendOp::Volume &&
     dOld[1] == BackendOp::Spatial &&
     dOld[2] == BackendOp::SourcePose);
  ck("voice admitted <8", voiceAdmitted(7) &&
     !voiceAdmitted(8) && !voiceAdmitted(-1));
  ck("cache admitted bounds", cacheAdmitted(15, 1024) &&
     !cacheAdmitted(16, 1024) &&
     !cacheAdmitted(1, kMaxPcmCacheBytes + 1));
  ck("idle shutdown at 25", idleShutdown(25) &&
     !idleShutdown(24));
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan needs fallback", !planOk(1,1,1,1,1,0,1,1,1,1));
  ck("plan needs finite guard", !planOk(1,1,1,1,1,1,1,0,1,1));

  /* C ABI */
  std::int64_t v = 0;
  ck("abi constant pr", lp_c552_headspatial_constant(0, &v) ==
     LP_OK && v == 568);
  ck("abi constant rate", lp_c552_headspatial_constant(2, &v) ==
     LP_OK && v == 48000);
  ck("abi constant bad", lp_c552_headspatial_constant(99, &v) !=
     LP_OK);
  const char* str = nullptr;
  ck("abi string header", lp_c552_headspatial_string(0, &str) ==
     LP_OK && std::strstr(str, "HeadTrackedSpatialAudio.h"));
  std::int32_t d = 0;
  ck("abi decision active", lp_c552_headspatial_decision(0, &d) ==
     LP_OK && d == 1);
  ck("abi decision front FC", lp_c552_headspatial_decision(1, &d) ==
     LP_OK && d == 1);
  ck("abi decision nan silent",
     lp_c552_headspatial_decision(2, &d) == LP_OK && d == 1);
  ck("abi decision summary", lp_c552_headspatial_decision(3, &d) ==
     LP_OK && d == 1);
  ck("abi plan", lp_c552_headspatial_plan(1,1,1,1,1,1,1,1,1,1,&d) ==
     LP_OK && d == 1);
  ck("abi plan rejects", lp_c552_headspatial_plan(
     1,1,1,1,1,0,1,1,1,1,&d) == LP_OK && d == 0);

  printf("%s head_tracked_spatial_audio: %d [FAIL]\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
