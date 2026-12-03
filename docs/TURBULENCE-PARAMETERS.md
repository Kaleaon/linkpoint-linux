# T Turbulence on prim water

Mirror cycle 96, Dec 3, 2026. Android remote main
`20ed52435f506029ec9a278738b070891ccfe800` — "feat(app):
Killer Frost water prims — T turbulence on prim water"
(parent `1e424b26`, tree `5f55d3f4`, committed
2026-12-03T09:45:26Z; 5 files, +131/−5). This cycle
mirrors the T landing: the C ABI consumer contract for
the description's turbulence as the `uTurbulence`
uniform, and the CPU-side reference model of what
`water.mat` does with it in both paths.

## 1. Trunk provenance (verified this cycle)

Commit + all five blobs fetched via the GitHub API and
SHA-1 recomputed from the decoded content (git blob
SHA-1, all MATCH; saved in
`hidden_files/scratch-c96/` with the trunk files at
`20ed5243`):

| File | Path on the trunk | Blob | Size |
|---|---|---|---|
| `water.mat` | `materials/water.mat` | `8f354694…` | 19,686 B (+28/−2) |
| `WaterPrimRenderer.kt` | `app/src/main/kotlin/app/linkpoint/viewer/world/WaterPrimRenderer.kt` | `165842ea…` | 26,760 B (+9/−2) |
| `WaterPrimRender.kt` | `core/src/main/kotlin/app/linkpoint/core/scene/WaterPrimRender.kt` | `4baba386…` | 24,945 B (+4/−3) |
| `WaterTurbulenceMaterialTest.kt` | `app/src/test/kotlin/app/linkpoint/viewer/world/WaterTurbulenceMaterialTest.kt` | `a87a1325…` | 4,402 B (+90, NEW) |
| `water.filamat` | `app/src/main/assets/materials/water.filamat` | `c599e419…` | 31,473 B (binary, recompiled with matc 1.81) |

CI NOTE (session 314, recorded — NOT diagnosed, NOT
re-landed here): BOTH CI run #42 and Publish run #65
FAILED on `20ed5243` — no v2.0.0.65; the latest release
is still v2.0.0.64. This cycle lands the source
contract only; whether the trunk's CI failure touches
the T code is the Android loop's question, not this
repo's.

## 2. The trunk test vectors (WaterTurbulenceMaterialTest 4/4)

The suite pins the `water.mat` contract at source
level. Transcribed here; the harness reproduces the
checkable ones, and the one that cannot be checked
from a C ABI is marked as such.

- **turbulenceUniformDeclared** — `uTurbulence` is
  declared as a float parameter
  (`{ type : float,  name : uTurbulence }`).
  Harness: the C ABI declares the matching range
  constants (`LP_WATER_PRIM_TURBULENCE_*`) and the
  resolve helper (C1/R1).
- **normalPathBoostsSmallWavesRelatively** — the wavef
  line carries `(1 + uTurbulence)` on BOTH small-wave
  weights, and the un-boosted line
  `vec3 wavef = (wave1 + wave2 * 0.4 + wave3 * 0.6) * 0.5;`
  is gone. Harness: W1 (T = 0 reproduces the
  cycle-95 combine exactly) + W2 (T = 1 against the
  independent double reference).
- **analyticPathScalesSlope** — `slope *= 1.0 +
  materialParams.uTurbulence;` is present AND before
  the analytic normal build (`scaleAt < normalAt`).
  Harness: A1 pins the factor; the ordering is a
  `.mat`-side property, recorded here, not checkable
  from the C ABI.
- **turbulenceReadInExactlyThreePlaces** — `uTurbulence`
  is read exactly three times in `water.mat`: two in
  the wavef line (one per small-wave layer) and one in
  the analytic slope, and no other consumer exists.
  TRUNK-SIDE ONLY: no C ABI symbol can count reads in
  a `.mat` this tree does not carry. The harness pins
  the three application sites instead (two weights in
  the T-aware combine + one slope scale).

## 3. The model

Spec §3 `T` (0–1, default 0): the description key
parses as a float coerced to [0, 1] (`WaterPrim.kt`
:105). It flows through `WaterPrimSettings.turbulence`
into `ResolvedWaterParams.turbulence`
(`WaterPrimRender.kt` :103, :489 — nullable, absent =
null) and the renderer sets it every sync
(`WaterPrimRenderer.kt` :431–435):
`mi.setParameter("uTurbulence", p.turbulence ?: 0f)`.

The `.mat` declares the parameter with NO explicit
default (`water.mat` :100–104) — Filament
zero-initialises material parameters, so the default
is 0, and the `.mat` comment says so: a prim without
the key, and the region water (which has no
description), render exactly as before.

The trunk choice (the `.mat` comment, :182–196): a
UNIFORM scale of `wavef` would be normalised away by
the `normalize()` below, so T boosts the small-wave
layers (littleA/littleB, the high-frequency chop)
RELATIVE to the big wave. Normal-mapped path (:197,
verbatim):

```
vec3 wavef = (wave1 + wave2 * 0.4 * (1.0 + materialParams.uTurbulence)
            + wave3 * 0.6 * (1.0 + materialParams.uTurbulence)) * 0.5;
```

At T = 0 the weights are today's 0.4/0.6 exactly; at
T = 1 the small waves count double. The surface
normal and the IBL normal both move (they derive from
`wavef`); the per-layer fresnel uses the raw layers,
so it does not move with T. Analytic fallback
(:241–246, verbatim):

```
slope *= 1.0 + materialParams.uTurbulence;
normal = normalize(vec3(-slope * materialParams.uNormalScale, 1.0));
```

Scaling the slope changes the normal's direction
(slope vs the fixed 1.0 z), so it survives the
`normalize()`. T = 0 leaves today's slope untouched.

Rejected by the trunk (recorded in the `.mat`
comment, not re-litigated here): scaling
`uNormalScaleMap` (the `n` key) — that only touches
the IBL reflection normal, duplicates `n`'s job, and
never moves the surface or the glint; and scroll
jitter on the fetch coordinates — chaotic phase,
harder to pin at source level, risks aliasing.

## 4. What moves with T (and what does not)

- MOVES: the surface normal (`normalize(wavef)`) and
  the IBL normal (`normalize(waveIbl)`, wavef-derived),
  in both paths. The reflected radiance moves with
  them: normal-path `radianceScale = max(0, fo - fs *
  dot(viewDir, normalize(wavef)))` (:218) and
  analytic-path reflectance `f1` from `cosV =
  dot(normal, viewDir)` (:249–252) both read the
  T-moved normal — that is the sense in which the
  glint moves with T.
- DOES NOT MOVE: the glint UNIFORMS themselves
  (`uRoughness` / `uReflectionLod` / `uSpecular`,
  from `WaterGlint` over `blurMultiplier`) — set from
  the same values at every T. The per-layer fresnel
  (`df3`, :207–216) uses the raw `wave1/wave2/wave3`
  and does not move with T.

## 5. The feed

NO new session verb: the per-sync application lives
inside the already-declared `lp_water_prim_draw_sync`,
which sets `uTurbulence` per kept prim per sync from
the entry's params (`p.turbulence ?: 0f`), alongside
the `LpWaterPrimUniformFeed`. The feed struct itself
is NOT extended for T — its builder signature is
frozen by the cycle-95 harness, and the T value
already rides the sync on every entry through
`LpWaterPrimParams.has_turbulence` / `turbulence`
(cycles 85/86). `LpWaterPrimTurbulence` +
`lp_water_prim_turbulence_resolve` is the per-sync
value the sync must set: absent → 0f, present → the
parsed (already [0, 1]-coerced) value. The Qt/Filament
side calls the sync; it never sets a water uniform
itself.

## 6. Exclusions

- **Region water** never sets `uTurbulence` and stays
  at the `.mat` default 0 (it has no description to
  carry a T from).
- **underwater.mat** has no wave terms and does NOT
  consume T (the underwater variant swaps the material
  instance — T rides only the `water.mat` instance).
- **Finite-box side walls** (`prim_blend`, NOT
  `water.mat`) do NOT consume T.

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

When the Qt 6 view exists, it calls
`lp_water_prim_draw_sync` with entries carrying the
description's T params; the base's sync resolves the
per-sync `uTurbulence` value per entry per sync and
sets it on the prim's material instance. The shell
never sets a water uniform itself. A CPU-side preview
(or a test) can recompute the T-aware layer
combination with
`lp_water_prim_turbulence_combine_waves` and the
analytic slope scale with
`lp_water_prim_turbulence_analytic_slope` from the
resolved value. No new preference, no new dialog —
T arrives in the prim description, like S/W/O.

## 8. Traps (do not "fix" them)

- A uniform scale of `wavef` would normalise away —
  the boost MUST be relative (small waves vs the big
  wave). Do not "simplify" the combine to a single
  `(1 + T)` on the whole field.
- The big wave (`wave1`, weight 1.0) is NEVER boosted:
  a field of big wave only is identical at every T.
- A small-wave-ONLY field does not move with T either:
  both small waves scale by the SAME (1 + T), so `wavef`
  scales uniformly and `normalize()` erases it. The
  boost is relative to the big wave — it needs a big
  wave present to be visible. (Harness W2 pins both
  halves of this.)
- The `(1 + T)` factor is the SAME in both paths — do
  not invent a second factor for the analytic slope.
- The slope scale happens AFTER the wave loop and
  BEFORE the normal is built — scaling after the
  `normalize()` would be a no-op.
- The per-layer fresnel uses the RAW layers and does
  not move with T — do not "fix" it to use `wavef`.
- The glint uniforms do not move with T — only the
  reflected radiance does, through the moved normal.
- T is parsed coerced to [0, 1] and the renderer
  takes absent as 0 — the C ABI clamp mirrors the
  parser, it is not a second opinion: a description
  value of 2.0 reaches the sync as 1.0.
- `uTurbulence` has NO explicit default in the `.mat`
  — the 0 is Filament's zero-initialisation. Do not
  "add" a default to the contract; the region water
  relies on the implicit 0.

## 9. Live legs

T live legs, waiting on the base C ABI export → link
real `.so` → Qt 6 + Filament 3D view → a live session
with scripted water prims:

- **L-WPD-34** — the per-sync `uTurbulence` value
  lands on a real material instance: absent → 0,
  present → the parsed value, every sync, per kept
  prim; region water stays at 0.
- **L-WPD-35** — the normal-mapped path visibly
  chops up as T rises (small-wave layers count
  relatively stronger; T = 1 doubles them) while a
  T = 0 prim renders exactly as before.
- **L-WPD-36** — the analytic fallback (no normal map
  bound) steepens with T through the slope scale;
  T = 0 leaves today's slope untouched.
- **L-WPD-37** — underwater and wall entities ignore
  T: the underwater variant and the finite-box walls
  render identically with T set vs unset.

## 10. Base follow-ups

- **BF-WPD-7** (cycles 94–95, still owed): the wind
  helpers + the draw sync carrying the resolver and
  the feed — now also carrying the per-sync
  `uTurbulence` value from the entry params.
- **BF-WPD-8** (cycle 95, still owed): the normal-map
  texture handoff — unchanged by T; T needs no
  texture of its own.
- The base's draw-sync implementation must set
  exactly the resolved `uTurbulence` per kept prim
  per sync (absent → 0f), alongside the
  `LpWaterPrimUniformFeed`.

## 11. Deliberately NOT declared

- No new session verb (the feed rides the
  already-declared `lp_water_prim_draw_sync`).
- No `LpWaterPrimUniformFeed` extension (its builder
  signature is frozen by the cycle-95 harness — T
  rides the sync from the entry params, not the feed).
- No Filament material-instance / engine / Texture
  symbol; no `water.mat` GLSL symbol (the shader text
  is pinned on the CPU side, not carried on the ABI).
- No underwater / region-water / wall symbol for T
  (they do not consume it — see §6).
- No R/D/P/C/V/Y symbol (still owed on the trunk —
  the remaining renderer keys are NOT folded into
  this cycle) and no normal-map fetch symbol (BF-WPD-8,
  the base sessions' work).
- No per-frame tick beyond the sync; no Qt symbol.
