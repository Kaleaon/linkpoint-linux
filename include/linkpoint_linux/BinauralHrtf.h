/* BinauralHrtf.h -- mirror cycle 559 (Linux).
 * Target: Android PR #542 "Add software binaural HRTF
 * audio mixer for 3D world sounds", merge
 * 302396f006aaa00f5f2ca857176b0567dd5ebfbc, 8 files
 * +2410/-60, read exact via PAT gh.py pulls/542+files
 * GH_LIMIT=1000000 uppercase. Newest Apple landing since
 * c558 (411e9ce9..3fc96152) is non-substantive: a
 * reachability-allowlist edit + one-line enum compile
 * fix, iOS-specific -- so deterministic queue first
 * item #542 (merged, substantive, MIRROR-STATE grep:
 * queue mentions only, not mirrored all-shells).
 * Linux #549 (c557) flag-blocked/owed separately, not
 * attempted; camera-bookmark still owed, not folded in.
 *
 * Android semantics (exact): SpatialAudio.computeSourcePose
 * (SL Z-up; gain/master clamped 0..1, silent if product
 * <=0; radius>0: Chebyshev edge >=radius silent, fade
 * over outer 10%; else dist>=maxDistance(96) silent,
 * fade over outer 25%; attenuation 1/max(dist,1);
 * level<0.002 silent; azimuth atan2(right,fwd) scaled
 * by dist inside 1m, elevation atan2(up,hypot); degenerate
 * forward/right/up fallbacks (1,0,0)/(0,-1,0)/(0,0,1)).
 * BinauralHrtfMixer: 44.1kHz, <=16 sources, 256-frame
 * blocks, 64-sample fractional delay ring, max delay
 * 48 samples; Woodworth-Schlosberg ITD (head radius
 * 0.0875m, c=343, latSin=sinAz*cosEl, near-field scale
 * dist/0.5 under 0.5m, ipsilateral ear undelayed);
 * Brown-Duda head-shadow 1st-order shelf (omega0=c/r,
 * alphaMin 0.1, thetaMin 150deg); broadband ILD
 * sqrt(0.5*(1-/+0.72*pan))*sqrt2; pinna notch biquad
 * 7200+2600*sinEl Hz clamped 5500..10500, Q3.5,
 * -4.5-2.5*rearFactor dB, rearGain 1-0.16*rearFactor;
 * per-block gain/delay ramps; soft limiter threshold
 * 0.85, tanh excess; PCM16 = clamp(limited*32767);
 * slot reuse same-channel > free > steal-quietest;
 * empty PCM rejected; stereo fallback RMS gain + pan.
 * SoundScene dispatches listener/source pose ops
 * outside its lock; stereo backends no-op by default.
 *
 * Linux translation (desktop parameters, never a copy):
 * Qt6 desktop, mouse+keyboard, PipeWire/ALSA stereo
 * sink later -- no AudioTrack/MediaCodec/head-tracker
 * sensor; .ogg decode and device output are wiring
 * catch-ups, this header is the DSP/pose contract the
 * Qt audio thread will call. Head-tracking delta is an
 * optional input (desktop: none by default, identity).
 * Credits: c552/c556 HeadTrackedSpatialAudio status
 * (route/summary stays there; this is the mixer DSP),
 * c519 sound-scene lock discipline. Qt6/base linux .so
 * pending U-66 -- contract-only, labelled.
 *
 * Defects not copied: (a) NaN gain/pose: Kotlin
 * coerceIn passes NaN, level<0.002 is false for NaN,
 * so NaN reaches the mixer; here non-finite inputs
 * are silent/rejected. (b) Negative/NaN distance in
 * near-field scale inverts ITD sign; clamped >=0.
 * (c) renderBlock frameCount<=0 / >BLOCK unchecked
 * beyond buffer size; here bounded 1..256. (d) Steal-
 * quietest can evict a looped ambience for a one-shot
 * with no priority; plan requires loop protection
 * flag honoured by wiring (steal non-loop first).
 * (e) Source-text/benchmark-only tests; behavioural
 * harness here. (f) Sample rate other than 44100
 * silently retunes every coefficient; plan pins rate
 * or explicit resample, never silent.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace linkpoint::binaural {
inline constexpr int kPr = 542;
inline constexpr int kCycle = 559;
inline constexpr int kFiles = 8;
inline constexpr int kAdditions = 2410;
inline constexpr int kDeletions = 60;
inline constexpr int kSampleRateHz = 44100;
inline constexpr int kMaxSources = 16;
inline constexpr int kBlockFrames = 256;
inline constexpr int kDelayRing = 64;
inline constexpr double kMaxDelaySamples = 48.0;
inline constexpr double kHeadRadiusM = 0.0875;
inline constexpr double kSpeedOfSound = 343.0;
inline constexpr double kAlphaMin = 0.1;
inline constexpr double kThetaMinRad = 150.0 * 3.141592653589793 / 180.0;
inline constexpr double kPinnaQ = 3.5;
inline constexpr double kNearFieldM = 0.5;
inline constexpr double kLimiterThreshold = 0.85;
inline constexpr double kReferenceDistance = 1.0;
inline constexpr double kDefaultMaxDistance = 96.0;
inline constexpr double kSilentBelow = 0.002;
inline bool finite(double v) { return std::isfinite(v); }
inline double clamp01(double v) {
  if (!finite(v)) return 0.0;
  return std::clamp(v, 0.0, 1.0);
}
struct Vec3 { double x = 0, y = 0, z = 0; };
inline Vec3 sub(Vec3 a, Vec3 b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
inline double dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
inline double length(Vec3 a) { return std::sqrt(dot(a, a)); }
inline Vec3 normOr(Vec3 a, Vec3 fb) {
  double l = length(a);
  if (!finite(l) || l <= 1e-6) return fb;
  return {a.x/l, a.y/l, a.z/l};
}
struct Pose {
  bool audible = false;
  double gain = 0, distance = 0, azimuth = 0, elevation = 0;
};
/* D-C559-1: computeSourcePose, NaN-safe. */
inline Pose computePose(Vec3 listenerPos, Vec3 forward, Vec3 up,
                        Vec3 source, double gain, double radius,
                        double maxDistance, double master) {
  Pose p;
  if (!finite(source.x) || !finite(source.y) || !finite(source.z) ||
      !finite(listenerPos.x) || !finite(listenerPos.y) ||
      !finite(listenerPos.z))
    return p;
  Vec3 to = sub(source, listenerPos);
  double dist = length(to);
  double g = clamp01(gain) * clamp01(master);
  if (g <= 0.0 || !finite(dist)) return p;
  double fade = 1.0;
  if (finite(radius) && radius > 0.0) {
    double edge = std::max({std::fabs(to.x), std::fabs(to.y),
                            std::fabs(to.z)});
    if (edge >= radius) return p;
    double start = radius * 0.9;
    if (edge > start) fade = (radius - edge) / (radius - start);
  } else {
    double md = (finite(maxDistance) && maxDistance > 0.0)
                    ? maxDistance : kDefaultMaxDistance;
    if (dist >= md) return p;
    double start = md * 0.75;
    if (dist > start) fade = (md - dist) / (md - start);
  }
  double level = g * (kReferenceDistance /
                      std::max(dist, kReferenceDistance)) * fade;
  if (!finite(level) || level < kSilentBelow) return p;
  Vec3 fwd = normOr(forward, {1, 0, 0});
  Vec3 right = normOr(cross(fwd, up), {0, -1, 0});
  Vec3 trueUp = normOr(cross(right, fwd), {0, 0, 1});
  p.audible = true;
  p.gain = clamp01(level);
  p.distance = dist;
  if (dist > 1e-4) {
    double lx = dot(to, right), ly = dot(to, fwd), lz = dot(to, trueUp);
    double az = std::atan2(lx, ly);
    if (dist < kReferenceDistance) az *= dist / kReferenceDistance;
    p.azimuth = az;
    p.elevation = std::atan2(lz, std::hypot(lx, ly));
  }
  return p;
}
/* D-C559-2: Woodworth-Schlosberg ITD samples (+ = right
 * ear closer, left delayed). */
inline double itdSamples(double azimuth, double elevation,
                         double distanceM, double fs) {
  if (!finite(azimuth) || !finite(elevation) || !finite(fs) || fs <= 0)
    return 0.0;
  double d = finite(distanceM) ? std::max(0.0, distanceM) : 0.0;
  double latSin = std::clamp(std::sin(azimuth) * std::cos(elevation),
                             -1.0, 1.0);
  double nearScale = d < kNearFieldM ? d / kNearFieldM : 1.0;
  double itd = (kHeadRadiusM / kSpeedOfSound) *
               (std::asin(latSin) + latSin) * fs * nearScale;
  return std::clamp(itd, -kMaxDelaySamples, kMaxDelaySamples);
}
struct EarDelays { double left = 0, right = 0; };
inline EarDelays earDelays(double azimuth, double elevation,
                           double distanceM, double fs) {
  double itd = itdSamples(azimuth, elevation, distanceM, fs);
  return {itd > 0 ? itd : 0.0, itd < 0 ? -itd : 0.0};
}
/* D-C559-3: Brown-Duda head-shadow alpha + shelf coeffs. */
inline double headShadowAlpha(double cosIncidence) {
  if (!finite(cosIncidence)) cosIncidence = 0.0;
  double theta = std::acos(std::clamp(cosIncidence, -1.0, 1.0));
  double clamped = std::min(theta, kThetaMinRad);
  double halfMin = kAlphaMin * 0.5;
  return (1.0 + halfMin) +
         (1.0 - halfMin) * std::cos(clamped * (3.141592653589793 /
                                               kThetaMinRad));
}
struct Shelf { double b0 = 0, b1 = 0, a1 = 0; };
inline Shelf headShadowShelf(double cosIncidence, double fs) {
  if (!finite(fs) || fs <= 0) fs = kSampleRateHz;
  double k = (kSpeedOfSound / kHeadRadiusM) / (2.0 * fs);
  double inv = 1.0 / (1.0 + k);
  double alpha = headShadowAlpha(cosIncidence);
  return {(alpha + k) * inv, (k - alpha) * inv, (k - 1.0) * inv};
}
/* D-C559-4: broadband ILD gains. */
struct Ild { double left = 1, right = 1; };
inline Ild ildGains(double azimuth, double elevation, double distanceM) {
  if (!finite(azimuth) || !finite(elevation)) return {};
  double d = finite(distanceM) ? std::max(0.0, distanceM) : 0.0;
  double latSin = std::clamp(std::sin(azimuth) * std::cos(elevation),
                             -1.0, 1.0);
  double nearScale = d < kNearFieldM ? d / kNearFieldM : 1.0;
  double pan = std::clamp(latSin * nearScale, -1.0, 1.0);
  const double s2 = std::sqrt(2.0);
  return {std::sqrt(0.5 * (1.0 - pan * 0.72)) * s2,
          std::sqrt(0.5 * (1.0 + pan * 0.72)) * s2};
}
/* D-C559-5: pinna notch + rear cue. */
inline double notchFreqHz(double elevation) {
  if (!finite(elevation)) return 7200.0;
  return std::clamp(7200.0 + 2600.0 * std::sin(elevation),
                    5500.0, 10500.0);
}
inline double rearFactor(double azimuth) {
  if (!finite(azimuth)) return 0.0;
  double c = std::cos(azimuth);
  return c < 0.0 ? -c : 0.0;
}
inline double notchDb(double azimuth) {
  return -4.5 - 2.5 * rearFactor(azimuth);
}
inline double rearGain(double azimuth) {
  return 1.0 - 0.16 * rearFactor(azimuth);
}
/* D-C559-6: soft limiter + PCM16 quantize, NaN-safe. */
inline double softLimit(double x) {
  if (!finite(x)) return 0.0;
  double ax = std::fabs(x);
  if (ax <= kLimiterThreshold) return x;
  double excess = (ax - kLimiterThreshold) / (1.0 - kLimiterThreshold);
  double compressed = kLimiterThreshold +
      (1.0 - kLimiterThreshold) * std::tanh(excess);
  return x >= 0.0 ? compressed : -compressed;
}
inline int16_t toPcm16(double x) {
  double q = std::trunc(softLimit(x) * 32767.0);
  return static_cast<int16_t>(std::clamp(q, -32768.0, 32767.0));
}
/* D-C559-7: slot allocation + stereo fallback + bounds. */
enum class SlotChoice { ReuseChannel, Free, StealQuietestNonLoop,
                        StealQuietest, Reject };
inline SlotChoice chooseSlot(bool sameChannelActive, bool freeSlot,
                             bool anyNonLoop, bool pcmEmpty) {
  if (pcmEmpty) return SlotChoice::Reject;
  if (sameChannelActive) return SlotChoice::ReuseChannel;
  if (freeSlot) return SlotChoice::Free;
  if (anyNonLoop) return SlotChoice::StealQuietestNonLoop;
  return SlotChoice::StealQuietest;
}
struct Fallback { double gain = 0, pan = 0; };
inline Fallback stereoFallback(double left, double right) {
  double l = clamp01(left), r = clamp01(right);
  double sum = l + r;
  Fallback f;
  if (sum > 1e-6) {
    f.gain = clamp01(std::sqrt(0.5 * (l*l + r*r)));
    f.pan = std::clamp((r - l) / sum, -1.0, 1.0);
  }
  return f;
}
inline bool blockFramesOk(int frames, int outCapacitySamples) {
  return frames >= 1 && frames <= kBlockFrames &&
         outCapacitySamples >= frames * 2;
}
/* D-C559-8: plan gate for Qt wiring. */
inline bool planOk(bool poseOutsideLock, bool ratePinnedOrResampled,
                   bool nanGuarded, bool loopProtectedSteal,
                   bool blockBounded, bool limiterApplied,
                   bool headTrackOptionalIdentity,
                   bool decodeOffAudioThread, bool fallbackKept,
                   bool contractLabelled) {
  return poseOutsideLock && ratePinnedOrResampled && nanGuarded &&
         loopProtectedSteal && blockBounded && limiterApplied &&
         headTrackOptionalIdentity && decodeOffAudioThread &&
         fallbackKept && contractLabelled;
}
}  // namespace linkpoint::binaural
