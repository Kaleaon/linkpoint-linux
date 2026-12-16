/* UiAudioCueVolumePolicy.h — mirror cycle 671.
 * Origin: queued parity, next cue/snooze
 * consumer slice after c670
 * GroupSnoozeLifecyclePolicy (63254014+d049204b);
 * no new origin landing this cycle. Audit gap
 * was real: no cue volume existed anywhere —
 * c667 settings are mute/ui/interaction
 * booleans only, the c668 sink start() carries
 * no gain, there is no slider/menu projection,
 * no preview semantics for adjusting a level,
 * and a zero level was indistinguishable from
 * master mute.
 * Linux parameters: a Settings-menu QSlider
 * (0..100 percent, keyboard steps of 5) beside
 * the c668 checkable actions, persisted to XDG
 * config via QSettings under its own strict v1
 * key (the c668 v1 settings value is untouched,
 * so older builds keep reading it). Gain is a
 * linear permille handed to the sink channel;
 * QSoundEffect::setVolume playback and the base
 * .so audio-settings feed are U-66 pending: the
 * sink starts Unavailable, requests are counted
 * unavailable, never faked performed.
 * Qt6/moc compile pending, labelled; arm64 CI
 * pending. Never invent protocol behaviour. */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "linkpoint_linux/UiAudioCueConsumerPolicy.h"

namespace linkpoint::uiaudiocuevolume {

namespace ua = linkpoint::uiaudiocue;
namespace uac = linkpoint::uiaudiocueconsumer;

inline constexpr int kCycle = 671;
inline constexpr int kDecisions = 4;
inline constexpr int kMinPercent = 0;
inline constexpr int kMaxPercent = 100;
inline constexpr int kDefaultPercent = 80;
inline constexpr int kStepPercent = 5;
inline constexpr int kGainPermilleMax = 1000;
inline constexpr const char* kVolumeSettingsKey =
    "audio/ui_cue_volume";
inline constexpr const char* kSliderObjectName =
    "audio_cue_volume_slider";

/* D-C671-1 volume model. Percent is the shell
 * unit (QSlider int); gain is linear permille
 * for the sink channel. Zero percent is its own
 * state, NOT master mute: the c667 settings are
 * untouched, unmuting never resurrects a level
 * the user set to zero, and cues at zero count
 * suppressed-by-volume, distinct from settings
 * suppression and from sink-unavailable. */
inline int clampPercent(int percent) {
  if (percent < kMinPercent) return kMinPercent;
  if (percent > kMaxPercent) return kMaxPercent;
  return percent;
}

/* A fractional level (0.0..1.0, e.g. a base .so
 * float) converts by rounding; NaN/infinity is
 * refused outright, never clamped into a guess. */
inline std::optional<int> percentFromFraction(
    double fraction) {
  if (!std::isfinite(fraction)) return std::nullopt;
  return clampPercent(
      static_cast<int>(std::lround(fraction * 100.0)));
}

inline int gainPermilleFor(int percent) {
  return clampPercent(percent) * 10;
}
inline bool audiblePercent(int percent) {
  return clampPercent(percent) > kMinPercent;
}

enum class VolumeBucket { Zero, Low, Medium, High };

inline VolumeBucket bucketFor(int percent) {
  const int p = clampPercent(percent);
  if (p == 0) return VolumeBucket::Zero;
  if (p <= 33) return VolumeBucket::Low;
  if (p <= 66) return VolumeBucket::Medium;
  return VolumeBucket::High;
}

inline const char* bucketKey(VolumeBucket bucket) {
  switch (bucket) {
    case VolumeBucket::Zero:
      return "audio.cue_volume.zero";
    case VolumeBucket::Low:
      return "audio.cue_volume.low";
    case VolumeBucket::Medium:
      return "audio.cue_volume.medium";
    case VolumeBucket::High:
      return "audio.cue_volume.high";
  }
  return "audio.cue_volume.zero";
}

struct VolumePlan {
  int percent = kDefaultPercent;
  int gainPermille = gainPermilleFor(kDefaultPercent);
  bool changed = false;
  bool audible = true;
};

class Volume {
 public:
  int percent() const { return percent_; }
  int gainPermille() const {
    return gainPermilleFor(percent_);
  }
  bool audible() const { return audiblePercent(percent_); }

  VolumePlan set(int next) {
    const int clamped = clampPercent(next);
    VolumePlan plan;
    plan.changed = clamped != percent_;
    percent_ = clamped;
    plan.percent = percent_;
    plan.gainPermille = gainPermille();
    plan.audible = audible();
    return plan;
  }

  /* Keyboard/menu step: direction sign only, one
   * kStepPercent move, clamped at the ends; a
   * zero direction changes nothing. */
  VolumePlan step(int direction) {
    if (direction == 0) return set(percent_);
    return set(percent_ + (direction > 0
                               ? kStepPercent
                               : -kStepPercent));
  }

 private:
  int percent_ = kDefaultPercent;
};

/* D-C671-2 persistence. Strict v1 encoding under
 * its own XDG/QSettings key; corrupt or foreign
 * text decodes to no value (caller keeps the
 * default), never a partial guess. The c668
 * audio/ui_cues v1 value is not extended, so a
 * build without volume still reads its settings
 * exactly. */
inline std::string encodeVolume(int percent) {
  return "v1:vol=" +
         std::to_string(clampPercent(percent));
}

inline std::optional<int> decodeVolume(
    const std::string& text) {
  /* Exact shape: v1:vol=N, N in 0..100, no
   * leading zero unless N itself is zero. */
  if (text.compare(0, 7, "v1:vol=") != 0)
    return std::nullopt;
  const std::string digits = text.substr(7);
  if (digits.empty() || digits.size() > 3)
    return std::nullopt;
  if (digits.size() > 1 && digits[0] == '0')
    return std::nullopt;
  int value = 0;
  for (char c : digits) {
    if (c < '0' || c > '9') return std::nullopt;
    value = value * 10 + (c - '0');
  }
  if (value > kMaxPercent) return std::nullopt;
  return value;
}

/* D-C671-3 gain application + preview. The
 * aggregate keeps the c668 consumer's
 * volumeAudible gate in sync, so every routed
 * cue (dock, action, toggle, selection, gate
 * travel) is suppressed-by-volume at zero
 * without touching settings or the sink.
 * Adjusting the level previews exactly once per
 * commit: intermediate drag values never sound,
 * a commit back at the starting level is silent,
 * and a keyboard step is its own commit. The
 * preview is a SelectionTick routed through the
 * consumer, so settings suppression and sink
 * unavailability stay honestly distinct.
 * Cues already playing are re-gained in place:
 * the plan names them, None never appears. */
struct RegainPlan {
  int gainPermille = gainPermilleFor(kDefaultPercent);
  std::vector<ua::Cue> cues;
};

inline RegainPlan regainPlan(const uac::Consumer& consumer,
                             int percent) {
  RegainPlan plan;
  plan.gainPermille = gainPermilleFor(percent);
  for (int i = 1; i <= ua::kCueKinds; ++i) {
    const auto cue = static_cast<ua::Cue>(i);
    if (consumer.sink.isPlaying(cue))
      plan.cues.push_back(cue);
  }
  return plan;
}

struct CommitPlan {
  VolumePlan volume;
  bool previewAttempted = false;
  uac::RoutePlan preview;
  RegainPlan regain;
};

/* D-C671-4 slider projection. The slider is
 * enabled iff UI sounds are on; master mute does
 * NOT disable it (setting a level before
 * unmuting is legitimate desktop behaviour) but
 * the preview would not sound while muted, and
 * the projection says so. Step affordances
 * disable at their end of the range. */
struct SliderPlan {
  bool enabled = true;
  int value = kDefaultPercent;
  VolumeBucket bucket = VolumeBucket::High;
  const char* statusKey = "audio.cue_volume.high";
  bool previewWouldSound = true;
  bool stepDownEnabled = true;
  bool stepUpEnabled = true;
};

inline SliderPlan sliderPlan(
    const ua::AudioCueSettings& settings, int percent) {
  SliderPlan plan;
  plan.value = clampPercent(percent);
  plan.enabled = settings.uiSoundsOn;
  plan.bucket = bucketFor(plan.value);
  plan.statusKey = bucketKey(plan.bucket);
  plan.previewWouldSound =
      settings.performerEnabled() &&
      audiblePercent(plan.value);
  plan.stepDownEnabled =
      plan.enabled && plan.value > kMinPercent;
  plan.stepUpEnabled =
      plan.enabled && plan.value < kMaxPercent;
  return plan;
}

/* Aggregate: owns the c668 consumer (its routing
 * verbs forward unchanged apart from the volume
 * gate) and the volume. Teardown silences the
 * consumer and abandons any uncommitted drag;
 * the committed level is a persisted setting and
 * is retained, never reset by teardown. */
class VolumeConsumer {
 public:
  uac::Consumer consumer;
  uint64_t previewsAttempted = 0;
  uint64_t previewsRouted = 0;

  int percent() const { return volume_.percent(); }
  int gainPermille() const { return volume_.gainPermille(); }
  bool audible() const { return volume_.audible(); }
  int committedPercent() const { return committed_; }

  /* Restore/programmatic set: no preview, the
   * committed level moves with it. */
  VolumePlan setVolume(int next) {
    VolumePlan plan = volume_.set(next);
    committed_ = volume_.percent();
    syncGate();
    return plan;
  }

  /* Drag intermediate: level (and gate) follow
   * the thumb, nothing sounds, nothing commits. */
  VolumePlan dragVolume(int next) {
    VolumePlan plan = volume_.set(next);
    syncGate();
    return plan;
  }

  /* Release/commit: one preview iff the level
   * actually moved from the last commit. */
  CommitPlan commitVolume() {
    CommitPlan plan;
    plan.volume = volume_.set(volume_.percent());
    plan.volume.changed =
        volume_.percent() != committed_;
    committed_ = volume_.percent();
    syncGate();
    plan.regain = regainPlan(consumer, volume_.percent());
    if (!plan.volume.changed) return plan;
    plan.previewAttempted = true;
    ++previewsAttempted;
    plan.preview =
        consumer.routeCue(ua::Cue::SelectionTick);
    if (plan.preview.verdict ==
        uac::RouteVerdict::CueRouted)
      ++previewsRouted;
    return plan;
  }

  /* Keyboard step: move and commit in one verb,
   * so each step previews exactly once and a
   * step clamped at an end stays silent. */
  CommitPlan stepVolume(int direction) {
    volume_.step(direction);
    return commitVolume();
  }

  SliderPlan slider() const {
    return sliderPlan(consumer.performer.settings,
                      volume_.percent());
  }
  RegainPlan regain() const {
    return regainPlan(consumer, volume_.percent());
  }

  /* Forwarded c668 routing verbs. */
  bool interactionSwitchEnabled() const {
    return consumer.interactionSwitchEnabled();
  }
  void seedSurface(uac::Surface surface, bool open) {
    consumer.seedSurface(surface, open);
  }
  uac::RoutePlan routeVisibility(uac::Surface surface,
                                 bool visible,
                                 uac::Origin origin,
                                 bool churn) {
    return consumer.routeVisibility(surface, visible,
                                    origin, churn);
  }
  uac::RoutePlan routeSurfaceAction() {
    return consumer.routeSurfaceAction();
  }
  uac::RoutePlan routePlainAction() {
    return consumer.routePlainAction();
  }
  uac::RoutePlan routeToggle(bool next, bool invert) {
    return consumer.routeToggle(next, invert);
  }
  uac::RoutePlan setMasterMuted(bool next) {
    return consumer.setMasterMuted(next);
  }
  uac::RoutePlan setUiSounds(bool next) {
    return consumer.setUiSounds(next);
  }
  uac::RoutePlan setInteractionSounds(bool next) {
    return consumer.setInteractionSounds(next);
  }

  void teardown() {
    consumer.teardown();
    /* Abandon the uncommitted drag silently; the
     * committed (persisted) level stands. */
    volume_.set(committed_);
    syncGate();
  }

 private:
  void syncGate() {
    consumer.volumeAudible = volume_.audible();
  }
  Volume volume_;
  int committed_ = kDefaultPercent;
};

inline bool uiAudioCueVolumeOk671() {
  VolumeConsumer vc;
  const auto zero = vc.setVolume(0);
  const auto suppressed = vc.routePlainAction();
  vc.setVolume(kDefaultPercent);
  vc.dragVolume(40);
  vc.dragVolume(60);
  const auto commit = vc.commitVolume();
  const auto again = vc.commitVolume();
  const auto decoded = decodeVolume(encodeVolume(60));
  return zero.changed && !zero.audible &&
         suppressed.verdict ==
             uac::RouteVerdict::SuppressedByVolume &&
         vc.consumer.volumeSuppressed == 1 &&
         vc.consumer.performer.performed == 0 &&
         commit.previewAttempted &&
         commit.preview.cue == ua::Cue::SelectionTick &&
         commit.preview.verdict ==
             uac::RouteVerdict::SinkUnavailable &&
         !again.previewAttempted &&
         vc.previewsAttempted == 1 &&
         decoded.has_value() && *decoded == 60 &&
         !decodeVolume("v1:vol=101").has_value() &&
         gainPermilleFor(60) == 600 &&
         sliderPlan(vc.consumer.performer.settings, 60)
             .previewWouldSound;
}

}  // namespace linkpoint::uiaudiocuevolume
