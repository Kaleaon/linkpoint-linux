# Y Dynamic waves on prim water

Mirror cycle 105, Dec 3, 2026. Android remote main
`e32ae6d3f62bfdd0ce5875e7cf920284583fb8de` — "feat(app):
Killer Frost water prims — Y dynamic waves freeze the
wave field" (parent `3b0b7c70`, tree `7984769a`,
committed 2026-12-03T15:22:38Z; 7 files, +167/−10).
This cycle mirrors the Y landing: the C ABI consumer
contract for the description's dynamic-waves toggle as
the `uDynamicWaves` uniform, and the CPU-side reference
model of what `water.mat` does with it in both paths.

## 1. Trunk provenance (verified this cycle)

Commit + all six text blobs fetched via the GitHub API
and SHA-1 recomputed from the decoded content (git blob
SHA-1, all MATCH; saved in
`hidden_files/scratch-c105/` with the trunk files at
`e32ae6d3`):

| File | Path on the trunk | Blob | Size |
|---|---|---|---|
| `water.mat` | `materials/water.mat` | `781e1434…` | 21,397 B (+26/−3) |
| `WaterPrimRenderer.kt` | `app/src/main/kotlin/app/linkpoint/viewer/world/WaterPrimRenderer.kt` | `275644ab…` | 27,386 B (+11/−2) |
| `WaterPrimRender.kt` | `core/src/main/kotlin/app/linkpoint/core/scene/WaterPrimRender.kt` | `34a5df4e…` | 25,769 B (+5/−3) |
| `WaterPrim.kt` | `core/src/main/kotlin/app/linkpoint/core/scene/WaterPrim.kt` | `8dac669a…` | 13,497 B |
| `EnvironmentRenderer.kt` | `app/src/main/kotlin/app/linkpoint/viewer/world/EnvironmentRenderer.kt` | `cff4f24a…` | 45,733 B (+8/−0) |
| `WaterDynamicWavesMaterialTest.kt` | `app/src/test/kotlin/app/linkpoint/viewer/world/WaterDynamicWavesMaterialTest.kt` | `7ef32320…` | 5,558 B (+111, NEW) |
| `water.filamat` | `app/src/main/assets/materials/water.filamat` | `f074eb6d…` | 31,591 B (binary, recompiled with matc 1.81) |

CI NOTE: the brief records CI run #45 + Publish run #68
green — v2.0.0.68 LIVE. No CI failure to record this
cycle (contrast cycle 96's #42/#65 failure).

## 2. The trunk test vectors (WaterDynamicWavesMaterialTest 5/5)

The suite pins the `water.mat` contract at source
level. Transcribed here; the harness reproduces the
checkable ones, and the one that cannot be checked
from a C ABI is marked as such.

- **dynamicWavesUniformDeclared** — `uDynamicWaves`
  is declared as a float parameter with default 1.0
  (`{ type : float,  name : uDynamicWaves, default : 1.0 }`).
  Harness: the C ABI declares the matching constants
  (`LP_WATER_PRIM_DYNAMIC_WAVES_*`) and the resolve
  helper (D1/R1).
- **regionWaterSetsDynamicWavesOne** — the region-water
  instance sets `uDynamicWaves` 1f at creation
  (`waterMi.setParameter("uDynamicWaves", 1f)`).
  Harness: F1 checks the pinned constant through
  `lp_water_prim_region_water_dynamic_waves()`.
- **normalPathGatesWaveTime** — the scroll-time line is
  the gated one
  (`float t = materialParams.uTime * 0.5 *
  materialParams.uDynamicWaves;`) and the un-gated line
  (`float t = materialParams.uTime * 0.5;`) is gone.
  Harness: W1 pins the gate formula and the frozen
  snapshot (scroll offsets at gate 0 equal the t = 0
  terms).
- **analyticPathGatesPhase** — the phase line is the
  gated one
  (`float arg = dot(direction[i], vWorld.xy) *
  frequency[i] + materialParams.uTime *
  materialParams.uDynamicWaves * phase[i];`) and the
  un-gated line is gone. Harness: A1 pins the phase
  term against the trunk wave tables.
- **dynamicWavesReadInExactlyTwoPlacesAndWakeNotGated**
  — `uDynamicWaves` is read exactly twice in
  `water.mat` (wave time + phase) and no wake call
  passes the gated value (the wake call sites still
  pass raw `uTime`). TRUNK-SIDE ONLY: no C ABI symbol
  can count reads in a `.mat` this tree does not
  carry. The harness pins the two application sites
  instead (the wave-time helper + the phase-term
  helper) and the wake-phase model (K1).

`WaterNormalMapTest` was also updated (+6/−2) to pin
the gated `t` line; its old assertion broke CI the
same way run 12's wavef assertion did. That update is
trunk-side test maintenance, not a new contract, and
is recorded here, not re-landed.

## 3. The model

Spec §3 `Y` (0/1, default 1): the description key
parses as a 0/1 boolean (`WaterPrim.kt` :109:
`'Y' -> parseBool01(value)?.let { s = s.copy(dynamicWaves = it) }`);
it flows through `WaterPrimSettings.dynamicWaves` into
`ResolvedWaterParams.dynamicWaves`
(`WaterPrimRender.kt` :113, :504 — a nullable
`Boolean?`, absent = null) and the renderer sets it
every sync (`WaterPrimRenderer.kt` :444):
`mi.setParameter("uDynamicWaves", if (p.dynamicWaves == false) 0f else 1f)`.
Absent is 1 — today's animated surface. Only an
explicit `false` freezes. The C ABI already carries
the key in `LpWaterPrimSettings` /
`LpWaterPrimParams` (`has_dynamic_waves` /
`dynamic_waves`, cycles 85/86); this section adds the
uniform-value contract + the two gate formulas, not a
second copy of the key.

The `.mat` (`water.mat` at `e32ae6d3`): the parameter
is declared float with an explicit default 1.0 (:109).
The trunk choice (the `.mat` comment, :177-186): the
spec gives the key but no formula. Y = 0 freezes the
wave field — the surface holds a static snapshot of
the wave pattern (the spatial terms still vary across
the surface, only the phase stops). The normal-mapped
path gates the scroll time (:189, verbatim):
`float t = materialParams.uTime * 0.5 * materialParams.uDynamicWaves;`
The analytic fallback gates the phase term (:261,
verbatim):
`float arg = dot(direction[i], vWorld.xy) * frequency[i] + materialParams.uTime * materialParams.uDynamicWaves * phase[i];`
At Y = 0 the scroll time is 0 and the phase term is
0, so both paths sit at their t = 0 shape. The
glint/fresnel freeze with the normal for free — they
derive from the same normal, so no gate of their own.
Rejected by the trunk (recorded in the `.mat`
comment): dropping the waves entirely at Y = 0 (a
flat normal) — the key reads as a motion toggle, and
a frozen pattern still reads as water; and gating the
glint/fresnel — they freeze with the normal already.

The CPU-side reference model (computed for real by
the stub, checked by the harness):

- `lp_water_prim_dynamic_waves_resolve(has, value)`:
  absent → 1.0f, present 0 → 0.0f, present 1 → 1.0f
  (the `== false` line, verbatim in intent).
- `lp_water_prim_dynamic_waves_wave_time(u_time, gate)`:
  `t = u_time * 0.5 * gate` (the :189 line).
- `lp_water_prim_dynamic_waves_analytic_phase(u_time, phase, gate)`:
  `term = u_time * gate * phase` (the phase term of
  the :261 line; the caller adds it to
  `dot(direction[i], vWorld.xy) * frequency[i]`).
- `lp_water_prim_region_water_dynamic_waves()`:
  always 1.0f (the region-water pin, below).

Y = 0 IDENTITY (frozen, not flat): at gate 0 the
scroll offsets equal the t = 0 position-only terms
(`bigWave = vWorld.xy * (0.04, 0.04)` etc.) and the
analytic `arg` equals `dot * frequency` alone — the
pattern is fully present, only its motion stops. The
harness pins this by comparing gate-0 offsets against
the t = 0 reference at two different uTimes (W1) and
by checking the frozen offsets still vary across the
surface (two positions differ at t = 0).

## 4. What moves with Y (and what does not)

The wave phase moves — in both paths. The surface
normal moves with it (the normal-mapped path's
`wavef` is built from the scrolled samples; the
analytic path's slope is built from the gated `arg`),
and the IBL normal, the glint and the fresnel move
with the normal for free, because they derive from
it. The glint UNIFORMS themselves (`uRoughness` /
`uReflectionLod` / `uSpecular`, from WaterGlint over
`blurMultiplier`) do NOT move with Y; they are set
from the same values at every Y — same standing as
for T (cycle 96).

What does NOT move with Y: the displacer wake. It
reads raw `uTime` — `displacerCut` takes `time` and
the four call sites pass `materialParams.uTime`
(:154-156), and the wake phase is
`sin(sd * 6.0 - time * 3.0)` (:137) — so a wake keeps
rippling against a frozen surface. The harness pins
this split with a wake-phase model: at gate 0 the
wake phase moves with uTime (`sin(3)` vs `sin(0)`)
while the wave time stays 0 (K1). S still scales
`uTime` itself (WaterPrimWind, cycle 94), so S = 0
freezes everything including the wake while Y = 0
freezes only the waves — the harness pins that split
too (wake phase identical at S = 0 for uTime 1 and 5,
moving at S = 1).

## 5. The feed

There is NO new session verb for Y — the per-sync
application lives inside the already-declared
`lp_water_prim_draw_sync`, which sets `uDynamicWaves`
per kept prim per sync from the entry's params (`if
(p.dynamicWaves == false) 0f else 1f`), alongside the
`LpWaterPrimUniformFeed`. The feed struct itself is
NOT extended for Y: its builder signature is frozen
by the cycle-95 harness, and the Y value already
rides the sync on every entry through
`LpWaterPrimParams.has_dynamic_waves` /
`dynamic_waves`. `lp_water_prim_dynamic_waves_resolve`
is the per-sync value the sync must set: absent → 1f,
present 0 → 0f, present 1 → 1f. The Qt/Filament side
calls the sync; it never sets a water uniform itself.

The region water is pinned to 1: it has no
description, so it is always animated — its instance
sets `uDynamicWaves` 1 at creation
(`EnvironmentRenderer.kt` :181-186). The `.mat`
default is 1.0 as well, but matc's reflection output
does not expose parameter defaults, so the region
instance does not rely on it — the explicit set is
the contract, and
`lp_water_prim_region_water_dynamic_waves()` pins the
value 1.0f on this side.

## 6. Exclusions

- The region water never takes a description value
  and stays at the explicit 1 (it has no description
  to carry a Y from).
- `underwater.mat` has no wave terms and does NOT
  consume Y (the underwater variant swaps the
  material instance — Y rides only the `water.mat`
  instance).
- The finite-box side walls (`prim_blend`, NOT
  `water.mat`) do NOT consume Y either.

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

- The Qt/Filament side never sets `uDynamicWaves`
  itself: it calls `lp_water_prim_draw_sync`, which
  sets the uniform per kept prim per sync from the
  entry params. The region water's 1 is set once at
  creation by the same code path that creates the
  region-water material instance (the Linux analogue
  of `EnvironmentRenderer.kt` :186).
- Linux parameters: resizable desktop window,
  keyboard-first Tab/Enter/Esc, XDG config
  (`~/.config/linkpoint/`). The Y key needs no UI of
  its own — it is a description key, read from the
  prim, not a preference. If a future water-prim
  inspector shows the resolved params, it shows the
  resolved `uDynamicWaves` value (0/1) as read-only
  state, never as an editable field: the description
  is the source of truth.
- A frozen prim (Y = 0) is still water: the inspector
  must not render it as flat/errored, and the
  status-bar water diagnostics (if any) report the
  frozen state as `dynamic waves: off`, not as a
  failure.

## 8. Traps (do not "fix" them)

- Y = 0 freezes the PHASE, not the pattern — the
  surface keeps its spatial variation (a static
  snapshot), it is never flattened to a flat normal.
- Absent Y is 1 (animated), NOT 0 — the `.mat`
  default is 1.0 and the renderer line reads
  `== false -> 0 else 1`, so only an explicit false
  freezes. Do not "simplify" the resolve to
  `has ? value : 0`.
- The gate multiplies the TIME (`uTime * 0.5 * gate`
  / `uTime * gate * phase`), never the normal or the
  wave amplitude — gating the normal would flatten
  the pattern, which the trunk rejected.
- The wake is NOT gated — do not "fix" the wake call
  sites to pass the gated time; a frozen surface with
  a live wake is the specified behaviour.
- S = 0 and Y = 0 are different freezes: S scales
  `uTime` itself (wake included), Y gates only the
  wave terms. Do not merge them into one helper.
- The region water sets `uDynamicWaves` 1 EXPLICITLY
  at creation — do not rely on the `.mat` default,
  which matc's reflection output cannot confirm.
- Y is parsed as a 0/1 boolean (`parseBool01`), not a
  float — a description value of "2" or "0.5" is
  rejected by the parser, never coerced; the stub
  already mirrors this (exactly one char, '0'/'1').
- `underwater.mat` does not consume Y — do not wire
  the gate into the underwater variant.
- matc does NOT resolve `//!include` — the include
  must be expanded against `materials/include/` first
  (the same expansion `scripts/build-materials.mjs`
  performs); compiling `water.mat` directly fails on
  the undeclared `toneMapSky`. Recorded here because
  the next person to recompile the material will hit
  it; it is not a Linux-side defect.

## 9. Live legs

- L-DW-1: a scripted water prim with `Y0` in its
  description, vs the local OpenSim: the prim's
  `uDynamicWaves` resolves 0, its wave time stays 0
  across syncs at growing uTime, and its scroll
  offsets equal the t = 0 terms.
- L-DW-2: the same prim with `Y1` (and with no Y
  key): `uDynamicWaves` resolves 1, wave time tracks
  `uTime * 0.5`.
- L-DW-3: a `Y0` prim with a displacer wake: the wake
  keeps animating (wake phase moves with uTime) while
  the wave field stays frozen.
- L-DW-4: S = 0 on a `Y1` prim: everything freezes,
  wake included — the Y-vs-S split, live.
- L-DW-5: the region water: `uDynamicWaves` is 1 at
  creation and stays 1 with no description.
- L-DW-6: a `Y2` description: the key is rejected,
  the prim animates (absent → 1).
All wait on the base `.so` link (+ Qt 6 + the
Filament 3D view + a live session with scripted
water prims).

## 10. Base follow-ups

- BF-DW-1: the base C ABI export landing (the
  standing follow-up for every cycle) — until it
  lands, `lp_water_prim_draw_sync` stays
  `LP_NOT_LINKED` and L-DW-1–L-DW-6 wait.
- No Y-specific base work is owed: the key already
  parses in the base (`WaterPrim.kt` :109) and flows
  through `ResolvedWaterParams` (`WaterPrimRender.kt`
  :113, :504); only the export is missing.

## 11. Deliberately NOT declared

- No new session verb (the per-sync application
  lives inside `lp_water_prim_draw_sync`).
- No Filament material-instance / engine / Texture
  symbol (the renderer owns those).
- No `water.mat` GLSL symbol (the shader text is
  pinned on the CPU side through the helpers).
- No `LpWaterPrimUniformFeed` extension (the feed
  builder's signature is frozen by the cycle-95
  harness).
- No underwater / wall symbol for Y (they do not
  consume it).
- No per-frame tick symbol beyond the sync (the sync
  IS the cadence).
- No Qt symbol (Qt 6 owns only the surrounding UI).
