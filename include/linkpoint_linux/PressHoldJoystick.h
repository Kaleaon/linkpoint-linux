/* Mirror cycle 511: Android PR #372 shared press-and-hold
 * component + keyboard joystick controls. Qt-free exact
 * contract, Linux desktop (keyboard+mouse, resizable
 * multi-window, XDG config, Filament Vulkan over
 * linkpoint-base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. Android origin: PR #372 merge
 * 871ed8f15f67959b4409667f409d1ad4cea4d329, head
 * 35f00b9076c0285d112de56067e2a73cc1840757, base
 * 5486102b2ab66db7e2cfcf6103d881f7788db06b, 8 files
 * +1044/-72, read exact via PAT (gh.py GET pulls/372 +
 * pulls/372/files, GH_LIMIT=10000000, uppercase).
 * Credits C338 joystick math (VirtualJoystickMath.resolve
 * unchanged by #372 -- keyboard state is a second source
 * feeding the same TouchJoystickState), FocusRing.h
 * (c510 ring pair), LiveRegionsPanelFocus.h (c497).
 * Camera-bookmark Linux leg still owed; noted, not
 * claimed, no scope-creep this cycle.
 *
 * D-C511-1: hold activation keys. Android set = Enter,
 * NumPadEnter, Spacebar, DirectionCenter. Linux Qt:
 * Key_Return, Key_Enter (keypad), Key_Space; gamepad
 * centre maps to Return at the input layer (no D-pad
 * centre key on desktop). KeyDown consumed, start only
 * on initial press (auto-repeat ignored); KeyUp
 * consumed, end only if held; non-activation keys
 * (Tab/Escape/arrows) never consumed; other event
 * types not consumed. Disabled control: key not
 * consumed, no start/end (Android pointer path defect
 * a below).
 * D-C511-2: hold lifecycle, source-refcounted (hardened).
 * Sources: keyboard, pointer, accessible-pulse. Start
 * fires on mask 0->nonzero, end on nonzero->0 only.
 * Focus loss clears keyboard source only; pointer
 * release/cancel/hide clears pointer only; dispose
 * clears all, end at most once. Min target 48, fire
 * button 64 circle, PTT full-width >=48. Semantics:
 * Role.Button + contentDescription + stateDescription
 * (Firing/Ready, Transmitting/Idle) + onClick fallback
 * (clickLabel defaults to contentDescription), gated
 * on enabled. Accessible activate: fire = bounded
 * pulse (caller-supplied KEY_TAP_PULSE_MS, value not in
 * #372 diff -- never invented here), PTT = toggle.
 * Pulse uses a generation token: a cancelled pulse's
 * finally must not end a newer hold (defect b).
 * D-C511-3: focus ring. Android hold ring: width
 * max(3, borderWidth+2), 2 padding, colour
 * ensureMinContrast(inputFocusedBorder, surface, 3.0)
 * opaque-forced. Linux reuses c510 resolveFocusRingPair
 * (ring+halo vs card/panel/header, inside bounds, no
 * layout shift) instead of the single-surface ring;
 * joystick ring likewise via linkpointFocusable/Circle
 * (Android's VirtualJoystickAccessibility.
 * resolveFocusRingColor is dead code -- defect c).
 * Focus-visible: ring for Tab/Backtab/Shortcut/
 * Programmatic, not mouse (c510 policy).
 * D-C511-4: joystick keyboard resolve exact.
 * Arrows/WASD -> Forward/Backward/Left/Right; Shift
 * (either) = run detent. forwardDir/horizDir cancel
 * opposites (F+B=0, L+R=0 -> NEUTRAL inactive).
 * TURN: turnRate=horizDir (+1 left CCW), strafeDir=0.
 * STRAFE: strafeDir=horizDir (+1 left), turnRate=0.
 * runDetent = shift && (forwardDir!=0 || strafeDir!=0)
 * -- pure turn + Shift does NOT run (trap, same as
 * c338 analog detent). Knob magnitude walk 0.65 /
 * run 1.0; knobX=-horizDir*mag (left = negative
 * screen X), knobY=forwardDir*mag. Hardened: diagonal
 * knob vector clamped to magnitude (Android diagonal
 * run knob is (1,1), |v|=1.414, outside the ring --
 * defect d); state fields unchanged.
 * D-C511-5: joystick key handling. Direction down/up
 * consumed, set is idempotent under auto-repeat;
 * emission only on actual set/shift change (Android
 * re-emits on every repeat and on stray key-up --
 * defect e). Shift down/up re-resolves only while a
 * direction is held; both shifts tracked separately
 * (releasing one while other held keeps run --
 * Android forces shiftHeld=false on any shift up,
 * defect f). Non-direction/non-shift keys not
 * consumed. Focus loss clears keyboard source only
 * and emits NEUTRAL if it was driving; an in-progress
 * pointer drag is NOT reset by focus loss (Android
 * resets on isPressed too, then pointer moves keep
 * emitting from a reset knob -- defect g). Dispose
 * emits NEUTRAL once. WASD only while joystick widget
 * has focus, so chat/text fields keep their keys.
 * D-C511-6: discrete steps + custom actions. Actions
 * in order: Move forward, Move backward, Turn left/
 * Turn right (TURN) or Strafe left/Strafe right
 * (STRAFE), optional Switch to D-Pad last. External
 * step handler (WorldScreen pulseForward/Turn/Strafe
 * +-1) bypasses internal pulse; otherwise internal
 * step = resolveKeysState({dir}, mode, no shift) for
 * DEFAULT_STEP_PULSE_MS=350 then NEUTRAL if no keys
 * held, generation-token guarded (defect b). Switch
 * to D-Pad: reset NEUTRAL first, then callback sets
 * MovementControlStyle.DPAD (c338 pref). State
 * description: Running / Moving / Neutral from
 * runDetent/isPressed. 16 new localized strings
 * (14 world + 2 social), catalogue below; no hardcoded
 * English in shell (Qt tr() / AT-SPI labels).
 * D-C511-7: guardrail + Qt translation. Source
 * guardrail: raw interactive pointerInput without
 * focusable+onKeyEvent rejected (components/ and
 * MapScreen baseline exempt on Android); Linux
 * classifier hardened (comment lines skipped, any
 * raw pointer handler in a hold/joystick widget file
 * must pair with key+focus handlers). Qt: QWidget
 * subclass, Qt::StrongFocus, keyPress/keyRelease
 * (ignore isAutoRepeat for hold start), focusOutEvent,
 * hideEvent, mouse grab with tracked button id,
 * QAccessible Button role + state text + AT-SPI
 * custom actions, QTimer single-shot pulse. No new
 * XDG pref (movement style/mode prefs are c338).
 * Qt wiring PENDING (no Qt6 build claim here).
 *
 * Defects not copied: (a) disabled pointer down is
 * consumed and its finally still fires onHoldEnd;
 * (b) cancelled fire/step pulse finally fires end/
 * NEUTRAL after a newer hold/step started; (c) dead
 * joystick resolveFocusRingColor, single-surface hold
 * ring, focus padding shifts layout; (d) diagonal
 * knob |v| up to 1.414 outside ring; (e) repeat/stray
 * key events re-emit state; (f) either-shift release
 * drops run while other shift held, shift key event
 * ignores actual modifier state; (g) focus loss
 * resets pointer drag mid-gesture; (h) keyboard+
 * pointer both held: releasing either ends the hold
 * (no source refcount), dispose can double-end via
 * currentActive; (i) guardrail substringBefore("//")
 * mangles string literals, exemptions by path only;
 * (j) WASD/arrows consumed with no text-field guard
 * beyond focus. Shared-core candidate (base untouched,
 * U-67): hold/joystick keyboard resolve belongs in
 * linkpoint-base commonMain eventually. */
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include "linkpoint_linux/FocusRing.h"

namespace linkpoint::presshold {

inline constexpr int kMinTarget = 48;
inline constexpr int kFireDiameter = 64;
inline constexpr double kWalkKnob = 0.65;
inline constexpr double kRunKnob = 1.0;
inline constexpr int64_t kStepPulseMs = 350;
inline constexpr int kNewStrings = 16;
inline constexpr int kWorldStrings = 14;
inline constexpr int kSocialStrings = 2;

/* D-C511-1 keys (Qt::Key subset, values local). */
enum class Key : int32_t {
  Return = 0, KeypadEnter = 1, Space = 2,
  DirectionCenter = 3, Tab = 4, Escape = 5,
  Up = 6, Down = 7, Left = 8, Right = 9,
  W = 10, A = 11, S = 12, D = 13,
  ShiftLeft = 14, ShiftRight = 15, Other = 16,
};
enum class EventType : int32_t { Down = 0, Up = 1, Other = 2 };
inline bool isActivationKey(Key k) {
  return k == Key::Return || k == Key::KeypadEnter ||
         k == Key::Space || k == Key::DirectionCenter;
}
struct HoldKeyResult { bool consumed = false, start = false, end = false; };
inline HoldKeyResult handleHoldKey(Key k, EventType t, bool active,
                                   bool enabled = true) {
  if (!enabled || !isActivationKey(k)) return {};
  if (t == EventType::Down) return {true, !active, false};
  if (t == EventType::Up) return {true, false, active};
  return {};
}

/* D-C511-2 source-refcounted hold machine. */
enum HoldSource : uint32_t {
  kKeyboard = 1, kPointer = 2, kPulse = 4,
};
struct HoldMachine {
  uint32_t mask = 0;
  bool active() const { return mask != 0; }
  /* returns +1 start, -1 end, 0 no transition */
  int acquire(uint32_t src) {
    bool was = active(); mask |= src;
    return (!was && active()) ? 1 : 0;
  }
  int release(uint32_t src) {
    bool was = active(); mask &= ~src;
    return (was && !active()) ? -1 : 0;
  }
  int focusLost() { return release(kKeyboard); }
  int dispose() {
    bool was = active(); mask = 0;
    return was ? -1 : 0;
  }
};
/* Generation-token pulse (fire accessible activate,
 * joystick discrete step): stale finally is inert. */
struct Pulse {
  uint64_t generation = 0;
  bool running = false;
  uint64_t begin() { running = true; return ++generation; }
  void cancel() { running = false; ++generation; }
  bool finish(uint64_t gen) {
    if (!running || gen != generation) return false;
    running = false; return true;
  }
};
enum class ActivateKind : int32_t { Pulse = 0, Toggle = 1 };
struct HoldSemantics {
  bool isButton = true;
  std::string content, state, clickLabel;
  ActivateKind kind = ActivateKind::Pulse;
};
inline HoldSemantics holdSemantics(std::string content,
                                   std::string state,
                                   ActivateKind kind,
                                   std::string clickLabel = "") {
  HoldSemantics s;
  s.content = content; s.state = state; s.kind = kind;
  s.clickLabel = clickLabel.empty() ? content : clickLabel;
  return s;
}
inline const char* fireState(bool pressed) {
  return pressed ? "Firing" : "Ready";
}
inline const char* pttState(bool active) {
  return active ? "Transmitting" : "Idle";
}

/* D-C511-3 ring: c510 pair, width rule retained. */
inline double holdRingWidth(double borderWidth) {
  return std::max(3.0, borderWidth + 2.0);
}
inline focusring::FocusPair holdRing(focusring::Rgb preferred,
                                     focusring::Rgb card,
                                     focusring::Rgb panel,
                                     focusring::Rgb header) {
  return focusring::resolveFocusRingPair(preferred, card,
                                         panel, header);
}

/* D-C511-4 joystick keyboard resolve. */
enum class Direction : int32_t {
  Forward = 0, Backward = 1, Left = 2, Right = 3,
};
enum class HorizMode : int32_t { Turn = 0, Strafe = 1 };
inline int directionForKey(Key k) {
  switch (k) {
    case Key::Up: case Key::W: return (int)Direction::Forward;
    case Key::Down: case Key::S: return (int)Direction::Backward;
    case Key::Left: case Key::A: return (int)Direction::Left;
    case Key::Right: case Key::D: return (int)Direction::Right;
    default: return -1;
  }
}
inline bool isShiftKey(Key k) {
  return k == Key::ShiftLeft || k == Key::ShiftRight;
}
struct JoyState {
  int forwardDir = 0, strafeDir = 0;
  double turnRate = 0;
  bool runDetent = false, active = false;
  double knobX = 0, knobY = 0;
  bool neutral() const {
    return forwardDir == 0 && strafeDir == 0 &&
           turnRate == 0 && !runDetent && !active;
  }
};
inline JoyState resolveKeys(uint32_t dirMask, HorizMode mode,
                            bool shiftHeld) {
  auto has = [&](Direction d) {
    return (dirMask >> (int)d) & 1u;
  };
  int fwd = (has(Direction::Forward) ? 1 : 0) -
            (has(Direction::Backward) ? 1 : 0);
  int horiz = (has(Direction::Left) ? 1 : 0) -
              (has(Direction::Right) ? 1 : 0);
  JoyState s;
  if (fwd == 0 && horiz == 0) return s;
  s.forwardDir = fwd;
  s.strafeDir = mode == HorizMode::Strafe ? horiz : 0;
  s.turnRate = mode == HorizMode::Turn ? (double)horiz : 0;
  s.runDetent = shiftHeld && (fwd != 0 || s.strafeDir != 0);
  s.active = true;
  double mag = s.runDetent ? kRunKnob : kWalkKnob;
  double kx = -horiz * mag, ky = fwd * mag;
  double len = std::hypot(kx, ky);
  if (len > mag && len > 0) { kx *= mag / len; ky *= mag / len; }
  s.knobX = kx; s.knobY = ky;
  return s;
}

/* D-C511-5 keyboard source tracker. */
struct JoyKeyboard {
  uint32_t dirMask = 0;
  uint32_t shiftMask = 0; /* bit0 left, bit1 right */
  bool shiftHeld() const { return shiftMask != 0; }
  struct Result { bool consumed = false, emit = false; JoyState state; };
  Result handle(Key k, EventType t, HorizMode mode) {
    int dir = directionForKey(k);
    if (dir >= 0) {
      if (t == EventType::Other) return {};
      uint32_t before = dirMask;
      if (t == EventType::Down) dirMask |= (1u << dir);
      else dirMask &= ~(1u << dir);
      Result r; r.consumed = true;
      r.emit = dirMask != before;
      r.state = resolveKeys(dirMask, mode, shiftHeld());
      return r;
    }
    if (isShiftKey(k)) {
      if (t == EventType::Other || dirMask == 0) return {};
      uint32_t bit = k == Key::ShiftLeft ? 1u : 2u;
      uint32_t before = shiftMask;
      if (t == EventType::Down) shiftMask |= bit;
      else shiftMask &= ~bit;
      Result r; r.consumed = true;
      r.emit = shiftMask != before;
      r.state = resolveKeys(dirMask, mode, shiftHeld());
      return r;
    }
    return {};
  }
  /* Focus loss / dispose: clear keyboard source; emit
   * NEUTRAL only if it was driving. Pointer source is
   * tracked by the widget, never cleared here. */
  bool reset() {
    bool was = dirMask != 0;
    dirMask = 0; shiftMask = 0;
    return was;
  }
};
inline const char* joyStateDesc(bool run, bool pressed) {
  return run ? "Running" : pressed ? "Moving" : "Neutral";
}

/* D-C511-6 custom actions + string catalogue. */
struct JoyAction { std::string label; int direction; bool switchToDpad; };
inline std::vector<JoyAction> joyActions(HorizMode mode,
                                         bool withSwitch) {
  std::vector<JoyAction> v = {
      {"Move forward", (int)Direction::Forward, false},
      {"Move backward", (int)Direction::Backward, false}};
  if (mode == HorizMode::Turn) {
    v.push_back({"Turn left", (int)Direction::Left, false});
    v.push_back({"Turn right", (int)Direction::Right, false});
  } else {
    v.push_back({"Strafe left", (int)Direction::Left, false});
    v.push_back({"Strafe right", (int)Direction::Right, false});
  }
  if (withSwitch) v.push_back({"Switch to D-Pad", -1, true});
  return v;
}
/* External step mapping (WorldScreen): sign per axis. */
struct StepPulse { int forward = 0, turn = 0, strafe = 0; };
inline StepPulse externalStep(Direction d, HorizMode mode) {
  StepPulse p;
  switch (d) {
    case Direction::Forward: p.forward = 1; break;
    case Direction::Backward: p.forward = -1; break;
    case Direction::Left:
      if (mode == HorizMode::Turn) p.turn = 1; else p.strafe = 1;
      break;
    case Direction::Right:
      if (mode == HorizMode::Turn) p.turn = -1; else p.strafe = -1;
      break;
  }
  return p;
}
inline const char* const* stringCatalogue(int* count) {
  static const char* s[] = {
      "world_fire_button_state_firing",
      "world_fire_button_state_ready",
      "world_touch_joystick_turn_cd",
      "world_touch_joystick_strafe_cd",
      "world_touch_joystick_state_neutral",
      "world_touch_joystick_state_active",
      "world_touch_joystick_state_running",
      "world_touch_joystick_action_forward",
      "world_touch_joystick_action_backward",
      "world_touch_joystick_action_turn_left",
      "world_touch_joystick_action_turn_right",
      "world_touch_joystick_action_strafe_left",
      "world_touch_joystick_action_strafe_right",
      "world_touch_joystick_action_switch_dpad",
      "social_voice_ptt_state_transmitting",
      "social_voice_ptt_state_idle"};
  if (count) *count = kNewStrings;
  return s;
}

/* D-C511-7 guardrail classifier (hardened). */
inline bool isRawPointerLine(const std::string& line) {
  size_t i = line.find_first_not_of(" \t");
  if (i == std::string::npos) return false;
  if (line.compare(i, 2, "//") == 0 || line[i] == '*')
    return false;
  return line.find(".pointerInput(") != std::string::npos ||
         line.find("mousePressEvent") != std::string::npos;
}
inline bool guardrailOk(bool hasRawPointer, bool hasFocusable,
                        bool hasKeyHandler) {
  return !hasRawPointer || (hasFocusable && hasKeyHandler);
}

inline bool planOk(bool keys, bool lifecycle, bool ring,
                   bool resolve, bool handling, bool actions,
                   bool guardrail, bool qt, bool defects,
                   bool credits) {
  return keys && lifecycle && ring && resolve && handling &&
         actions && guardrail && qt && defects && credits;
}

}  // namespace linkpoint::presshold
