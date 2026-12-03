# SWO-RENDERER-KEYS-PARAMETERS.md — Killer Frost water prims: S/W/O renderer keys (Linux)

Mirror cycle 94, Dec 3, 2026. Source: Linkpoint-Android remote main
`1e424b26ef6464395488f6e66650c417434cf5bc` ("feat(app): Killer Frost
water prims — S/W/O renderer keys on prim water", single parent
`84017d51`, committed 2026-12-03T08:31:45Z; 4 files, +220/−12;
WaterPrimWindTest — "11/11" in the commit message, but the file at
`1e424b26` holds exactly 10 `@Test` methods; the discrepancy is the
trunk's, recorded in `include/linkpoint_base.h`, not reconciled here).
The full commit + all 4 blobs were verified via the GitHub API this
cycle (git blob SHA-1 recomputed from the decoded content, all MATCH;
saved in goal `hidden_files/scratch-c94/` along with the compare diff
`84017d51...1e424b26` and WaterPrim.kt at `1e424b26`).

This cycle mirrors ONLY the S/W/O DELTA on top of the cycle-92
underwater variant (`84017d51`) and the cycle-93 cubemap source (same
trunk commit — the S/W/O commit's parent). No `.mat` change on the
trunk — the shader already consumes `uTime`/`uWaveDir` — and none
here.

## 1. Model (WaterPrimWind.kt :core + WaterPrimRenderer.kt :app)

Three renderer-specific description keys (spec §3), resolved by the
pure `:core` resolver `WaterPrimWind` and applied per sync by the
renderer. The resolver is pure — no Filament, no Android — so the
app renderer just applies what it returns.

- **S (time scale, 0–4, default 1)** scales the elapsed time before
  it reaches the shader: `uTime = timeSeconds * S`. It moves EVERY
  time-driven term in water.mat at once — the normal-map scroll
  (`t = uTime * 0.5`), the analytic four-wave phase (`uTime * phase`),
  and the displacer wake ripple (`sin(... - time * 3)`). S = 0 freezes
  the water; S = 2 doubles its animation rate.
- **O (wind rotation, degrees, default 0)** rotates the prim's wave
  directions in world frame, AFTER the prim-yaw rotation that turns
  them from prim-local to world. Counterclockwise in XY viewed from
  +Z: O = 90 turns (1, 0) into (0, 1).
- **W (wind speed, 0.1–50, default 1)** scales the MAGNITUDE of the
  world-frame wave directions. In the normal-map path the scroll
  offset is `uWaveDir * t * coeff`, so a longer direction scrolls
  faster — W = 2 scrolls twice as fast. The analytic fallback keeps
  the fixed web-renderer wave tables (`uDirection01/23`), which are
  NOT the description's wave directions, so W and O move ONLY the
  normal-mapped path; S moves BOTH paths, through `uTime`.
- **Missing keys** fall back to the no-change defaults (S = 1, W = 1,
  O = 0), so a prim without them renders exactly as before. Values
  are coerced to the spec ranges in the resolver as well as in the
  parser, so the resolver is safe on raw floats.
- **Composition order is FIXED**: prim-local → prim yaw (the trunk's
  `Quat.rotate`, full quaternion — the shader scrolls on world XY, so
  only x/y survive) → wind rotation O (2D rotation matrix) → scale by
  wind speed W. Yaw-then-wind, never wind-then-yaw: local (1, 0), yaw
  90, wind 90, W 2 gives (-2, 0).

Clamps, applied in the resolver (Kotlin `coerceIn` on Float):

| Key | Default | Clamp | Notes |
|-----|---------|-------|-------|
| S   | 1       | [0, 4] | 9 → 4, -1 → 0 |
| W   | 1       | [0.1, 50] | 100 → 50, 0 → 0.1 |
| O   | 0°      | none in the resolver | 360 = identity, 180 flips, -90 turns; the PARSER normalises O to [0, 360) |

The parser (`WaterPrim.kt` at `1e424b26`, pinned here so the shell
never re-derives the ranges): `'W'` → `windSpeed.coerceIn(0.1, 50)`;
`'O'` → `windRotation` normalised `((it % 360) + 360) % 360`;
`'S'` → `timeScale.coerceIn(0, 4)`. The wave directions themselves
clamp to ±20 (`'w'`/`'v'`). All three keys are nullable Floats on
`WaterPrimSettings` and pass through `ResolvedWaterParams` unchanged
(`WaterPrimRender.kt` :486-487 at `1e424b26`) — the Linux
`LpWaterPrimParams` already carries `has_wind_speed` / `wind_speed`,
`has_wind_rotation` / `wind_rotation`, `has_time_scale` / `time_scale`,
and `lp_water_prim_resolve_params` passes them through as-is (absent
stays absent).

Per-sync application (`WaterPrimRenderer.kt` `updateUniforms`, +20/−9):
every sync, per kept prim, the renderer resolves the wind from the
prim's resolved params and its entry rotation, then sets `uTime =
WaterPrimWind.scaledTime(timeSeconds, p.timeScale)`,
`uWaveDir1 = wind.largeDirection`, `uWaveDir2 = wind.smallDirection`,
replacing the old direct sets (`uTime = timeSeconds`; `uWaveDir1/2` =
the yaw-rotated prim-local dirs via
`entry.rotation.rotate(Vec3(...))` — the `Vec3` import is gone,
`WaterPrimWind` is imported instead). The rest of `updateUniforms` is
untouched.

The C ABI has NO new session verb for this: the application lives
inside `lp_water_prim_draw_sync`, which already takes the entries
(params + rotation) and the frame (raw `time_seconds`) — the base's
sync implementation applies the resolver per entry per sync. The
harness pins the application through a harness-local reference model
of `updateUniforms`' S/W/O lines, labelled as a model, not a live
call.

## 2. Trunk test vectors (WaterPrimWindTest, 10 tests)

Recorded here as real-.so expectations; the harness checks the pure
helpers against them verbatim (tolerance 1e-5 on rotated vectors —
float trig, never exact equality):

- defaultsPassThrough: null/null/null → dirs unchanged (1, 0.3) /
  (0.4, 0.75), timeScale 1, scaledTime(10, null) = 10.
- timeScaleScalesTime: scaledTime(10, 2) = 20, (10, 0) = 0,
  (10, 4) = 40, (10, 0.5) = 5.
- timeScaleClampedToSpecRange: scaledTime(10, 9) = 40,
  scaledTime(10, -1) = 0; resolve(..., S=9) → timeScale 4.
- windRotationTurnsDirections: O=90, identity yaw → (1, 0) → (0, 1);
  (0, 1) → (-1, 0).
- windRotationFullTurnIsIdentity: O=360 → dirs unchanged
  (1, 0.3) / (0.4, 0.75).
- windRotationHalfTurnFlips: O=180 → (1, 0) → (-1, 0); (0, 1) →
  (0, -1).
- windSpeedScalesMagnitude: W=2 → (1, 0) → (2, 0), (0, 1) → (0, 2);
  W=0.5 → (0.5, 0).
- windSpeedClampedToSpecRange: W=100 → (50, 0); W=0 → (0.1, 0).
- yawThenWindComposes: local (1, 0), yaw 90, W 2, O 90 → (-2, 0) for
  both dirs.
- yawAloneStillRotates: yaw 90, no keys → (1, 0) → (0, 1); (0, 1) →
  (-1, 0).

The harness adds, beyond the trunk vectors: the clamp helpers
directly; O = -90 / 720 / 450 (the resolver does not clamp O);
present-zero vs absent (`has_*` flags decide — present W = 0 clamps
to 0.1, present S = 0 really freezes); NULL-argument errors; and the
per-sync application model (M1: missing keys reproduce today's values
exactly — `uTime` is the raw elapsed time, dirs are the yaw-rotated
prim-local dirs — checked against
`lp_water_prim_rotate_wave_direction`; S=2/W=2/O=90 gives uTime 20,
dirs (-2, 0); S=0 freezes uTime at 0 while the dirs still resolve).

## 3. Why no new session verb

The trunk applies S/W/O inline in `updateUniforms` — there is no
separate `applyWind` method to mirror. The Linux sync already owns
exactly the inputs the application needs (the entry's params +
rotation, the frame's raw elapsed time), so the contract is: the
base's `lp_water_prim_draw_sync` implementation applies the resolver
per entry per sync. A new verb would invent a seam the trunk does
not have. The pure helpers are the testable surface; the sync is the
session verb that carries them.

## 4. Qt 6 consumption (Linux parameters)

- The S/W/O values arrive in the prim's description — there is no
  Qt 6 control for them in this chunk. If a future prim inspector
  exposes them, it edits the description text and re-parses; the
  shell never holds a separate S/W/O state.
- The 3D view's per-sync uniform push is the Filament path
  (`LpWaterPrimDrawSet` + `lp_water_prim_draw_sync`); Qt 6 owns only
  the surrounding UI (resizable desktop window, keyboard-first
  Tab/Enter/Esc, XDG config under `~/.config/linkpoint/`).
- No XDG config file for S/W/O: the keys live on the prim, not in
  the shell's settings. A debug overlay (if ever added) would show
  the resolved `uTime` / `uWaveDir1` / `uWaveDir2` per selected
  water prim, read back from the sync — it does not exist yet.

## 5. Traps (do not "fix" them)

- O is NOT clamped in the resolver — only the parser normalises it.
  A resolver that clamps O to [0, 360) would still pass the trunk
  vectors but would diverge from the trunk on O = -90 (the trunk
  turns it; a clamping resolver would need the same wrap rule, not a
  clamp).
- W and O move ONLY the normal-mapped path. A prim whose normal map
  has not landed yet keeps the analytic waves, and W/O do nothing
  visible to it — S still moves it, through `uTime`.
- S = 0 freezes the water but does NOT stop the sync: uniforms still
  ride every sync, the waves just stop advancing.
- The yaw step is the FULL quaternion rotate, not a yaw-angle
  extraction: a pitched prim's wave dirs are rotated by its whole
  rotation and truncated to x/y. (A yaw-only prim is the common
  case — the finite-box plan already requires yaw-only.)
- Float trig: the trunk computes cos/sin on Float (`PI.toFloat()`);
  the stub uses cosf/sinf on `(float)` pi. O = 360 lands within 1e-6
  of the identity — the harness tolerance is 1e-5, never exact
  equality on rotated vectors.
- The old direct `uWaveDir` sets are GONE from the trunk renderer
  (the `Vec3` import went with them); the Linux
  `lp_water_prim_rotate_wave_direction` (the yaw step, cycle 87) is
  NOT superseded — the resolver calls it for the yaw leg, then
  applies wind + speed on top.
- Present-zero is not absent: a description with `W0` clamps to
  0.1, it does not fall back to 1; a description with `S0` freezes.
  The `has_*` flags on the C ABI are what distinguish them — never
  infer absence from a zero value.

## 6. What is NOT in this cycle

- No Filament material-instance / engine symbol; no water.mat GLSL
  symbol (the shader already consumes `uTime`/`uWaveDir` — no .mat
  change on the trunk, none here).
- No analytic-wave-table symbol (the fallback tables
  `uDirection01/23` are fixed web-renderer tables the shell never
  feeds — W/O deliberately do not move them).
- No displacer-wake symbol of its own (the wake ripple rides `uTime`
  through S — it is covered by `scaled_time`).
- No per-frame tick symbol beyond the sync (the sync IS the cadence).
- No Qt symbol (the S/W/O values arrive in the description).
- The remaining renderer-specific keys (R/D/P/T/C/V/Y) still pass
  through as-is — they have no consumer yet, on any shell.

## 7. Live legs (wait on the .so + Qt 6 + the Filament 3D view)

- **L-WPD-26** — S freezes: a water prim with `S0` renders frozen
  (normal-map scroll, analytic phase, wake ripple all still) while
  the region water next to it keeps moving; `S2` doubles the rate
  against a wall-clock reference.
- **L-WPD-27** — O turns: a water prim with `O90` shows its wave
  scroll turned 90° CCW from the no-key orientation at the same prim
  yaw; `O180` flips it.
- **L-WPD-28** — W speeds: a water prim with `W2` scrolls twice as
  fast as its no-key twin (same prim, same yaw); `W0.5` half as fast.
  Only on the normal-mapped path — a prim whose normal map has not
  landed shows no W/O change (S still moves it).
- **L-WPD-29** — Composition + missing keys: a yaw-90 prim with
  `W2 O90` resolves to the (-2, 0) direction against the (-2, 0)
  expectation; a prim with no S/W/O keys renders byte-identical to
  today's build (same `uTime`, same `uWaveDir1/2`).

## 8. Base follow-ups

- **BF-WPD-7** — base C ABI export for S/W/O: `lp_water_prim_wind_*`
  (the four pure helpers) + the draw sync carrying the resolver per
  entry per sync. The header stays a documented target contract
  until the export lands.
- **BF-WPD-1..BF-WPD-6 / BF-87-1 / BF-91-1 / BF-91-2** — unchanged
  from the earlier water-prims cycles; the base sessions' work.
