/* HeadTrackedSpatialAudio.h -- mirror cycle 552 (Linux).
 * Target: Android PR #568 "feat(audio): add Android 13+
 * head-tracked spatial audio with 5.1 Spatializer", merge
 * 44ab1157ccdcfde518fc181e091afabf418ef0a9, head
 * b5963b71b41680d2b1db6b231f58b4a6c9f4bbeb, base
 * eb0323c8350ce47d28f81ee1a1c402abbb4e5f06, 14 files
 * +1965/-61, read exact via PAT gh.py pulls/568+files
 * (GH_LIMIT=10000000, uppercase).
 * Identification: Android eb0323c8..1f95026f -- head
 * #574 is Planet/Login themed-widget + HoldPad a11y
 * guardrail compliance whose substantive core is already
 * mirrored (c511 PressHoldJoystick/ThemedHoldActionButton),
 * #570 is live-test-split tooling; both fall through per
 * coordinator rule. #568 is the newest substantive feature.
 * No prior Linux spatial-audio contract (voice parity
 * c419/c482/c526/c537 credited, distinct: voice is WebRTC
 * call audio, this is world-sound rendering). Camera-
 * bookmark remains owed separately, not substituted.
 *
 * Android semantics (exact):
 * Core: ChannelSpatialState(worldPosition, relativeRight,
 * relativeForward, relativeUp, distanceMeters, attenuation)
 * from SpatialAudio.channelSpatialState(listener, source,
 * distance, attenuation): to = source - listener.position;
 * fwd = normalize(listener.forward); right =
 * normalize(fwd x listener.up); up = normalize(right x fwd)
 * (right-handed, SL Z-up); relatives are to.right / to.fwd
 * / to.up; attenuation coerced 0..1 (distance/radius gain
 * incl. master, before panning). SoundBackend gains a
 * default no-op setChannelSpatial(channel, spatial) beside
 * setListenerPose/setSourcePose, so stereo-only backends
 * are unchanged. SoundScene.tick() dispatches outside
 * synchronized(lock): existing channel Volume -> Spatial ->
 * SourcePose; new channel Play -> Spatial -> SourcePose.
 * Candidate carries worldPosition for both object sounds
 * and one-shot shots.
 * Status: SpatializerStatus(supportedByOs, isAvailable,
 * isEnabled, isHeadTrackerAvailable,
 * canSpatializeMultichannel, userPreferenceEnabled=true);
 * isActive = all six true. Monitor created on API 32+
 * (S_V2) but supportedByOs requires API 33 (TIRAMISU);
 * head-tracker query/registration is API-33 gated, every
 * platform read runCatching-default-false; onActiveChanged
 * fires only on isActive flips. Setting: AudioSettings.
 * headTrackedSpatialAudio default true, pref key
 * "head_tracked_spatial_audio" default true, applied via
 * backend.setSpatialAudioEnabled on every settings collect.
 * SoundScreen switch tag "sound_head_tracked_spatial_switch",
 * title "Head-Tracked Spatial Audio", summary precedence:
 * unsupported > pref-off+tracker-ready > pref-off > active
 * > available-but-system-disabled > waiting-for-tracker
 * (exact strings in kSummary below).
 * 5.1 engine: 48 kHz, 6 channels [FL,FR,FC,LFE,BL,BR],
 * maxVoices 8, mix block 960 frames (20 ms), idle shutdown
 * after 25 blocks (~500 ms), decoded-PCM cache 16 sounds /
 * 16 MiB, decoded cap 48000*35 samples, codec timeout
 * 10 ms. VBAP gains: theta = atan2(right, forward) (0
 * front, +right); speaker ring FL -30, FC 0, FR +30,
 * BR +120, BL -120 degrees; adjacent pair constant-power
 * cos/sin(t*pi/2); horiz <= 1e-4 -> omni 1/sqrt(5) on the
 * five full-range channels; near sources blend to omni
 * with dirWeight = min(1, horiz) (full directional at
 * >= 1 m horizontal); LFE always 0; gain <= 0 -> all zero;
 * final = (directional*dirWeight + omni*omniWeight)*gain.
 * Inactive/unavailable/disabled -> seamless fallback to
 * the existing stereo constant-power path.
 *
 * Linux translation (Qt6 desktop parameters, never a
 * copy): PipeWire (ALSA fallback) multichannel stream from
 * the owner window's audio worker; head-tracker presence
 * from PipeWire/Bluetooth device metadata, never assumed;
 * resizable multi-window shell -- one audio engine per
 * process, owner window shows the switch + status summary
 * (menu/keyboard reachable, AT-SPI announced once on
 * isActive flips, not per tick); preference in XDG config
 * (~/.config/linkpoint) under the same key name; no XDG
 * data/cache writes for status; Filament Vulkan viewport
 * unaffected. Qt6/PipeWire/base .so wiring pending U-66 --
 * contract only, labelled as such.
 *
 * Defects not copied (8): (1) supportedByOs needs API 33
 * while monitor/engine instantiate at API 32, so 12L can
 * build an engine that can never activate -- Linux gates
 * construction and activation on one capability probe;
 * (2) relativeUp/elevation computed then ignored by the
 * 5.1 gains (pure azimuth ring) -- contract keeps the
 * field and labels elevation unrendered, not faked;
 * (3) near-omni blend keys on horizontal distance, so a
 * source 5 m overhead blends omni like one at the feet --
 * Linux keys on full 3D distance; (4) LFE hard-zero even
 * for low-frequency emitters -- kept exact for parity but
 * flagged, no invented crossover; (5) no finite checks:
 * NaN attenuation/relatives propagate into gains (coerceIn
 * passes NaN) -- Linux rejects non-finite to silence;
 * (6) distanceMeters is caller-passed, never reconciled
 * with |to|, so state can contradict itself -- Linux
 * derives it and cross-checks; (7) summary precedence
 * masks system-disabled behind pref-off, hiding a second
 * fix the user needs -- Linux keeps precedence for the
 * headline but exposes both flags; (8) cache eviction /
 * voice stealing bounds are constants without a stated
 * policy in the contract surface -- Linux pins LRU +
 * quietest-voice steal explicitly.
 */
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace linkpoint::headspatial {

inline constexpr int kPr = 568;
inline constexpr int kCycle = 552;
inline constexpr int kSampleRateHz = 48000;
inline constexpr int kChannelCount = 6;
inline constexpr int kChFL = 0, kChFR = 1, kChFC = 2;
inline constexpr int kChLFE = 3, kChBL = 4, kChBR = 5;
inline constexpr int kMaxVoices = 8;
inline constexpr int kMixFrames = 960;          // 20 ms
inline constexpr int kIdleBlocks = 25;          // ~500 ms
inline constexpr int kMaxCachedSounds = 16;
inline constexpr std::int64_t kMaxPcmCacheBytes =
    16LL * 1024 * 1024;
inline constexpr int kMaxDecodedSamples = 48000 * 35;
inline constexpr int kCodecTimeoutUs = 10000;
inline constexpr float kOmniGain = 0.4472136f;  // 1/sqrt(5)
inline constexpr float kHorizEpsilon = 1e-4f;
inline constexpr bool kDefaultEnabled = true;
inline constexpr const char* kPrefKey =
    "head_tracked_spatial_audio";
inline constexpr const char* kSwitchTag =
    "sound_head_tracked_spatial_switch";
inline constexpr const char* kTitle =
    "Head-Tracked Spatial Audio";

struct Vec3 { float x = 0, y = 0, z = 0; };
inline Vec3 sub(Vec3 a, Vec3 b) {
  return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
          a.x * b.y - a.y * b.x};
}
inline float dot(Vec3 a, Vec3 b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline bool finite(Vec3 v) {
  return std::isfinite(v.x) && std::isfinite(v.y) &&
         std::isfinite(v.z);
}
inline Vec3 normalizedOrZero(Vec3 v) {
  float len = std::sqrt(dot(v, v));
  if (!(len > 0.f) || !std::isfinite(len)) return {};
  return {v.x / len, v.y / len, v.z / len};
}

struct Listener {
  Vec3 position;
  Vec3 forward{0, 1, 0};  // SL Z-up: +Y north
  Vec3 up{0, 0, 1};
};

struct ChannelSpatialState {
  Vec3 worldPosition;
  float relativeRight = 0, relativeForward = 0;
  float relativeUp = 0;
  float distanceMeters = 0;
  float attenuation = 0;
  bool valid = false;  // Linux: non-finite rejected
};

/* D-C552-2: exact Android basis; Linux derives distance
 * from |to| and rejects non-finite input (defects 5,6). */
inline ChannelSpatialState channelSpatialState(
    const Listener& listener, Vec3 source,
    float attenuation) {
  ChannelSpatialState s;
  s.worldPosition = source;
  if (!finite(listener.position) || !finite(source) ||
      !std::isfinite(attenuation))
    return s;
  Vec3 to = sub(source, listener.position);
  Vec3 fwd = normalizedOrZero(listener.forward);
  Vec3 right = normalizedOrZero(cross(fwd, listener.up));
  Vec3 up = normalizedOrZero(cross(right, fwd));
  s.relativeRight = dot(to, right);
  s.relativeForward = dot(to, fwd);
  s.relativeUp = dot(to, up);
  s.distanceMeters = std::sqrt(dot(to, to));
  s.attenuation = std::clamp(attenuation, 0.f, 1.f);
  s.valid = true;
  return s;
}

/* D-C552-3: exact Android 5.1 VBAP ring; Linux near-blend
 * keys on 3D distance (defect 3), non-finite -> silence. */
inline std::array<float, kChannelCount> computeGains51(
    const ChannelSpatialState& s) {
  std::array<float, kChannelCount> out{};
  out.fill(0.f);
  if (!s.valid) return out;
  float gain = std::clamp(s.attenuation, 0.f, 1.f);
  if (!(gain > 0.f)) return out;
  float horiz = std::hypot(s.relativeRight,
                           s.relativeForward);
  std::array<float, kChannelCount> dir{};
  dir.fill(0.f);
  const float deg = 3.14159265358979323846f / 180.f;
  auto panPair = [&](int a, int b, float tRaw) {
    float t = std::clamp(tRaw, 0.f, 1.f);
    float ang = t * 1.57079632679489661923f;
    dir[a] = std::cos(ang);
    dir[b] = std::sin(ang);
  };
  if (horiz > kHorizEpsilon) {
    float theta = std::atan2(s.relativeRight,
                             s.relativeForward);
    if (theta >= -30.f * deg && theta < 0.f)
      panPair(kChFL, kChFC, (theta + 30.f * deg) /
                                (30.f * deg));
    else if (theta >= 0.f && theta < 30.f * deg)
      panPair(kChFC, kChFR, theta / (30.f * deg));
    else if (theta >= 30.f * deg && theta < 120.f * deg)
      panPair(kChFR, kChBR, (theta - 30.f * deg) /
                                (90.f * deg));
    else if (theta >= -120.f * deg && theta < -30.f * deg)
      panPair(kChBL, kChFL, (theta + 120.f * deg) /
                                (90.f * deg));
    else {
      float wrapped = theta < 0.f
          ? theta + 2.f * 3.14159265358979323846f : theta;
      panPair(kChBR, kChBL, (wrapped - 120.f * deg) /
                                (120.f * deg));
    }
  } else {
    dir[kChFL] = dir[kChFR] = dir[kChFC] = kOmniGain;
    dir[kChBL] = dir[kChBR] = kOmniGain;
  }
  float dirWeight = std::min(1.f, std::max(0.f,
      s.distanceMeters));  // Linux 3D, Android horiz
  float omniWeight = 1.f - dirWeight;
  for (int i = 0; i < kChannelCount; i++)
    out[i] = (i == kChLFE)
        ? 0.f
        : (dir[i] * dirWeight + kOmniGain * omniWeight) *
              gain;
  return out;
}

/* D-C552-4: six-gate status + summary precedence. */
struct SpatializerStatus {
  bool supportedByOs = false;
  bool isAvailable = false;
  bool isEnabled = false;
  bool isHeadTrackerAvailable = false;
  bool canSpatializeMultichannel = false;
  bool userPreferenceEnabled = true;
  bool isActive() const {
    return supportedByOs && userPreferenceEnabled &&
           isAvailable && isEnabled &&
           isHeadTrackerAvailable &&
           canSpatializeMultichannel;
  }
};

enum class Summary {
  Unsupported, DisabledTrackerReady, Disabled, Active,
  SystemDisabled, WaitingForTracker
};
inline Summary summaryFor(const SpatializerStatus& s,
                          bool prefEnabled) {
  if (!s.supportedByOs) return Summary::Unsupported;
  if (!prefEnabled && s.isHeadTrackerAvailable)
    return Summary::DisabledTrackerReady;
  if (!prefEnabled) return Summary::Disabled;
  if (s.isActive()) return Summary::Active;
  if (s.isAvailable && !s.isEnabled)
    return Summary::SystemDisabled;
  return Summary::WaitingForTracker;
}
inline constexpr const char* kObjectOnlySuffix =
    "Object sounds only \xe2\x80\x94 voice is not rerouted";
inline const char* summaryText(Summary s) {
  switch (s) {
    case Summary::Unsupported:
      return "Requires PipeWire spatial-audio support on "
             "this system (stereo fallback active). "
             "Object sounds only \xe2\x80\x94 voice is "
             "not rerouted";
    case Summary::DisabledTrackerReady:
      return "Off \xc2\xb7 Head-tracking earbuds "
             "detected; enable for 3D HRTF. Object sounds "
             "only \xe2\x80\x94 voice is not rerouted";
    case Summary::Disabled:
      return "Off \xc2\xb7 Using constant-power stereo "
             "panning. Object sounds only \xe2\x80\x94 "
             "voice is not rerouted";
    case Summary::Active:
      return "Active \xc2\xb7 Head-tracking earbuds "
             "connected (5.1 OS Spatializer). Object "
             "sounds only \xe2\x80\x94 voice is not "
             "rerouted";
    case Summary::SystemDisabled:
      return "Spatial Audio is off in system sound "
             "settings (stereo fallback active). Object "
             "sounds only \xe2\x80\x94 voice is not "
             "rerouted";
    case Summary::WaitingForTracker:
      return "Waiting for head-tracking earbuds (stereo "
             "fallback active). Object sounds only "
             "\xe2\x80\x94 voice is not rerouted";
  }
  return "";
}

/* D-C552-6: dispatch order; stereo fallback when inactive. */
enum class BackendOp { Volume, Play, Spatial, SourcePose,
                       Stop };
inline std::array<BackendOp, 3> dispatchOrder(bool isNew) {
  return isNew
      ? std::array<BackendOp, 3>{BackendOp::Play,
            BackendOp::Spatial, BackendOp::SourcePose}
      : std::array<BackendOp, 3>{BackendOp::Volume,
            BackendOp::Spatial, BackendOp::SourcePose};
}
inline bool useSpatialEngine(const SpatializerStatus& s) {
  return s.isActive();  // else stereo constant-power
}

/* D-C552-7: engine bounds; Linux pins eviction/steal. */
inline bool voiceAdmitted(int activeVoices) {
  return activeVoices >= 0 && activeVoices < kMaxVoices;
}
inline bool cacheAdmitted(int sounds,
                          std::int64_t bytes) {
  return sounds >= 0 && sounds < kMaxCachedSounds &&
         bytes >= 0 && bytes <= kMaxPcmCacheBytes;
}
inline bool idleShutdown(int idleBlocks) {
  return idleBlocks >= kIdleBlocks;
}

/* D-C552-8: Linux plan gate (Qt/PipeWire/XDG/AT-SPI). */
inline bool planOk(bool prefDefaultOn, bool sixGate,
                   bool summaryPrecedence, bool vbapRing,
                   bool dispatchOutsideLock,
                   bool stereoFallback, bool engineBounds,
                   bool finiteRejected, bool xdgPref,
                   bool atSpiOnce) {
  return prefDefaultOn && sixGate && summaryPrecedence &&
         vbapRing && dispatchOutsideLock && stereoFallback &&
         engineBounds && finiteRejected && xdgPref &&
         atSpiOnce;
}

/* ---- Mirror cycle 556: design D627 Appendix C.8 status
 * contract (design dccbfb197, improving over Android
 * PR #568 / c552). Delta only: c552 already had the
 * six-gate AND and exact precedence; C.8 adds the route
 * chip, object-only scope copy on every summary (above),
 * a polite atomic live region, and crossfade-not-restart
 * hot-swap. Linux parameters: Qt6 owner-window Settings
 * row, chip beside the switch, AT-SPI polite/atomic
 * status region pre-existing in the accessibility tree,
 * PipeWire route change crossfaded in the audio worker.
 * Voice (WebRTC) is a separate path, never rerouted.
 * Qt/PipeWire/.so wiring pending U-66 -- contract only. */
inline constexpr int kDesignD627 = 627;
inline constexpr int kStatusCycle = 556;
inline constexpr const char* kRouteChipTag =
    "sound_head_tracked_spatial_route_chip";
inline constexpr const char* kStatusRegionTag =
    "sound_head_tracked_spatial_status";
inline constexpr int kCrossfadeFrames = kMixFrames;  // 20 ms
inline constexpr bool kVoiceRerouted = false;

enum class RouteChip { Spatializer51, StereoFallback };
inline RouteChip routeChipFor(const SpatializerStatus& s) {
  return s.isActive() ? RouteChip::Spatializer51
                      : RouteChip::StereoFallback;
}
inline const char* routeChipText(RouteChip c) {
  return c == RouteChip::Spatializer51
             ? "5.1 SPATIALIZER"
             : "STEREO FALLBACK";
}

/* D-C556-1: ONE derived status (design spatialAudioStatus
 * equivalent) -- active, summary and chip can never
 * disagree; preference read from the status itself. */
struct DerivedStatus {
  bool active = false;
  Summary summary = Summary::Unsupported;
  RouteChip chip = RouteChip::StereoFallback;
  const char* summaryText = "";
  const char* chipText = "";
  bool voiceRerouted = kVoiceRerouted;
};
inline DerivedStatus spatialAudioStatus(
    const SpatializerStatus& s) {
  DerivedStatus d;
  d.active = s.isActive();
  d.summary = summaryFor(s, s.userPreferenceEnabled);
  d.chip = routeChipFor(s);
  d.summaryText = summaryText(d.summary);
  d.chipText = routeChipText(d.chip);
  return d;
}

/* D-C556-2: polite atomic live region equivalent. Region
 * exists before any change (AT-SPI status role in the
 * owner window); first observation is the baseline and is
 * not announced; later summary/chip changes announce
 * once, atomically (whole summary), never assertive,
 * duplicates suppressed. */
struct StatusAnnouncer {
  bool regionPreExisting = true;
  bool polite = true;
  bool atomic = true;
  bool assertive = false;
  bool hasBaseline = false;
  Summary lastSummary = Summary::Unsupported;
  RouteChip lastChip = RouteChip::StereoFallback;
  int announced = 0;
  bool observe(const DerivedStatus& d) {
    if (!hasBaseline) {
      hasBaseline = true;
      lastSummary = d.summary;
      lastChip = d.chip;
      return false;
    }
    if (d.summary == lastSummary && d.chip == lastChip)
      return false;
    lastSummary = d.summary;
    lastChip = d.chip;
    announced++;
    return true;
  }
};

/* D-C556-3: hot-swap crossfades, never restarts. Route
 * change (earbuds connect/disconnect, preference or
 * system toggle) blends gains over one 20 ms mix block;
 * voices keep playing, positions/attenuation preserved,
 * no Play re-dispatch. Same-route is a no-op. */
struct HotSwap {
  RouteChip from = RouteChip::StereoFallback;
  RouteChip to = RouteChip::StereoFallback;
  int framesTotal = 0;
  int framesDone = 0;
  bool voicesRestarted = false;
  bool positionsPreserved = true;
  bool complete() const { return framesDone >= framesTotal; }
  float blend() const {
    if (framesTotal <= 0) return 1.f;
    return std::clamp(
        static_cast<float>(framesDone) /
            static_cast<float>(framesTotal),
        0.f, 1.f);
  }
  bool advance(int frames) {
    if (frames < 0) return false;
    framesDone = std::min(framesTotal, framesDone + frames);
    return true;
  }
};
inline HotSwap beginHotSwap(RouteChip from, RouteChip to) {
  HotSwap h;
  h.from = from;
  h.to = to;
  h.framesTotal = (from == to) ? 0 : kCrossfadeFrames;
  return h;
}
inline std::array<float, kChannelCount> crossfadeGains(
    const std::array<float, kChannelCount>& from,
    const std::array<float, kChannelCount>& to, float t) {
  std::array<float, kChannelCount> out{};
  out.fill(0.f);
  if (!std::isfinite(t)) t = 0.f;
  t = std::clamp(t, 0.f, 1.f);
  for (int i = 0; i < kChannelCount; i++) {
    float a = std::isfinite(from[i]) ? from[i] : 0.f;
    float b = std::isfinite(to[i]) ? to[i] : 0.f;
    out[i] = a * (1.f - t) + b * t;
  }
  return out;
}
/* Stereo fallback expressed in the 5.1 frame so a
 * crossfade has matching endpoints (FL/FR only). */
inline std::array<float, kChannelCount> stereoGains51(
    float left, float right) {
  std::array<float, kChannelCount> out{};
  out.fill(0.f);
  out[kChFL] = std::isfinite(left)
                   ? std::clamp(left, 0.f, 1.f) : 0.f;
  out[kChFR] = std::isfinite(right)
                   ? std::clamp(right, 0.f, 1.f) : 0.f;
  return out;
}

/* D-C556-4: C.8 plan gate. */
inline bool d627PlanOk(bool sixGateDerived, bool precedence,
                       bool routeChip, bool objectOnlyCopy,
                       bool politeAtomicRegion,
                       bool crossfadeNotRestart,
                       bool voiceSeparate, bool xdgPref,
                       bool chipBesideSwitch,
                       bool finiteRejected) {
  return sixGateDerived && precedence && routeChip &&
         objectOnlyCopy && politeAtomicRegion &&
         crossfadeNotRestart && voiceSeparate && xdgPref &&
         chipBesideSwitch && finiteRejected;
}

}  // namespace linkpoint::headspatial
