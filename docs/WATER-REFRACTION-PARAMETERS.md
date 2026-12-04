# Screen-space refraction consumption on water

Mirror cycle 118 (Dec 3, 2026): Killer Frost water prims, spec §3
keys R/D/P (Phase 5 track, step (c)+(d)) — the shader half the
cycle-117 render-target scaffold was built for. Trunk:
Linkpoint-Android remote main 11b5e5d2 (parent 9ec76b87;
"feat(water): screen-space refraction — water.mat samples the
RefractionPass texture (R/D/P)").

## 1. Trunk provenance (verified this cycle)

- Commit 11b5e5d232e541f457659d74e1d92e80a34f52e5, parent
  9ec76b8764c92d125aded992f11fd2628753b171 — fetched via the
  GitHub API (gh_fetch.py, PAT route), NOT from the stale
  local Android tree.
- Files in 11b5e5d2 (9, +422/−23): `materials/water.mat`
  +64/−1, `app/.../assets/materials/water.filamat` (recompiled
  with matc 1.81), `app/.../world/WaterPrimRenderer.kt`
  +64/−1, `EnvironmentRenderer.kt` +57/−0, `WorldRenderer.kt`
  +11/−0, `core/.../scene/WaterPrimRefraction.kt` +16/−17,
  `WaterPrimRender.kt` +5/−4, `app/.../world
  /WaterRefractionMaterialTest.kt` (new, +195, 11/11),
  `core/.../WaterPrimRefractionTest.kt` +10/−0 (11/11).
- All eight source blobs SHA-1-verified by recomputation
  (git blob frame): water.mat 5570e66d…, WaterPrimRefraction.kt
  5504fd3a…, WaterPrimRender.kt 3e8e7061…, WaterPrimRenderer.kt
  3148b86f…, EnvironmentRenderer.kt b150854e…, WorldRenderer.kt
  69e63ee2…, WaterRefractionMaterialTest.kt df332104…,
  WaterPrimRefractionTest.kt 61c94cd6…. The .filamat blob
  40ab81a6… (33,157 B) also SHA-1-verified: SREV_TAM header,
  material version 81, `shadingModel : unlit` (water.mat
  :10), sampler table uNormalMap 1 / uNormalMap2 2 /
  uEnvironmentMap 3 / uRefractionMap 4 — binding 4 read from
  the binary, not assumed.
- Trunk verification: verify-plan.sh scoped ALL RUNS OK (176
  core + 61 material tests) + WORLD COMPILE OK.
- Saved in the goal hidden_files/scratch-c118-linux/ (the
  eight .kt/.mat sources + water.filamat + commit.json +
  compare.json + diff.txt).

## 2. The trunk test vectors

WaterRefractionMaterialTest 11/11 + the new
WaterPrimRefractionTest test (11/11). The material test is a
source-text test against water.mat + the renderer sources;
this cycle encodes the same constants + the same formulas
through the C pure helpers in
tools/water_refraction_harness.cpp (59 [ok] checks), and the
new resolver test as T11 in tools/r_d_p_refraction_harness.cpp.

| # | Trunk test | What it pins |
|---|-----------|--------------|
| M1 | refractionUniformsDeclared | Six uniforms: uRefractionMap sampler2d, uUseRefraction float 0.0, uRefractionOffset float 0.0, uRefractionEta float 0.0, uRefractionDispersion float 0.0, uRefractionDepth float 1.0 |
| M2 | refractionSampleUsesScreenUv | Sample UV is `getNormalizedViewportCoord().xy` (builtin returns a vec3 in this Filament version) |
| M3 | simpleModeOffsetsByWaveNormal | SIMPLE: offsetDir = normal.xy; green sampled at the base offset |
| M4 | iorModeRefractsViewRay | IOR: `refr = refract(-viewDir, normal, eta)`; zero ray falls back to the wave normal (`dot(refr, refr) > 0.0001`) |
| M5 | dispersionSpreadsChannels | Red at (1 + P), green at 1, blue at (1 − P) the offset |
| M6 | depthFogsSampleTowardAnalyticTint | `refractFog = 1.0 - exp(-fogDensity * 0.6 * depth)`; `refracted = mix(sampled, refracted, refractFog)` |
| M7 | refractionBlockOrdering | Block after the analytic refracted colour, before the caustics modulation (which still applies to the sampled colour) |
| M8 | useRefractionReadInExactlyOnePlace | uUseRefraction read exactly once (the block gate) |
| M9 | primRendererBindsAndResolvesRefraction | WaterPrimRenderer.bindRefractionMap + per-sync resolve + four uniform sets |
| M10 | regionRendererBindsAndResolvesRefraction | EnvironmentRenderer.bindRefractionMap + per-sync resolve + four uniform sets |
| M11 | worldRendererBindsRefractionTextureToBothWaters | syncEnvironment binds RefractionPass.texture to both waters |
| R11 | iorEtaInvertsBelowWater | IOR eta 1.33 below the surface, 1/1.33 above it |

## 3. The model

`LpWaterRefractionBind` + `lp_water_refraction_bind_resolve`
(pure — the stub computes it for real) +
`lp_water_refraction_fog_factor` (pure) +
`lp_water_refraction_sample_active` (pure) +
`lp_region_water_bind_refraction_map` /
`lp_water_prim_bind_refraction_map` (session verbs, +2) +
the existing `lp_water_prim_refraction_resolve` (eye-side-aware
eta since this cycle — no new plan symbol):

- **Uniforms (water.mat, v81 unlit).** uRefractionMap
  (sampler2d, binding 4), uUseRefraction (float, default 0.0),
  uRefractionOffset (float, default 0.0), uRefractionEta
  (float, default 0.0), uRefractionDispersion (float, default
  0.0), uRefractionDepth (float, default 1.0 — the same
  shallow-water default as the resolver). uUseRefraction 0
  until the first bind lands, so unbound water renders
  exactly as before.
- **The sample.** The fragment's screen UV is where the
  water fragment lands on screen, so the sample is the scene
  behind the surface at that point. SIMPLE offsets by the
  wave normal (`normal.xy *` the resolved scale). IOR
  refracts the view ray by Snell's law
  (`refract(-viewDir, normal, eta)` — eta 1/1.33 above, 1.33
  below) and offsets by the refracted ray's xy, falling back
  to the wave normal on total internal reflection (refract
  returns the zero vector; the trunk tests
  `dot(refr, refr) > 0.0001`). Dispersion samples the three
  channels at the resolver's spread (1 + P, 1, 1 − P).
- **The fog term.** The sample is the scene WITHOUT water
  fog, so it is fogged toward the analytic tint by the
  refracted ray's path through the water column:
  `1 - exp(-fogDensity * 0.6 * D)`, the same exponential
  shape and the same 0.6 fog-path constant as the opacity
  term, with the resolved depth D in place of the
  view-path length — murky water (or a deep D) keeps the
  analytic tint, clear shallow water shows the scene. The
  caustics modulation still applies to the sampled colour;
  the fresnel mix with the sky reflection, the glint and
  the opacity alpha are unchanged.
- **The bind.** Identity-gated, the same pattern as the
  cubemap bind. Called from WorldRenderer.syncEnvironment
  beside the cubemap bind, outside the IBL if/else (the
  pass renders regardless). The texture is
  RefractionPass.texture, or null before the first resize.
  A null bind leaves the analytic path in place (the flag
  stays 0, so the texture is never read). The region
  renderer keeps the enabled flag and flips uUseRefraction
  only on a real bind/unbind, never per sync; the prim
  renderer sets uUseRefraction 1/0 per instance on every
  bind call, and a prim created after a bind starts in the
  bound state. Both water kinds always see the same
  texture in the same sync.
- **The per-sync plan.** Set unconditionally every sync
  like the other water uniforms; the shader only reads
  them while uUseRefraction is 1. The prim plan resolves
  from the description (refractionAbove/Below/Mode/Depth/
  dispersion) with eye_below = camera_z < plan.waterLevel.
  The REGION plan resolves from the EEP water's a/b scales
  with mode null, depth null → 1.0 m, dispersion null → 0,
  and eye_below = camera_z < waterHeight — i.e. the region
  water is the same pure helper called with the EEP
  defaults (0.0299 / 0.2), not a second resolver.
- **Initial state.** White placeholder + uUseRefraction 0
  on the region instance at creation and on every prim
  instance at create — the analytic path until the first
  bind lands.
- **What does NOT consume R/D/P.** The underwater variant
  (underwater.mat) has no surface to refract through; the
  finite-box walls have no wave terms. Neither binds the
  texture.

## 4. What moves with refraction consumption (and what does not)

- The cycle-112 resolver gains the eye-side-aware eta:
  IOR mode now returns 1/1.33 above the surface and 1.33
  below it (the shader takes the plan's eta straight, so
  the resolver — not the shader — owns the side). SIMPLE
  still carries no eta. The R/D/P doc §3 and §8 carry the
  UPDATE cycle 118 notes; the resolver harness gains T11.
- The cycle-117 scaffold's "texture is unconsumed" record
  is struck: water.mat now declares the sampler and reads
  it. The render-target doc + header section carry the
  UPDATE cycle 118 notes. The scaffold itself (layer,
  target shape, pass lifecycle) is unchanged.
- What does NOT move: no Filament Texture / RenderTarget /
  View handle symbol (Filament-owned objects stay
  shell-side); no per-eye / stereo pass symbol (mono path
  only — stereo samples the last mono-pass texture); no
  underwater-variant or finite-box-wall symbol; no
  double-tone-mapping / transparent-ghost fix symbol (the
  two known-unverified points are open items, §8); no
  region-water plan symbol (the region plan IS the
  existing resolver); no per-frame tick symbol beyond the
  sync (the sync IS the cadence); no Qt symbol (Qt 6 owns
  only the surrounding UI). UPDATE cycle 119: the per-eye
  pass HAS now landed — e5839404; the contract lives in
  the header PER-EYE REFRACTION PASS section + docs
  /PER-EYE-REFRACTION-PARAMETERS.md, and §8 item 3 above
  is struck.

## 5. The feed

No feed change. The feed builder's signature is frozen by
the cycle-95 harness — R/D/P ride the sync from the entry
params, not the feed. The bind takes the
RefractionPass.texture the shell already owns (or NULL
before the first resize); the shell never invents a
handle.

## 6. Exclusions

- No Filament Texture / MaterialInstance / engine symbol.
- No per-eye / stereo pass symbol.
- No underwater-variant symbol, no finite-box-wall symbol.
- No water.mat / underwater.mat GLSL symbol (the shader
  text is pinned on the CPU side through the constants +
  pure helpers, not carried on the ABI).
- No double-tone-mapping / transparent-ghost fix symbol.
- No region-water plan symbol (see §3).
- No per-frame tick symbol beyond the sync.

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

- The 3D view (Filament/Vulkan) consumes the contract when
  the base export lands: per sync, bind the refraction
  target's texture into the region water and every
  prim-water instance beside the cubemap bind (same call
  site, same sync, outside the IBL branch); set the four
  plan uniforms from the resolved plan per water surface
  (prim: description keys; region: EEP scales + SIMPLE
  defaults); the shader samples the behind-water scene
  with the resolved offset and fogs it toward the analytic
  tint by 1 − exp(−fogDensity * 0.6 * D).
- Linux parameters: resizable desktop window (the pass's
  render target resizes with it — the bind re-fires on the
  fresh Texture identity after a resize, which the
  identity gate handles); keyboard-first (no refraction UI
  control in this chunk — the keys are description-driven,
  not user-facing knobs); XDG config `~/.config/linkpoint/`
  holds no refraction setting (nothing to persist — the
  values live in prim descriptions + EEP + the pass
  target); password never stored (unchanged by this chunk).
- A future Preferences → Graphics → Water page may expose
  the pass's quality (SIMPLE vs IOR) as a viewer-side
  override — that is a shell decision for a later chunk,
  not this contract: the resolver always honours the
  description's R.

## 8. Known unverified points (carried, not fixed)

From the water.mat comment, recorded in the header and here
as open items — the trunk records them as open, and so does
this contract:

1. **Possible double tone-mapping of the sample.** The
   refraction texture is sampled raw — if the refraction
   View tone-maps its target, the sample is
   double-tone-mapped through the main view. Settles when
   a device/CI run proves the refraction View's
   tone-mapping path (BF-WR-2).
2. **The transparent-blend ghost at low opacity.** The
   transparent blend still composites the live framebuffer
   behind the surface under the sampled colour, so a faint
   un-offset ghost remains at low opacity. Settles when a
   device run measures it against the analytic path
   (BF-WR-3).
3. **Stereo samples the last mono-pass texture — CLOSED
   cycle 119.** The stereoscopic preview renders its own
   per-eye refraction pass and binds that eye's texture
   before each eye's main render, so each half samples
   the scene from its own eye (e5839404; contract in the
   header PER-EYE REFRACTION PASS section + tools
   /per_eye_refraction_harness.cpp + docs
   /PER-EYE-REFRACTION-PARAMETERS.md).

## 9. Traps (do not "fix" them)

- uUseRefraction 0 until the first bind lands — unbound
  water renders EXACTLY as before, and a null bind never
  reads the texture.
- The gate is uUseRefraction > 0.5, not != 0 — the flag is
  a float and 0.5 itself does NOT sample.
- The fog constant is 0.6, the SAME constant as the opacity
  term — do not "correct" it to 1.0.
- D is the PATH LENGTH through the water column (the
  resolved depth), not the view-path length and not the
  camera distance.
- eta is eye-side-aware in the RESOLVER — the shader takes
  the plan's eta straight and never inverts it itself.
- The TIR fallback tests dot(refr, refr) > 0.0001, not
  refr != 0 — a near-zero refracted ray still falls back
  to the wave normal.
- Dispersion P = 1 zeroes the blue channel's offset
  (1 − P = 0), it does not invert it.
- The region plan is the EEP scales + SIMPLE defaults —
  the region water has no description and never takes a
  prim's R/D/P keys.
- The underwater variant and the finite-box walls do NOT
  consume R/D/P.
- The bind is identity-gated — a resize rebuilds the
  target as a fresh Texture object, so an identity check
  IS the rebind trigger.
- Stereo samples the LAST mono-pass texture (no per-eye
  pass yet).
- `LP_WATER_PRIM_REFRACTION_IOR` is the enum member (mode
  IOR = 1), NOT the constant — the IOR constant is
  `LP_WATER_PRIM_REFRACTION_IOR_VALUE` (1.33f).

## 10. Live legs

All wait on the base C ABI export (no .so link yet) + Qt 6
+ the Filament 3D view + a live session with scripted water
prims. No shell has drawn a live refraction leg on screen yet.

- L-WR-1: unbound water — before the first resize the
  region water and a prim show the analytic tint exactly
  (uUseRefraction 0, white placeholder bound).
- L-WR-2: first bind — after the first resize both waters
  sample the RefractionPass texture in the same sync
  (uUseRefraction 1 on both).
- L-WR-3: resize rebind — a window resize rebuilds the
  target as a fresh texture; the next sync rebinds on the
  identity move, no stale texture.
- L-WR-4: SIMPLE offset — a prim with R s shows the scene
  behind it offset by the wave normal × the resolved scale
  (a above, b below the surface).
- L-WR-5: IOR bend — a prim with R i bends the view ray
  (eta 1/1.33 above, 1.33 below); the bend inverts as the
  camera ducks under the surface.
- L-WR-6: dispersion — P 0.5 splits red/blue around green
  on the sampled offset; P 1 zeroes blue.
- L-WR-7: depth fog — D 5 vs D 0.1 changes how far the
  sample is fogged toward the analytic tint
  (1 − exp(−fogDensity * 0.6 * D)).
- L-WR-8: region water — the EEP scales (0.0299 / 0.2)
  drive the region plan with SIMPLE defaults; the region
  water never takes a prim's R/D/P keys.
- L-WR-9: null bind — teardown restores the white
  placeholder and the analytic path (flag back to 0).
- L-WR-10: the three open items (§8) — tone-mapping path,
  low-opacity ghost, stereo last-texture behaviour, each
  checked on a device run.

## 11. Base follow-ups

- BF-WR-1: the base C ABI export itself (the standing
  blocker for every harness — the header stays a documented
  target contract until the export lands).
- BF-WR-2: double tone-mapping — prove the refraction
  View's tone-mapping path on a device/CI run.
- BF-WR-3: transparent-blend ghost — measure the
  low-opacity ghost against the analytic path on a device
  run.
- BF-WR-4: per-eye refraction pass for the stereoscopic
  preview (a cross-platform chunk, not a Linux-only one).
- BF-WR-5: the base port record — carry the bind + the
  plan uniforms through the draw sync when the export
  lands (the BF-WPD family).
