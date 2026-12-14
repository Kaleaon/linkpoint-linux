/* Mirror cycle 559 harness: PR #542 binaural HRTF.
 * Behavioural, no sockets. */
#include "linkpoint_linux/BinauralHrtf.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
using namespace linkpoint::binaural;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b, double e = 1e-6) {
  return std::fabs(a - b) < e;
}
static const double kPi = 3.141592653589793;
int main() {
  ck("pr 542", kPr == 542);
  ck("cycle 559", kCycle == 559);
  ck("files 8", kFiles == 8);
  ck("additions 2410", kAdditions == 2410);
  ck("deletions 60", kDeletions == 60);
  ck("rate 44100", kSampleRateHz == 44100);
  ck("max sources 16", kMaxSources == 16);
  ck("block 256", kBlockFrames == 256);
  ck("ring 64", kDelayRing == 64);
  ck("max delay 48", near(kMaxDelaySamples, 48.0));
  /* D1 pose: listener at origin facing +x, up +z;
   * right = fwd x up = (0,-1,0) per Android fallback
   * convention, so source at -y is to the right. */
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{1,0,0},1,0,96,1);
    ck("front audible", p.audible);
    ck("front gain 1", near(p.gain, 1.0));
    ck("front azimuth 0", near(p.azimuth, 0.0));
    ck("front elevation 0", near(p.elevation, 0.0)); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{0,-2,0},1,0,96,1);
    ck("right azimuth +pi/2", near(p.azimuth, kPi/2, 1e-9));
    ck("dist2 attenuation .5", near(p.gain, 0.5)); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{0,2,0},1,0,96,1);
    ck("left azimuth -pi/2", near(p.azimuth, -kPi/2, 1e-9)); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{0,0,2},1,0,96,1);
    ck("above elevation +pi/2", near(p.elevation, kPi/2, 1e-9)); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{100,0,0},1,0,96,1);
    ck("beyond max silent", !p.audible); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{84,0,0},1,0,96,1);
    ck("fade zone audible", p.audible);
    ck("fade gain small", p.gain > 0 && p.gain < 0.01); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{5,0,0},1,5,96,1);
    ck("radius edge silent", !p.audible); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{4.75,0,0},1,5,96,1);
    ck("radius fade audible", p.audible); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{1,0,0},0,0,96,1);
    ck("zero gain silent", !p.audible); }
  { double nan = std::numeric_limits<double>::quiet_NaN();
    auto p = computePose({0,0,0},{1,0,0},{0,0,1},{1,0,0},nan,0,96,1);
    ck("nan gain silent (defect fixed)", !p.audible);
    auto q = computePose({0,0,0},{1,0,0},{0,0,1},{nan,0,0},1,0,96,1);
    ck("nan source silent", !q.audible); }
  { auto p = computePose({0,0,0},{0,0,0},{0,0,1},{1,0,0},1,0,96,1);
    ck("degenerate forward fallback", p.audible && near(p.azimuth, 0)); }
  { auto p = computePose({0,0,0},{1,0,0},{0,0,1},{0,-0.5,0},1,0,96,1);
    ck("near azimuth scaled", near(p.azimuth, kPi/4, 1e-9)); }
  /* D2 ITD */
  ck("itd front 0", near(itdSamples(0, 0, 2, 44100), 0));
  { double itd = itdSamples(kPi/2, 0, 2, 44100);
    ck("itd right positive ~29", itd > 28 && itd < 30); }
  ck("itd left negative", itdSamples(-kPi/2, 0, 2, 44100) < -28);
  ck("itd near halved",
     near(itdSamples(kPi/2, 0, 0.25, 44100),
          itdSamples(kPi/2, 0, 2, 44100) * 0.5, 1e-9));
  ck("itd negative dist clamped 0",
     near(itdSamples(kPi/2, 0, -3, 44100), 0));
  ck("itd nan 0", near(itdSamples(
      std::numeric_limits<double>::quiet_NaN(), 0, 2, 44100), 0));
  { auto d = earDelays(kPi/2, 0, 2, 44100);
    ck("right ear undelayed", near(d.right, 0) && d.left > 28); }
  { auto d = earDelays(-kPi/2, 0, 2, 44100);
    ck("left ear undelayed", near(d.left, 0) && d.right > 28); }
  /* D3 head shadow */
  ck("alpha ipsilateral ~2", near(headShadowAlpha(1), 2.0, 1e-9));
  ck("alpha contralateral ~0.1", near(headShadowAlpha(-1), 0.1, 1e-9));
  ck("alpha front ~0.756", near(headShadowAlpha(0), 0.756, 0.01));
  { auto s = headShadowShelf(1, 44100);
    ck("shelf dc unity", near((s.b0 + s.b1) / (1 + s.a1), 1, 1e-9));
    ck("shelf hf alpha ipsi", near((s.b0 - s.b1) / (1 - s.a1), 2.0, 1e-9)); }
  { auto s = headShadowShelf(-1, 44100);
    ck("shelf contra hf alpha", near((s.b0 - s.b1) / (1 - s.a1), 0.1, 1e-9)); }
  /* D4 ILD */
  { auto g = ildGains(0, 0, 2);
    ck("ild front unity", near(g.left, 1) && near(g.right, 1)); }
  { auto g = ildGains(kPi/2, 0, 2);
    ck("ild right boost", g.right > 1.2 && g.left < 0.8); }
  { auto g = ildGains(-kPi/2, 0, 2);
    ck("ild left boost", g.left > 1.2 && g.right < 0.8); }
  /* D5 pinna/rear */
  ck("notch level 7200", near(notchFreqHz(0), 7200));
  ck("notch up 9800", near(notchFreqHz(kPi/2), 9800, 1e-6));
  ck("notch down 4600->5500 clamp", near(notchFreqHz(-kPi/2), 5500));
  ck("rear front 0", near(rearFactor(0), 0));
  ck("rear behind 1", near(rearFactor(kPi), 1, 1e-9));
  ck("notch db front -4.5", near(notchDb(0), -4.5));
  ck("notch db rear -7", near(notchDb(kPi), -7.0, 1e-9));
  ck("rear gain behind .84", near(rearGain(kPi), 0.84, 1e-9));
  ck("rear gain front 1", near(rearGain(0), 1));
  /* D6 limiter/PCM */
  ck("limit below threshold identity", near(softLimit(0.5), 0.5));
  ck("limit at threshold", near(softLimit(0.85), 0.85));
  ck("limit huge saturates 1", near(softLimit(100), 1.0, 1e-12));
  ck("limit symmetric", near(softLimit(-2), -softLimit(2), 1e-12));
  ck("limit nan 0", near(softLimit(
      std::numeric_limits<double>::quiet_NaN()), 0));
  ck("pcm full", toPcm16(0.85) == 27851);
  ck("pcm zero", toPcm16(0) == 0);
  ck("pcm clamp hi", toPcm16(100) == 32767);
  ck("pcm clamp lo", toPcm16(-100) == -32767);
  /* D7 slots/fallback/bounds */
  ck("slot empty reject",
     chooseSlot(true, true, true, true) == SlotChoice::Reject);
  ck("slot reuse first",
     chooseSlot(true, true, true, false) == SlotChoice::ReuseChannel);
  ck("slot free second",
     chooseSlot(false, true, true, false) == SlotChoice::Free);
  ck("slot steal nonloop",
     chooseSlot(false, false, true, false) ==
         SlotChoice::StealQuietestNonLoop);
  ck("slot steal any last",
     chooseSlot(false, false, false, false) ==
         SlotChoice::StealQuietest);
  { auto f = stereoFallback(1, 1);
    ck("fallback centre", near(f.gain, 1) && near(f.pan, 0)); }
  { auto f = stereoFallback(0, 1);
    ck("fallback right", near(f.pan, 1) && near(f.gain, 0.7071, 1e-4)); }
  { auto f = stereoFallback(0, 0);
    ck("fallback silent", near(f.gain, 0) && near(f.pan, 0)); }
  ck("block 256 ok", blockFramesOk(256, 512));
  ck("block 257 rejected", !blockFramesOk(257, 1024));
  ck("block 0 rejected", !blockFramesOk(0, 512));
  ck("block small buffer rejected", !blockFramesOk(256, 256));
  /* D8 plan + ABI */
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan needs nan guard", !planOk(1,1,0,1,1,1,1,1,1,1));
  ck("plan needs loop protection", !planOk(1,1,1,0,1,1,1,1,1,1));
  { int64_t v = 0;
    ck("abi const pr", lp_c559_binaural_constant(0, &v) == LP_OK && v == 542);
    ck("abi const cycle", lp_c559_binaural_constant(1, &v) == LP_OK && v == 559);
    ck("abi const bad", lp_c559_binaural_constant(99, &v) != LP_OK);
    ck("abi const null", lp_c559_binaural_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string", lp_c559_binaural_string(0, &s) == LP_OK && s != nullptr);
    ck("abi string bad", lp_c559_binaural_string(99, &s) != LP_OK); }
  { int32_t o = 0;
    ck("abi decision itd", lp_c559_binaural_decision(0, &o) == LP_OK && o == 1);
    ck("abi decision limiter", lp_c559_binaural_decision(1, &o) == LP_OK && o == 1);
    ck("abi decision pose", lp_c559_binaural_decision(2, &o) == LP_OK && o == 1);
    ck("abi decision slot", lp_c559_binaural_decision(3, &o) == LP_OK && o == 1);
    ck("abi decision bad", lp_c559_binaural_decision(99, &o) != LP_OK); }
  { int32_t o = 0;
    ck("abi plan", lp_c559_binaural_plan(1,1,1,1,1,1,1,1,1,1,&o) == LP_OK && o == 1);
    ck("abi plan null", lp_c559_binaural_plan(1,1,1,1,1,1,1,1,1,1,nullptr) != LP_OK); }
  printf("%s %d failures\n", fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
