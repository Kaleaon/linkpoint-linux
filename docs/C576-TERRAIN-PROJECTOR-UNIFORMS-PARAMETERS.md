# C576 — Terrain projector shadow-map uniforms (Android PR #582)

Mirror cycle 576 (Linux), Dec 14, 2026. Origin:
Linkpoint-Android PR #582 merge
`8a021e53231eff6ce0b7622a961e3ddef1d476ed`, head
`1e8713d0f9e60938d1512f5f13bbfd1726363413`, base
`ae322363d1b71fad3138933037cc43464ea3dea4`
(5 files +219/-17, exact via PAT API, GH_LIMIT=1000000).
Contract: `include/linkpoint_linux/TerrainProjectorUniforms.h`
(D-C576-1..8), harness
`tools/terrain_projector_uniforms_harness.cpp`.
Qt6 / Filament desktop-Vulkan material recompile + base
linux `.so` wiring is U-66 pending — contract-only,
labelled; no live parity claimed on the harness.

## Root cause at origin (#580)

`forEachLitAndMaskedInstance` also visits the shared
`terrainInstance`, but `terrain.mat`/`terrain.filamat`
lacked `uUseProjShadowMap` (float), `uProjLightSpaceMatrix`
(mat4), `uProjShadowMap` (sampler2d) added to `prim_lit*`
with dedicated projector depth maps. Unconditional
`setParameter` crashed Filament's precondition in
`doFrame`: uniform `uUseProjShadowMap` not found.

## Linux translation (C++ Qt6, Filament Vulkan)

- **Declarations (D-C576-1):** terrain declares the three
  uniforms beside `uUseProjector`/`uProjShadow`, exact
  types. Declaration checks are whitespace-insensitive
  (origin's exact-spacing test not copied).
- **Bundle parity (D-C576-2):** `prim_lit`, `prim_lit_mask`,
  `prim_lit_blend`, `terrain` bundles all carry the four
  shadow uniforms as tokens; stale/missing/empty scan
  fails, never a vacuous pass.
- **Sampling (D-C576-3):** 512×512 reversed-Z map, 2×2 PCF
  `step(depth, refDepth) * 0.25`, texel 1/512, bias
  `max(0.005*(1-Nl), 0.001) * ndc.z`, gated on
  `uUseProjShadowMap > 0.5`, clip `w > 0`, UV in [0,1]²,
  else `uProjShadow` fallback. NaN falls back.
- **Guarded binding (D-C576-4/5):** all-or-nothing
  `hasParameter` check before any write; partial/stale
  material writes none of the three and never crashes;
  enabled = use 1 + mat4 + depth texture, disabled =
  use 0 + white fallback, no mat4; `uProjShadow = 1` only
  when declared. NaN/short matrix disables.
- **Call sites (D-C576-6):** texture-destroy replacement,
  terrain registration (white bound before first frame),
  lit-param application, projector bind — all through the
  one guarded applier; no direct unguarded writes.
- **Bundles (D-C576-7):** pinned matc 1.81.1, only
  `terrain.filamat` changed of 18; stale bundle is a
  build failure, never shipped. Linux desktop-Vulkan
  bundle recompile pending with Qt6/Filament wiring.
- **Shell (D-C576-8):** Qt6 graphics settings + AT-SPI
  shadow status, render-thread `Material::hasParameter`
  guard — U-66 pending.

## Defects not copied

Exact-whitespace declaration test; substring bundle check
(comment false-positive); NaN matrix/depth propagation;
unguarded writes on any variant.

## Pending / catch-up

Qt6/Filament-Vulkan wiring + terrain bundle recompile +
base linux `.so` U-66; camera-bookmark + Linux #549
(flag-blocked) still owed separately.
