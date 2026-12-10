# C414 — Sky elements to world vertex domain (Linux parameters)

Mirror cycle 414 (Dec 10, 2026). Target: Android
`96331384cc0617617a6f7446fd00bb86f71b55bb`
"refactor(materials): switch sky elements to world vertex
domain" (parent `fe51689d`, 34 files). Read at that ref via
the GitHub connector: `FilamentRenderPolicy.kt` (blob
`13b2ddd3`), `FilamentAtmosphereMaterialsTest.kt` (blob
`98087758`), and code search over the `.mat` assets.

## What landed on Linux

The contract half, in `include/linkpoint_base.h` (cycle-414
section), computed for real by the stub and pinned by
`tools/sky_world_domain_harness.cpp`:

- Five dome layers (`lp_sky_dome_layer_count` /
  `lp_sky_dome_layer`), all `vertexDomain : world`,
  `depthCulling : true`, `depthWrite : false`, strictly
  nested radii inside `CAMERA_FAR = 1100 m`:
  sky 1060 m (priority 0) > stars 1050 m (1) =
  aurora_sky 1050 m (1) > clouds 1040 m (2) >
  god_rays 1030 m (7). This supersedes the cycle-369
  single-1050 m-dome reading; `LP_SKY_DOME_RADIUS_M` is now
  the stars/aurora shell.
- Camera-centred dome vertex rule
  (`lp_sky_dome_vertex`): `camera + dir * radius`, the
  trunk's `getWorldCameraPosition() + p * RADIUS`. Never
  `clip.xyww`, never a manual `getClipFromWorldMatrix`
  multiply in the vertex stage — both break under Filament
  reversed-Z (the pre-853f4c00 bug class).
- Render priorities 0/1/2/4/5/6/7 (sky, stars+aurora,
  clouds, opaque world, water, transparent+particles,
  god rays).
- Shader literals the trunk test pins: clouds Z-up
  projection `dir.xy / (dir.z + 0.35)`, below-horizon
  discard `dir.z <= 0.02`, premultiplied alpha out
  (`mapped * alpha1`, stars `col.rgb * col.a`, aurora
  `auroraCol * alpha`, water `color * alpha`, underwater
  `color * opacity`), water refraction UV clamp
  `[0.002, 0.998]`, sky/water atmosphere inlined (no
  `//!include` in the mobile-compiled copies).
- Pure `FilamentRenderPolicy` resolvers:
  `shouldRunRefractionPass` (64 m look-up / 180 m max
  altitude gates, low-preset and load shedding),
  `resolveSunCascadeCount`, `resolveShadowMapMaxSize`,
  `selectCascadeSplitPositions` (always 3 floats; the
  Filament setter indexes 0..2 unconditionally),
  `shouldRunSceneSync` (80/180/250/500 ms throttle),
  particle readiness / scale clamp [0.01, 4.0] m /
  near-camera smoothstep fade 0.35–1.15 m.

## Linux consumption (when the Filament view exists)

- Qt 6 shell, Filament on Vulkan: the same five materials
  compiled with desktop `matc` (no MobileMaterialCompiler —
  that is the Android on-device path, D-C414-1). Material
  sources are NOT copied into this repo yet (D-C369-6
  stands); when they land they must satisfy the layer table
  above, and a source-text test mirroring
  `FilamentAtmosphereMaterialsTest` should pin
  world-domain/depth flags/no-`clip.xyww` the same way.
- Dome entities are camera-followed world geometry: the
  shell sets each dome's transform from the camera position
  each frame (or bakes the offset in the vertex shader via
  `getWorldCameraPosition()` as the trunk does); either way
  foreground terrain/prims/avatars occlude the domes by
  real depth, which is the point of the refactor.
- Priorities map straight onto Filament renderable
  priority; cascade splits feed
  `LightManager::ShadowOptions::setCascadeSplitPositions`
  (3 floats always); refraction gating decides whether the
  offscreen behind-water pass runs this frame.

## Deliberately not mirrored this cycle

- The `.mat` sources and any Filament entity/compile
  symbol (D-C414-1, D-C369-6).
- CameraRig / WorldRenderer / EnvironmentRenderer /
  terrain / particles file deltas in the same 34-file
  commit — their diffs were not read this cycle, so they
  stay on the catch-up list instead of being guessed
  (D-C414-5). The pure policy half they consume is here.
- Aurora blending mode (not read; D-C414-3) — the layer
  table therefore carries no blending field.

## Verification

`sky_world_domain_harness` compiles clean
(`g++ -std=c++17 -Wall -Wextra`) and runs against the stub;
see `docs/VERIFICATION.md` for the cycle-414 record. No Qt 6
build, no Filament compile, no live leg on this VM — the
dome occlusion leg waits on the Filament 3D view.
