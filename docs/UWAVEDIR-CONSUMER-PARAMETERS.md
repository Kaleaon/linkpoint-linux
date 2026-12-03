# W/O Consumer — lit-program uWaveDir uniforms + normal-map scroll

Mirror cycle 95, Dec 3, 2026. Android remote main
`1e424b26ef6464395488f6e66650c417434cf5bc` — the SAME trunk
commit cycle 94 mirrored (S/W/O renderer keys). This cycle
mirrors the CONSUMER half of that landing: the C ABI symbols
the Qt/Filament side uses to feed the resolved uWaveDir +
S-scaled uTime into the material, and the CPU-side reference
model of what `water.mat` does with them. No new trunk commit
this cycle — the trunk side of C94-1 is `1e424b26`.

## 1. Trunk provenance (verified this cycle)

All four blobs fetched via the GitHub API and SHA-1
recomputed from the decoded content (git blob SHA-1, all
MATCH; saved in
`hidden_files/scratch-c95/` with the trunk files at
`1e424b26`):

| File | Path on the trunk | Blob | Size |
|---|---|---|---|
| `water.mat` | `materials/water.mat` | `293ad0ba…` | 17,743 B — UNCHANGED in `1e424b26` |
| `WaterPrimRenderer.kt` | `app/src/main/kotlin/app/linkpoint/viewer/world/WaterPrimRenderer.kt` | `f2664418…` | 26,296 B |
| `WaterPrimWind.kt` | `core/src/main/kotlin/app/linkpoint/core/scene/WaterPrimWind.kt` | `53acbf22…` | 4,153 B |
| `WaterPrimWindTest.kt` | `core/src/test/kotlin/app/linkpoint/core/WaterPrimWindTest.kt` | `52510f2c…` | 4,616 B — exactly 10 `@Test` methods |

The commit message's "11/11" is the trunk's count, not
reconciled here (see the S/W/O section in
`include/linkpoint_base.h`). The `.mat` already consumed
`uTime`/`uWaveDir` on the normal-map scroll path before
`1e424b26`; the S/W/O commit only changed which values the
renderer feeds it.

## 2. The consumer model

Every sync, per kept prim, `WaterPrimRenderer.updateUniforms`
(`1e424b26` :382–470) resolves the wind from the prim's
resolved params and its entry rotation, then sets on the
prim's material instance:

```
uTime          = WaterPrimWind.scaledTime(timeSeconds, p.timeScale)
uWaveDir1      = wind.largeDirection (x, y)
uWaveDir2      = wind.smallDirection (x, y)
uPixelAngle    = pixelAngle
uWaterHeight   = plan.waterLevel
uNormalScaleMap = p.waveletNormalScale
uWaterBlend    = 0f            (always — one map in both slots)
uUseNormalMap  = 1f while a normal map is bound, 0f otherwise
```

The C ABI carries this as `LpWaterPrimUniformFeed` +
`lp_water_prim_build_uniform_feed` (pure — the stub computes
it for real). The feed is the contract the base's
`lp_water_prim_draw_sync` implementation must satisfy for
every kept prim, every sync. There is NO new session verb
for the feed: the application lives inside the
already-declared `lp_water_prim_draw_sync`, which already
takes the entries (params + rotation) and the frame (raw
`time_seconds`). The Qt/Filament side calls the sync; it
never sets a water uniform itself. COUNTED NAMES: +0 session
verbs. The three pure helpers are NOT counted names
(cycle-57 precedent).

## 3. The normal-map scroll computation (water.mat :153–183)

The normal-map path is gated on `uUseNormalMap > 0.5`.
Three scrolling coordinate sets, six fetches, each layer
mixed current/next by `uWaterBlend`, combined
`(wave1 + wave2*0.4 + wave3*0.6)*0.5`:

```
t        = uTime * 0.5
bigWave  = vWorld.xy * (0.04, 0.04) + uWaveDir1 * t * 0.055
littleA  = vWorld.xy * (0.45, 0.9)  + uWaveDir2 * t * 0.13
littleB  = vWorld.xy * (0.1, 0.2)   + uWaveDir1 * t * 0.1
wavef    = (wave1 + wave2*0.4 + wave3*0.6) * 0.5
normal   = normalize(wavef)                          // UNSCALED field
waveIbl  = wavef * uNormalScaleMap; waveIbl.z *= 2.0
normalIbl = normalize(waveIbl)
```

Coefficients pinned as `LP_WATER_PRIM_SCROLL_*` constants
in `include/linkpoint_base.h` — transcribed verbatim from
the `.mat`, never re-derived — and computed by
`lp_water_prim_normal_scroll` (pure, stub computes for
real) and `lp_water_prim_combine_waves` (pure, stub
computes for real). Worked check (harness S1): world
(10, 20), dirs (1, 0.3) / (0.4, 0.75), `uTime` 10 → t = 5 →
bigWave (0.675, 0.8825), littleA (4.76, 18.4875), littleB
(1.5, 4.15).

Notes the harness pins:

- The 0.5 in `t = uTime * 0.5` is the SHADER's half, not S:
  S scales `uTime` first (`scaledTime`), the `.mat` halves
  it again. S = 2 gives t = `timeSeconds`, not twice that.
- bigWave and littleB scroll on `uWaveDir1` (large);
  littleA scrolls on `uWaveDir2` (small). The harness checks
  each layer against its own direction.
- The three layers have DIFFERENT world scales AND
  different scroll coefficients: the scale is the spatial
  frequency, the coeff is the scroll rate.
- `uWaterBlend` is 0 ALWAYS on this trunk — the two slots
  hold the SAME map, so the `mix()` is a no-op. The feed
  builder hard-codes 0 and takes no blend input; a blend
  != 0 would need a second, distinct map and a trunk
  change.
- The main surface normal is the UNSCALED field
  (waterF:230); the normal scale touches only the
  reflection normal (waterF:226–228), and the IBL
  z-doubling happens AFTER the normal-scale multiply.
- The tangent basis is the identity (tangent +X,
  bitangent +Y, normal +Z), so the sampled field is
  already world-space. Coords are computed from world XY
  (the viewer computes them in the vertex stage on an 8x8
  grid while the trunk's water is a single quad; the
  horizon sweep, waterV:90–91, is not part of the normal
  field).

## 4. The bind (updateUniforms :435–443)

The description's single normal map goes into BOTH sampler
slots (`uNormalMap` + `uNormalMap2`), `uWaterBlend` stays 0,
and the applied-id gate decides when: bind only when
`pw.appliedNormalMap != p.normalMapId`; set `uUseNormalMap`
1f once when a map first lands; set it 0f when the map
leaves (applied cleared). The map id rides the sync on
every entry already — `LpWaterPrimParams.has_normal_map_id`
/ `normal_map_id` (cycle 86) — so the base's sync owns the
applied state per prim inside the draw set and the shell
supplies only the id. The harness pins the state machine
(bind / no-rebind / rebind-on-change / unbind) through a
harness-local model of the trunk lines, not a live call.

## 5. The analytic-fallback boundary

While `uUseNormalMap == 0` the shader uses the FIXED
web-renderer tables (`uFrequency` / `uPhase` / `uAmplitude` /
`uDirection01` / `uDirection23` — already contracted as
`lp_water_prim_wave_tables`, cycle 85):

```
arg   = dot(direction[i], vWorld.xy) * frequency[i] + uTime * phase[i]
slope += direction[i] * amplitude[i] * frequency[i] * cos(arg) * weight
```

W and O do NOT enter that formula anywhere — the directions
are the fixed tables, not the description's wave directions,
so a prim whose normal map has not landed yet keeps the
analytic waves and W/O do nothing visible to it. S DOES
move it, through `uTime` (the phase term). In short: **W/O
are NORMAL-MAP-PATH ONLY; S moves BOTH paths.** The harness
pins this with a harness-local model of the arg formula:
varying the resolved dirs leaves the arg unchanged,
varying S moves it. The displacer wake ripple also rides
`uTime` through S (`sin(... - time * 3)`); it has no symbol
of its own.

## 6. The texture seam (open — NOT a symbol)

The shell owns the Filament texture (it fetches the normal
map); the base's sync needs the fetched texture to bind it
into the two slots. No C ABI symbol can carry a Filament
Texture — there is deliberately no Filament handle type on
the ABI — so the handoff is NOT declared here and no `void*`
handle is invented. The map id rides the sync via the
params; the texture handoff waits on the base's
texture-store design — base follow-up BF-WPD-8. Until it
lands, the consumer contract is the feed + the scroll model
+ the bind state machine, all pinned without a live texture.

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

When the Qt 6 view exists, it calls
`lp_water_prim_draw_sync` with entries carrying the
description's S/W/O params and the frame carrying the raw
elapsed time; the base's sync builds the feed per entry per
sync and sets the uniforms on the prim's material instance.
The shell never sets a water uniform itself, never
recomputes the scroll (the `.mat` does it from the feed),
and never binds the texture directly — the bind rides the
sync via the map id. A CPU-side preview (or a test) can
recompute the scroll coordinates with
`lp_water_prim_normal_scroll` and the layer combination
with `lp_water_prim_combine_waves` from the feed's values.

## 8. Traps (do not "fix" them)

- S = 0 freezes the scroll (t = 0, coords = world * scale)
  but does NOT stop the sync: the feed still rides every
  sync, the waves just stop advancing — and the analytic
  phase freezes too.
- The analytic fallback's `uDirection01/23` are the FIXED
  web-renderer tables. Feeding the resolved dirs into the
  analytic path would be a divergence, not an improvement.
- `uUseNormalMap` is an exact 0/1 flag, gated on `> 0.5`
  in the shader — never a fractional blend.
- The combine's degenerate all-zero field yields (0, 0, 0)
  normals in the stub — a documented harness guard; the
  trunk's GLSL `normalize` of a zero vector is undefined
  and the sampled field is never exactly zero in practice.
- The old direct `uWaveDir` sets are GONE from the trunk
  renderer; the Linux `lp_water_prim_rotate_wave_direction`
  (cycle 87) is NOT superseded — the resolver calls it for
  the yaw leg, then applies wind + speed on top.
- Float trig: the stub uses `cosf`/`sinf` via `std::cos`/
  `std::sin` on float; the harness tolerance is 1e-5 on
  scroll coordinates, never exact equality on rotated
  vectors.

## 9. Live legs

Consumer live legs, waiting on the base C ABI export → link
real `.so` → Qt 6 + Filament 3D view → a live session with
scripted water prims:

- **L-WPD-30** — the per-sync feed lands on a real material
  instance: `uTime` advances with S, `uWaveDir1/2` track the
  resolver, every sync, per kept prim.
- **L-WPD-31** — the normal-map scroll visibly moves once a
  normal map is fetched and bound: big/little layers scroll
  at the pinned rates (0.055 / 0.13 / 0.1 on t = uTime*0.5).
- **L-WPD-32** — the analytic fallback renders identically
  with W/O set vs unset (W/O invisible without a map); S
  still animates it.
- **L-WPD-33** — a map-id change rebinds both slots once; a
  map loss returns the prim to the analytic path
  (`uUseNormalMap` 0) with no stale bind.

## 10. Base follow-ups

- **BF-WPD-7** (cycle 94, still owed): the wind helpers +
  the draw sync carrying the resolver.
- **BF-WPD-8** (new this cycle): the normal-map texture
  handoff — the base's texture-store design for handing the
  shell-fetched normal-map texture to the sync so it can
  bind it into `uNormalMap`/`uNormalMap2`. No C ABI symbol
  until the base designs it; no `void*` handle invented
  here.
- The base's draw-sync implementation must set exactly the
  `LpWaterPrimUniformFeed` per kept prim per sync (the
  applied-id bind state machine included).
