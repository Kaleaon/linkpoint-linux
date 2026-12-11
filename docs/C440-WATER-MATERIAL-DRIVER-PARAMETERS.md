# C440 — Shared WaterMaterialDriver (Android PR61)

Mirror cycle 440 (Dec 11, 2026). Target: Android PR #61 merge
`cd40b9cb1656423855ad607c738889000666d9db` (parents `46ea14d6` +
`2c319446`, 9 files +521/-553), read exact via the PAT route
(gh.py GET, GH_LIMIT=1000000, uppercase), plus
`WaterNormalBind.kt` at that commit for the resolver semantics.

## What Android did

New `WaterMaterialDriver.kt` (+319) dedupes the water material
logic that `EnvironmentRenderer` (region water, -268) and
`WaterPrimRenderer` (Killer Frost prim water, -220) each carried:

- `WaterSurfaceParams` (32 fields): per-sync surface + underwater
  parameters both renderers populate. Defaults: `normalMapNext =
  normalMapCurrent`, `waterBlend 0`, refraction mode/depth/
  dispersion null, `turbulence 0`, `dynamicWaves true`,
  `caustics 0`, `volumetricLighting false`, `displacers` empty.
  `displacerTarget` has no default.
- One driver per water plane owns one `water.mat` instance and
  one `underwater.mat` instance, tracks all sampler bindings
  (`uNormalMap`, `uNormalMap2`, `uEnvironmentMap`,
  `uRefractionMap`), writes every shared uniform, and swaps the
  entity's material instance when the camera crosses the plane.
- Init: wave tables (frequency/phase/amplitude/direction01/23),
  `uNormalScale 0.06`, `uSunUp 1`, white normal/env/refraction
  placeholders with use-flags 0, explicit matc defaults
  (`uDynamicWaves 1`, `uTurbulence 0`, `uCaustics 0`,
  `uDisplacerCount 0`, refraction offset/eta/dispersion 0,
  depth 1) so neither water kind relies on unconfirmed matc
  reflection defaults; underwater `uLightDir (0,0,1)`,
  `uVolumetric 0`. Initial env/refraction textures seed the
  binds (prims created mid-session start bound).
- `bindEnvironmentMap` / `bindRefractionMap`: identity-gated via
  `resolveEnvironmentMapBind`; null restores the white
  placeholder + flag 0. Refraction always binds with
  `clampLinearSampler`, never the repeating mipmap sampler.
- `update(...)`: atmosphere uniforms, fog/fresnel/light/
  ambient (sun or moon by `sunUp`)/camera/time/pixel-angle/
  height, displacer cuts for the target level, wave dirs,
  normal-scale map, blend, turbulence, dynamic waves, caustics,
  readiness-gated normal bind, glint roughness/LOD/specular,
  refraction resolve (camera-below arg), all 9 underwater
  uniforms every sync (modified fog density, fog KS), then the
  material swap only when `wantUnderwater` changes.
- Normal bind (`resolveWaterNormalBind`, exact): current not
  ready → analytic fallback; current ready, next not → current
  bound to both slots; both ready → current + next cross-fade.
  Rebind only on id/texture-identity move; losing the current
  map unbinds both slots to white and clears state.
- `onBeforeDestroyTexture`: rebind normal samplers referencing
  the dying texture to the replacement (or white, clearing id
  and disabling the path when replacement is null).
- `destroy()`: water instance, then underwater instance.
- Region population: EEP water values, next-normal cross-fade +
  blend, `DisplacerCut.REGION`, defaults for the prim-only
  fields. Prim population: description values, wind dirs,
  wind-scaled time, single normal map, `DisplacerCut.PRIMS`,
  absent optionals → turbulence/caustics 0, dynamic waves true
  unless explicitly false, volumetric only when true.
- `WorldRenderer` +14/-6: `bindWaterEnvironmentMap` helper fans
  one cubemap to both waters (teardown-null before
  `reflections.uninstall`, rebuild bind after); mono refraction
  dispatch goes through the existing `bindWaterRefractionMap`.
- 5 guard tests move assertions to the driver:
  TextureLifecycleGuard, WaterCaustics, WaterDynamicWaves,
  WaterRefraction, WaterVolumetric.

## Linux translation (contract-only)

Linux `src/` has no Qt/Filament water/renderer surface yet
(LoginDialog/SessionController/main only), so this lands as a
pure C ABI state/plan contract in `include/linkpoint_base.h`
(C440 section), computed for real by the labelled stub, with
`tools/water_material_driver_harness.cpp`. When the Qt 6 +
Filament/Vulkan shell grows its water renderer, one
`WaterMaterialDriver.cpp` per plane implements exactly this:
region water and each prim water hold a driver; mouse+keyboard
desktop parameters do not change the material contract (window
resize only re-creates the refraction target, whose rebind is
the identity gate above).

Decisions:

- D-C440-1: texture/UUID identity is an int64 token (-1 = null);
  the shell passes identities it already owns.
- D-C440-2: core-computed values (WaterGlint,
  WaterPrimRefraction.resolve, WaterFog, displacer cuts,
  atmosphere uniforms) enter as inputs — contracted in earlier
  cycles; C440 pins where they are written.
- D-C440-3: no Qt/Filament/Vulkan/GPU verb declared.
- D-C440-4: prim water now also gets `uSunUp 1` at init
  (region-only before PR61; shared init) — mirrored, flagged.
- D-C440-5: `underwaterApplied` flips even when the renderable
  instance is 0 (no setMaterialInstanceAt call) — mirrored.
- D-C440-6: refraction bind reuses `resolveEnvironmentMapBind`
  and always `clampLinearSampler`.

Base untouched (U-67); the driver + params are base candidates
once the base export exists.

## Pending / catch-up

Qt 6 build (absent on VM), base `.so` link (no C ABI export),
Qt/Filament `WaterMaterialDriver.cpp` + region/prim renderer
wiring, live region+prim water leg (cross-fade, underwater
swap, env/refraction rebind on resize/teardown).
