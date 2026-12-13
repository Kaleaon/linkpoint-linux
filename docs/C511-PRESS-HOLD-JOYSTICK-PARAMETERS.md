# C511 — Press-and-hold + keyboard joystick (Qt 6 parameters)

Mirror cycle 511 (Dec 12, 2026): Android PR #372 "Add shared
press-and-hold component and keyboard joystick controls", merge
871ed8f15f67959b4409667f409d1ad4cea4d329, head
35f00b9076c0285d112de56067e2a73cc1840757, base
5486102b2ab66db7e2cfcf6103d881f7788db06b, 8 files +1044/-72,
read exact via PAT (gh.py GET pulls/372 + pulls/372/files,
GH_LIMIT=10000000, uppercase). WCAG 2.2 SC 2.1.1 / 2.4.7 /
2.5.7 / 4.1.2. Credits C338 joystick math (resolve unchanged),
FocusRing.h c510, LiveRegionsPanelFocus.h c497.
Camera-bookmark Linux leg still owed — noted, not claimed.

## What Android landed

- `HoldActionAccessibility` + `ThemedHoldActionButton`
  (AccessibleControls.kt +270): activation keys Enter /
  NumPadEnter / Spacebar / DirectionCenter, repeat-ignored
  start, focus-loss + dispose release, >=48dp target,
  Role.Button + content/state description + TalkBack/Switch
  onClick fallback, focus ring max(3, border+2)dp ensured
  >=3.0:1 vs surface.
- Fire button (world_fire_button, 64dp circle) migrated:
  accessible activate = bounded pulse (KEY_TAP_PULSE_MS,
  value outside this diff), state Firing/Ready.
- Voice PTT (voice_ptt_hold_button) migrated: hold =
  setUserPttState(true/false), accessible activate =
  toggleUserPttState(), state Transmitting/Idle.
- Joystick: `VirtualJoystickAccessibility` — Arrows/WASD +
  Shift run detent (walk knob 0.65, run 1.0), focusable +
  focus-loss neutral reset, TalkBack custom actions
  (forward/backward, turn or strafe left/right, Switch to
  D-Pad), discrete step pulse 350ms or external
  pulseForward/Turn/Strafe(+-1), state Running/Moving/
  Neutral. 16 new localized strings (14 world + 2 social).

## Linux contract (D-C511-1..7, PressHoldJoystick.h)

Qt-free exact contract; Qt wiring pending (no Qt6 build
claim). Keyboard+mouse desktop translation: Return/keypad
Enter/Space activation (gamepad centre mapped at input
layer), source-refcounted hold (keyboard/pointer/pulse —
releasing one source never ends another's hold),
generation-token pulses, c510 ring pair instead of
single-surface ring, joystick resolve exact (opposites
cancel, pure turn+Shift does not run, knobX=-horiz*mag)
with diagonal knob clamped to magnitude, both shifts
tracked, emission only on change, focus loss clears
keyboard source only (pointer drag survives), WASD only
while joystick focused, AT-SPI custom actions in Android
order, hardened raw-pointer guardrail. No new XDG pref.
C511 C ABI + stub (lp_c511_press_*).

## Defects not copied

(a) disabled pointer finally fires onHoldEnd; (b) cancelled
pulse finally ends newer hold/step; (c) dead joystick
resolveFocusRingColor, single-surface ring, padding layout
shift; (d) diagonal knob |v|=1.414; (e) repeat/stray key
re-emission; (f) either-shift release drops run; (g) focus
loss resets pointer drag; (h) no source refcount, dispose
double-end; (i) guardrail string-literal mangling;
(j) WASD focus guard only.

## Verification

press_hold_joystick_harness 92 checks, g++ strict
ASan+UBSan; build_manifest +7; total 46972 [ok]/233
(46873+92+7). Qt6/AT-SPI/base .so/live wiring pending,
contract-only labelled.
