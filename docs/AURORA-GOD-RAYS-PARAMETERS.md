# Aurora / god rays: Linux parameters

Mirror cycle 181 (Dec 5, 2026). Android commit `c6c98df0`
"feat(graphics): add atmospheric aurora and god rays"
(parent `b9b7629c`, landed 13:40:47 CST, 55 files).
Sources read in full via the GitHub API this cycle
(compare `b9b7629c...c6c98df0`, saved in goal
hidden_files `scratch-c181-linux/`):
`core/.../env/AuroraAtmosphere.kt` (+260, new),
`core/.../AuroraAtmosphereTest.kt` (+162, new),
`app/.../assets/materials/aurora_sky.mat` (+53, new),
`app/.../assets/materials/god_rays.mat` (+54, new),
`app/.../world/EnvironmentRenderer.kt` (+127),
`app/.../world/Materials.kt` (+6),
`app/.../data/Prefs.kt` (+44),
`app/.../ui/GraphicsSettingsSection.kt` (+64),
`app/.../ui/PhototoolsDrawer.kt` (+56),
`app/.../world/WorldRenderer.kt` (+389/−116, the
aurora call sites only),
`core/.../env/Environment.kt` (EnvSample / skyState /
DEFAULT_SKY / DEFAULT_WATER, read at `c6c98df0`),
`core/.../env/WaterFog.kt`
(`modifiedWaterFogDensity`),
`core/.../scene/CameraRig.kt` (CameraPose),
plus the compare file list for the kitchen-sink
scope split in §5.

The C ABI contract for this surface lives in
`include/linkpoint_base.h` (the "Aurora / god rays"
section); the non-Qt check is
`tools/aurora_god_rays_harness.cpp` (196 checks, all
passing against the stub — the solver is pure math
and the stub computes it for real). This document is
the Linux parameters + the Qt 6 consumption + the
Filament remainder (specified, not built: no Qt 6 /
Filament on this VM).

## 1. What c6c98df0 is

The Android app gains an Aurora-Viewer-inspired
atmosphere: screen-space radial crepuscular god
rays around the sun and the bright full moon, animated
northern-lights curtains across night and twilight
skies, height-aware atmospheric fog with directional
sun inscatter, and unified bloom + exposure — all
driven by one pure per-frame solver
(`AuroraAtmosphere.evaluate`) that both the OpenGL ES
and the Filament backends consume identically.

Linux shape of the same thing: the solver is
base-side pure math (`lp_aurora_evaluate`); the Linux
shell owns only the settings UI and the Filament
pass that binds the frame's uniforms (§3). The GLES
twin (`GlesEnvironmentPasses`, `GlesPostBloomPass`)
is Android/OpenGL-only and is NOT mirrored — Linux
renders this surface through Filament only, using
the two `.mat` files verbatim in intent (§3.1).

The same commit also bundles a large
adaptive-optimisation pipeline, a TeleportModalSheet
rework, and avatar hover-height Prefs. Those are NOT
aurora: §5 records them as carried / queued, and no
symbol of theirs is declared in this contract.

## 2. The solver's rules (pinned from the trunk)

### 2.1 Settings

`AuroraRenderSettings` (all seven fields mirrored
in `LpAuroraRenderSettings`, Prefs keys in §4):

| field | default | range | Prefs key |
|---|---|---|---|
| godRaysEnabled | true | — | `aurora_god_rays_enabled` |
| godRaysIntensity | 0.65 | [0, 1] | `aurora_god_rays_intensity` |
| skyAuroraEnabled | true | — | `aurora_sky_enabled` |
| skyAuroraIntensity | 0.55 | [0, 1] | `aurora_sky_intensity` |
| skyAuroraForcePreview | false | — | **none — session-only** |
| fogDensityMultiplier | 1.0 | [0, 2] | `aurora_fog_density_multiplier` |
| bloomStrength | 0.55 | [0, 1.5] | `aurora_bloom_strength` |
| progressiveAvatarStreaming | true | — | `aurora_progressive_avatar_streaming` |

`normalized()` clamps the four multipliers to
their ranges; the toggles and the streaming flag
pass through unchanged. The Prefs getters/setters
clamp identically, so a stored value can never
escape its range on either side.

**Force preview has no Prefs key.** On Android
`setAuroraSkyForcePreview` updates only the
in-memory `StateFlow` — it is a PhotoTools toggle
for previewing the curtains in daylight and is
forgotten on restart. The Linux shell keeps it
session-only too (a PhotoTools checkbox, never
written to `linkpoint.conf`).

### 2.2 Inputs

`evaluate` reads, from one `EnvSample` + one
`CameraPose` (Z-up region coordinates):

- `state.lightDirection` — the sun when up, the
  moon when only it is up, `(0, 0, −1)` when
  neither is up (the viewer's `getLightDirection`
  else-branch; `Env.skyState`).
- `sunUp` (`sunDirection.z >= 0`).
- `lightColor` = `sunUp ? sunDiffuse :
  moonDiffuse` — the ATTENUATED diffuse, **not**
  the raw `sunlightColor`. The ray colour and the
  fog horizon both derive from it; using the raw
  sunlight colour would double-count the
  attenuation.
- `ambientColor` = `sunUp ? sunAmbient :
  moonAmbient` (`sunAmbient` is the raw ambient
  raised by `cloudShadow`; `moonAmbient` is the
  fixed `(0.66, 0.66, 1.2) * 0.0125`).
- `sky.cloudPosDensity1[2]` — cloud coverage,
  default `0.35` when the vec4 is short.
- `sky.hazeDensity`, `sky.hazeHorizon`,
  `sky.blueHorizon`.
- Water `fogColor` / `fogDensity` / `fogMod`
  (default water: `(0.0156, 0.149, 0.2509)` / 2.0 /
  0.25).
- Camera `eye` / `center` / `up` (default
  `(0, 0, 1)`) / `fovYDegrees` (default 60),
  aspect ratio, water height, elapsed seconds,
  the settings, and the glow toggle.

The C ABI takes these as the flattened
`LpAuroraEnvInput` + `LpAuroraCameraPose` — no
`EnvSample` / `Sky` / `Water` type crosses the
C ABI. The shell fills the input from the
`EnvSample` the base already hands it.

### 2.3 God rays

- The camera basis is built Z-up: forward =
  normalize(center − eye) (fallback `(1, 0, 0)`),
  right = normalize(cross(fwd, upHint)) (fallback
  `(0, −1, 0)`), camUp = normalize(cross(right,
  fwd)) (fallback `(0, 0, 1)`); every normalize
  falls back when the length is at most `1e-5`.
- The light direction projects to normalized
  screen coordinates with aspect clamped to
  `[0.35, 4.0]`, FOV clamped to `[25, 120]`
  degrees, `tanHalfY` floored at `0.1`, the
  projection denominator floored at `0.12`, and
  NDC clamped to `±1.6` (`sunScreenU/V =
  ndc * 0.5 + 0.5`).
- The strength envelope is:
  `intensity * alignment * horizonFade *
  goldenHourBoost * cloudAccent * bodyScale *
  offScreenFade`, clamped to `[0, 1]`, where
  alignment = smoothstep(0.12, 0.96, forwardDot),
  horizonFade = smoothstep(−0.08, 0.12, lz),
  goldenHourBoost = `1 + 0.35 * (1 −
  smoothstep(0.08, 0.65, |lz|))`, cloudAccent =
  `0.78 + 0.32 * smoothstep(0.05, 0.55, cc) *
  (1 − 0.55 * smoothstep(0.75, 1.0, cc))`,
  bodyScale is 1.0 for the sun and **0.58** for
  the moon, and offScreenFade is `1 −
  smoothstep(0.0, 0.6, offScreenDist)` with
  offScreenDist the amount the projected sun sits
  outside the `[-1, 1]` NDC square.
- The strength is exactly `0` when the toggle is
  off, the camera is underwater, or the intensity
  is at most `0.001`.
- Ray colour by day: warm gold blended with the
  region's light colour —
  `r = clamp(lc.r * 0.78 + 0.28, 0.35, 1.25)`,
  `g = clamp(lc.g * 0.72 + 0.20, 0.28, 1.15)`,
  `b = clamp(lc.b * 0.58 + 0.10, 0.18, 1.05)`.
  By night: the cool moon tint `(0.68, 0.80,
  1.00)` blended the same way —
  `r = clamp(0.68 * 0.75 + lc.r * 0.35, 0.35, 1.0)`,
  `g = clamp(0.80 * 0.75 + lc.g * 0.35, 0.45, 1.0)`,
  `b = clamp(1.00 * 0.80 + lc.b * 0.30, 0.60, 1.1)`.
  The moon tint skews blue (`b > r`); the sun
  tint skews warm.

### 2.4 Sky aurora

- Visibility: `nightVisibility = 1 −
  smoothstep(−0.10, 0.16, sunZ)` where `sunZ`
  is `lz` by day and `−|lz|` at night; at night
  the visibility is at least **0.85**; force
  preview pins it to `1.0`.
- Strength = `skyAuroraIntensity *
  nightVisibility`, clamped to `[0, 1]`; exactly
  `0` when the toggle is off, underwater, or the
  intensity is at most `0.001`.
- At high noon the aurora is exactly `0` unless
  force preview is on, in which case it is
  exactly the intensity setting (trunk test).
- Phase = `(timeSeconds * 0.18) mod 2π`,
  wrapped into `[0, 2π)` (negative times wrap
  forward).
- Colours are fixed: primary emerald
  `(0.14, 0.92, 0.60)`, secondary violet
  `(0.56, 0.24, 0.90)`.

### 2.5 Fog

- Dry: `hazeBase = clamp(hazeDensity, 0.05,
  2.5) * 0.0042 + clamp(hazeHorizon, 0, 1.5) *
  0.0018`; density = `clamp(hazeBase *
  multiplier, 0, 0.035)`; height falloff =
  `clamp(0.012 + 0.006 * multiplier, 0.004,
  0.03)`.
- Underwater: density =
  `clamp(modifiedWaterFogDensity(fogDensity,
  fogMod, true), 0.02, 4.0)` — for the default
  water `2.0 ^ 0.25 ≈ 1.189207`; falloff is
  exactly `0.0`. `modifiedWaterFogDensity` is the
  viewer's `getModifiedWaterFogDensity`
  (`llsettingswater.cpp:378-401`): above water
  the raw density returns unchanged; only
  underwater AND `fogMod > 0` does it modify —
  the modifier clamps to `[0, 10]`, a negative
  density with a non-integer modifier becomes
  `1.0` (viewer BUG-233797/233798), then
  `density = pow(density, fogMod)`.
- Horizon colour underwater is the water fog
  colour; otherwise `blueHorizon * dayMix +
  ambient * (1 − dayMix)` with dayMix `0.76` by
  day / `0.42` by night, channels clamped to
  `(0.02, 0.03, 0.05) .. 1`.
- Inscatter colour is the god-ray colour clamped
  to `[0.15, 1.15]`; inscatter power is `6.5` by
  day, `5.0` by night.
- Underwater is `eye.z < waterHeight` — exactly
  at the plane is NOT underwater
  (`WaterFog.cameraUnderWater`).

### 2.6 Bloom + exposure

- Bloom is on when glow is on AND the strength
  is over `0.01`; otherwise the strength the
  frame carries is `0`.
- Threshold = `clamp(1.05 − 0.18 *
  min(strength, 1.0), 0.75, 1.15)`.
- Exposure is `1.0` by day, `1.08` by night.
- The post pass scales the strength by `0.65`
  and clamps to `[0, 1]`
  (`WorldRenderer.syncGlow`).

## 3. The Filament consumption (specified, not built)

### 3.1 Materials

Two new Filament materials, compiled shell-side
(the Android side compiles them natively via
filamat; on Linux the Qt 6 build compiles the
same `.mat` sources — the material text is the
contract, the compile step is the shell's):

- **`aurora_sky`** — night/twilight aurora
  curtains over the sky dome. Unlit, additive
  blending, no culling, no depth write / depth
  culling, `vertexDomain: device`. Uniforms:
  `uAuroraStrength` (float),
  `uAuroraPhase` (float), `uTime` (float),
  `uAuroraPrimary` (float3),
  `uAuroraSecondary` (float3). The fragment
  shader discards below elevation `0.05` or at
  strength at most `0.005`, builds two
  Gaussian curtains from travelling sine waves,
  shimmers at `0.68 + 0.32 * sin(auv.x * 11 +
  auv.y * 7 + t * 0.9)`, masks the band to
  elevations `0.06..0.96`, mixes emerald →
  violet with elevation, and emits
  `auroraCol * alpha` with `alpha =
  clamp(auroraAmt * strength * 0.82, 0, 1)`.
- **`god_rays`** — screen-space radial
  crepuscular rays. Unlit, additive, no culling,
  no depth write / depth culling, `vertexDomain:
  device`, requires `uv0`. Uniforms:
  `uSunScreenPos` (float2), `uRayColor`
  (float3), `uRayStrength` (float),
  `uTime` (float), `uAspect` (float). The
  fragment shader discards at strength at most
  `0.005`, takes the aspect-corrected delta
  from the sun position, builds three shaft
  patterns (`sin(angle * 11 + t * 0.22)`,
  `sin(angle * 23 − t * 0.15 + 1.3)`,
  `cos(angle * 7 + t * 0.09)`, weighted
  0.45/0.35/0.20, powered 2.2), decays radially
  as `exp(−dist * 2.15)`, adds a core glow
  `exp(−dist * 7.5) * 0.42`, masks the lower
  screen edge, and emits `rayColor * intensity`
  with intensity clamped to `0.85` and an
  overall `0.52` gain.

### 3.2 Geometry + scene

- The aurora dome is an **icosphere(2)** (the
  renderer's existing inward-wound unit
  icosphere, subdivided twice), priority **1**,
  culling off, bounding box `±1e6`, no shadows.
- The god-rays quad is a fullscreen triangle
  pair (`(-1,-1) (1,-1) (1,1) (-1,1)`, UVs
  `(0,0) (1,0) (1,1) (0,1)`, 6 indices),
  priority **7**, culling off, bounding box
  `±1e6`, and the **water layer mask** — the
  screen-space rays are kept out of the
  refraction pass, exactly as the trunk's
  `layerMask(WATER_LAYER_SELECT,
  WATER_LAYER_VALUES)`.
- Both materials are nullable on the Android
  side (a failed compile yields no pass rather
  than a crash); the Linux shell does the same
  — a missing `aurora_sky` / `god_rays`
  material disables that pass, it never blocks
  the world.

### 3.3 Per-frame update (`updateAurora`)

Once per frame, after the solver runs, with the
elapsed seconds and the (≥ 0.2-coerced) aspect:

- The aurora entity joins the scene only while
  `showSky && skyLayerVisible && material !=
  null && entity != 0 && auroraStrength >
  0.005`; it leaves the scene the frame the
  condition fails. While in, the five uniforms
  are set from the frame.
- The god-rays entity follows the same gate on
  `godRaysStrength > 0.005`, with its five
  uniforms (`uAspect` coerced to at least
  `0.2`).
- The visibility gates are pinned as
  `lp_aurora_sky_visible` /
  `lp_aurora_rays_visible` (frame strength only
  — the `showSky` / layer / material / entity
  parts are renderer state, not frame state).

### 3.4 Scene fog + bloom sync

- `syncAuroraFog` runs only when the frame fog
  density is over `0.0005`; density / falloff
  quantize ×1000, horizon colours ×100
  (Kotlin `roundToInt` — halves away from zero,
  `std::lround` here); the change hash is
  `((r * 31 + g) * 31 + b) + (underwater ? 997 :
  0)` and the fog is re-applied only when the
  hash changes. Applied values: distance `2.5`
  underwater / `28.0` dry; maximum opacity
  `0.88` underwater / `clamp(density * 20,
  0.05, 0.72)` dry; applied density
  `clamp(density * 0.06, 0.01, 0.25)`
  underwater / `clamp(density * 0.45, 0.001,
  0.05)` dry; height falloff from the frame;
  inscatter start / size `0 / −1` underwater,
  `18 / 24` dry; fog colour from the IBL when
  `dynamicSkyIbl && !underwater`. Pinned as
  `lp_aurora_fog_apply`.
- Bloom: the post pass uses
  `clamp(bloomStrength * 0.65, 0, 1)` and runs
  only when glow is on and the frame bloom
  strength is over `0.01`
  (`lp_aurora_bloom_scaled_strength`).

## 4. Linux parameters

- **Window:** the settings live in the Graphics
  settings panel (the existing Qt 6 settings
  window, resizable child `QWidget` panel —
  same pattern as the camera floater). Layout
  mirrors the Android sections: "Progressive
  Avatar Load-In" sits with the other
  performance toggles; a new "Aurora Atmosphere
  & Shaders" section sits in the Lighting tab
  under Glow / Bloom, in trunk order — "Sun &
  Moon God Rays" toggle + "God-Ray Intensity"
  slider (0–100%, shown only while the toggle
  is on), "Night & Twilight Sky Aurora" toggle
  + "Sky Aurora Intensity" slider (0–100%,
  shown only while on), "Atmospheric Fog
  Density" slider (0–2×), "Bloom Glow Strength"
  slider (0–1.5×, disabled while Glow is off,
  with the "Enable Glow / Bloom above to apply
  bloom strength" hint).
- **Keyboard-first:** Tab moves between the
  toggles and sliders; Space toggles, arrow keys
  move a focused slider, Enter activates,
  Esc closes the panel (changes apply
  immediately, like the Android panel — no
  Apply button, no discarded-changes prompt).
- **XDG config:** the seven Prefs keys live in
  the XDG config file
  `~/.config/linkpoint/linkpoint.conf` (Qt
  `QSettings`, same file as the other viewer
  settings), under the `aurora/` group
  (`aurora/god_rays_enabled`,
  `aurora/god_rays_intensity`,
  `aurora/sky_enabled`, `aurora/sky_intensity`,
  `aurora/fog_density_multiplier`,
  `aurora/bloom_strength`,
  `aurora/progressive_avatar_streaming`).
  `sky_aurora_force_preview` is NOT stored
  anywhere — it lives only in the PhotoTools
  panel's session state.
- **PhotoTools:** the "Atmosphere & Aurora"
  section carries "Force Sky Aurora Preview"
  (a session toggle) and a god-ray intensity
  slider that turns the rays on when dragged
  above `0.01` while they are off — the same
  two behaviours as the Android drawer.
- **Renderer remainder:** the Filament
  materials (§3.1), the icosphere dome +
  fullscreen quad (§3.2), the per-frame
  `updateAurora` (§3.3) and the fog/bloom sync
  (§3.4) are specified here, not built in this
  chunk — they need the Qt 6 + Filament build,
  which does not exist on this VM.

## 5. Carried / queued — the rest of c6c98df0

The commit is a kitchen sink; only the
aurora/god-rays surface is mirrored this cycle.
The rest is recorded here, not declared, not
landed:

- **Adaptive-optimisation pipeline (queued,
  next mirrorable chunk):** new
  `SpatialOctree.kt` (+328),
  `SharedRenderResourcePool.kt` (+569),
  `SharedTextureStreamer.kt` (+459),
  `AdaptiveFrameGovernor.kt` (+165),
  `BackgroundFramePrepWorker.kt` (+136),
  `PriorityTextureLoadQueue.kt` (+117), plus
  the `SceneStore` / `AvatarRenderer` /
  `GpuTextures` / `SharedAvatarPoseCoordinator`
  / `SharedSceneCuller` / `AvatarRig` /
  `TextureData` / `AssetFetcher` /
  `FrustumCuller` / `TextureEviction` /
  `NativeBufferPool` / `Geometry` / `Particles`
  changes and the two new test files
  (`AdaptiveOptimizationPipelineTest.kt`,
  `SharedRenderResourcePoolTest.kt`).
  **Dependency note:** the aurora solver does
  NOT depend on any of it (pure math over
  `EnvSample` + `CameraPose` — verified by
  reading `evaluate` end to end). The one
  coupling is the `progressiveAvatarStreaming`
  flag: its *effect* (self + nearby avatars
  ahead of distant scenery in the texture /
  mesh queues) lives in `SharedTextureStreamer`
  + `PriorityTextureLoadQueue` and is queued
  with the pipeline; the flag itself is
  mirrored now.
- **TeleportModalSheet rework (queued):**
  `TeleportModalSheet.kt` +144/−207 — a sheet
  UI rework in the same commit, not aurora;
  the teleport surface already has its own
  Linux contract, this rework is queued behind
  it.
- **Avatar hover height (queued):** the Prefs
  additions `avatarHoverHeight` /
  `setAvatarHoverHeight` (`avatar_hover_z_
  <uuid>`, −0.50..+0.50 m) and the
  `hover_height_*` strings — a per-avatar
  offset feature, not aurora.
- **GLES twin (not mirrored, by design):**
  `GlesEnvironmentPasses.kt` (+194/−47), new
  `GlesPostBloomPass.kt` (+299),
  `GlesShaderLibrary.kt` (+471/−88),
  `GlesTextureCache.kt`, `GlesDrawList.kt`,
  `GlesGeometryCache.kt`, `GlesWorldRenderer.kt`
  — the OpenGL ES rendering of the same
  effects. Linux renders through Filament
  only; these files have no Linux analogue.
- **Stray screenshot asset (never copied):**
  `public/assets/aistudio/
  screenshot_1_b14490be.png` — a capture
  bundled in the commit, not a source file.
- **ViewerSession / WorldRenderer plumbing
  (carried in the contract):** the
  `auroraSettings` StateFlow, the per-frame
  `evaluate` call site (water height from the
  region, `safeAspect = aspect.coerceAtLeast
  (0.2)`, `elapsedSeconds`, `glowEnabled =
  glowOn`), `syncAuroraFog`, and the scaled
  bloom in `syncGlow` are all reflected in
  this contract's types and helpers — the
  Linux `ViewerSession` equivalent wires them
  the same way when the Filament pass lands.

## 6. What is deliberately NOT declared

- No Filament `Engine` / `SwapChain` / material
  symbol — the `.mat` files compile shell-side
  and the uniform names above are the whole
  interface the shell needs.
- No GLES symbol (see §5).
- No adaptive-pipeline symbol (see §5).
- No progressive-streaming verb — the flag's
  effect is the queued pipeline's job.
- No TeleportModalSheet / hover-height symbol
  (see §5).
- No `EnvSample` / `Sky` / `Water` type — the
  flattened `LpAuroraEnvInput` is the whole
  surface the solver needs.
- No session verb at all for this surface —
  the solver is stateless; the only state is
  the settings (XDG-persisted, shell-side) and
  the force-preview flag (session-only).

## 7. Live legs (pending — need the .so + Qt 6 + Filament)

- **L-AR-1** — Filament materials compile:
  `aurora_sky` + `god_rays` build under the
  Linux Filament toolchain and load in the
  viewer.
- **L-AR-2** — Dome + quad in scene: the
  icosphere(2) dome (priority 1) and the
  fullscreen quad (priority 7, water layer
  mask) appear / disappear exactly on the
  `0.005` gates against the local OpenSim.
- **L-AR-3** — Golden-hour frame: facing a low
  sun over the local region, the solved frame
  matches the harness goldens live (strength
  ≈ 0.96 at intensity 0.8, sun U ≈ 0.48).
- **L-AR-4** — Night aurora: after region
  sunset, the curtains appear with strength
  ≈ 0.7 at intensity 0.7, and vanish at noon
  unless force preview is on.
- **L-AR-5** — Underwater: below the local
  region water height both passes vanish and
  the fog switches to the water-fog density.
- **L-AR-6** — Settings round-trip: the seven
  XDG-persisted keys survive a restart with
  their ranges enforced; force preview does
  not survive a restart.
- **L-AR-7** — Qt 6 build proof: the Graphics
  settings "Aurora Atmosphere & Shaders"
  section + PhotoTools preview render and
  behave keyboard-first on a machine with Qt 6.

## 8. Verification

`tools/aurora_god_rays_harness.cpp` — 196 checks,
all passing against the stub (g++ `-std=c++17
-Wall -Wextra`, zero warnings): the three trunk
tests transcribed (facing low sun, away from sun,
underwater; night moon; high noon normal vs force
preview; bloom + fog vs the glow toggle), exact
frame goldens from the independent Python
reference model (`ref_model.py`, scratch
dir), envelope edges (cloud accent 0.78 base,
aspect / FOV clamps, phase wrap, the 0.001
intensity cutoff, the 0.005 visibility gate),
the water-fog density rules incl. the viewer
negative-density bug case, the fog-sync hash
goldens (45689 dry / 3409 underwater), and
argument validation (NULL + NaN rejected).
Full suite: 116 harnesses / 10555 checks, 0
failures — see `docs/VERIFICATION.md`.
