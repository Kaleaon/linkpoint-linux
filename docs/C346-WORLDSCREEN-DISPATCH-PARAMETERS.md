# C346 — WorldScreen movement dispatch, W1–W4 — Linux parameters

Mirror cycle 346 (Dec 9, 2026). Android source: remote commit
`a60b1d1c` "feat(viewer): add new UI layout packs and movement
preferences" (parent `cea65f1a`; remote Android main `d7557524`,
v2.0.0.106 "Linkpoint 2.0.4", LIVE). W5–W9 (Compact Essentials
Cockpit, movement pad / joystick toggle, Cam/Hover collapse,
drawer mounts, chat-bar onMessageSent) are the NEXT cycle, NOT
this one. The ThemedToolChrome / WorldChatBar-geometry /
AdaptiveSplitCockpit NavChrome branches are the queued 4-new-packs
piece, NOT this rework.

Source of truth (read-only): `c346-WorldScreen.patch` (1,582
lines) + `c346-WorldInput.patch` (71 lines) in the Apple goal's
`hidden_files/test-vectors/` (extracted by the session-905 scope
survey from the `cea65f1a...a60b1d1c` compare) +
`cycle346-worldscreen-scope.md` + WorldScreen.kt blob
`005e11213901af53a959f0ea54829bea25f1cc4b` (112,775 B, pinned in
cycle 344) + trunk ViewerSession.kt blob `f43ea556`
(setMovement :5914). The Android parity spec
(`mirror-worldscreen-dispatch-parity-spec.md`) does NOT exist —
this doc pins the patch text directly.

## What Android landed (W1–W4 only)

- **W1 Movement dispatch reworked** — the Joe bug-report fix
  (forward/back buttons only turned). The 16/33 ms loop now
  dispatches on state change (fwd/strafe/vertical/turn/fly/
  mouselook) OR every 96 ms while input is held OR on yaw
  change (0.02 rad with input, 0.04 without; no-input yaw
  dispatch only while `autoPilot is Idle`). Strafe is now
  dispatched from the stick (was hardware-only); `fast` comes
  from `stick.runDetent` (else true). Dispatch call: trunk
  `setMovement(forward, strafe, up, yaw, fly, fast, turn,
  mouselook, fromAutoPilot=false)`.
- **W2 Hardware nav-key pulses.** New `WorldInput.movementPulses`
  flow (MutableSharedFlow, buffer 32): a first ACTION_DOWN of a
  holdable key emits a pulse even when ACTION_UP arrives between
  frame ticks. Mapping: MOVE_FORWARD/BACKWARD → fwd pulse,
  STRAFE_LEFT/RIGHT → strafe pulse, TURN_LEFT/RIGHT → turn pulse
  (0.08 rad), JUMP/CROUCH → vertical pulse — all 160 ms.
  Companion fix: `releaseAllHoldingKey` now returns Bool; an
  ACTION_UP with changed modifiers still releases a held action
  bound to that physical key, so movement never sticks.
- **W3 Viewport focus helper** `requestViewportFocus(
  clearComposeFocus)` — called on surface touch-down, on overlay
  close, on message sent (W9, NOT this cycle), on surface
  attach/update. The 2.0.4 focus half of the bug-report fix.
- **W4 DPad hold fix.** `DirectionalPadButton` records press start
  (`SystemClock.uptimeMillis`); `onClick` is suppressed when the
  press lasted ≥ 220 ms (a sustained hold already moves via the
  loop; only a tap steps).
- Constants (WorldScreen.kt tail): `STEP_NUDGE_MS` 350,
  `STEP_TURN_RAD` 0.28, `KEY_TAP_PULSE_MS` 160,
  `KEY_TAP_TURN_RAD` 0.08, `DPAD_HOLD_THRESHOLD_MS` 220.

## The contract (include/linkpoint_base.h, C346 section)

- `LpMovementInput` — one tick's resolved input: fwd/strafe/up/
  turn (-1/0/1), fly/mouselook/fast (0/1). Yaw rides separately
  (it is the camera rig's, not the input's); fromAutoPilot is
  shell-always-0 (D-C346-5).
- `LpMovementDispatchState` — the last-dispatched snapshot:
  last_fwd/strafe/up/turn/fly/mouselook, last_yaw,
  move_refresh_accum_ms. Shell-owned, threaded, never a hidden
  global (D-C346-1).
- `LpMovementAutoPilotState` — Idle / Following / WalkingTo
  (B346-2 target). The plain `LP_AUTOPILOT_*` names are TAKEN by
  the existing `LpAutoPilotMode` step enum (no Idle); the
  `MOVEMENT` infix is deliberate.
- `LpLocomotionState` — trunk AoLocomotionState (B346-3 target):
  fwd/strafe/up/turn + is_flying/is_running/is_seated/
  is_ground_sitting. Read-only; the AO engine (cycle 339) and
  the presence anim swap (cycle 343) are its consumers.
- `LpMovementPulse` — one W2 pulse: action, channel
  (FWD/STRAFE/TURN/VERTICAL), dir (-1/1), duration 160 ms,
  orbit step 0.08 rad for turn pulses, 0 otherwise.
- Pure companions (computed FOR REAL by the stub):
  `lp_movement_dispatch_state_defaults`,
  `lp_movement_resolve_axis` (hardware wins when non-zero),
  `lp_movement_run_fast` (stick.runDetent when active, else 1),
  `lp_movement_has_input`, `lp_movement_yaw_changed` (strict >,
  0.02 with input / 0.04 without),
  `lp_movement_should_dispatch` (the W1 decision verbatim,
  threading the next state), `lp_movement_pulse_for_action`
  (the W2 map), `lp_dpad_click_suppressed` /
  `lp_dpad_press_duration` (W4), `lp_viewport_focus_should_request`
  (W3 gates).
- Counted session verbs (LP_NOT_LINKED vs the stub):
  `lp_movement_dispatch` (target contract for trunk
  setMovement, B346-1), `lp_movement_pulse`,
  `lp_movement_release_holding_key` (W2 companion fix),
  `lp_viewport_request_focus`,
  `lp_movement_autopilot_state` (B346-2),
  `lp_movement_locomotion_snapshot` (B346-3).

## Base gaps B346-1–B346-4 (base follow-ups, specified not faked)

- **B346-1 setMovement shape.** Trunk: `setMovement(forward,
  strafe, up, yaw, fly, fast, turn=0, mouselook=false,
  fromAutoPilot=false)` — turn → TURN_LEFT/RIGHT + YAW_POS/NEG,
  mouselook → MOUSELOOK flag, manual input cancels AutoPilot.
  Base :5157: `(forward, strafe, up, yaw, fly, fast)` — no turn,
  no mouselook, no fromAutoPilot, no AutoPilot cancel, no
  `_locomotion` publish, no AWAY flag in `sendAgentUpdate`.
- **B346-2 AutoPilotState exposure.** Trunk has `autoPilot:
  StateFlow` (Idle / Following / WalkingTo); base has none.
- **B346-3 Locomotion snapshot.** Trunk publishes `_locomotion`
  (AoLocomotionState) from `setMovement`; base has none.
- **B346-4 Run-rule divergence.** Trunk run = `(fast ||
  alwaysRun) && (forward != 0 || strafe != 0)` → FAST_AT +
  ALWAYS_RUN. Base `keyboardRunning = fast && forward != 0` —
  strafe-only never runs on base, alwaysRun not consulted.
  (Known siblings: base lacks `setLocalHoverHeight` /
  `setAlwaysRun` / `setFixedEnvironment` / `setPresence` —
  cycles 343–344.)

## Linux decisions (D-C346-*)

- **D-C346-1** Dispatch state is shell-owned and threaded:
  the shell keeps one `LpMovementDispatchState` per session,
  advances it once per frame tick (16 ms, 33 ms when
  battery-saver / targetFps ≤ 35 — the same stepMs rule as
  Android), and calls `lp_movement_dispatch` only when
  `lp_movement_should_dispatch` returns 1.
- **D-C346-2** Qt key auto-repeat is NOT a pulse. Android emits
  a pulse only on a first ACTION_DOWN with repeatCount == 0;
  the Linux equivalent is to ignore `QKeyEvent::isAutoRepeat()`
  for the first-down pulse. Held keys ride the held-axes path.
- **D-C346-3** The 220 ms hold gate is translated, not copied:
  it applies to the on-screen pad's click handler in the
  future world viewport. Keyboard keys never go through a
  click handler — they use the pulse path (W2). A keyboard
  key held ≥ 220 ms is a hold, not a suppressed tap.
- **D-C346-4** Focus is a Qt widget request:
  `QWidget::setFocus(Qt::OtherFocusReason)` on the Filament
  viewport widget, gated by `lp_viewport_focus_should_request`
  (visible, no overlay open, no text input focused, no HUD
  focused). No focusManager / surfaceView on Linux; the helper
  is the portable half of W3.
- **D-C346-5** from_autopilot is shell-always-0; the export
  rejects 1 as `LP_INVALID_ARGUMENT`. AutoPilot lives base-side.
- **D-C346-6** No wire symbol, no Filament symbol. The export
  sends the AgentUpdate. The turn pulse's 0.08 rad orbit step
  rides the pulse struct as data; the shell applies it to its
  own camera rig (the future Filament rig).
- **D-C346-7** The run rule is passed through, not decided here:
  the dispatch carries `fast` verbatim; the `(fast ||
  alwaysRun) && (fwd || strafe)` decision and the FAST_AT /
  ALWAYS_RUN flags are the export's (B346-4).
- **D-C346-8** Fixed buffers are the ABI bound (D261
  convention); no string crosses this section. The pulse
  buffer capacity (32) is the only bound; a 33rd pulse is
  dropped by the export, never queued.

## Forward/back — the answer (Joe's live bug report)

**This contract does NOT change forward/back movement
behaviour on Linux.** There is no Linux forward/back path to
change:

1. This header had NO `lp_set_movement` verb before this
   cycle — the only prior mention is a comment at :15008.
   Keyboard/gamepad input on Linux rides the U-55
   game-control engine (`lp_joystick_feed_axes` →
   `AGENT_CONTROL_*` flags), which this cycle does not touch.
2. Linux has no world viewport UI, no DPad, and no
   forward/back buttons yet — there is nothing that could
   have been wired to turn.
3. The new `lp_movement_dispatch` keeps fwd and turn as
   SEPARATE parameters, and the pulse map pins
   MOVE_FORWARD/BACKWARD to the fwd channel only — so the
   Android failure mode (forward/back dispatching as turn)
   cannot be expressed through this contract.

The exact path forward/back WILL take once the viewport
lands: Qt key / on-screen pad → `LpMovementInput.fwd` →
`lp_movement_dispatch` → base `setMovement(forward=fwd,
turn=turn)` → AgentUpdate. Until the export lands that path
is contract-only (`LP_NOT_LINKED`).

## Qt 6 consumption (future world viewport — specified, not built)

- The render loop calls `lp_movement_should_dispatch` once
  per tick (16/33 ms) with the resolved input (hardware axes
  via `lp_movement_resolve_axis`, stick state via cycle-338
  `lp_joystick_resolve`, step pulses via the W2 pulse queue)
  and dispatches only on 1.
- The on-screen DPad (future) applies
  `lp_dpad_click_suppressed` in its click handler and
  `lp_movement_pulse` on first key-down (auto-repeat ignored,
  D-C346-2).
- The viewport widget requests focus through
  `lp_viewport_request_focus` on touch-down / overlay close /
  message sent / attach-update, after the pure gate passes.
- Keyboard-first: Tab/Enter/Esc as elsewhere; movement keys
  (WASD / arrows / Space / E / C) are captured by the
  viewport only while it holds focus — the W3 gate is what
  makes that reliable.

## Test vectors (harness: tools/worldscreen_dispatch_harness.cpp)

- **V1 Dispatch decision.** State change (fwd 0→1) dispatches
  at once, lasts updated, accumulator reset to 0. No change +
  no input + accum 16: hold, accum 16, lasts kept. Input held
  + accum 80+16=96: dispatch. Input held + accum 79+16=95:
  hold, accum 95. No input + yaw +0.05 + AutoPilot Idle:
  dispatch. Same yaw + AutoPilot busy: hold. No input + yaw
  +0.03: hold. Input held + yaw +0.03: dispatch. Fly change
  dispatches; mouselook change dispatches. NULL last/cur/next
  → -1. Two quiet ticks thread the accumulator 0→16→32.
- **V2 Yaw thresholds.** Strictly greater: 0.02 exact with
  input does NOT dispatch; 0.021 does. 0.04 exact without
  input does NOT dispatch; 0.041 does. Negative yaw change
  counts by magnitude.
- **V3 Pulse map.** All eight actions map to the right
  channel/dir/duration; turn pulses carry 0.08 rad orbit,
  others 0. TOGGLE_FLY / TOGGLE_RUN / COUNT are not pulses
  (`LP_INVALID_ARGUMENT`); NULL out is invalid.
- **V4 DPad hold.** 219 ms fires; 220 ms suppresses; 500 ms
  suppresses; no recorded start never suppresses; click
  before press start never suppresses.
- **V5 Focus gate.** All clear → 1; each single blocker
  (invisible / overlay / text input / HUD) → 0; all blocked
  → 0.
- **V6 Session verbs.** Valid dispatch → `LP_NOT_LINKED`;
  out-of-range axis (fwd/strafe/turn ±2), out-of-range flag
  (fly/fast 2), from_autopilot 1 → `LP_INVALID_ARGUMENT`;
  NULL input → invalid. Pulse of a non-pulse action →
  invalid; of a pulse action → `LP_NOT_LINKED`. Release key,
  focus 0/1, autopilot, locomotion → `LP_NOT_LINKED`; focus
  2, NULL autopilot/locomotion → invalid.

## Traps (do not copy)

- The old Android loop dispatched strafe from hardware ONLY
  (`strafe = hwStrafe`) — the rework dispatches it from the
  stick too. A shell that keeps the old rule drops stick
  strafing.
- `fast` is NOT "always true" — it is `stick.runDetent` when
  the stick is active, true otherwise. A shell that hard-codes
  fast=1 runs on every touch.
- The no-input yaw branch requires AutoPilot Idle. A shell
  that dispatches idle yaw changes while AutoPilot is
  Following/WalkingTo fights the autopilot.
- The 96 ms cadence is a REFRESH, not the tick: the loop
  still ticks at 16/33 ms for look/turn/zoom. A shell that
  slows the whole loop to 96 ms makes the camera stutter.
- A pulse is 160 ms; a step nudge is 350 ms. They are
  different durations for different paths — do not unify them.
- The DPad gate suppresses the CLICK, not the hold: a
  ≥ 220 ms press already moved via the loop. A shell that
  suppresses the whole press loses the hold movement.
- `releaseAllHoldingKey` returning Bool is load-bearing: an
  ACTION_UP with changed modifiers must still release. A
  shell that only releases on an exact match sticks movement
  when Shift is released first.
- The trunk run rule counts STRAFE (B346-4). A shell that
  copies the base `keyboardRunning` rule (fwd only) never
  runs on strafe-only input.
- `LpAutoPilotMode` (step modes, no Idle) is NOT
  `LpMovementAutoPilotState` (StateFlow state, has Idle).
  Do not merge them.

## Verification

`worldscreen_dispatch_harness` compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) + runs,
125/125 [ok]; every counted session verb fails honestly as
`LP_NOT_LINKED`. Full suite re-run: see docs/VERIFICATION.md
cycle-346 record. No Qt 6 build (no Qt 6 on this VM — label
pending); no live leg (waits on the base .so link + the
future world viewport).

## Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
  yet — NONE of the dispatch verbs exist in linkpoint-base;
  B346-1–B346-4 are the export's work, U-67 queue).
- Live dispatch leg (state-change / 96 ms refresh / yaw
  thresholds / pulse steps / DPad hold / focus regain vs a
  live session on the local OpenSim) waits on the .so + the
  world viewport.
- W5–W9 next cycle: cockpit, movement pad / joystick toggle,
  Cam/Hover collapse, drawer mounts, chat-bar onMessageSent.
