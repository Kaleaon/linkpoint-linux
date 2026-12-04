# ADAPTIVE-QUALITY-PARAMETERS.md — adaptive quality, DeltaFPS (be19cf5b slice 5)

Mirror cycle 142 (Dec 4, 2026). Source: linkpoint-pc remote main
be19cf5b ("Modernization pass 2: ... adaptive quality (DeltaFPS),
...", local twin c257520, tree ac5a4e02) — PcRenderOptimization.kt
+85 lines (PcAdaptiveQualityController + the DeltaFPS comment) +
View3DPanel.kt onFpsSample hook (+3) + SelfTest.kt `runPass2Checks`
V-P2 adaptive-quality vectors + AppConfig.kt
adaptiveQualityEnabled (+4) + Main.kt arm/apply wiring, mirrored
to Linux parameters. ONLY slice 5 of that 13-file bundle: O7-a
slice 1 (cycle 138), chat modernisation (cycle 139), inventory
favourites (cycle 140) and minimap rings/wedge (cycle 141) are NOT
in this document; font scaling (slice 6) and the O4 panels
(slice 7) are queued. The slice was pinned against the PC diff
itself (read from the local twin c257520); the Windows leg's
authoritative slice spec was not in hand for this cycle — if it
disagrees with the diff on any value, the diff wins and this
document is corrected to match it.

## §1 — What slice 5 is

The official viewer's DeltaFPS work and Cool VL's low-VRAM
engineering share one idea: when the frame rate stays low,
quality steps DOWN on its own; when headroom returns, it steps
back UP — but never above the level the user chose. The PC
controller is that decision, pure: it consumes FPS samples (the
3D view already computes them, ~2/sec) and the user's ceiling
preset level, and emits a target level only when the evidence is
sustained (hysteresis + cooldown, so a single busy frame or a
teleport spike never flaps the settings).

Texture/VRAM discipline is the preset ladder itself: every step
down lowers draw distance, object budget and LOD together (the
cycle-116 snapshots), which is what bounds texture working set
in the bridge's GL renderer. There is NO separate VRAM counter
in the bridge — none is invented here, and no C-ABI symbol in
this section counts VRAM.

The feature is OFF by default: `adaptiveQualityEnabled` defaults
to false, so the user's preset is never changed silently until
they opt in (AppConfig.kt comment, verbatim in spirit).

## §2 — The model (pinned values)

| Item | Value | Source |
|---|---|---|
| LOW_FPS | 24 | PC `PcAdaptiveQualityController.LOW_FPS` |
| HIGH_FPS | 55 | PC `HIGH_FPS` |
| LOW_SAMPLES_TO_DROP | 6 | PC `LOW_SAMPLES_TO_DROP` |
| HIGH_SAMPLES_TO_RESTORE | 20 | PC `HIGH_SAMPLES_TO_RESTORE` |
| COOLDOWN_SAMPLES | 10 | PC `COOLDOWN_SAMPLES` |
| MIN_LEVEL | 0 | PC `MIN_LEVEL` |
| MAX_LEVEL | 6 | PC ladder (7 presets, levels 0..6) |
| RECOMMENDED level | 2 (Mid) | PC `PcGraphicsPreset.RECOMMENDED = MID` |
| FPS sample window | >= 500 ms (~2/sec) | PC `View3DPanel` (`now - fpsStamp >= 500`) |
| FPS formula | `frames * 1000 / max(1, elapsed_ms)` | PC `View3DPanel` (integer division) |
| Enable key | `adaptive_quality_enabled` | PC `AppConfig.toProperties/fromProperties` |
| Enable default | false (OFF) | PC `AppConfig.adaptiveQualityEnabled = false` |

The preset ladder (PC `PcGraphicsPreset`, levels 0..6):

| Level | Key | Label | Draw distance | Max drawn objects | LOD factor |
|---|---|---|---|---|---|
| 0 | `low` | Low | 64 m | 500 | 0.75 |
| 1 | `low_mid` | Low-Mid | 96 m | 750 | 1.00 |
| 2 | `mid` | Mid | 128 m | 1000 | 1.25 |
| 3 | `mid_high` | Mid-High | 160 m | 1300 | 1.50 |
| 4 | `high` | High | 224 m | 1600 | 2.00 |
| 5 | `high_ultra` | High+ | 320 m | 2000 | 2.50 |
| 6 | `ultra` | Ultra | 512 m | 2500 | 4.00 |

`byLevel` coerces out-of-range levels into [0, 6]; `byKey` is
case-insensitive and falls back to RECOMMENDED for an unknown
key. The C-ABI `lp_adaptive_quality_preset` mirrors `byLevel`
(out-of-range returns 0, never a clamped preset);
`lp_adaptive_quality_preset_by_key` mirrors `byKey` exactly,
including the RECOMMENDED fallback.

Controller state machine (PC `evaluate`, verbatim):

1. `fps <= 0` → null decision, reason `"no sample"`. NO counter
   moves — not even samples-since-change.
2. Otherwise `samplesSinceChange++`, then exactly one counter
   moves: `fps < 24` grows `lowSamples` and clears
   `highSamples`; `fps > 55` grows `highSamples` and clears
   `lowSamples`; the middle band `24..55` (inclusive) clears
   BOTH counters.
3. While `samplesSinceChange < 10` → null decision, reason
   `"cooldown"`.
4. `lowSamples >= 6` and `currentLevel > 0` → level drops one,
   reason `"sustained low fps (<fps>)"`, `lowSamples = 0`,
   `samplesSinceChange = 0`.
5. `highSamples >= 20` and `currentLevel < ceilingLevel` →
   level rises one, reason `"sustained headroom (<fps>)"`,
   `highSamples = 0`, `samplesSinceChange = 0`.
6. Otherwise → null decision, reason `"holding"`.

`onUserPreset(level)`: a manual preset pick re-pins ceiling AND
current to the level, clears both counters, and re-arms
`samplesSinceChange` to 10 — a manual pick is never followed by
an immediate adaptive step. Levels are coerced into [0, 6]
(the PC passes a `byLevel` result, already in range; the
coercion is the C-ABI's guard for raw callers).

Timing consequences (hand-traced from the PC code — the
harness pins them, do not "fix" them):

- Counters keep growing DURING the cooldown, so after a drop
  the next eligible sample drops again at once: from ceiling 3,
  60 samples at 10 fps drop at samples 6, 16 and 26 (NOT
  6/21/36 — that spacing wrongly assumes the low counter
  resets during cooldown).
- From level 2 under a ceiling of 4, 80 samples at 60 fps
  restore at samples 20 and 40 (NOT 20/49 — same reason).
- A middle-band sample resets BOTH counters, so 5 low + 1
  middle + 5 low is no drop; the 6th consecutive low drops.
- The first sample after construction is eligible
  (`samplesSinceChange` starts at 10), so the first drop
  needs only 6 low samples.

Ceiling source (PC `Main.armAdaptiveQuality`): the currently
matched preset level for the stored render snapshot, or
RECOMMENDED (MID, level 2) when the stored snapshot is custom
(no preset matches). The controller is re-armed only when the
ceiling changes. Applying a step rewrites the stored preset,
which would raise the ceiling — the shell re-pins the
controller's current level to the level it chose (the
controller tracks current/ceiling itself). On the PC the manual
preset path also calls `onUserPreset(preset.level)`.

## §3 — Qt 6 consumption (Linux parameters)

- The Settings GRAPHICS section carries the "Adaptive quality"
  checkbox, label per PC Main.kt: "Adaptive quality (auto-lower
  preset on sustained low FPS, restore on headroom)". The
  checkbox is shell-side Qt state; the C ABI carries only the
  key (`adaptive_quality_enabled`) and its default (OFF).
- The stored key lives in the XDG config properties file
  (`~/.config/linkpoint/`, the same properties file the other
  AppConfig keys use). Parse is `== "true"` — a missing or
  unknown value fails open to OFF, like the other AppConfig
  booleans. No new config file is introduced.
- The FPS sampler is the Filament 3D view's frame counter:
  count frames since the last stamp; every >= 500 ms compute
  `frames * 1000 / max(1, elapsed_ms)` and feed the result to
  `lp_adaptive_quality_evaluate`. The sampler stays UNWIRED
  until the Filament 3D view exists — the controller takes fps
  as an input; no symbol here invents a frame rate, and the
  shell must never feed a guessed number.
- When the controller emits a target level, the shell applies
  the preset snapshot for that level through the existing
  render-settings path (the same path a manual preset pick
  uses), then re-pins the controller's current level to the
  level it chose. The controller itself holds no file and
  writes no config: quality persistence is the existing
  render-snapshot store (the applied preset snapshot is what
  gets written).
- The decision reason string (`"sustained low fps (10)"`,
  `"sustained headroom (60)"`, `"cooldown"`, `"holding"`,
  `"no sample"`) is the status-line / log text, in the PC's
  exact wording (Main.kt formats it as
  `"Adaptive quality: <label> (<reason>)"`).
- Resizable desktop window, keyboard-first Tab/Enter/Esc,
  XDG config — the standard Linux parameters. Per-install
  device id: none — adaptive quality is per-account config,
  not per-device.

## §4 — Test vectors (harness V-AQ-1..V-AQ-13)

All vectors are in `tools/adaptive_quality_harness.cpp`
(78 checks); the pure helpers and the controller are computed
for real by the stub.

- V-AQ-1 (PC SelfTest golden 1): ceiling 3, 60 samples at
  10 fps → 3 drops, at samples 6/16/26, ends at level 0.
- V-AQ-2 (PC SelfTest golden 2): ceiling 4 driven to level 2
  by the low phase, then 80 samples at 60 fps → exactly 2
  restores, at samples 20/40, ends at the ceiling 4; a manual
  preset re-pins ceiling+current to 1; `evaluate(0)` on a
  fresh ceiling-2 controller is a null decision.
- V-AQ-3: fps 24 and 55 are middle band ("holding"); fps -5
  is "no sample" and moves no counter.
- V-AQ-4: after a drop, the next 9 low samples are all
  "cooldown"; the 10th drops again.
- V-AQ-5: ceiling 0 never drops; ceiling 6 at level 6 never
  restores; already at the ceiling never restores.
- V-AQ-6: a middle-band sample resets both counters (5 low +
  1 middle + 5 low = no drop; the 6th consecutive low drops;
  same shape on the high side, 19 + 1 + 19 + 1).
- V-AQ-7: the full 7-preset ladder, exact values; out-of-range
  levels return 0; NULL out returns -1; `by_key` is
  case-insensitive ("ULTRA" → 6, "Low_Mid" → 1); an unknown key
  falls back to RECOMMENDED (level 2).
- V-AQ-8: the sampler rule — (30, 500 ms) → 60; (0, 500) → 0;
  (15, 500) → 30; (10, 0 ms) → 10000 (elapsed coerced to 1);
  (5, 250) → 20; (120, 1000) → 120; negative inputs → -1.
- V-AQ-9: create coerces the ceiling (99 → 6, -2 → 0);
  NULL-controller / NULL-out calls are LP_INVALID_ARGUMENT;
  `destroy(NULL)` is a safe no-op.
- V-AQ-10: `on_user_preset` clears counters and re-arms (5 low
  before + 5 low after = no drop; the 6th drops); it coerces
  (99 → 6, -1 → 0).
- V-AQ-11: the enable flag defaults OFF; the key string is
  `adaptive_quality_enabled`; all constants pinned.
- V-AQ-12: the reason strings verbatim ("sustained low fps
  (10)", "sustained headroom (60)", "holding" after the
  cooldown drains, "no sample").
- V-AQ-13: end to end at the RECOMMENDED ceiling — 60 samples
  at 10 fps step down to LOW (64 m / 500 / 0.75); 80 samples
  at 60 fps restore to MID (128 m / 1000 / 1.25).

## §5 — Traps, gaps and open items

- K-AQ-1 (stub arithmetic, flagged not silently changed):
  the PC computes fps as Kotlin Int arithmetic (`frames * 1000
  / elapsed`, 32-bit, would wrap past ~2.1M frames in a 500 ms
  window); the stub computes in 64-bit and clamps to
  INT32_MAX, so the value never wraps. No real sampler can
  produce that many frames; the observable values are
  identical.
- The drop/restore sample numbers (6/16/26, 20/40) are the
  hand-traced consequence of counters growing during the
  cooldown. Any re-implementation that resets the counters
  on a change (instead of only the counter that fired) or
  that blocks counter growth during cooldown will produce
  different numbers and is WRONG against the PC.
- `evaluate(0)` returns BEFORE incrementing
  samples-since-change: a no-sample frame does not consume
  cooldown either.
- There is no VRAM counter, no dynamic-resolution symbol and
  no battery-saver symbol in this section — those are
  separate features that share the AppConfig file, not this
  slice. Do not fold them in.
- The Windows leg's authoritative slice spec was not in hand
  for this cycle; the slice is pinned against the PC diff
  itself. If the Windows spec disagrees on any value, the
  diff wins and this document, the header and the harness are
  corrected together.
- G-AQ-L1: the Qt 6 Settings GRAPHICS checkbox widget is
  specified, not built (no Qt 6 on this VM).
- G-AQ-L2: the Filament 3D view frame counter (the FPS
  sampler source) does not exist yet; the sampler stays
  unwired until it does.
- G-AQ-L3: the ceiling source (`matchingPresetForBridge` /
  RECOMMENDED fallback for a custom snapshot) is a shell
  rule, not a C-ABI symbol — the shell computes the ceiling
  and passes it to `lp_adaptive_quality_create`.

## §6 — Live legs (wait on the .so + Qt 6 + a live session)

- L-AQ-1: enable the checkbox, run a busy scene on the local
  OpenSim, watch the applied preset step down one level at a
  time (status line shows "Adaptive quality: <label>
  (sustained low fps (<fps>))") and never below Low.
- L-AQ-2: return to an empty scene, watch the preset restore
  toward the user's ceiling one level at a time and never
  above it.
- L-AQ-3: a manual preset pick mid-flight re-pins ceiling +
  current and the next adaptive step waits out the re-armed
  cooldown.
- L-AQ-4: disable the checkbox (or restart with the key
  absent) — the stored preset is never changed; the key
  round-trips `false` through the XDG properties file.

## §7 — What was deliberately NOT declared

- No VRAM-counter symbol (the PC has none).
- No apply-preset-snapshot verb (the shell applies the
  snapshot through the existing render-settings path).
- No dynamic-resolution / battery-saver symbol (separate
  features, same AppConfig file, not this slice).
- No per-frame render-scale symbol.
- No Qt widget symbol, no telemetry / logging symbol (the
  reason string IS the status-line/log text).
- No `matchingPresetForBridge` / ceiling-source symbol (the
  shell computes the ceiling; G-AQ-L3).
- No FPS-sampler symbol beyond the pure
  `lp_adaptive_quality_fps_from_frames` rule (the sampler
  itself is the Filament view's frame counter; G-AQ-L2).
