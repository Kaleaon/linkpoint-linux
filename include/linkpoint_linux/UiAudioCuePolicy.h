/* UiAudioCuePolicy.h — mirror cycle 667.
 * Origin: Android 57b49fe2..228613a3, f7185b45
 * "Fix drawer close, mute, and control UI audio
 * cues" (+ merges, PR #1083). Genuine contract:
 * a drawer/panel close affordance emits exactly
 * one DRAWER_CLOSE and zero BUTTON_TAP (the close
 * button's own tap cue is suppressed,
 * playCloseSound=false, host owns the semantic
 * cue); master-mute toggles are inverted (mute =
 * TOGGLE_OFF falling, unmute = TOGGLE_ON rising,
 * invertAudioCue) while DND/zen toggles follow
 * their next state; notification bell/settings
 * emit BUTTON_TAP; filter SELECTION_TICK and
 * post-disconnect TAB_SWITCH fire only on an
 * actual change (re-selecting is silent); the
 * QuickPrefs uiInteractionSoundsOn switch is
 * enabled iff effectiveUiOn.
 * Linux audit: no UI audio cue policy or performer
 * existed at all. This is that contract in Linux
 * desktop parameters: QAction/QTabBar/QDockWidget
 * surfaces, keyboard activation carries the same
 * semantic cue as a mouse click (no haptics on
 * desktop), performer is an injected sink.
 * QSoundEffect playback + base .so audio settings
 * feed are U-66 pending — constructed in main,
 * not faked as live; nothing sounds yet.
 * Qt6/moc compile pending, labelled; arm64 CI
 * pending. Never invent protocol behaviour. */
#pragma once
#include <cstdint>

namespace linkpoint::uiaudiocue {

inline constexpr int kCycle = 667;
inline constexpr int kDecisions = 4;
/* Audible semantic cues (None excluded). */
inline constexpr int kCueKinds = 7;

/* D-C667-1 semantic cue kinds + toggle direction.
 * One cue per user action, named by meaning, not
 * by widget. Toggle direction follows the next
 * state, inverted for mute-like controls whose
 * "on" means silence. */
enum class Cue {
  None,
  ButtonTap,
  SelectionTick,
  TabSwitch,
  ToggleOn,
  ToggleOff,
  DrawerOpen,
  DrawerClose,
};

inline bool isAudible(Cue cue) { return cue != Cue::None; }

inline const char* cueName(Cue cue) {
  switch (cue) {
    case Cue::ButtonTap: return "button_tap";
    case Cue::SelectionTick: return "selection_tick";
    case Cue::TabSwitch: return "tab_switch";
    case Cue::ToggleOn: return "toggle_on";
    case Cue::ToggleOff: return "toggle_off";
    case Cue::DrawerOpen: return "drawer_open";
    case Cue::DrawerClose: return "drawer_close";
    case Cue::None: return "none";
  }
  return "none";
}

inline Cue toggleCue(bool next, bool invert = false) {
  const bool rising = invert ? !next : next;
  return rising ? Cue::ToggleOn : Cue::ToggleOff;
}

/* Master mute: muting falls, unmuting rises. */
inline Cue muteCue(bool nextMuted) {
  return toggleCue(nextMuted, true);
}

/* Plain command affordances (notification bell,
 * drawer settings gear): one BUTTON_TAP. */
inline Cue buttonTapCue() { return Cue::ButtonTap; }

/* D-C667-2 exactly-once surface cues. The close
 * affordance of a drawer/dock/modal surface is
 * NOT a button tap: the host emits the single
 * semantic DrawerClose (Android playCloseSound=
 * false on the button itself). A gate per surface
 * makes open/close transitions exactly-once —
 * duplicate open/close requests (double click,
 * Esc + close button, visibility churn) are
 * silent and transition nothing. */
inline Cue closeAffordanceCue() { return Cue::DrawerClose; }
inline Cue openAffordanceCue() { return Cue::DrawerOpen; }

struct SurfacePlan {
  Cue cue = Cue::None;
  bool transitioned = false;
};

class SurfaceCueGate {
 public:
  bool isOpen() const { return open_; }
  SurfacePlan planOpen() {
    if (open_) return {Cue::None, false};
    open_ = true;
    return {Cue::DrawerOpen, true};
  }
  SurfacePlan planClose() {
    if (!open_) return {Cue::None, false};
    open_ = false;
    return {Cue::DrawerClose, true};
  }
  /* Window/session teardown: forget state without
   * emitting a cue for a surface nobody closed. */
  void reset() { open_ = false; }

 private:
  bool open_ = false;
};

/* D-C667-3 selection cues only on actual change.
 * Filters tick, tabs switch; re-selecting the
 * current entry is silent. The action itself is
 * still delivered (Android still runs onClick) —
 * only the cue is suppressed. */
enum class SelectionKind { Filter, Tab };

struct SelectionPlan {
  Cue cue = Cue::None;
  bool changed = false;
  bool deliverAction = true;
};

inline SelectionPlan planSelection(SelectionKind kind,
                                   int current, int next) {
  if (current == next) return {Cue::None, false, true};
  return {kind == SelectionKind::Filter
              ? Cue::SelectionTick
              : Cue::TabSwitch,
          true, true};
}

/* D-C667-4 settings + performer gate. The
 * interaction-cues switch is enabled iff the UI
 * sound path is effective (Android: disabling
 * uiSoundsOn disables the switch; Linux also
 * treats master mute as making it ineffective —
 * a switch that cannot sound is not offered).
 * The performer suppresses (and counts) cues
 * while gated off; None is never performed or
 * counted. Toggling a gate itself is audible in
 * the direction of travel: turning interaction
 * cues / UI sounds off emits the falling cue
 * while the path is still open, turning them on
 * emits the rising cue once open; muting emits
 * the falling cue, unmuting the rising cue. */
struct AudioCueSettings {
  bool masterMuted = false;
  bool uiSoundsOn = true;
  bool uiInteractionSoundsOn = true;
  bool effectiveUiOn() const {
    return uiSoundsOn && !masterMuted;
  }
  bool interactionSwitchEnabled() const {
    return effectiveUiOn();
  }
  bool performerEnabled() const {
    return effectiveUiOn() && uiInteractionSoundsOn;
  }
};

class Performer {
 public:
  AudioCueSettings settings;
  uint64_t performed = 0;
  uint64_t suppressed = 0;
  Cue lastCue = Cue::None;

  bool perform(Cue cue) {
    if (!isAudible(cue)) return false;
    if (!settings.performerEnabled()) {
      ++suppressed;
      return false;
    }
    return emit(cue);
  }

  bool performToggle(bool next, bool invert = false) {
    return perform(toggleCue(next, invert));
  }

  bool setMasterMuted(bool nextMuted) {
    const bool wasEnabled = settings.performerEnabled();
    settings.masterMuted = nextMuted;
    return gateToggle(muteCue(nextMuted), wasEnabled);
  }

  bool setUiSounds(bool next) {
    const bool wasEnabled = settings.performerEnabled();
    settings.uiSoundsOn = next;
    return gateToggle(toggleCue(next), wasEnabled);
  }

  bool setInteractionSounds(bool next) {
    const bool wasEnabled = settings.performerEnabled();
    settings.uiInteractionSoundsOn = next;
    return gateToggle(toggleCue(next), wasEnabled);
  }

 private:
  bool emit(Cue cue) {
    ++performed;
    lastCue = cue;
    return true;
  }
  /* Audible if the path was open before the toggle
   * (falling cue) or is open after it (rising). */
  bool gateToggle(Cue cue, bool wasEnabled) {
    if (wasEnabled || settings.performerEnabled()) {
      return emit(cue);
    }
    ++suppressed;
    return false;
  }
};

inline bool uiAudioCueOk667() {
  SurfaceCueGate gate;
  Performer performer;
  return muteCue(true) == Cue::ToggleOff &&
         muteCue(false) == Cue::ToggleOn &&
         toggleCue(true) == Cue::ToggleOn &&
         closeAffordanceCue() == Cue::DrawerClose &&
         gate.planClose().cue == Cue::None &&
         gate.planOpen().cue == Cue::DrawerOpen &&
         gate.planOpen().cue == Cue::None &&
         gate.planClose().cue == Cue::DrawerClose &&
         planSelection(SelectionKind::Filter, 1, 1).cue ==
             Cue::None &&
         planSelection(SelectionKind::Tab, 0, 2).cue ==
             Cue::TabSwitch &&
         performer.perform(buttonTapCue()) &&
         performer.setMasterMuted(true) &&
         performer.lastCue == Cue::ToggleOff &&
         !performer.perform(buttonTapCue()) &&
         performer.suppressed == 1;
}

}  // namespace linkpoint::uiaudiocue
