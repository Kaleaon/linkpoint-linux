# U-68 Movement prediction + remote interpolation — Linux parameters

Mirror cycle 23, 2026-12-01 ~03:54 CST. Target: U-68 movement
prediction + remote interpolation (design §14), mirroring Windows
loop session 179's WinUI 3 shell spec
(`hidden_files/u68-motion-interpolation-spec.md`, 664 lines,
§§0–14 — read in full) + design §14 U-68 survey passage
(`NEW-VERSION-DESIGN.md:2284–2330`, re-read).

Shared core: NO base work — U-68 has no base-side landing (no U-68
surface in base commonMain, no queue home G-U68-9). Do NOT touch
base-seed (U-63 in flight there, tree dirty; Windows-loop Session 2
flag blocks base-seed ops). No WORK-QUEUE claim. Base-seed is
read-only reference only.

Standing: TARGET CONTRACT. The base exports no C ABI yet (no @CName
exports, no `.so`), so `include/linkpoint_base.h`'s U-68 section is a
documented target contract the base-side export must satisfy; it is
NOT a live link. The harness proves only the pure-function goldens
+ the session-call shapes vs the stub, never a live leg.

## 1. What U-68 is (and is not)

Forward extrapolation (dead reckoning) from the last ObjectUpdate,
with a phase-out (survey F340.1, pinned from the official viewer's
own source, `indra/newview/llviewerobject.cpp`, main branch). Per
frame, `idleUpdate` advances each non-static, unselected object by
`pos += (vel + 0.5*(dt−1/45)*accel)*dt` with dt scaled by region time
dilation; attachments get angular velocity only.

What U-68 is NOT (D-U68-2, K-U68-1 — the §14 entry's shooter model
is wrong for SL):

- No client-side prediction of your own movement with server
  reconciliation. The official viewer does none of it.
- No interpolation between ObjectUpdate snapshots with a render
  delay. Snapshots of a straight-line walking avatar arrive once
  every 1–2 s, so a snapshot buffer would add 1–2 s of visible lag
  to every remote avatar.

## 2. The five settings (spec §2)

Ship identically in official viewer 26.5 and Firestorm 7.2.5
`settings.xml` (survey F340.2). Presented under their viewer names —
never renamed, never paraphrased. Defaults are the SHIPPED defaults.

| Setting | Control | Default | Meaning |
|---|---|---|---|
| `VelocityInterpolate` | ToggleSwitch | **1 (ON)** | Extrapolate object motion from last packet based on received velocity |
| `PingInterpolate` | ToggleSwitch | **0 (OFF)** | Extrapolate object position along velocity vector based on ping delay |
| `InterpolationTime` | NumberBox, seconds, 1 decimal | **3** | How long to extrapolate object motion after last packet received |
| `InterpolationPhaseOut` | NumberBox, seconds, 1 decimal | **1** | Seconds to phase out interpolated motion |
| `RegionCrossingInterpolationTime` | NumberBox, seconds, 1 decimal | **1** | How long to extrapolate object motion after crossing regions |

Rules:

- **Validation is shell-side and minimal:** each NumberBox accepts
  any finite, non-negative number. The shell does not invent a max
  (G-U68-1: the official `settings.xml` min/max/step were not pinned
  by the survey — defaults only). The effective behaviour caps live
  in the core (§3): a user-entered `InterpolationTime` of 30 s still
  stops extrapolating at 3 s of silence, because the core's phase
  table, not the setting, is the authority on the stop. The shell
  never claims a large number buys longer extrapolation.
- **Disabling `VelocityInterpolate` is not free** (survey F340.2):
  it also kills `llTargetOmega` wheel/spinner animation, which is
  pure client-side rotation with no update traffic behind it. The
  toggle's help line says so verbatim: "Turning this off also stops
  llTargetOmega wheels and spinners." Do not soften it to "may
  affect animations".
- **The toggle drives both ends** (survey F340.5): flipping
  `VelocityInterpolate` sends a reliable `VelocityInterpolateOn` /
  `VelocityInterpolateOff` message (AgentData: AgentID + SessionID)
  to the simulator, and applies to the client-side static every
  frame. THE SIM-SIDE SEND IS GATED on packet-capture verification
  (spec §8, D-U68-7, G-U68-5/O-U68-5) — until that verification
  lands, the toggle drives the client-side static only, and the
  spec says so rather than pretending the message is already
  proven. NO separate sim-side send symbol exists in this contract.
- **Ping interpolation is OFF by default and stays off unless the
  user turns it on.** It advances a freshly received position by
  `velocity × 0.5 × dilation × (ping + one frame)` at apply time
  (survey F340.4; goldens §10 T6–T8). The shell never enables it
  silently "for smoothness".

## 3. The intended mapping — the swap correction (D-U68-1)

Load-bearing. `LLViewerObjectList::update`
(`llviewerobjectlist.cpp:841-854`) reads the settings and assigns
them **crossed**:

```cpp
LLViewerObject::setPhaseOutUpdateInterpolationTime( interp_time );  // phase-out = 3.0
LLViewerObject::setMaxUpdateInterpolationTime( phase_out_time );    // max = 1.0
```

That violates the invariant at `llviewerobject.cpp:129`
("sMaxUpdateInterpolationTime must be greater than
sPhaseOutUpdateInterpolationTime"). Net shipped behaviour:
full-strength extrapolation for 3 s after the last update, then a
hard stop; the gradual taper is dead code under shipped defaults.
**Linkpoint implements the intended mapping, not the swap**
(D-U68-1). Whether Linden intends the swap is unpinned (G-U68-8).

Phase table (time since last update `t`, seconds;
`InterpolationTime` = 3, `InterpolationPhaseOut` = 1, both
user-settable — stated in terms of the settings, not hardcoded
constants):

| `t` | Extrapolation strength | Behaviour |
|---|---|---|
| 0 – 1 | Full (1.0) | `new_pos = pos + (vel + 0.5·(dt − 1/45)·accel)·dt`, `new_v = vel + accel·dt`, with `dt` scaled by region time dilation. `PHYSICS_TIMESTEP = 1/45 s`: the velocity in an update is the *average* velocity of the last physics timestep, not the final velocity, so the half-step correction matters. |
| 1 – 3 | Tapering (1.0 → 0) | Strength strictly decreases with `t` (§10 T11). The taper curve shape is the core claim's pin (O-U68-4) — this contract asserts the boundaries only, never a curve. |
| > 3 | 0 — hard stop | No runaway. The 3-second runaway timer in the community write-up is the same 3 s as `InterpolationTime` (survey F340.6). |

Scope guards (survey F340.9 step 5 + F340.1; enforced in the core,
restated here so the shell never asks for an exception):

- Never extrapolate past the 3 s cap; never extrapolate through a
  region crossing longer than `RegionCrossingInterpolationTime`
  (1 s).
- Never move an object the user has selected; never extrapolate a
  static object. Attachments get angular velocity only.
- Stop dead when the circuit is dead or blocked (the official
  phase-out gate, `llviewerobject.cpp:2576-2591`).
- Z is clamped to land height for avatars and region max height
  otherwise; positions clip to visible regions (height source and
  the "visible regions" definition are G-U68-10 / O-U68-7 — NO
  Z-clamp symbol in this contract until the claim pins the height
  source).
- Own-avatar prediction stays server-echo-only — no
  client-authoritative position, ever (§6 of the spec, D-U68-8).

## 4. M2 ship shape — visible, disabled, honest (spec §4, D-U68-4)

All five rows are **visible and disabled in M2**, with one honest
line under the sub-section header:

> "Motion smoothing arrives with the 3D view (M3)."

- **No file is written in M2.** The voice-processing precedent
  (D-VPS, Session 174) governs: a disabled control that writes a
  settings file is a fake control — the value would sit on disk
  claiming to be a preference nothing reads. The five rows show the
  shipped defaults (1 / 0 / 3 / 1 / 1) as display values only. When
  the U-68 milestone lands, the section becomes live and the shell
  persists the values in the shell settings store (settings spec
  §6) + pushes them to the core once per login (the U-67 push
  pattern: once, always, even when default).
- **SAVE CHANGES never claims them saved.** The settings spec §2
  rule governs: renderer/backend prefs are disabled, so there is
  nothing staged to apply; the button must never claim a disabled
  pref was saved.
- **Capabilities:** one key for the whole section,
  `motion_interpolation`, `false` in M2 and `true` at the U-68
  milestone with a live session (the `voice_processing` /
  `recording_consent` one-key rule — settings spec §8). Per-setting
  keys are not offered: the five settings live or die together,
  because the core's MotionState + tick land as one chunk.
- **The sub-section lives in GRAPHICS** (D-U68-3), below the six
  renderer rows (Draw Distance / Quality / Framerate / Complexity /
  Shadows / Battery). Motion smoothing is a rendering behaviour, and
  GRAPHICS is where the M3 renderer prefs live. It is a sub-section,
  not a new category pill — the voice-processing precedent (a
  sub-section inside AUDIO & VOICE) governs.

## 5. The M3 frame contract — one tick per rendered frame (spec §5)

The core owns the motion state (`MotionState` per object: last
position / velocity / acceleration / omega + last-message time +
last-interp time) and the pure `predict(state, now, dt,
timeDilation)` (survey F340.9). The shell owns exactly one
obligation: **call `lp_motion_tick()` once per rendered frame, from
the Filament render loop**.

- **The tick takes no `now` argument** (D-U68-7). The core owns the
  clock (`animationNow()`, currently private — the public-accessor
  follow-up is O-U68-3, shared with U-58/U-61, NOT this cycle). The
  shell passing time across the ABI would invite drift between the
  shell's frame clock and the core's session clock; the core's own
  clock is the single source of "now".
- **A paused tick loses nothing.** The tick recomputes from
  MotionState each frame; there is no accumulated drift to preserve.
  When the viewport is hidden or minimised, no frame is rendered
  and no tick is needed — nothing is drawn from stale predictions,
  because prediction is a render-time transform, not stored scene
  state the rest of the viewer reads. Whether the core mutates
  stored positions per tick (the official-viewer shape) or predicts
  on read is the core claim's decision (O-U68-2); the shell
  contract — one `lp_motion_tick()` per rendered frame — holds
  under either shape.
- **The renderer reads predicted positions, never raw ones, while
  the tick is running.** The shell does not keep a second copy of
  the prediction, does not re-implement `predict()` in C++, and
  does not smooth on top of the core's extrapolation (no double
  smoothing — the taper is the smoothing).
- **Frame-rate independence is the core's job.** The tick's `dt` is
  the real frame interval scaled by time dilation (survey F340.1),
  not a fixed 1/60. The shell passes no dt; it only guarantees the
  call happens once per frame, so the core sees the true interval.

## 6. Own avatar — server-echo-only, never predicted (spec §6)

- **No client-side position prediction for your own avatar, ever**
  (D-U68-8; survey F340.6/F340.9 step 5). The server is
  authoritative about agent position; the client is authoritative
  about camera position and rotation. The official viewer moves you
  only when the sim's ObjectUpdate echo arrives, and Linkpoint does
  the same. Walk-through-walls is the reason: the server yanks you
  back, and a yank hidden by interpolation is still a yank.
- **Responsiveness comes from three honest sources, not from
  prediction:** (a) client-authoritative body rotation — AgentUpdate
  carries body yaw, and the camera presets resolve from it; (b) the
  sim echoing quickly; (c) the same extrapolation applying to your
  own avatar *object* (your avatar is an object in the scene like
  any other — its rendered position extrapolates; your *agent*
  position does not predict).
- **The echo path, pinned:** `followOwnAvatar()` copies the sim's
  ObjectUpdate echo into the region position with a 0.01 m no-op
  threshold. `agentUpdateLoop()` sends at 10 Hz while moving and
  1 Hz idle. Upstream AgentUpdate runs up to 20/s per the wiki —
  the base's 10 Hz is the current rate, not a spec this document
  changes; if the rate ever moves, it moves in the core, not in
  this shell spec.

## 7. Diagnostics pointer + camera-smoothing companion (spec §7)

- **Diagnostics · 5020 needs no new row for U-68.** The TIME
  DILATION KPI card (`[ENG-01-TD100]`, "1.000 = Real-time sync")
  already exists in the diagnostics spec and is NOT CONNECTED until
  the SimStats chunk lands. Time dilation is the same value U-68
  consumes as its `dt` scaler and the same value the card displays
  — one SimStats input, two consumers. The dilation value arrives
  on the slower SimStats/heartbeat path, so a sudden sim slowdown
  still outruns the correction (survey F340.7); the card's "—"
  before the first SimStats arrival is the honest state for both
  consumers. NO Time Dilation KPI feed symbol is declared in this
  contract; that is the SimStats chunk's job.
- **No extrapolation-state readout is specified.** The official
  viewer has no "currently extrapolating N objects" readout, and
  this spec invents none (D-U68-9).
- **Camera smoothing is the companion, not the core of U-68**
  (survey F340.7). This contract adds no smoothing controls
  (D-U68-10): the floater has no smoothing/transition controls
  until then, and neither does Settings. Camera smoothing is
  carried as O-U68-8, not decided here.

## 8. Qt 6 consumption (Linux parameters)

The Linux shell is C++ + Qt 6, Filament on Vulkan, over
linkpoint-base linuxX64/linuxArm64 via C ABI. U-68's shell surface
is a Settings sub-section, a 3D-view frame contract, and a
Diagnostics pointer — no new screen, no new LCARS code (spec §1).

### 8.1 Settings · 4030 GRAPHICS — MOTION SMOOTHING sub-section

- **Host:** the Qt 6 Settings dialog, GRAPHICS category, below the
  six renderer rows (Draw Distance / Quality / Framerate /
  Complexity / Shadows / Battery). A sub-section, not a new
  category pill (D-U68-3).
- **M2:** all five rows VISIBLE and DISABLED, with the honest line
  "Motion smoothing arrives with the 3D view (M3)." under the
  sub-section header. No file is written in M2; SAVE CHANGES never
  claims them saved (§4).
- **M3 (live):** the five rows become enabled. Controls, in viewer
  order:
  - `VelocityInterpolate` — QCheckBox, checked by default.
    Help line verbatim: "Turning this off also stops llTargetOmega
    wheels and spinners."
  - `PingInterpolate` — QCheckBox, unchecked by default.
  - `InterpolationTime` — QDoubleSpinBox, seconds, 1 decimal,
    default 3.0. Accepts any finite, non-negative number (no max
    invented — G-U68-1).
  - `InterpolationPhaseOut` — QDoubleSpinBox, seconds, 1 decimal,
    default 1.0. Same validation.
  - `RegionCrossingInterpolationTime` — QDoubleSpinBox, seconds,
    1 decimal, default 1.0. Same validation.
- **Keyboard-first:** Tab moves between the five rows in viewer
  order; Space toggles a checkbox; Enter commits the focused
  NumberBox value (and stages it for SAVE CHANGES); Esc discards
  the staged edits and restores the last saved values. The dialog
  is resizable; the sub-section scrolls with the GRAPHICS page.
- **Persistence (M3 only):** per-account settings file under
  `~/.config/linkpoint/` in the shell settings store (the U-67
  pattern: key `motion_interpolation`, values under the viewer
  setting names). Pushed to the core once per login — once, always,
  even when default (the U-67 push pattern). No file is written in
  M2.
- **Capabilities:** one key, `motion_interpolation`, `false` in M2
  (from `lp_motion_capabilities_json`), `true` at the U-68
  milestone with a live session.

### 8.2 3D VIEW · 1010 — frame contract

- **M3:** the Filament render loop calls `lp_motion_tick()` once
  per rendered frame. The tick takes NO `now` argument (D-U68-7).
  The renderer reads predicted positions, never raw ones, while
  the tick is running; the shell does not re-implement `predict()`
  in C++ and does not smooth on top of the core's extrapolation.
- **M2:** the viewport is a labelled M3 placeholder; there is no
  frame to tick and no tick call is made. A paused/hidden viewport
  loses nothing (§5).
- **XDG config:** no new key for the tick itself. The five settings
  are the only new persisted values (§8.1).

### 8.3 Diagnostics · 5020 — TIME DILATION KPI card (pointer only)

- The card already exists (`[ENG-01-TD100]`); this chunk wires
  nothing to it. It shows "—" before the first SimStats arrival
  and never shows a stale dilation as current (G-U68-6). No
  extrapolation-state readout is added (D-U68-9).

### 8.4 Control map

| Control | Qt 6 widget | Default | M2 | M3 |
|---|---|---|---|---|
| VelocityInterpolate | QCheckBox | checked (1) | visible, disabled | live; drives client-side static now, sim send after G-U68-5 verification |
| PingInterpolate | QCheckBox | unchecked (0) | visible, disabled | live; takes effect at next update-apply |
| InterpolationTime | QDoubleSpinBox (1 dp) | 3.0 s | visible, disabled | live; any finite non-negative |
| InterpolationPhaseOut | QDoubleSpinBox (1 dp) | 1.0 s | visible, disabled | live; any finite non-negative |
| RegionCrossingInterpolationTime | QDoubleSpinBox (1 dp) | 1.0 s | visible, disabled | live; any finite non-negative |
| Honest line | QLabel | "Motion smoothing arrives with the 3D view (M3)." | shown | removed when live |

### 8.5 State machine

```
M2:  rows visible + disabled, honest line shown,
     no file written, capabilities motion_interpolation=false.
        |
        | U-68 milestone lands (core MotionState + tick +
        | C-ABI export live, session connected)
        v
M3:  rows enabled, staged edits -> SAVE CHANGES ->
     lp_motion_set_* per changed knob ->
     lp_motion_settings_json poll (1 s timer while Settings
     is open, the diagnostics D1 precedent) confirms.
     Per-frame: render loop -> lp_motion_tick() once.
     Toggle flip -> lp_motion_set_velocity_interpolate
     (+ reliable On/Off send ONLY after G-U68-5
     packet-capture verification).
```

## 9. C-ABI surface (header `include/linkpoint_base.h`, U-68 section)

PROPOSED/TARGET contract — the freeze stands at 152 until a claim
lands one of the proposed sets. Freeze delta (recorded, NOT
decided): +2 getters + 6 actions = +8 names → 152 → 160
(proposed-only). Pure functions carry no freeze count, per this
header's convention.

**Settings struct:** `LpMotionSettings` — the five settings in C
form (the JSON payload's shape); shipped defaults via
`LP_MOTION_VELOCITY_INTERPOLATE_DEFAULT` (1),
`LP_MOTION_PING_INTERPOLATE_DEFAULT` (0),
`LP_MOTION_INTERPOLATION_TIME_DEFAULT` (3.0f),
`LP_MOTION_PHASE_OUT_DEFAULT` (1.0f),
`LP_MOTION_REGION_CROSSING_TIME_DEFAULT` (1.0f);
`LP_MOTION_PHYSICS_TIMESTEP` (1/45 s).

**Pure functions (computed by the stub for real):**

| Function | Formula / rule |
|---|---|
| `lp_motion_phase_is_full(t, phase_out)` | 1 when t ≤ phase_out (default 1 s) |
| `lp_motion_phase_is_tapering(t, interpolation_time, phase_out)` | 1 when phase_out < t < interpolation_time (defaults 1 < t < 3) — band only, NEVER a curve |
| `lp_motion_phase_is_stopped(t, interpolation_time)` | 1 when t ≥ interpolation_time (default 3 s) |
| `lp_motion_predict(pos, vel, accel, dt, dilation, out_pos, out_vel)` | `dt_eff = dt·dilation`; `out_pos = pos + (vel + 0.5·(dt_eff−1/45)·accel)·dt_eff`; `out_vel = vel + accel·dt_eff` |
| `lp_motion_ping_delay(ping, dilation, frame)` | `0.5 · dilation · (ping + frame)` |
| `lp_motion_ping_advance(velocity, ping, dilation, frame)` | `velocity · delay` |
| `lp_motion_omega_rotation(omega, dt)` | `omega · dt` — rotation continues while translation stops |
| `lp_motion_may_extrapolate(selected, static, circuit_dead)` | 0 when any guard trips, else 1 |
| `lp_motion_within_region_crossing(since, region_crossing_time)` | 1 while since ≤ region_crossing_time |

**Getters (2, proposed):** `lp_motion_settings_json`,
`lp_motion_capabilities_json` (canonical getter signatures).

**Actions (6, proposed):** `lp_motion_set_velocity_interpolate`,
`lp_motion_set_ping_interpolate`,
`lp_motion_set_interpolation_time`, `lp_motion_set_phase_out`,
`lp_motion_set_region_crossing_time`, `lp_motion_tick` (no `now`
argument, D-U68-7). Setters return `LP_INVALID_ARGUMENT` on
negative / NaN / infinite (time setters) or anything but 0/1
(toggles); `LP_NOT_LINKED` with no session (the spec names the
tick's no-session return `LP_NOT_CONNECTED`; this header has no
such enumerator — `LP_NOT_LINKED` is the header's no-session code,
same note as the U-67 action).

**Events (0).** Settings change only via the shell's own actions;
the settings JSON is polled on the 1 s timer while Settings is open
(the diagnostics D1 precedent).

**Deliberately NOT declared:** no snapshot-buffer / render-delay
symbol (D-U68-2); no own-movement prediction symbol (D-U68-8); no
sim-side VelocityInterpolateOn/Off send symbol until the
packet-capture verification lands (D-U68-7 / G-U68-5); no
taper-curve symbol (O-U68-4 — boundaries only); no engine/renderer
symbol; no Time Dilation KPI feed symbol (SimStats chunk's job); no
Z-clamp symbol (O-U68-7); no extrapolation-state readout symbol
(D-U68-9); no camera-smoothing symbol (D-U68-10 / O-U68-8); no
JSON-document setter (D-U68-6); no per-setting capabilities keys
(D-U68-5).

## 10. Test vectors T1–T20 (spec §10)

Formula goldens computed live in the Windows session via python3
(literal values only — no live grid, no socket). `predict` is the
survey F340.1 formula; ping advance is F340.4.

- **T1 — straight-line walk, no acceleration.** vel (2, 0, 0) m/s,
  accel (0, 0, 0), dt 0.5 s → displacement (1.0, 0.0, 0.0) m,
  new velocity (2.0, 0.0, 0.0).
- **T2 — acceleration integration.** vel (2, 0, 0), accel (1, 0, 0),
  dt 1.0 s → displacement (2.488889, 0.0, 0.0) m, new velocity
  (3.0, 0.0, 0.0). The 0.5·(dt − 1/45) half-step term is the
  discriminator: a naive `vel·dt + 0.5·accel·dt²` gives 2.5, not
  2.488889.
- **T3 — two-axis.** vel (1, 2, 0), accel (0.5, 0, 0), dt 2.0 s →
  displacement (2.988889, 4.0, 0.0) m, new velocity (2.0, 2.0, 0.0).
- **T4 — at rest.** vel (0, 0, 0), accel (0, 0, 0), dt 3.0 s →
  displacement (0.0, 0.0, 0.0). Rest stays rest at any dt.
- **T5 — deceleration.** vel (3, 0, 0), accel (−1, 0, 0), dt 0.25 s →
  displacement (0.721528, 0.0, 0.0) m, new velocity (2.75, 0.0, 0.0).
- **T6 — ping advance, defaults.** vel 2 m/s, ping 100 ms, dilation
  1.0, frame 1/60 s → delay 0.058333 s, advance 0.116667 m.
- **T7 — ping advance, slow sim.** vel 2 m/s, ping 200 ms, dilation
  0.5, frame 1/60 s → delay 0.054167 s, advance 0.108333 m. Dilation
  shrinks the advance even though the ping is longer.
- **T8 — ping advance, stationary.** vel 0, ping 100 ms, dilation 1.0
  → delay 0.058333 s, advance 0.0 m. Ping interpolation never moves a
  stationary object.
- **T9 — omega wheel.** omega 1.0 rad/s × 2.0 s → 2.0 rad of rotation;
  omega 0.5 rad/s × 3.0 s → 1.5 rad. Rotation continues while
  translation stops.
- **T10 — dilation-scaled frame dt.** Frame 1/60 s at dilation 0.5 →
  effective dt 0.008333 s; at dilation 1.0 → 0.016667 s.
- **T11 — phase boundaries.** Strength is 1.0 for `t ≤ 1` s and 0.0
  for `t ≥ 3` s, strictly decreasing between. The curve shape is
  O-U68-4 — the vector asserts the boundaries, never a curve.
- **T12 — late turn update.** Avatar walking +X at 2 m/s; the first
  update after the turn starts arrives 1.5 s late, showing the new
  heading. The rendered avatar snaps back, bounded inside the taper —
  the correction is visible but small, never a teleport across the
  region. (Harness-local model: at t=1.5 the phase is tapering.)
- **T13 — stop.** A zero-velocity update halts extrapolation at once;
  the object does not coast past its stopping point.
- **T14 — 3 s silence.** No update for 3 s → hard stop, no runaway,
  no drift. (Harness-local model: the shell never calls predict
  once the stopped predicate fires.)
- **T15 — region crossing.** An object crossing regions extrapolates
  for at most `RegionCrossingInterpolationTime` (1 s), then stops —
  even if `InterpolationTime` would allow 3 s.
- **T16 — omega wheel, translation stopped.** An `llTargetOmega`
  spinner keeps rotating after its translation phase-out; disabling
  `VelocityInterpolate` stops it.
- **T17 — selected object.** An object the user has selected is never
  extrapolated, at any `t` — it sits exactly where the last update
  put it.
- **T18 — static object.** A static object is never extrapolated.
- **T19 — dead circuit.** Circuit dead or blocked → extrapolation
  stops dead at once (the official phase-out gate).
- **T20 — own avatar.** The agent position moves only on the sim echo
  (`followOwnAvatar`, 0.01 m threshold); no client prediction. Body
  yaw still turns client-side with the next AgentUpdate.
  (Harness-local model: no predict call targets the agent position.)

## 11. Gaps (spec §11, carried)

- **G-U68-1 — Official ranges/steps unpinned.** The survey read
  `settings.xml` for defaults only. The NumberBox controls accept any
  finite non-negative number (§2); the official min/max/step are owed
  from the official settings file at the claim.
- **G-U68-2 — Omega wire location unpinned.** The terse form has no
  visible omega field and the survey did not pin its location in the
  full form (F340.9 step 1). The landing chunk pins it before
  claiming omega support; until then omega vectors (T9/T16) are
  core-test vectors, not a shell promise.
- **G-U68-3 — Terse velocity unpacking unpinned.** `c.skip(6)` is
  3×u16 compressed velocity; the exact scale/offset per the message
  template is owed at the claim (F340.9 step 1).
- **G-U68-4 — Taper curve shape unpinned.** Boundaries pinned (T11);
  the curve between 1 s and 3 s is O-U68-4.
- **G-U68-5 — Sim-side effect of VelocityInterpolateOn/Off
  unpinned.** The local OpenSim 0.9.3.0 implements the handlers
  (binary strings: `HandleVelocityInterpolateOn/Off`,
  `m_VelocityInterpolate`), but what changes in the updates the sim
  sends when the flag is off (velocity zeroed? updates sent more
  often?) is verified by packet capture against the local grid before
  the landing relies on it (survey F340.5). The C-ABI toggle action
  carries this as a gate (§8).
- **G-U68-6 — Dilation arrives late.** The dilation value comes on
  the slower SimStats/heartbeat path, so a sudden sim slowdown
  outruns the correction (survey F340.7). The shell shows "—" on the
  TIME DILATION card before the first SimStats; it never shows a
  stale dilation as current.
- **G-U68-7 — Rotation margin unverified.** The look-direction /
  avatar-rotation margin (~15–20°, adjustable down to ~2°) is
  forum-reported (NiranV, Oct 2024), not verified in source. Never
  quoted as a spec number (survey F340.6).
- **G-U68-8 — Linden's intent for the swap unpinned.** No commit
  message or comment explains the crossed assignment (survey
  F340.3). Linkpoint implements the intended mapping regardless.
- **G-U68-9 — No WORK-QUEUE home for U-68.** 0 mentions in
  `WORK-QUEUE.md`; no U-entry step is needed (U-68 exists in design
  §14), but the queue item itself is owed at the claim.
- **G-U68-10 — Z-clamp height source unpinned.** The clamp needs land
  height for avatars and region max height otherwise; which call
  supplies the height at tick time is owed (O-U68-7).
- **G-U68-11 — "Visible regions" clip unpinned.** The region-edge
  clip rule (survey F340.9 step 2) does not define which regions
  count as visible at tick time.
- **G-U68-12 — Camera smoothing has no core home.** U-61 G4 stands:
  `CameraPositionSmoothing` / `CameraFocusTransitionTime`, 0 hits in
  `src/`. Companion follow-up (§7), not this spec.

### Linux gaps (this chunk)

- **G-U68-L1 — No Qt 6 on this VM.** The Settings GRAPHICS MOTION
  SMOOTHING sub-section + the Filament render-loop tick call are
  specified (§8), not built. The Qt 6 build proof waits on a Qt 6
  machine (Joe's PC or a Qt 6 VM).
- **G-U68-L2 — No base `.so` link.** The base exports no C ABI yet;
  the header is a target contract. The live leg (T1–T20 against the
  real `.so` + scripted traffic vs the local OpenSim) waits on the
  export + the Filament 3D view (M3).
- **G-U68-L3 — `LP_NOT_CONNECTED` vs `LP_NOT_LINKED`.** The spec
  names the tick's no-session return `LP_NOT_CONNECTED`; this header
  has no such enumerator — `LP_NOT_LINKED` is the header's
  no-session code. The claim reconciles the name if it pins
  `LP_NOT_CONNECTED` as distinct (same note as the U-67 action).

## 12. Open items (spec §12, carried)

- **O-U68-1 — Official ranges/steps** for the five settings (G-U68-1).
- **O-U68-2 — Tick vs predict-on-read.** Whether the core mutates
  stored positions per tick (official-viewer shape) or predicts on
  read (pure function, no mutation). The shell contract (one
  `lp_motion_tick()` per rendered frame) holds under either shape.
- **O-U68-3 — Public clock accessor.** `animationNow()` is private;
  the interpolator's per-frame tick needs the public core clock
  accessor, or the tick must live in the session where the clock
  already exists. Shared with U-58 and U-61 — land the accessor
  once, use it three times.
- **O-U68-4 — Taper curve shape** between 1 s and 3 s (G-U68-4).
- **O-U68-5 — On/Off send gate** (G-U68-5): packet-capture
  verification of the sim-side effect against the local OpenSim
  before the toggle action sends the reliable message.
- **O-U68-6 — Omega wire location** (G-U68-2) and terse velocity
  unpacking (G-U68-3).
- **O-U68-7 — Z-clamp height source + region-edge clip definition**
  (G-U68-10/G-U68-11).
- **O-U68-8 — Camera smoothing home** (G-U68-12).

## 13. Decisions (spec §13, carried)

- **D-U68-1 — Intended mapping, not the swap.** Linkpoint tapers
  from 1 s and stops at 3 s.
- **D-U68-2 — No snapshot buffer, no render delay.** Forward
  extrapolation (dead reckoning) from the last update, with a
  phase-out.
- **D-U68-3 — MOTION SMOOTHING sub-section inside GRAPHICS.** Not a
  new category pill.
- **D-U68-4 — M2 visible-but-disabled, no file written.** The
  voice-processing precedent governs.
- **D-U68-5 — One capabilities key for the section**
  (`motion_interpolation`).
- **D-U68-6 — Per-setting actions, not one JSON setter.**
- **D-U68-7 — Tick takes no `now` argument.** The core owns the
  clock.
- **D-U68-8 — Own avatar never client-predicted.** Server-echo-only,
  always.
- **D-U68-9 — No extrapolation-state readout in Diagnostics.**
- **D-U68-10 — Camera smoothing is a follow-up, not in this spec.**

### Linux decisions (this chunk)

- **D-U68-L1 — Pure functions computed by the stub.** The phase
  predicates, predict, ping delay/advance, omega rotation, and
  scope-guard predicates are pure arithmetic with no session behind
  them, so the stub computes them for real — the same standing as
  `lp_mesh_lod_select_detail` / `lp_light_fade_visibility`. The
  taper curve is NOT computed anywhere: the phase predicates assert
  the boundaries only (O-U68-4).
- **D-U68-L2 — Qt 6 widgets specified, not built.** QCheckBox /
  QDoubleSpinBox control map (§8.4) + state machine (§8.5) are the
  Linux consumption spec; no Qt 6 exists on this VM, so no widget
  code is written this cycle.
- **D-U68-L3 — No per-account file in M2.** The per-account settings
  file under `~/.config/linkpoint/` is an M3 artefact (§8.1); in M2
  the five rows show shipped defaults as display values only and
  nothing is written — the voice-processing precedent (D-VPS).

## 14. Corrections (spec §14, carried)

- **K-U68-1 — The §14 entry's shooter model is wrong for SL.**
- **K-U68-2 — Survey line numbers stale** (tree moved since
  e7c58b0): `animationNow()` :2861 → :3377; `followOwnAvatar`
  :4716-4723 → :5230-5236; `agentUpdateLoop` :4736-4746 → :5238-5246.
- **K-U68-3 — "The viewer assumes dilation 1.0" forum lore is
  wrong.** The code scales the extrapolation dt by region time
  dilation (`llviewerobject.cpp:2507-2509`).
- **K-U68-4 — "InterpolationTime 3 / PhaseOut 1" as shipped do NOT
  mean taper-1/stop-3.** The shipped mapping is full-strength 3 s
  then hard stop (the swap, §3).
- **K-U68-5 — The mockup has no motion-smoothing controls
  anywhere.** The MOTION SMOOTHING sub-section is a spec addition.
- **K-U68-6 — The bridge already names the missing render
  position.** `PunctualLights.kt:354` documents the
  last-decoded-position stand-in.
- **K-U68-7 — The diagnostics label exists; the value does not.**
  `DIAGNOSTICS_TIME_DILATION` is in `StringKeys.kt` with zero
  producers in `src/` — U-63 extraction ran ahead of the SimStats
  chunk. The TIME DILATION card shows "—" until SimStats lands.
- **K-U68-8 — The design's "1–2 s" snapshot cadence is the
  constraint, not a bug to buffer around.** The fix is
  extrapolation, not more updates and not a buffer.

## 15. Live legs (follow-up, not this cycle)

- **L1 — Pure goldens vs the real `.so`.** T1–T10 + T11 boundaries
  replayed through the exported `lp_motion_*` pure functions once
  the base export lands; the stub's numbers are the expectation.
- **L2 — Session leg vs the local OpenSim.** Settings round-trip
  (`lp_motion_settings_json` echo), capabilities flip at the U-68
  milestone, setter validation against a live session, one
  `lp_motion_tick()` per rendered frame from the Filament loop,
  scope guards (T15/T17/T18/T19) against scripted traffic.
- **L3 — Qt 6 build.** Settings GRAPHICS MOTION SMOOTHING
  sub-section + per-account file round-trip in the real
  `~/.config/linkpoint/` layout, on a Qt 6 machine.
- **L4 — Packet-capture verification (G-U68-5/O-U68-5).** The
  sim-side effect of `VelocityInterpolateOn/Off` verified by
  packet capture against the local OpenSim before the toggle
  action sends the reliable message. Until then the toggle drives
  the client-side static only.
