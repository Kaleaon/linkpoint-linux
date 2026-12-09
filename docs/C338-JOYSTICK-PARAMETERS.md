# C338 — Movement preferences + VirtualTouchJoystick (Qt 6 parameters)

Mirror cycle 338 (Dec 8, 2026): Android remote commit a60b1d1c
"feat(viewer): add new UI layout packs and movement preferences"
(parent cea65f1a; remote Android main d7557524, v2.0.0.106
"Linkpoint 2.0.4", LIVE). First bounded piece of the rest of
a60b1d1c; cycle 337 already mirrored its theme data (remote
linux 3d25e8fe record).

Source of truth (read-only — fetched this cycle via the GitHub
API, saved in scratch-c338-linux/): VirtualTouchJoystick.kt blob
f45ae911 (10,999 B, 266 lines — the scope doc's "267" is off by
one), SavedAccountProfiles.kt blob 9863ad16 (enums at lines
5-28), Prefs.kt blob 10a46f9e (movement accessors at lines
561-568). The Android parity spec (mirror-joystick-parity-spec.md)
did NOT exist when this cycle started — this contract is pinned
from the blobs, not from a spec.

## 1. What Android landed

- `MovementControlStyle` (SavedAccountProfiles.kt:5-16):
  `DPAD("D-Pad", "D-Pad")` / `JOYSTICK("Touch Joystick",
  "Joystick")`; `fromKey` is case-insensitive, trims, and
  returns DPAD for null / unknown. Selectable on the World HUD
  or inside Quick-Prefs.
- `JoystickHorizontalMode` (SavedAccountProfiles.kt:19-28):
  `TURN("Turn Left / Right")` / `STRAFE("Strafe Left / Right")`;
  `fromKey` is case-insensitive, trims, and returns TURN for
  null / unknown.
- `VirtualTouchJoystick` composable (136dp, testTag
  "world_touch_joystick"): pointer drag, emits
  `TouchJoystickState` on every move, emits NEUTRAL on dispose
  and on release. Haptics MOVEMENT_PRESS on down,
  SELECTION_TICK on run-detent entry. Accessibility
  descriptions per mode: "Virtual movement joystick: drag to
  walk, run, and turn" / "...and strafe".
- `VirtualJoystickMath.resolve(dxPx, dyPx, maxRadiusPx,
  horizontalMode, deadzone = 0.18, runThreshold = 0.82)` —
  pure radial math, verbatim in the C ABI contract
  (D-L-JOYSTICK-1 in include/linkpoint_base.h):
  maxRadius guard (<= 0.001 -> NEUTRAL, active false);
  displacement clamped to maxRadius; normX = cx/maxRadius,
  normY = -cy/maxRadius (up = positive forward); mag <
  deadzone -> NEUTRAL with active true; forwardDir +/-1 on
  normY vs deadzone; TURN shapes turnRate as
  ((|normX|-deadzone)/(1-deadzone)), positive = left (CCW);
  STRAFE gives strafeDir +/-1 (left +1, right -1); runDetent
  = mag >= 0.82 AND (forwardDir != 0 OR strafeDir != 0).
- Prefs keys `movement_control_style` /
  `joystick_horizontal_mode` (Prefs.kt:561-568): getters read
  through fromKey (unknown stored value reads back as the
  default); setters store the enum name.
- Geometry: maxRadiusPx = diameter * 0.34; outer ring =
  0.46 * minDimension; run ring = 0.82 * outer; knob =
  0.40 * outer; crosshair ticks 0.72–0.88 * outer.

## 2. Linux C ABI contract (D-L-JOYSTICK-1)

In include/linkpoint_base.h, implemented for real (pure
helpers) or failing honestly (session verbs) by
tools/linkpoint_base_stub.cpp:

- `LpMovementControlStyle` (DPAD 0 / JOYSTICK 1),
  `LpJoystickHorizontalMode` (TURN 0 / STRAFE 1),
  `LpTouchJoystickState` (forward_dir, strafe_dir,
  turn_rate, run_detent, active, norm_x, norm_y).
- Pure, computed for real by the stub:
  `lp_joystick_resolve` (verbatim resolve(), norms included
  in the returned struct), `lp_movement_style_from_key` /
  `lp_joystick_mode_from_key` (case-insensitive, trim,
  name-only — the display label is NOT a key),
  `lp_movement_style_key` / `lp_joystick_mode_key`
  (NULL out of range), `lp_joystick_action_flags`
  (discrete AGENT_CONTROL_* mapping), `lp_joystick_feed_axes`
  (analog 6-axis mapping).
- Session verbs, LP_NOT_LINKED until the base exports them
  (getters echo the trunk defaults DPAD / TURN):
  `lp_movement_get_style` / `lp_movement_set_style`,
  `lp_movement_get_mode` / `lp_movement_set_mode`.
- Deliberately NOT declared: no Qt widget symbol, no
  Filament symbol, no haptics symbol, no dispatch verb of
  its own (dispatch rides the U-55 game-control channel),
  no setMovement symbol (the core's setMovement is reached
  through the engine).

## 3. Qt 6 consumption (Linux parameters)

- Widget: a pointer-drag joystick widget overlaid on the 3D
  view (bottom-left by default, following the active layout
  pack's chrome; it is shell UI, not Filament). Size:
  136dp-equivalent — 136 logical px at 96 DPI, scaled by
  `logicalDotsPerInch() / 96` on HiDPI displays. It draws
  the same geometry as Android (base ring, run ring at
  0.82x, crosshair ticks, knob 0.40x) in the active
  palette's surface/primary/tertiary roles.
- Pointer: press inside the widget captures the pointer;
  every move resolves through `lp_joystick_resolve` and
  feeds (section 5); release emits NEUTRAL and releases
  capture. Widget teardown (view hidden / session end)
  also emits NEUTRAL — a released joystick must never
  leave a stuck direction.
- Keyboard-first: the widget is focusable (Tab reaches it);
  with focus, arrow keys drive the knob (Up/Down =
  forward/back, Left/Right = turn or strafe per mode),
  Enter/Space grabs the knob, Esc releases to NEUTRAL and
  returns focus to the 3D view. The DPAD control style
  stays the default: keyboard WASD movement (D-A11Y-L6:
  W/A/S/D forward / strafe left / back / strafe right,
  Q/E turn) is unchanged and is the keyboard path when the
  style is DPAD.
- Resizable desktop window: the widget is anchored, not
  absolutely positioned in pixels — it survives window
  resizes and multi-window layouts (the 3D view is one
  window among several; the joystick belongs to the world
  window only).
- No haptics on Linux: the Android haptic cues have no
  desktop equivalent; the run-detent entry is shown
  visually (ring + knob turn tertiary) instead. The two
  accessibility descriptions are exposed as the widget's
  accessible text, per mode.
- Prefs: the two keys live in the global prefs under
  `~/.config/linkpoint/` (same XDG layout as the other
  global settings — NOT per-account: Android stores them
  in global SharedPreferences, and the Linux file follows
  that scope). Unknown stored values read back as the
  defaults (DPAD / TURN); the file is written on change,
  never on every frame.

## 4. Dispatch — the existing session movement channel

No new wire protocol, no new session verb. The joystick
state rides the U-55 game-control channel
(`lp_game_control_feed_input` / `lp_game_control_feed_keyboard`,
AgentUpdate control flags via the engine — the core's
setMovement is reached through the engine, never directly):

- Analog (preferred): `lp_joystick_feed_axes` writes the 6
  canonical axes for `lp_game_control_feed_input`. LEFT_Y =
  -normY (SDL: stick up is negative; the engine's default
  Advance invert flips it to forward). STRAFE mode: LEFT_X =
  -normX (drag left -> stick right -> default Strafe invert
  -> strafe left). TURN mode: RIGHT_X = -turnRate (drag left
  -> turnRate positive -> stick left -> default Turn invert
  -> turn left). All other axes 0. The bindings are the
  trunk's default Avatar mapping (Strafe axis 1, Advance
  axis 2, Turn axis 3, all inverted).
- Discrete (fallback / keyboard parity):
  `lp_joystick_action_flags` returns the AGENT_CONTROL_*
  bits for `lp_game_control_feed_keyboard`: forwardDir +1 ->
  AT_POS, -1 -> AT_NEG; strafeDir +1 -> LEFT_POS, -1 ->
  LEFT_NEG; turnRate > 0 -> YAW_POS, < 0 -> YAW_NEG;
  runDetent -> FAST_AT (feed_keyboard takes is_running =
  runDetent alongside). NEUTRAL -> 0. Yaw positive is turn
  left (CCW) on the wire.
- Feed on every pointer move while pressed; feed NEUTRAL
  (all axes 0 / flags 0) on release. The engine merges
  with the keyboard flags, so a released joystick must
  clear, never linger. There is no analog channel besides
  feed_input on Linux today — if the base later exports a
  dedicated joystick verb, this mapping is replaced, not
  extended in parallel.

## 5. Test vectors (tools/joystick_harness.cpp, 71 checks)

R1 centre / R3-R4 deadzone in/out / R15 sideways deadzone;
R2 full up / R5 full back / R11 clamp (normY 1, run detent);
R6-R7 TURN shaping (+/- shaped), R13 full TURN (turnRate
+1, NO detent — the key trap), R15b tiny turn; R8-R9
STRAFE dirs, R14 full STRAFE (detent); R10 diagonal TURN
(fwd +1, turn +0.7561, detent, norms -0.8/+0.6); R12
maxRadius guard (active 0) + negative radius; R16 custom
deadzone/runThreshold; R17 unknown mode resolves as TURN;
R18 NaN dx is the guard neutral; R19 fromKey (case,
trim, NULL, empty, label-is-not-a-key); R20 key
round-trips + NULL out of range; R21 action flags (each
bit alone, FAST_AT combo, NEUTRAL 0, NULL 0, out-of-range
dir invents nothing); R22 feed_axes (TURN + STRAFE +
NULLs); R23 session verbs (getters echo defaults +
NOT_LINKED, setters NOT_LINKED, out-of-range
INVALID_ARGUMENT).

## 6. What is NOT in this chunk

- No Qt widget built (no Qt 6 on this VM — the widget is
  specified in section 3, not compiled). No Filament
  implementation. No haptics.
- No D307 claim: whether this closes the "no touch-joystick"
  gap is the plan job's pass-9 re-verification, NOT this
  cycle and NOT the mirror.
- D243 NOT landed — untouched. Login screen, animesh, E-1,
  U-59, theme contracts untouched.
- The rest of a60b1d1c (AO/presence, ChatLogStore,
  SavedAccountProfiles, shopping tools, QuickPrefsDrawer,
  login changes, WorldScreen rework, core ViewerSession
  changes) is queued for cycles 339+.

## 7. Traps (do NOT "fix" these)

- The two neutrals differ: maxRadius guard -> active 0,
  deadzone branch -> active 1. A shell that treats them
  the same will either swallow the first touch or fail to
  clear on a bad radius.
- normY is negated screen Y; forgetting the minus flips
  forward/back.
- TURN shaping divides by (1 - deadzone) with a 0.01
  floor and flips sign — drag right is a NEGATIVE turnRate.
- runDetent needs a direction: full-deflection pure turn
  does not detent.
- STRAFE left is strafeDir +1; TURN left is turnRate
  positive — same word, different fields, different signs
  in the feed (LEFT_X = -normX vs RIGHT_X = -turnRate).
- fromKey matches the enum NAME only. "D-Pad" and "Turn
  Left / Right" are display labels, not keys.
- The scope doc says 267 lines; the blob decodes to 266.
