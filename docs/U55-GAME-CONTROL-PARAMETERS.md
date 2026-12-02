# U-55 Game controller / joystick support — Linux parameters

Mirror cycle 56 (Dec 2, 2026). Core LANDED in linkpoint-base remote
main `a87bd38f` (suite 1028; live leg vs the local OpenSim: login ok,
13 caps, gate false — the seed answers a SimulatorFeatures cap URL
whose map lacks the key — controller feed stick-up + SOUTH →
AgentUpdate `0x411` (AT_POS | UP_POS) with 0 GameControlData, keyboard
W+run → `0x411` with FAST_AT and no NUDGE_AT_POS, sit/stand one
AgentUpdate each). This doc is the Linux shell-side piece: the C ABI
contract subsection in `include/linkpoint_base.h` ("Game controller /
joystick support (U-55)"), the `tools/u55_game_control_harness.cpp`
link check, and the Qt 6 consumption specified here — not built.

Source of truth: `core/input/GameControl.kt` (blob `9cb5f8c7`,
1321 lines), `core/net/Wire.kt` (AgentControl table + Msg table),
`core/net/Messages.kt` (gameControlData / agentRequestSit builders),
`core/ViewerSession.kt` (gameControl verbs), `core/input/
GameControlTest.kt` (19 tests) + `jvmTest GameControlSessionTest.kt`
(5 tests), all read from remote base main `f251ca87` via the GitHub
API — NOT from the stale local base-seed clone (HEAD `9ab9dd4`).
Official viewer 26.5 @ `cf586871` (`llgamecontrol.h/.cpp`,
`message_template-26.5.msg`, `indra_constants.h`,
`llappviewer.cpp`, `llviewerregion.cpp`) governs; never invent
protocol behaviour.

## 1. What the core owns vs what the shell owns

| Piece | Owner |
|---|---|
| Canonical model (6 axes S16 SDL convention, 32 buttons SDL names), semantic slots, calibration, trigger fan-out/merge, default mode mappings verbatim, keyboard translation, `computeServerState` / `computeActions`, run hysteresis, `GameControlEngine`, region gate | Core (`GameControl.kt`) |
| 32-bit AgentControl table (ALWAYS_RUN deleted — it is NUDGE_AT_POS, bit 19), GameControlData High 33 send-only, AgentRequestSit High 6, gameControlData / agentRequestSit builders | Core (`Wire.kt`, `Messages.kt`) |
| Session verbs: `feedGameControlInput`, `setGameControlMode`, cursor position/buttons, sit/stand one-pulse, `requestSitOnObject`, `maybeSendGameControlData`, `setMovement` rewritten onto the engine (FAST_AT only) | Core (`ViewerSession.kt`) |
| Gamepad device source (evdev / SDL-style), axis/button normalisation to canonical S16 + mask, settings UI, per-account persistence, rumble pulses | Linux shell (this doc) |
| Camera application of turn/look amplitudes + flycam channels | Linux shell (Filament view; U-61 follow-up for the turn-rate constant) |

No camera model in core (F55.4): `LpGameControlActions` exposes
`yaw_amplitude` / `pitch_amplitude` in [-1, 1] and the seven flycam
channels in [-1, 1] for the shell's camera; `bodyYaw` is NOT
integrated from yaw amplitude (no pinned turn-rate constant — a
U-61 follow-up). The mode is shell-set; the core never auto-derives
CAPTIVE from sitting (F55.5).

## 2. Gamepad source (Qt 6 consumption)

The Qt 6 layer owns the device source. The choice is recorded, not
invented: the Linux shell reads the gamepad through the platform's
evdev device nodes (`/dev/input/event*`, `EV_ABS` / `EV_KEY`) or an
SDL-style gamepad layer if one is already linked — whichever the Qt
build already depends on. Do NOT invent a Qt API that does not exist:
there is no `QGamepad` in Qt 6 (it was removed after Qt 5); if the
build has no SDL dependency, the evdev path is the source. The
adapter's only job is normalisation:

- Axes to canonical S16 in SDL convention: stick up/left NEGATIVE,
  stick down/right POSITIVE; triggers one-sided [0, 32767]. Raw
  evdev absolutes are scaled into that range; the core's
  `lp_game_control_calibrate` (multiplier / dead zone / offset) is
  applied per axis before feeding.
- Buttons to the canonical U32 mask (bit = `LpGameControlButton`).
- Feed through `lp_game_control_feed_input` with normalised floats
  in [-1, 1] (the core's `feedNormalized` scales by 32767 and
  clamps); out-of-range floats are clamped by the core, never
  rejected.
- Hot-plug: a disconnect calls `lp_game_control_clear` (input state
  reset; the packet sequence keeps running across regions, as in the
  viewer). A reconnect re-feeds from zero.
- No physical controller exists in this VM — the live controller leg
  (a real gamepad driving the avatar through `feed_input` +
  AgentUpdate flags + GameControlData to a script) waits on a machine
  with a controller, the `.so`, and the Qt 6 build.

## 3. Modes and default mappings

Modes (wire values): Avatar 0, Mouselook 1, Flycam 2, Captive 3,
Cursor 4, NONE -1 (never sent). Semantic slot counts:
Avatar/Mouselook/Captive 5, Flycam 7, Cursor 6, NONE 0.

The built-in defaults are verbatim from the viewer's
`buildDefaultModeMappings` (`llgamecontrol.cpp:713-885`) and are
pinned in the harness through the `lp_game_control_default_*`
pure helpers — action labels are the viewer's exact strings and
must be kept verbatim wherever they are persisted:

- **Avatar**: Strafe LEFT_X, Advance LEFT_Y, Turn RIGHT_X, Look
  RIGHT_Y, Fly = trigger pair, Zoom +/- and Scroll +/- unbound;
  Jump SOUTH, Crouch EAST, Toggle sit WEST, Toggle mouse cursor
  SELECT, Toggle speak HOME, Toggle mouselook START, Toggle flycam
  RIGHT_STICK, Advance forward/back + Strafe left/right on the
  D-pad, Scroll +/- unbound; invert Strafe / Advance / Turn.
- **Mouselook**: Avatar's mapping + Mouse click left on
  LEFT_SHOULDER, Mouse click right on RIGHT_SHOULDER, ESC unbound.
- **Cursor**: left stick drives the cursor (Mouse left/right LEFT_X,
  Mouse up/down LEFT_Y), Turn RIGHT_X, Look RIGHT_Y, Fly = trigger
  pair; buttons are Mouselook's. The shell feeds the on-screen
  cursor position via `lp_game_control_set_cursor_position`
  (pixels from the upper-left of the window rect) and the hardware
  mouse buttons via `lp_game_control_set_cursor_buttons`.
- **Flycam**: Truck LEFT_X, Dolly LEFT_Y, Pan RIGHT_X, Tilt RIGHT_Y,
  Boom = trigger pair, Roll unbound; Zoom out SOUTH, Zoom in NORTH,
  Toggle mouse cursor SELECT, Toggle flycam RIGHT_STICK, Unroll /
  Roll CCW / Roll CW / ESC unbound, Orbit RIGHT_SHOULDER; invert
  Truck / Dolly / Pan.
- **Captive**: reuses Avatar's mapping (the viewer's own makeMode
  call).

ModeButtons rule (F55.2): a pressed button sets the bit for
whichever action is CURRENTLY bound to it, looked up against the
mode's DEFAULT mapping — not the bit matching the button's own
canonical index. The template doc names Flycam bit 4 "Toggle
AltZoom" and bit 10 "Roll CW", but the code binds SELECT → "Toggle
mouse cursor" and R_SHOULDER → "Orbit"; this contract follows the
code.

User remapping: the settings UI (below) may rebind actions; the
core keeps the live mapping, and the ModeButtons slot lookup always
uses the DEFAULT mapping, so a remap never changes what scripts
see. The shell must never re-implement the slot table — it reads it
through `lp_game_control_default_button`.

## 4. Calibration, run, keyboard

- Per-axis options (`LpGameControlAxisOptions`): multiplier
  (default 1; -1 inverts), dead zone (default 2048 of 32767, max
  16384), offset (default 0, max ±16384). Calibrate =
  clamp((raw + offset) * multiplier), then zero inside the dead
  zone. The harness pins the core's vectors: 1000/2047 → 0,
  2048 → 2048, 3000 → 3000, offset 1000 + raw 2000 → 3000,
  multiplier -1 flips 5000 → -5000, multiplier 2 clamps at
  ±32767/-32768, dead zone 0 passes 1.
- Run hysteresis: engage past 90% of full stick magnitude, release
  below 70%. The core test vectors: 28000 (0.855) stays walking,
  31000 (0.946) runs, 25000 (0.763) stays running, 23000 (0.702)
  stays running, 22000 (0.671) walks again.
- Analog→digital threshold: 4096 (32768/8) — a deflection past it
  sets the control flag.
- Keyboard translation: the AGENT_CONTROL_* bits that map directly
  onto a canonical axis, at half (walk, 16383) / full (run, 32767)
  magnitude, plus buttons reverse-looked-up through the live
  mapping. Keyboard C (crouch = UP_NEG) yields LEFT_TRIGGER -16383
  plus BUTTON_EAST pressed. F55.1: keyboard W is +16383 on the
  canonical LEFTY while stick-up is -32767; the semantic fold-in
  agrees (+16383 ADVANCE either way). The shell feeds keyboard
  flags through `lp_game_control_feed_keyboard` (the `setMovement`
  mirror); the session ORs keyboard flags with the controller
  flags, and FAST_AT is set only while a movement flag
  (forward/back/strafe) is present and the keyboard is running or
  the controller's analog run hysteresis is engaged.
- Trigger pair: fan-out splits a bidirectional value (negative →
  left trigger, positive → right trigger); the merge is the
  device-routing inverse (right minus left) and is NOT how the
  semantic slots combine the pair — there the two halves are
  separate bindings and the slot takes the strongest (max-wins):
  LT 10000 + RT 25000 gives RISE +25000, not +15000 (F55.6).

## 5. The wire state

- **GameControlData** (High 33, NotTrusted, Zerocoded,
  unreliable, send-only — no parse arm): AgentData (AgentID,
  SessionID, Packet U8 sequence wrapping 255 → 0, ActionMode) +
  canonical Axes (S16, ≤ 6, trailing zeros truncated) + Buttons
  (U32 mask, count 0 when empty) + ModeAxes (S16, per-mode slot
  count, trailing zeros truncated) + ModeButtons (U32, bit = the
  canonical index the action is mapped to BY DEFAULT). Zerocoded
  in the template, but it goes out through `Circuit.send`'s plain
  encode — the base never zero-encodes outbound packets (F55.3).
  Empty-state body is 38 bytes.
- **AgentRequestSit** (High 6, reliable): AgentData + TargetObject
  (TargetID + Offset vec3) — `lp_game_control_request_sit_on_object`.
- **Sit on ground / stand up** are AgentUpdate control flags
  (SIT_ON_GROUND / STAND_UP), not messages: each rides exactly ONE
  AgentUpdate (one-pulse — a lost unreliable packet means the sit
  did not happen and the shell retries).
- **Send scheduling**: a state change pulls the next-send deadline
  up to at most now + the minimum send period; after a send the
  deadline moves to now + max(resend period, minimum period), with
  the resend period starting at 100 ms and ×4 per resend. Minimum
  send period is max(1/serverFrameRate, 1/45 Hz); the server frame
  rate defaults to 45 Hz, clamps to [1, 45], ≤ 0 restores 45 Hz
  (`lp_game_control_set_server_frame_rate`). The "Send GameControl
  Data to Server" preference (`lp_game_control_set_send_to_server`,
  default true) gates all sends. The packet sequence keeps running
  across regions.
- **The 32-bit AgentControl table** is verbatim from
  `indra_constants.h:290-357`. Bit 19 is NUDGE_AT_POS — there is no
  ALWAYS_RUN anywhere in the viewer (F295.1); it is DELETED, not
  deprecated, and this header deliberately defines no
  `LP_AGENT_CONTROL_ALWAYS_RUN`. Run on the wire is just FAST_AT.

## 6. The region gate (two-step, fails closed)

`lp_game_control_enabled` reads the session's gate state: the
region's SimulatorFeatures are resolved in the viewer's two steps
(`llviewerregion.cpp`):

1. Seed POST resolves the SimulatorFeatures *capability URL*.
2. GET that URL — the returned map IS the feature map; read
   `GameControlEnabled` from it.

A seed POST alone returns the URL, not the features — the one-step
mistake the core's live leg caught before landing. The gate fails
closed (false) when the region does not answer, does not carry the
key, or the fetch fails. The session checks the gate BEFORE the
engine's send poll, so while unsupported the resend deadline is
left untouched and the first frame after the feature appears sends
immediately.

Linux behaviour, caps-absent / region-disabled:

- The local OpenSim answers the cap URL but its feature map lacks
  the key: gate false, no GameControlData is ever sent, and a
  controller feed moves the avatar through AgentUpdate flags only
  (the core live leg proved exactly this: stick-up + SOUTH →
  AgentUpdate `0x411`, 0 GameControlData).
- The Qt 6 UI shows the gate as a read-only status indicator
  (controller connected / region supports game control / sending
  to scripts) — never as a spinner that implies the feature is
  coming, and never as an error. A region that never answers
  leaves the gate shut silently.
- The LSL half (`game_control` event, PERMISSION_GAME_CONTROL,
  `llGetGameControlMode/Axes/Buttons`) is server-side: no viewer
  code exists for it. The shell never synthesises it.

## 7. Settings UI and persistence (Qt 6)

Settings live per account under XDG config, following the Linux
shell's own per-account settings-file convention (camera presets,
text-mode settings, macro settings):

- File: `~/.config/linkpoint/game-control-<agent-uuid>.conf`
  (one file per account; the uuid is the logged-in agent's
  canonical UUID, lowercase, as in the other per-account files).
  Format: `# linkpoint-game-control-settings v1` header line,
  then `key=value` lines; unknown keys ignored on load (forward
  compatibility); a corrupt file fails safe to the viewer
  defaults (the same fail-safe rule as the text-mode settings).
- Keys (all optional; absent = default):
  - `mode` — `avatar` (default) / `mouselook` / `flycam` /
    `captive` / `cursor`. Shell-set at login from the file; the
    core never auto-derives CAPTIVE from sitting.
  - `send_to_server` — `1` (default) / `0`.
  - `server_frame_rate_hz` — float, clamped [1, 45]; ≤ 0 or
    absent = 45.
  - Per-axis `axis.<name>.multiplier` (default 1),
    `axis.<name>.dead_zone` (default 2048, range 0..16384),
    `axis.<name>.offset` (default 0, range -16384..16384),
    where `<name>` is `left_x`, `left_y`, `right_x`, `right_y`,
    `left_trigger`, `right_trigger`.
  - Per-action remap `bind.<action-label>` — the viewer's exact
    action string as the key (e.g. `bind.Jump`), value the
    canonical button name (`SOUTH`, `DPAD_UP`, …) or `none`;
    axis remaps use `axisbind.<action-label>` with value a
    canonical axis name or `triggers` or `none`. A remap never
    changes the ModeButtons slot (the slot lookup always uses
    the DEFAULT mapping — see §3).
  - Rumble toggles (see §8): `rumble.teleport`,
    `rumble.im_arrival`, `rumble.collision` — `0` (default, all
    OFF, opt-in) / `1`.
- Settings UI: a Game Controller page under Preferences → Input
  (Qt 6): mode selector, send-to-server checkbox, server frame
  rate slider (1–45 Hz), per-axis dead zone / sensitivity /
  inversion controls, an action→button remap list (labels
  verbatim from the viewer), and the three rumble toggles. The
  page is specified here, not built — no Qt 6 on this VM.
- The shell applies the file at login (after the session is
  created, before the first feed) and re-applies on mode change;
  the file is written on Apply, never on every frame.

## 8. Rumble / haptics (Games extension, shell adapter)

The design §14 Games extension (Nov 30, 2026): haptics /
controller rumble — rumble on teleport, on IM arrival, on
collision, per-action toggles — is the feel half of U-55, a shell
adapter over the core input surface. There is NO core rumble
surface: a code search of remote base main `f251ca87` finds zero
hits for "rumble" or "haptic" anywhere in the tree. The
`lp_game_control_rumble_*` functions and
`LpGameControlRumbleSettings` in the header are therefore
SHELL-LOCAL symbols, implemented by the Linux shell's gamepad
adapter, NOT part of the base export, and NOT counted in the
freeze. The base export must NOT provide them.

- Triggers: teleport (`LP_GAME_CONTROL_RUMBLE_TELEPORT`), IM
  arrival (`LP_GAME_CONTROL_RUMBLE_IM_ARRIVAL`), collision
  (`LP_GAME_CONTROL_RUMBLE_COLLISION`). Each fires one brief
  pulse when its toggle is on; no strength or duration is pinned
  (one brief pulse per trigger until a device needs more).
- Toggles: per-action, all OFF by default (opt-in), persisted in
  the per-account settings file (§7) and read through
  `lp_game_control_rumble_toggles`.
- Device path: the gamepad adapter drives the pulse through the
  device's force-feedback channel (evdev `FF_RUMBLE` / SDL
  haptics — the Qt layer owns the choice, same as §2). With no
  gamepad device present, triggers are no-ops (the stub returns
  `LP_NOT_LINKED`); the toggles are still kept in the shell's own
  settings regardless.
- The shell must never rumble for an event the user did not
  enable, and never rumble while the controller is disconnected.

## 9. Test vectors (from GameControlTest, base a87bd38f)

Pinned in `tools/u55_game_control_harness.cpp` (235 checks):

- **V1 constants**: axis count 6, button count 32, max 32767,
  min -32768, threshold 4096, dead zone 2048 / max 16384, offset
  max 16384, run 0.9/0.7, frame rate 45/1 Hz, resend 100 ms ×4,
  wire High 33 / High 6 / deprecated High 32.
- **V2 AgentControl table**: the core's 18 spot checks incl.
  NUDGE_AT_POS `0x80000` at bit 19 and ML_LBUTTON_UP
  `0x80000000`; ALWAYS_RUN is not defined (deleted, F295.1).
- **V3 modes**: wire 0/1/2/3/4, NONE -1; semantic counts
  5/5/7/5/6/0.
- **V4 calibration**: 1000/2047 → 0, 2048 → 2048, 3000 → 3000,
  offset 1000 + raw 2000 → 3000, multiplier -1 flips 5000 →
  -5000, multiplier 2 clamps at ±32767/-32768, dead zone 0
  passes 1.
- **V5 trigger pair**: fan-out -20000 → (20000, 0), 20000 →
  (0, 20000), 0 → (0, 0); merge(10000, 25000) = 15000,
  merge(10000, 0) = -10000.
- **V6 run hysteresis**: 28000 stays walking, 31000 engages,
  25000/23000 stay running, 22000 releases.
- **V7 default mappings**: the verbatim Avatar / Mouselook /
  Cursor / Flycam / Captive tables (axis, button, invert per
  action label), incl. Captive = Avatar, Flycam Roll CCW/CW
  unbound (F55.2, code wins over the template doc), Scroll +/-
  unbound in Avatar, ESC unbound in Mouselook/Flycam.
- **V8 session verbs**: all 17 fail honestly vs the stub
  (`LP_NOT_LINKED`; getters -1); the state getters fill the
  defined empty form (mode AVATAR, all zeros); argument
  validation is pinned (NULL axes, is_running 2, mode 99,
  negative rect, button value 2, bad/NULL target id, NaN
  frame rate, send value 2, NULL outs).
- **V9 rumble**: all three triggers fail honestly with no
  device; toggles echo the shell default (all OFF); toggle
  value 2 and NULL are invalid.

NOT probed here: wire packing (the 38-byte empty GameControlData
body is core-internal — the harness cannot see the packet through
this ABI); the send schedule (engine-internal — the session
drives it through the feed/mode/cursor verbs); the gate fetch
itself (transport-only inside the core; the Linux leg is the
caps-absent OpenSim leg in §6).

## 10. Traps (do not copy)

- Do NOT treat stick-up as positive: SDL convention is
  up/left NEGATIVE; the default invert flips it to +AT_POS.
  Keyboard W is +16383 on the canonical LEFTY while stick-up
  is -32767 — both fold to +ADVANCE (F55.1).
- Do NOT merge the trigger pair into the semantic slot: the
  slots take the strongest half (max-wins), not the difference
  (F55.6). The merge helper is device-routing only.
- Do NOT send ALWAYS_RUN: bit 19 is NUDGE_AT_POS; run is
  FAST_AT, driven by the 0.9/0.7 hysteresis (F295.1).
- Do NOT one-step the gate: a seed POST returns the
  SimulatorFeatures cap URL, never the feature map.
- Do NOT auto-derive CAPTIVE from sitting: the mode is
  shell-set (F55.5).
- Do NOT follow the template doc's Flycam ModeButtons names
  ("Toggle AltZoom" bit 4, "Roll CW" bit 10): the code binds
  SELECT → "Toggle mouse cursor" and R_SHOULDER → "Orbit"
  (F55.2).
- Do NOT treat a stub fill as live: the state getters echo
  mode AVATAR + all zeros with rc = failure; no caller may
  use them as live values.
- Do NOT invent a Qt gamepad API: there is no `QGamepad` in
  Qt 6. The source is evdev or an SDL-style layer the build
  already links — record the choice, do not invent one.
- Do NOT rumble without a device or without the toggle on.

## 11. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM): the Preferences → Input page, the
  gamepad adapter (evdev/SDL source), the per-account settings
  file writer/reader, and the rumble driver are specified, not
  built.
- Base `.so` link (no C ABI export yet; this section adds +17
  counted names — the freeze moves 285 → 302 standalone /
  295 → 312 standing order, PROPOSED-ONLY until the C-ABI claim
  freezes them).
- Live U-55 legs (wait on the `.so` + a live session + a real
  controller + the Qt 6 build): L1 caps-absent OpenSim leg
  (gate false, feed → AgentUpdate `0x411`, 0 GameControlData);
  L2 mode flips (Avatar → Mouselook → Flycam → Cursor → NONE,
  wire ActionMode + slot counts per mode); L3 sit/stand
  one-pulse + `requestSitOnObject` against a scripted object;
  L4 rumble pulses on teleport / IM arrival / collision with
  per-action toggles; L5 a grid that offers GameControlEnabled
  (unproven anywhere — the server half rests on the protocol
  tests + the scripted-socket session test).
- The turn-rate constant for integrating bodyYaw from yaw
  amplitude (F55.4) is a U-61 follow-up; the amplitudes are
  exposed, not applied to a camera model, in this chunk.
