# Analytic four-wave fallback on prim water

Mirror cycle 97, Dec 3, 2026. Android remote main
`20ed52435f506029ec9a278738b070891ccfe800` — "feat(app):
Killer Frost water prims — T turbulence on prim water"
(parent `1e424b26`, tree `5f55d3f4`, committed
2026-12-03T09:45:26Z; 5 files, +131/−5). This cycle
mirrors the analytic four-wave fallback port (water-prims
stack, finding D96-3): the C ABI consumer contract for
the `water.mat` :220–254 branch — the `uUseNormalMap == 0`
fallback the web renderer's four-wave model provides
until a normal map is fetched and bound. The trunk
commit is the SAME one cycle 96 pinned for T; no new
trunk landing this cycle.

## 1. Trunk provenance (re-verified this cycle)

Commit + all three blobs fetched via the GitHub API and
SHA-1 recomputed from the decoded content (git blob
SHA-1 over the `blob <size>\0` frame — the first attempt
this cycle hashed the raw content and mismatched; the
frame is what git hashes):

| File | Path on the trunk | Blob | Size |
|---|---|---|---|
| `water.mat` | `materials/water.mat` | `8f354694…` | 19,686 B |
| `WaterPrimRenderer.kt` | `app/src/main/kotlin/app/linkpoint/viewer/world/WaterPrimRenderer.kt` | `165842ea…` | 26,760 B |
| `WaterPrimRender.kt` | `core/src/main/kotlin/app/linkpoint/core/scene/WaterPrimRender.kt` | `4baba386…` | 24,945 B |

CI NOTE (session 314, recorded — NOT diagnosed, NOT
re-landed here): BOTH CI run #42 and Publish run #65
FAILED on `20ed5243` — no v2.0.0.65; the latest release
is still v2.0.0.64. This cycle lands the source contract
only; whether the trunk's CI failure touches the water
code is the Android loop's question, not this repo's.

## 2. The model

### The branch

`water.mat` :158 takes the normal-mapped path when
`uUseNormalMap > 0.5` and the analytic fallback
otherwise (:220, `else`). The fallback runs until the
normal map is fetched and bound — the region water runs
it too (it has no description and never sets
`uUseNormalMap`), and every prim runs it from create
until its map lands. The fallback is the web renderer's
four-wave model (`WATER_WAVES` in `sky.ts`), ported
verbatim; the `.mat` header says so (:1–7).

### The shader lines (water.mat :220–254, verbatim)

```glsl
vec4 frequency = materialParams.uFrequency;
vec4 phase = materialParams.uPhase;
vec4 amplitude = materialParams.uAmplitude;
vec2 direction[4];
direction[0] = materialParams.uDirection01.xy;
direction[1] = materialParams.uDirection01.zw;
direction[2] = materialParams.uDirection23.xy;
direction[3] = materialParams.uDirection23.zw;

float footprint = distanceToCamera * materialParams.uPixelAngle
    / max(viewDir.z, 0.1);
vec2 slope = vec2(0.0);
for (int i = 0; i < 4; i++) {
    float weight = clamp(1.0 - footprint * frequency[i] / 3.14159,
                         0.0, 1.0);
    float arg = dot(direction[i], vWorld.xy) * frequency[i]
        + materialParams.uTime * phase[i];
    slope += direction[i] * amplitude[i] * frequency[i]
        * cos(arg) * weight;
}
slope *= 1.0 + materialParams.uTurbulence;
normal = normalize(vec3(-slope * materialParams.uNormalScale, 1.0));
normalIbl = normal;
float cosV = max(dot(normal, viewDir), 0.0);
float f1 = clamp(materialParams.uFresnelOffset
    - materialParams.uFresnelScale * cosV, 0.0, 1.0);
reflectance = clamp(f1 * f1 * 4.0, 0.0, 1.0);
radianceScale = 1.0;
```

### The wave tables (WaterPrimRenderer.kt :313–318)

Set once per material instance at `create` — the same
constants `EnvironmentRenderer` sets on the region water
instance:

| Uniform | Values |
|---|---|
| `uFrequency` | (17.951958, 12.566371, 8.975979, 15.707963) |
| `uPhase` | (1.73, 0.64, 1.27, 0.9) |
| `uAmplitude` | (0.5, 0.5, 0.3, 0.4) |
| `uDirection01` | (1, 0.3, 0.4, 0.75) → dir0 (1, 0.3), dir1 (0.4, 0.75) |
| `uDirection23` | (-0.5, 0.7, 0.63, -0.3) → dir2 (-0.5, 0.7), dir3 (0.63, -0.3) |
| `uNormalScale` | 0.06 |

The direction pairs are NOT unit vectors (dir0 has length
~1.044) — pinned as the trunk sets them.

### The feed (no new session verb)

The feed rides the existing per-sync loop
(`lp_water_prim_draw_sync`):

- **Create-time:** the wave tables + `uNormalScale`
  (`WaterPrimRenderer.kt` :313–318).
- **Per sync** (`updateUniforms`, :403–404 / :424–425 /
  :431–435): `uTime` =
  `WaterPrimWind.scaledTime(timeSeconds, p.timeScale)` (S
  scales the elapsed time, so it moves the analytic phase
  too); `uPixelAngle` (passed into `sync` by the caller —
  the angle subtended by one pixel at the water, from the
  camera field of view and the viewport height);
  `uFresnelScale` / `uFresnelOffset` from the resolved
  params (the description's `fresnel` key or the EEP
  water, `WaterPrimRender.kt` :478–479 — no fixed numeric
  default on the trunk, so the fresnel helper takes them
  as inputs); `uTurbulence` (cycle 96).

The Qt/Filament side calls the sync; it never sets a
water uniform itself.

### Footprint fade

`footprint` is the ground footprint of one pixel,
stretched at grazing angles by the `/ max(viewDir.z, 0.1)`
term. A wave whose wavelength is shorter than two
footprints would alias into speckle, so each wave fades
out once it drops below that limit (weight hits 0 when
`footprint * frequency / PI >= 1`). The 0.1 floor on
`viewDir.z` is the grazing guard — a fragment exactly
edge-on (`viewDir.z = 0`) still gets a finite footprint.

Worked weights at footprint 0.175 (harness fixture):
wave 0 → 0, wave 1 → 0.3, wave 2 → 0.5, wave 3 → 0.125.

### T = 0 identity

With `uTurbulence` 0 the slope is the raw four-wave sum —
today's surface exactly. The `(1 + T)` factor is the SAME
factor cycle 96 pinned for both paths (the harness
cross-checks it: the analytic slope at T = 1 equals the
cycle-96 `lp_water_prim_turbulence_analytic_slope`
applied to the T = 0 slope).

### Fresnel order

The analytic fresnel reads the PRE-WAKE normal — `cosV` /
`f1` / `reflectance` / `radianceScale` are computed at
:247–253, BEFORE the wake is applied at :255–260. The
wake perturbs the normal the lighting uses, but NOT the
reflectance already computed from it. `radianceScale` is
the constant 1.0.

## 3. The wake exclusion (D96-3)

The wake slope from nearby displacers is accumulated
BEFORE the branch (`displacerCut`, :125–135, :148–152)
and applied AFTER both branches (:255–260):

```glsl
normal = normalize(vec3(normal.xy + wakeSlope, normal.z));
normalIbl = normalize(vec3(normalIbl.xy + wakeSlope, normalIbl.z));
```

The wake is NEVER scaled by T and NEVER scaled by the
`(1 + T)` slope factor — it is added to the already-built
normal, after the slope scale. The slope helper takes NO
wake input (its signature has no wake parameter); the
harness pins the order through a reference model of the
whole branch and shows the scaled-wake variant would
differ (W1).

## 4. The C ABI contract

`include/linkpoint_base.h`, analytic-fallback section
(after the cycle-96 T section):

- Wave-table constants `LP_WATER_PRIM_ANALYTIC_*`:
  `FREQUENCY` / `PHASE` / `AMPLITUDE` /
  `DIRECTION01` / `DIRECTION23` (static const arrays),
  `NORMAL_SCALE` 0.06, `PI` 3.14159 (the `.mat` literal),
  `FOOTPRINT_MIN_VIEW_Z` 0.1, `RADIANCE_SCALE` 1.0.
- `lp_water_prim_analytic_slope(world_xy,
  distance_to_camera, pixel_angle, view_dir_z, time,
  turbulence, slope_out)` — the :233–246 loop + footprint
  fade + `(1 + T)`, T clamped to [0, 1].
- `lp_water_prim_analytic_fresnel(normal, view_dir,
  fresnel_offset, fresnel_scale, reflectance_out)` — the
  :247–252 fresnel from the PRE-WAKE normal.
- `lp_water_prim_analytic_normal(slope, normal_scale,
  normal_out, normal_ibl_out)` — the :246–248 normal;
  `normal_ibl` IS `normal` in the analytic path.

COUNTED NAMES: +0 session verbs — the per-sync
application lives inside the already-declared
`lp_water_prim_draw_sync`. The three pure helpers are
computed for real by the stub and are NOT counted names
(cycle-57 precedent).

## 5. Qt 6 consumption (Linux parameters)

- The Filament water material instance takes the wave
  tables + `uNormalScale` once at create and the per-sync
  uniforms from the draw sync — the shell never sets a
  water uniform itself.
- `uPixelAngle` comes from the camera: field of view and
  viewport height, recomputed on resize (the window is
  resizable; a resize changes the footprint fade).
- The analytic branch is the live path from prim create
  until the normal map lands; the region water runs it
  permanently (it has no description). The shell shows no
  UI for it — the fallback is invisible when it works.
- Keyboard-first, XDG config: nothing new. The fallback
  takes no preference, no file, no key.

## 6. Harness vectors

`tools/analytic_fallback_harness.cpp`, 46 checks (C1
constants 9, S1 slope 10, F1 fresnel 6, N1 normal 5, W1
wake exclusion 4, M1 feed model 4, E1 NULL errors 8),
all computed by the stub for real and checked against an
independent double reference of the whole :220–254
branch:

- **C1** — the five wave tables + `uNormalScale` 0.06 +
  the PI literal 3.14159 + the 0.1 grazing guard +
  `radianceScale` 1.0.
- **S1** — fixture A (world (3, −2), 12.5 m, pixelAngle
  0.001, viewDir.z 0.8, time 7.3) at T = 0 and T = 1 vs
  the double reference; the cross-factor check (slope at
  T = 1 is the cycle-96 `(1 + T)` scale of the T = 0
  slope); T = 2 clamps to ×2; the footprint kill
  (footprint 0.175 → weights (0, 0.3, 0.5, 0.125),
  wave 0 out, cross-checked against a hand-rolled 3-wave
  sum); grazing (`viewDir.z` 0.05 floors to 0.1;
  `viewDir.z` 0 gives the same footprint); distance 0
  (footprint 0, all weights 1); time 0 (phase term drops
  out). Slope comparisons use tolerance 1e-3, not 1e-5:
  the phase arguments are large (tens of radians), so
  float rounding of `arg` (~3e-6 rad) times
  amplitude × frequency (~9) puts ~2.5e-5 of float noise
  into the slope — the first run failed four S1 checks
  on a 2.5e-5 diff, the code was right and the tolerance
  was wrong (cycle-96 class), so the tolerance was
  widened with the reason recorded here. A real error
  (wrong weight, dropped wave, wrong direction) moves
  the slope by ~0.1–1.0, far above 1e-3.
- **F1** — head-on 0.04, view-from-below 1.0, f1 0.6
  squares to 1.44 and clamps to 1.0, cosV 0.5 → 0.01,
  negative offset → 0, and the fresnel on the T = 1
  pre-wake normal vs the double reference.
- **N1** — slope (0.3, −0.7) at scale 0.06 vs the
  reference normal; `normalIbl` IS `normal`; length 1;
  zero slope → (0, 0, 1); scale 0 → (0, 0, 1).
- **W1** — post-wake normals at T = 1 and T = 0 vs the
  double reference; a `(1 + T)`-scaled wake would give a
  different normal (the exclusion is observable); the
  fresnel on the waked normal differs, so the fresnel
  reads the pre-wake normal.
- **M1** — the branch gate (`uUseNormalMap` 0 → analytic,
  0.5 → analytic, 1 → mapped) and the sync's T value
  (cycle-96 resolve factor 1.5 at T = 0.5).
- **E1** — NULL errors on every helper.

## 7. Traps (do not "fix" them)

- The PI literal is 3.14159 — do not "correct" it to the
  full constant; the contract pins the `.mat` text.
- The direction pairs are not unit vectors — do not
  normalise them.
- The footprint divides by `max(viewDir.z, 0.1)`, not by
  `viewDir.z` — do not drop the floor.
- The `(1 + T)` scale happens AFTER the wave loop and
  BEFORE the normal is built.
- `normalIbl` IS `normal` in the analytic path — the two
  differ only in the normal-mapped path.
- The fresnel reads the PRE-WAKE normal.
- The wake is added AFTER the slope scale and is never
  itself scaled.
- `uFresnelScale` / `uFresnelOffset` have NO fixed numeric
  default on the trunk — the helper takes them as inputs.
- The wave tables are create-time constants, not per-sync
  values.

## 8. Deliberately NOT declared

No new session verb; no `LpWaterPrimUniformFeed`
extension (the feed builder's signature is frozen by the
cycle-95 harness — the analytic inputs already ride the
sync); no Filament / engine / Texture symbol; no
`water.mat` GLSL symbol (the shader text is pinned on the
CPU side, not carried on the ABI); no wake helper
(`displacerCut` is the cycle-89 displacer chunk's domain
and the wake is a shader-side accumulation — only its
ordering rule is pinned here); no underwater /
region-water / wall symbol for the fallback (the region
water runs the same branch through the same uniforms;
the walls are `prim_blend`); no normal-map fetch symbol
(BF-WPD-8 — the fetch is what retires the fallback); no
R/D/P/C/V/Y symbol (still owed on the trunk — NOT folded
into this cycle).

## 9. Live legs

L-WPD-34–L-WPD-37 (the water-prims live legs) wait on the
base C ABI export → link real `.so` → harnesses live →
Qt 6 build proof. The analytic fallback's live leg is
part of that set: a scripted water prim with no normal
map yet, observed before and after the map lands (the
branch flip at `uUseNormalMap` 0.5), plus a grazing-angle
footprint check and a wake-near-displacer check that the
wake does not grow with T. Base follow-ups BF-WPD-7
(the feed-carrying draw sync) + BF-WPD-8 (the normal-map
texture handoff) are the base sessions' work — recorded
only.
