# C438 — weather_precip.mat GLSL ES 3.00 fix (mirror cycle 438)

Target: Android PR #63 merge `e3118eced080e630a28cb6dcabab593f97370035`
(parents `facb66d0` + `e922b6d7`, 2 files +116/-6; issue #47),
read exact via PAT route (`gh.py GET`, `GH_LIMIT=1000000`, uppercase),
including the full fixed `.mat` at that commit.

## What Android changed

Only `app/src/main/assets/materials/weather_precip.mat` (+7/-6)
plus a new regression test `WeatherPrecipMaterialTest.kt` (+109):

1. `flipUV : false` added to the material block — signed UV0 quad
   corners `[-0.5, +0.5]^2` and UV1 per-drop seeds must not be flipped.
2. Vertex stage: `getUV0()`/`getUV1()` → `material.uv0`/`material.uv1`
   (`MaterialVertexInputs`); the `getUV*()` accessors exist only in
   the fragment stage.
3. `active` → `dropActive` in both stages — `active` is a GLSL ES
   3.00 reserved keyword and broke `filamat-android` compilation.
   Fragment keeps `getUV0()`/`getUV1()` and premultiplied alpha.

The test pins: name `weather_precip`, `unlit`, `transparent`,
`world` vertexDomain, `depthCulling : true`, `depthWrite : false`,
`doubleSided : true`, `flipUV : false`, `requires : [ uv0, uv1 ]`,
the 11 `WeatherRenderer` uniforms with types (`uCameraPos` float3,
`uVolumeSize` float3, `uTime`/`uDensity`/`uKind`/`uFallSpeed` float,
`uWindDrift`/`uDropSize` float2, `uSwayAmp` float, `uTint` float3,
`uLightningBoost` float), no vertex `getUV*(`, no word `active`,
and `material.baseColor = vec4(litTint * finalAlpha, finalAlpha);`.

## Linux translation (C++/Qt 6, Filament Vulkan, base .so C ABI)

Linux had no weather material or renderer surface at all, so this
cycle lands the material itself plus a pure contract:

- `materials/weather_precip.mat` — verbatim fixed Android source.
  On Linux, Filament materials compile with desktop `filamat` for
  Vulkan (SPIR-V) / OpenGL rather than `filamat-android`, but all
  three fixes are backend-independent Filament material rules
  (D-C438-1..3 in `include/linkpoint_base.h`): `flipUV : false`
  preserves signed corners/seeds on every backend, vertex UVs come
  from `MaterialVertexInputs`, and reserved-word identifiers are
  rejected by the GLSL front end filamat uses for every target.
- C ABI contract: `lp_weather_precip_audit` (16 independent flags +
  param/reserved/getUV/dropActive counts, so a regression names
  exactly what broke), `lp_weather_precip_param` (the 11 uniforms),
  `lp_weather_precip_eval` (pure numeric mirror of the shader math:
  `step(seed.x, clamp(density))` drop activation, size scale,
  near-keep/near-fade/far-fade smoothsteps, rain/snow/sleet shape
  alphas 0.42/0.76/0.52 at kind thresholds 1.5/2.5, final alpha
  clamp 0.85, discard below 0.004, premultiplied tint with
  lightning boost), constants and strings. No Qt/Filament/Vulkan/
  GPU verb is declared (D-C438-4).
- `tools/weather_precip_harness.cpp` replays the Android test
  vectors against the landed `.mat`, feeds mutated sources for
  each pre-PR63 defect (missing/true flipUV, vertex getUV0/getUV1,
  reserved `active`, renamed/wrong-type uniform, depthWrite true,
  unpremultiplied output) and checks the shader math.

## Honest limits / catch-up

Contract-only: no Qt 6 build (absent on VM), no base `.so` link
(no C ABI export yet), no Filament material compile of the `.mat`
with desktop filamat, no WeatherRenderer/Qt wiring, no live
rain/snow/sleet leg. Those wait on the Qt renderer surface; the
material + audit contract are what this cycle proves.
