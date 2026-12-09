# C369 — Materials / Renderer Half: Depth Culling + Sky-Dome Clipping

Mirror cycle 369 (Dec 9, 2026). Source: Android 2.0.5 landing
853f4c00 'feat(materials): enable depth culling and correct sky
dome clipping' (full sha 853f4c00de4f3b547d96b8634549550af847167a,
parent d7557524; remote Android main fe51689d is a README-only
marker on top; v2.0.0.107 LIVE). This cycle mirrors ONLY the
materials/renderer half (14 files, read from the saved patches
in the goal hidden_files/c369-materials-patches.txt, commit
verified via the GitHub API — STATUS 200, message + tree
8696df3c match). The UI-shell half of the same commit
(ClassicAppShells / LiquidGlassShaders / SkinNativeControls +
UI deltas, incl. the "glass effects state configuration in
ViewerHost" named in the commit message) is cycle 370 — NOT
landed here, and no symbol for it exists in this repo yet.

## What the trunk changed

### The bug being fixed

Before 853f4c00 the sky-dome materials pinned themselves to the
far plane with `clip.xyww` — i.e. clip-space Z = W, so z/w = 1.0.
Under Filament's reversed-Z depth buffer (1.0 = NEAR plane, 0.0
= FAR plane) that is the NEAR plane, not the far plane: the sky
dome drew at the nearest possible depth and, with
`depthCulling : false`, nothing occluded it — sky, clouds,
stars and god rays painted OVER foreground terrain, prims and
avatars. The zero-output arms (`baseColor = vec4(0.0); return`)
added a second defect: with additive / transparent blending a
zeroed fragment still writes a translucent veil over the
viewport.

### The fix (14 files)

| File | Change |
| --- | --- |
| `aurora_sky.mat` (assets) | `depthCulling : true`; dome at 1050 m via the projection matrix; `discard` at elev ≤ 0.05 / strength ≤ 0.005 |
| `clouds.mat` (assets, NEW) | `depthCulling : true`; 1050 m dome; `discard` at scale < 0.001 / alpha1 ≤ 0.001; premultiplied alpha |
| `god_rays.mat` (assets) | `depthCulling : true`; exact clip depth at −1050 m from the view matrix; `discard` at strength ≤ 0.005 / intensity ≤ 0.002; retune (see below) |
| `stars.mat` (assets, NEW) | `depthCulling : true`; 1050 m dome; `discard` at alpha ≤ 0.001 |
| `EnvironmentRenderer.kt` | `setLayerVisibility` gains `showCloudsAndStars` (default true); `updateAurora` takes effective strengths; `activeGodRaysStrength` |
| `Materials.kt` | clouds/stars via `MobileMaterialCompiler.loadOrCompile(..., preferSourceOverAsset = true)` with `load()` fallback |
| `WorldRenderer.kt` | glow/fog syncs move to `FilamentRenderPolicy` plans; diagnostics snapshot carries `RenderPipelineTelemetry` |
| `GlesSceneDiagnostics.kt` / `GlesWorldRenderer.kt` | GLES reports the same telemetry shape; god-rays draw gains the `showGodRays` gate |
| `SharedSceneDiagnostics.kt` | `pipelineTelemetry` parameter threaded through |
| `SceneDiagnostics.kt` (core) | `RenderDebugFilter` gains six toggles; `RenderPipelineTelemetry` (15 fields); formatter prints the new section |
| `FilamentRenderPolicy.kt` (core, NEW +202) | the pure policy resolvers mirrored in `linkpoint_base.h` |
| `clouds.mat` / `stars.mat` (materials/ sources) | same depth-culling + 1050 m + discard/premultiply changes as the asset copies |

## The 1050 m dome (LpSkyDome)

- Dome radius **1050 m**, camera far **1100 m** (reuses
  `LP_SUN_CAMERA_FAR`), max draw distance **512 m**. The dome
  follows the camera (`getWorldCameraPosition() + position *
  1050.0`) through Filament's active projection matrix, so depth
  testing is exact on both GLES and Vulkan.
- Reversed-Z far plane NDC **0.0** (`LP_RENDER_POLICY_REVERSED_Z_FAR_PLANE_NDC`).
  Sky-dome, cloud, star and aurora shaders pin clip-space Z to
  0.0 — NEVER `clip.w`.
- `depthCulling : true` on all four sky materials.
- God rays are the one exception to the dome formula: they
  compute exact clip-space depth at −1050 m from Filament's
  active view matrix (`getClipFromViewMatrix() * vec4(0, 0,
  -1050, 1)`), so opaque world geometry occludes them.
- Discard thresholds: aurora elev ≤ 0.05 / strength ≤ 0.005;
  clouds scale < 0.001 / alpha1 ≤ 0.001; stars alpha ≤ 0.001;
  god rays strength ≤ 0.005 / intensity ≤ 0.002.
- Clouds use **premultiplied alpha** for Filament's
  `blending : transparent` (ONE / ONE_MINUS_SRC_ALPHA):
  `baseColor = vec4(mapped * alpha1, alpha1)`. Clear sky
  (alpha = 0) adds nothing — no white haze veil.
- Clouds tone-map with `pow(1 - exp(-c * 1.2), 1 / 2.2)`.
- God-rays retune (old → new): radial decay `exp(-dist *
  2.15)` → `exp(-dist * 2.45)`; pattern `(0.45 + 0.95 *
  rayPattern)` → `(0.35 + 0.90 * rayPattern)`; core glow
  `exp(-dist * 7.5) * 0.42` → `exp(-dist * 9.0) * 0.24`;
  intensity factor `0.52` → `0.42`; clamp `0.85` → `0.45`.

## FilamentRenderPolicy (the pure resolvers)

All five resolvers are pure Kotlin in `:core` and are mirrored
as pure C functions, computed for real by the stub (D-C369-1).
There is no session verb in this cycle: the applied plans and
the environment renderer's in-scene flags are shell-side
Filament state.

### resolvePostProcess → LpFilamentPostProcessPlan

- `bloomActive = glowOn && filter.showFilamentBloom &&
  auroraSettings.bloomStrength > 0.01 && requestedStrength >
  0.01`, where `requestedStrength = auroraFrame?.bloomStrength
  ?: auroraSettings.bloomStrength`.
- OFF plan: post-processing off, bloom off, strength 0,
  resolution = glow buffer resolution at the default pow 9
  (512 px), levels 3 (SAFE), threshold on, highlight clamp
  4.0, anamorphism 1.0, lens flare off, additive on, tone
  mapping "OFF".
- ON plan: `safeStrength = (requested * 0.35).coerceIn(0.02,
  0.28)`; bloom strength = the `resolveGlowBloom` result for
  `GlowSettings(strength = safeStrength)` clamped to 0.28;
  resolution = that result capped at **384 px**; levels 3;
  threshold on; highlight 4.0; anamorphism 1.0; lens flare
  off; additive = the resolve result's blend mode; tone
  mapping "LINEAR".
- Constants: `MAX_BLOOM_HIGHLIGHT_CLAMP` 4.0,
  `MAX_FILAMENT_BLOOM_STRENGTH` 0.28, `SAFE_FILAMENT_BLOOM_LEVELS`
  = `LP_GLOW_FILAMENT_LEVELS_MIN` (3, D-C369-3).

### resolveViewFog → LpFilamentViewFogPlan

- `enabled = filter.showFilamentViewFog && !underwater &&
  fogDensity > 0.0005`. View fog is **off by default**:
  Linkpoint world space is Z-up, Filament's built-in
  `View.FogOptions` assumes Y-up (`worldPosition.y -
  fog.height`) and applies across unlit / device-domain
  layers; underwater fog is already handled in Z-up shaders.
- OFF plan: distance 0, cutOff +infinity, maxOpacity 0,
  density 0, height 0, heightFalloff 0, inScatteringStart 0,
  inScatteringSize −1, fogColorFromIbl off, colour 0.
- ON plan: distance 36; cutOff = `(drawDistance *
  1.10).coerceIn(64, max(cameraFar − 40, 64))`; maxOpacity =
  `(fogDensity * 14).coerceIn(0.04, 0.45)`; density =
  `(fogDensity * 0.25).coerceIn(0.0005, 0.012)`; height 0;
  heightFalloff 0; inScatteringStart 0; inScatteringSize −1;
  fogColorFromIbl off (never inject HDR IBL radiance into
  fog colour); colour = fog horizon colour clamped [0, 1]
  (NULL reads as the trunk defaults 0.6 / 0.7 / 0.85,
  D-C369-5).
- The resolver never reads `fogHeightFalloff` (the old
  `syncAuroraFog` hash did; the policy drops it), so it takes
  no such parameter (D-C369-9).

### resolveDynamicResolutionEnabled

`userEnabled && filter.enableDynamicResolution`. The
WorldRenderer marks `dynamicResDirty` when the resolved value
changes.

### resolveGodRaysStrength / resolveSkyAuroraStrength

- God rays: 0 when `!showSky` (the FOLDED layer visibility —
  `renderDebugFilter.showSky && isolatedLocalId == null`,
  D-C369-2) or `!filter.showGodRays`; 0 when non-finite or
  ≤ 0.005; otherwise `(raw * 0.65).coerceIn(0, 0.45)`.
- Sky aurora: 0 on the same folded gate or
  `!filter.showSkyAurora`; 0 when non-finite or ≤ 0.005;
  otherwise `raw.coerceIn(0, 1)`.

## RenderDebugFilter (six new toggles)

Defaults from `SceneDiagnostics.kt`: `showCloudsAndStars`
true, `showSkyAurora` true, `showGodRays` true,
`showFilamentBloom` true, `showFilamentViewFog` **false**,
`enableDynamicResolution` true. The `isFiltered()` predicate
gains the six new terms (`!showCloudsAndStars ||
!showSkyAurora || !showGodRays || !showFilamentBloom ||
showFilamentViewFog || !enableDynamicResolution`); the
pre-existing toggles are owned by other cycles' contracts and
are NOT re-declared here (D-C369-8) — a shell reporting
"filtered" ANDs the new terms with the existing ones.

## Environment layer visibility (LpEnvironmentLayerVisibility)

`setLayerVisibility(showSky, showWater, showCloudsAndStars =
true)` removal rules:

- Clouds + stars leave when `!showSky` OR
  `!showCloudsAndStars` (also enforced in `bindCloudNoise` /
  `bindStarBloom`).
- Aurora sky + god rays leave ONLY when `!showSky`
  (`updateAurora` also drops them when the effective strength
  is ≤ 0.005, and resets `lastAppliedGodRaysStrength` to 0).
- The GLES god-rays draw adds a further gate:
  `renderDebugFilter.showGodRays` (in addition to `showSky`
  and `isolatedLocalId == null`).
- `activeGodRaysStrength` is the last applied strength, or 0
  when god rays are not in the scene.

## RenderPipelineTelemetry (15 fields)

Carried on the scene diagnostics snapshot; the formatter
prints a "Render Pipeline & Post-Processing Telemetry"
section. Fields: backendLabel, postProcessingEnabled,
toneMapping, bloomEnabled, bloomStrength, bloomLevels,
bloomHighlightClamp, viewFogEnabled, viewFogIblColor,
dynamicResolutionEnabled, maxRenderScalePercent,
auroraSkyActive, godRaysActive, godRaysStrength,
refractionPassActive.

- Filament half: assembled by the shell from the applied
  post-process plan (or a fresh resolve), the applied view-fog
  plan, `stats.maxRenderScalePercent`, the environment
  renderer's `isAuroraSkyActive` / `isGodRaysActive` /
  `activeGodRaysStrength`, and `refractionPass.texture !=
  null`. No C function assembles it — it needs live renderer
  state (D-C369-1).
- GLES half: pure, pinned by
  `lp_render_pipeline_telemetry_gles` — backend "OpenGL ES
  3.0" / "OpenGL ES 2.0"; postProcessing = glowOn; tone
  "ACES" / "DIRECT"; bloom = glowOn && showFilamentBloom;
  bloom strength = glowOn ? settings : 0; levels 2 / 0;
  highlight clamp 1; view fog off; dynamic resolution off;
  max scale 100; aurora active = showSky && showSkyAurora &&
  skyAuroraEnabled; god-rays active = showSky && showGodRays
  && godRaysEnabled; god-rays strength = showGodRays ?
  intensity : 0; refraction off.

## Qt 6 consumption (Linux parameters)

- One sky-dome draw at 1050 m, depth-tested, device domain;
  the four sky materials share the dome (aurora, clouds,
  stars additive/transparent, god rays additive screen-space
  at −1050 m clip depth). Foreground geometry occludes them
  through the depth buffer — no manual far-plane pin.
- Post-process / bloom / fog plans are resolved per sync
  from the policy and applied only when the plan CHANGES
  (the trunk keeps `appliedPostProcessPlan` /
  `appliedViewFogPlan` and returns early on equality).
- The diagnostics telemetry section is the renderer health
  readout for the status bar / diagnostics dialog: backend,
  post-processing + tone mapping, bloom (strength/levels/
  highlight), view fog, dynamic resolution + max scale,
  aurora / god-rays activity, refraction pass.
- The six new `RenderDebugFilter` toggles surface in the
  Diagnostics 3D debug UI alongside the existing layer
  toggles (showSky etc.); `showFilamentViewFog` is a
  diagnostics-only switch, OFF by default, never a user
  graphics preference.
- Dynamic-resolution enablement is the AND of the user
  graphics setting and the filter; flipping it marks the
  resolution dirty.

## Renderer remainder (specified, not built)

- The Linux Filament materials themselves (`.mat` sources
  compiled for the Linux Filament/Vulkan path) — the Android
  `.mat` sources are NOT copied into this repo (D-C369-6);
  the Linux material compile + load path is a later chunk.
- `MobileMaterialCompiler.loadOrCompile` is Android-only
  (filamat-android); the Linux equivalent (host-side filamat
  or precompiled `.filamat`) is unpinned.
- Filament light entities, spot projection, multi-light
  batching and spot shadow maps remain the E-3 renderer
  remainder.
- Live legs (all wait on the base `.so` export + a Filament
  3D view): dome occlusion vs scripted foreground geometry
  at 512 m draw distance; cloud premultiply (no white veil
  at alpha 0); god-rays retune vs the old values; post-process
  plan changes applying only on change; view-fog ON leg
  (diagnostics switch, Z-up safe — no white haze oval);
  telemetry section in a real diagnostics snapshot.

## Must-not-copy rules

- NEVER pin a sky layer with `clip.xyww` / z/w = 1.0 — under
  reversed Z that is the NEAR plane, the exact bug 853f4c00
  fixes. The dome is a real 1050 m dome, not a far-plane pin.
- NEVER return a zero `baseColor` from a disabled sky layer —
  `discard`, or the layer writes a veil.
- NEVER copy the cloud shader without premultiplied alpha:
  `vec4(mapped * alpha1, alpha1)` is load-bearing for the
  transparent blend mode.
- NEVER enable Filament view fog as a user preference — it is
  diagnostics-only, OFF by default, and underwater it must
  stay off (Z-up water-fog shaders own that).
- NEVER present the 384 px cap, the 0.35 / 0.02 shaping, the
  0.65 god-rays scale or the view-fog literals as viewer
  values — they are trunk policy literals (D-C369-10).
- NEVER invent a glass-effects / ViewerHost symbol — that is
  cycle 370's half of this commit.

## Traps

- `SAFE_FILAMENT_BLOOM_LEVELS` is 3, NOT the glow resolve's
  level count (iterations × 2 = 4 at the defaults, clamped
  [3, 12]) — the policy overrides levels to 3 after
  resolving.
- The ON-plan bloom resolution is 384, NOT the glow buffer's
  512 — the policy caps it.
- `resolveGodRaysStrength`'s `showSky` is the FOLDED
  visibility (showSky && isolatedLocalId == null), not the
  raw filter toggle — passing the raw toggle double-counts
  nothing but misstates the gate.
- The GLES telemetry's `auroraSkyActive` / `godRaysActive`
  do NOT depend on `glowOn` — only the strength/levels/
  tone-mapping fields do.
- The old `syncAuroraFog` signature hash (density + falloff
  + colour + underwater) is GONE — the plan object IS the
  change detector now. Do not reintroduce the hash.
- `Materials.kt` still falls back to `load("clouds")` /
  `load("stars")` when the mobile compile returns null —
  the override is best-effort, not a hard dependency.

## Verification

`tools/materials_harness.cpp`: 223 checks, 0 failures,
compiles clean (`g++ -std=c++17 -Wall -Wextra`, zero
warnings). The five resolvers + defaults + layer predicates
+ GLES telemetry are pure and computed FOR REAL by the stub;
there is no session verb in this cycle (D-C369-1), so no
`base_not_linked` call exists to fail honestly — the honest
limit is stated instead: the Filament half of the telemetry
and the material compile/load path wait on the base `.so`
export + a Filament 3D view. Full suite: see
docs/VERIFICATION.md (cycle-369 record).

## Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base `.so` link (no C ABI
  export yet); live materials leg (dome occlusion, cloud
  premultiply, god-rays retune, view-fog ON leg, telemetry
  section) waits on the `.so` + the Filament 3D view.
- Linux Filament `.mat` sources + compile/load path (later
  chunk, D-C369-6).
- Cycle 370: the UI-shell half of 853f4c00 (glass effects
  state in ViewerHost + ClassicAppShells / LiquidGlassShaders
  / SkinNativeControls deltas).
