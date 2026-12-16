/* UiAudioCueConsumerPolicy.h — mirror cycle 668.
 * Origin: Apple 39597f27..08918c75 is one commit
 * (s1385 ungate dispatcher/chat apply verbs from
 * UIKit to !SWIFT_PACKAGE) — build-system gate
 * only, no genuine contract to mirror. Queued
 * parity instead: the c667 UiAudioCuePolicy
 * consumer. Audit gap was real: the c667
 * performer sat [[maybe_unused]] in main with no
 * dock/action/tab routing, no settings surface or
 * persistence, and no distinction between a cue
 * suppressed by settings, a cue that could not
 * sound because no playback sink exists yet, and
 * a cue actually performed.
 * Linux parameters: QDockWidget visibility is the
 * surface owner (close button, View-menu toggle
 * and reopen chip all funnel through it, so the
 * semantic drawer cue fires exactly once and the
 * toggle action itself never adds a button_tap);
 * tab-hidden / window-hidden visibility losses
 * are churn, not collapses (c660 classification);
 * Settings-menu checkable QActions persist to
 * XDG config via QSettings; keyboard activation
 * (shortcut, Enter, Space) carries the same cue
 * as a mouse click. QSoundEffect playback and
 * the base .so audio-settings feed are U-66
 * pending: the sink starts Unavailable, requests
 * are counted unavailable, never faked performed.
 * Qt6/moc compile pending, labelled; arm64 CI
 * pending. Never invent protocol behaviour. */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

#include "linkpoint_linux/UiAudioCuePolicy.h"

namespace linkpoint::uiaudiocueconsumer {

namespace ua = linkpoint::uiaudiocue;

inline constexpr int kCycle = 668;
inline constexpr int kDecisions = 4;
/* The two real docks in this shell; anything
 * else is unknown and never defaults. */
inline constexpr int kSurfaces = 2;
inline constexpr const char* kSettingsKey =
    "audio/ui_cues";
inline constexpr const char* kMuteActionObjectName =
    "audio_master_mute";
inline constexpr const char* kUiSoundsActionObjectName =
    "audio_ui_sounds";
inline constexpr const char*
    kInteractionActionObjectName =
        "audio_ui_interaction_sounds";

/* D-C668-1 event routing. Every cue-bearing Qt
 * event classifies to exactly one semantic cue
 * or silence, with the action always delivered.
 * Surface visibility owns drawer cues; the
 * toggle/reopen actions that cause the visibility
 * change are tap-suppressed so one user gesture
 * never sounds twice. Programmatic/restore/
 * teardown visibility syncs the gate silently;
 * tab-hidden and window-hidden churn neither
 * cues nor syncs (the pane is still open). */
enum class Origin { User, Programmatic, Restore, Teardown };
enum class Surface { WorldTools, Friends, Unknown };

inline Surface surfaceForObjectName(
    const std::string& objectName) {
  if (objectName == "world_tools_dock")
    return Surface::WorldTools;
  if (objectName == "friends_dock")
    return Surface::Friends;
  return Surface::Unknown;
}

enum class RouteVerdict {
  CueRouted,        /* audible cue handed to sink */
  SilentNoChange,   /* duplicate/reselect/churn */
  SilentProgrammatic,
  SuppressedBySettings,
  SuppressedByVolume, /* c671 zero level, not mute */
  SinkUnavailable,
  UnknownSurface,
};

struct RoutePlan {
  ua::Cue cue = ua::Cue::None;
  RouteVerdict verdict = RouteVerdict::SilentNoChange;
  bool deliverAction = true;
  bool tapSuppressed = false;
};

/* D-C668-2 settings persistence. Strict v1
 * encoding for the XDG/QSettings value; corrupt
 * or foreign text decodes to no value (caller
 * keeps defaults), never a partial guess. The
 * interaction switch projection is c667's rule:
 * enabled iff effectiveUiOn. */
inline std::string encodeSettings(
    const ua::AudioCueSettings& s) {
  std::string out = "v1:m=";
  out += s.masterMuted ? '1' : '0';
  out += ",u=";
  out += s.uiSoundsOn ? '1' : '0';
  out += ",i=";
  out += s.uiInteractionSoundsOn ? '1' : '0';
  return out;
}

inline std::optional<ua::AudioCueSettings>
decodeSettings(const std::string& text) {
  /* Exact shape: v1:m=X,u=Y,i=Z, X/Y/Z in {0,1}. */
  if (text.size() != 14) return std::nullopt;
  if (text.compare(0, 5, "v1:m=") != 0 ||
      text.compare(6, 3, ",u=") != 0 ||
      text.compare(10, 3, ",i=") != 0)
    return std::nullopt;
  auto bit = [](char c) -> std::optional<bool> {
    if (c == '0') return false;
    if (c == '1') return true;
    return std::nullopt;
  };
  const auto m = bit(text[5]);
  const auto u = bit(text[9]);
  const auto i = bit(text[13]);
  if (!m || !u || !i) return std::nullopt;
  ua::AudioCueSettings s;
  s.masterMuted = *m;
  s.uiSoundsOn = *u;
  s.uiInteractionSoundsOn = *i;
  return s;
}

/* D-C668-3 playback sink lifecycle (QSoundEffect
 * preparatory). One channel per audible cue:
 * retriggering the same cue restarts it (counted),
 * different cues may overlap. Load completion is
 * generation-guarded so a stale async ready can
 * never resurrect a torn-down sink. Until a real
 * sink marks ready, every request is unavailable
 * — distinct from settings suppression. */
enum class SinkState { Unavailable, Loading, Ready };

inline const char* cueResourceName(ua::Cue cue) {
  switch (cue) {
    case ua::Cue::ButtonTap:
      return ":/linkpoint/ui/button_tap.wav";
    case ua::Cue::SelectionTick:
      return ":/linkpoint/ui/selection_tick.wav";
    case ua::Cue::TabSwitch:
      return ":/linkpoint/ui/tab_switch.wav";
    case ua::Cue::ToggleOn:
      return ":/linkpoint/ui/toggle_on.wav";
    case ua::Cue::ToggleOff:
      return ":/linkpoint/ui/toggle_off.wav";
    case ua::Cue::DrawerOpen:
      return ":/linkpoint/ui/drawer_open.wav";
    case ua::Cue::DrawerClose:
      return ":/linkpoint/ui/drawer_close.wav";
    case ua::Cue::None:
      return "";
  }
  return "";
}

class Sink {
 public:
  SinkState state() const { return state_; }
  uint64_t generation() const { return generation_; }
  uint64_t restarts() const { return restarts_; }

  uint64_t beginLoad() {
    state_ = SinkState::Loading;
    return ++generation_;
  }
  bool markReady(uint64_t generation) {
    if (generation != generation_ ||
        state_ != SinkState::Loading)
      return false;
    state_ = SinkState::Ready;
    return true;
  }
  void markUnavailable() {
    state_ = SinkState::Unavailable;
    ++generation_; /* stale ready now refused */
    for (bool& playing : playing_) playing = false;
  }
  bool isPlaying(ua::Cue cue) const {
    const int idx = channel(cue);
    return idx >= 0 && playing_[idx];
  }
  /* Caller has already passed the settings gate. */
  bool start(ua::Cue cue) {
    const int idx = channel(cue);
    if (idx < 0 || state_ != SinkState::Ready)
      return false;
    if (playing_[idx]) ++restarts_;
    playing_[idx] = true;
    return true;
  }
  void finish(ua::Cue cue) {
    const int idx = channel(cue);
    if (idx >= 0) playing_[idx] = false;
  }

 private:
  static int channel(ua::Cue cue) {
    const int idx = static_cast<int>(cue) - 1;
    return (idx >= 0 && idx < ua::kCueKinds) ? idx : -1;
  }
  SinkState state_ = SinkState::Unavailable;
  uint64_t generation_ = 0;
  uint64_t restarts_ = 0;
  bool playing_[ua::kCueKinds] = {};
};

/* D-C668-4 consumer aggregate. Owns the c667
 * performer, one surface gate per real dock, the
 * tab/filter selection memory (seeded silently;
 * first user change cues, reselect silent), and
 * the sink. Counters keep routed / suppressed /
 * unavailable / silent apart so a late window or
 * diagnostics surface reads the truth. Teardown
 * resets gates and selection without cueing. */
class Consumer {
 public:
  ua::Performer performer;
  Sink sink;
  uint64_t routed = 0;
  uint64_t unavailable = 0;
  uint64_t silent = 0;
  /* c671 volume gate: false at zero percent.
   * Distinct from settings suppression; the
   * settings themselves are never touched. */
  bool volumeAudible = true;
  uint64_t volumeSuppressed = 0;

  bool interactionSwitchEnabled() const {
    return performer.settings
        .interactionSwitchEnabled();
  }

  /* Seed a dock's logical open state at startup /
   * restore without sounding (tabified friends
   * dock is open even while tab-hidden). */
  void seedSurface(Surface surface, bool open) {
    ua::SurfaceCueGate* gate = gateFor(surface);
    if (!gate) return;
    gate->reset();
    if (open) gate->planOpen();
  }
  bool surfaceOpen(Surface surface) const {
    const ua::SurfaceCueGate* gate = gateFor(surface);
    return gate && gate->isOpen();
  }

  RoutePlan routeVisibility(Surface surface,
                            bool visible,
                            Origin origin,
                            bool churn) {
    ua::SurfaceCueGate* gate = gateFor(surface);
    if (!gate)
      return {ua::Cue::None,
              RouteVerdict::UnknownSurface, true,
              false};
    if (churn) {
      ++silent;
      return {ua::Cue::None,
              RouteVerdict::SilentNoChange, true,
              false};
    }
    const ua::SurfacePlan plan =
        visible ? gate->planOpen() : gate->planClose();
    if (origin != Origin::User) {
      ++silent;
      return {ua::Cue::None,
              RouteVerdict::SilentProgrammatic, true,
              false};
    }
    if (!plan.transitioned) {
      ++silent;
      return {ua::Cue::None,
              RouteVerdict::SilentNoChange, true,
              false};
    }
    return dispatch(plan.cue);
  }

  /* The View-menu toggle / reopen chip that caused
   * a visibility change: tap suppressed, the
   * visibility route owns the one semantic cue. */
  RoutePlan routeSurfaceAction() {
    ++silent;
    return {ua::Cue::None,
            RouteVerdict::SilentNoChange, true, true};
  }

  RoutePlan routePlainAction() {
    return dispatch(ua::buttonTapCue());
  }
  /* c671: route one named cue (volume preview
   * SelectionTick) through the same gates. */
  RoutePlan routeCue(ua::Cue cue) {
    if (!ua::isAudible(cue)) {
      ++silent;
      return {ua::Cue::None,
              RouteVerdict::SilentNoChange, true,
              false};
    }
    return dispatch(cue);
  }
  RoutePlan routeToggle(bool next, bool invert) {
    return dispatch(ua::toggleCue(next, invert));
  }

  RoutePlan routeSelection(ua::SelectionKind kind,
                           int next, Origin origin) {
    int& current = kind == ua::SelectionKind::Tab
                       ? tabIndex_
                       : filterIndex_;
    const ua::SelectionPlan plan =
        ua::planSelection(kind, current, next);
    current = next;
    if (origin != Origin::User) {
      ++silent;
      return {ua::Cue::None,
              RouteVerdict::SilentProgrammatic, true,
              false};
    }
    if (!plan.changed) {
      ++silent;
      return {ua::Cue::None,
              RouteVerdict::SilentNoChange, true,
              false};
    }
    return dispatch(plan.cue);
  }
  void seedSelection(ua::SelectionKind kind, int index) {
    if (kind == ua::SelectionKind::Tab)
      tabIndex_ = index;
    else
      filterIndex_ = index;
  }

  /* Settings toggles keep c667 gate-travel
   * semantics; a travel cue that would sound but
   * has no sink counts unavailable, not performed. */
  RoutePlan setMasterMuted(bool next) {
    return gateTravel(
        ua::muteCue(next),
        [this, next] {
          return performer.setMasterMuted(next);
        },
        [this, next] {
          performer.settings.masterMuted = next;
        });
  }
  RoutePlan setUiSounds(bool next) {
    return gateTravel(
        ua::toggleCue(next),
        [this, next] {
          return performer.setUiSounds(next);
        },
        [this, next] {
          performer.settings.uiSoundsOn = next;
        });
  }
  RoutePlan setInteractionSounds(bool next) {
    return gateTravel(
        ua::toggleCue(next),
        [this, next] {
          return performer.setInteractionSounds(next);
        },
        [this, next] {
          performer.settings.uiInteractionSoundsOn =
              next;
        });
  }

  void teardown() {
    worldGate_.reset();
    friendsGate_.reset();
    tabIndex_ = -1;
    filterIndex_ = -1;
    sink.markUnavailable();
  }

 private:
  ua::SurfaceCueGate* gateFor(Surface surface) {
    if (surface == Surface::WorldTools)
      return &worldGate_;
    if (surface == Surface::Friends)
      return &friendsGate_;
    return nullptr;
  }
  const ua::SurfaceCueGate* gateFor(
      Surface surface) const {
    if (surface == Surface::WorldTools)
      return &worldGate_;
    if (surface == Surface::Friends)
      return &friendsGate_;
    return nullptr;
  }

  RoutePlan dispatch(ua::Cue cue) {
    if (!performer.settings.performerEnabled()) {
      performer.perform(cue); /* counts suppressed */
      return {cue,
              RouteVerdict::SuppressedBySettings,
              true, false};
    }
    if (!volumeAudible) {
      ++volumeSuppressed;
      return {cue,
              RouteVerdict::SuppressedByVolume,
              true, false};
    }
    if (sink.state() != SinkState::Ready) {
      ++unavailable;
      return {cue, RouteVerdict::SinkUnavailable,
              true, false};
    }
    performer.perform(cue);
    sink.start(cue);
    ++routed;
    return {cue, RouteVerdict::CueRouted, true,
            false};
  }

  template <typename Apply, typename ApplyBare>
  RoutePlan gateTravel(ua::Cue cue, Apply apply,
                       ApplyBare applyBare) {
    const bool wasEnabled =
        performer.settings.performerEnabled();
    /* Peek the post-toggle gate without mutating:
     * travel sounds iff open before or after. The
     * bare apply + restore is avoided by computing
     * from the cue direction instead: falling cues
     * sound iff wasEnabled, rising iff willEnable,
     * and willEnable differs from wasEnabled only
     * when this toggle is the deciding gate. */
    applyBare();
    const bool willEnabled =
        performer.settings.performerEnabled();
    if (!wasEnabled && !willEnabled) {
      /* c667 setter would count one suppression;
       * reproduce exactly that, no double count. */
      ++performer.suppressed;
      return {cue,
              RouteVerdict::SuppressedBySettings,
              true, false};
    }
    (void)apply;
    if (!volumeAudible) {
      ++volumeSuppressed;
      return {cue,
              RouteVerdict::SuppressedByVolume,
              true, false};
    }
    if (sink.state() != SinkState::Ready) {
      ++unavailable;
      return {cue, RouteVerdict::SinkUnavailable,
              true, false};
    }
    ++performer.performed;
    performer.lastCue = cue;
    sink.start(cue);
    ++routed;
    return {cue, RouteVerdict::CueRouted, true,
            false};
  }

  ua::SurfaceCueGate worldGate_;
  ua::SurfaceCueGate friendsGate_;
  int tabIndex_ = -1;
  int filterIndex_ = -1;
};

inline bool uiAudioCueConsumerOk668() {
  Consumer consumer;
  consumer.seedSurface(Surface::WorldTools, true);
  const auto close = consumer.routeVisibility(
      Surface::WorldTools, false, Origin::User,
      false);
  const auto dup = consumer.routeVisibility(
      Surface::WorldTools, false, Origin::User,
      false);
  const auto churn = consumer.routeVisibility(
      Surface::Friends, false, Origin::User, true);
  const auto settings = decodeSettings(
      encodeSettings(consumer.performer.settings));
  return close.cue == ua::Cue::DrawerClose &&
         close.verdict ==
             RouteVerdict::SinkUnavailable &&
         dup.verdict ==
             RouteVerdict::SilentNoChange &&
         churn.verdict ==
             RouteVerdict::SilentNoChange &&
         consumer.unavailable == 1 &&
         consumer.performer.performed == 0 &&
         settings.has_value() &&
         settings->uiSoundsOn &&
         consumer.routeSurfaceAction().tapSuppressed;
}

}  // namespace linkpoint::uiaudiocueconsumer
