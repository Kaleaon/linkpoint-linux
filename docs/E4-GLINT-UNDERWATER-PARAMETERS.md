# E-4 PBR Water Glint + Underwater Surface Variant — Linux parameters

Design §6, water bullet; mirror cycle 37 (Dec 1, 2026). Landed in
Linkpoint-Android remote main 95f6a0fc (Dec 1, 2026, sessions
249/250: "PBR glint (blurMultiplier → roughness, incl. the ×2 bind)
+ gUnderWaterProgram surface variant (E-4 remainder, all-effects
audit, Phase 4 EEP polish)"). This closes G-FOG-1 + G-FOG-2 from
the cycle-32 water-fog chunk (docs/E4-WATER-FOG-PARAMETERS.md
§5). E-4 is CLOSED in the trunk.

This doc is the Linux consumption spec for the glint /
underwater C ABI contract in `include/linkpoint_base.h` (the "PBR
water glint + underwater surface variant" section):
`LpWaterGlint` + `lp_water_glint_roughness` /
`lp_water_glint_probe_lod` / `lp_water_glint_cubemap_levels` /
`lp_water_glint_specular` / `lp_water_glint_punctual_normal` /
`lp_water_glint_punctual_spec` / `lp_water_glint_resolve` and
`LpWaterUnderwaterParams` + `lp_water_underwater_resolve`. The
trunk reference was read via `git show 95f6a0fc:...` — never the
dirty Android working tree.

## 1. The model

### 1.1 The sun term is GGX, not Blinn-Phong

The viewer's sun term on water is GGX `pbrPunctual`
(`class1/deferred/deferredUtil.glsl:457-517`) called from
`class3/environment/waterF.glsl:321`, with `metallic = 1.0` (so
`diffuseColor = 0` and the term is purely specular),
`perceptualRoughness = blurMultiplier` (`waterF.glsl:289-291`),
the C++ bind `fmaxf(0, blurMultiplier) * 2`
(`lldrawpoolwater.cpp:254` — the only `blurMultiplier` occurrence
in the pool), and the `specular` uniform bound as
`WATER_SPECULAR <- light_diffuse` in `renderPostDeferred` (the
sun/moon light colour, normalised then scaled by
`1.5 + 6 * ground_proj_sq`). There is NO Blinn-Phong exponent
anywhere in the water path — the trunk's old fixed
`pow(..., 220.0) * 3.0` glint is gone.

`lp_water_glint_roughness(blurMultiplier)` is the bind:
`2 * max(0, blurMultiplier)`, clamped to [0, 1] (D-GLINT-L3 —
the viewer bind has no upper clamp, but a perceptual roughness
is definitionally 0..1 and the probe-lod computation needs a
bounded value; a setting above 0.5 saturates there — no stock
water setting does). The default water setting
(blurMultiplier 0.04) gives 0.08.

`lp_water_glint_punctual_spec` is the CPU reference of
`pbrPunctual` for the water case: `spec = F * G * D /
(4 * NdotL * NdotV)` and `nl = NdotL`, with the roughness floor
(`deferredUtil.glsl:468`, `LP_WATER_GLINT_ROUGHNESS_FLOOR` 8/255),
Schlick Fresnel (pow 5), Smith-Schlick-GGX occlusion, and the
GGX / Trowbridge-Reitz distribution. `specular_color` is the
LINEAR specular colour (`specular_linear`); `n` / `v` / `l` are
the flattened normal, surface→camera and surface→light
directions.

### 1.2 The distance-flattened punctual normal

`lp_water_glint_punctual_normal` is `waterF.glsl:321`:
`normalize(wavef + up * max(dist, 32.0) / 32.0 * (1.0 - vdu))`
with `vdu = clamp(-dot(viewVec, up) * 2, 0, 1)` (`:398`, `:411`),
`viewVec` the eye→surface vector and `up` the world +Z. In trunk
terms (`viewDir` is surface→camera, so `-viewDir` is the
eye→surface vector): `vdu = clamp(2 * viewDirZ, 0, 1)`,
`dist` the eye distance. Overhead (`viewDirZ = 1`) there is no
flattening; grazing (`viewDirZ = 0`) it grows with distance. The
viewer's `dist = max(dist, 5.0)` clamp (`:426`) does not affect the
factor (`max(dist, 32.0)` dominates), so it is not reproduced
here. The punctual term is clamped to 10 (`waterF:323`,
`LP_WATER_GLINT_PUNCTUAL_CLAMP`).

### 1.3 The probe mip

The probe mip is the class3 formula (`class3/deferred/
reflectionProbeF.glsl:749-750`, `doProbeSample`: `lod =
(1.0-glossiness)*reflection_lods`, consumed via `textureLod` in
`tapRefMap`; `sampleReflectionProbesWater :781-791`, no automatic
probes for water, void probe always included).
`class2/deferred/reflectionProbeF.glsl` (81 lines) has NO lod at
all — its water function samples
`texture(environmentMap, env_vec)` with no LOD (`:47-52`); that
is the probes-disabled form. The trunk applies the class3 lod
formula to its single cubemap anyway: the trunk's cubemap mip
chain IS the roughness chain, so
`textureLod(uEnvironmentMap, reflectDir, roughness * (levels - 1))`
with `levels - 1 = 6` for the 64px / 7-level cubemap; the analytic
`atmosphereColor` fallback takes no lod.

`lp_water_glint_probe_lod(roughness, levels)` is
`roughness * (levels - 1)`; `lp_water_glint_cubemap_levels(size)`
is `log2(size) + 1` (7 for the 64px default,
`LP_WATER_GLINT_CUBEMAP_BASE_SIZE` 64).

### 1.4 The underwater surface variant

The viewer's `gUnderWaterProgram` (`class3/environment/
underWaterF.glsl`, 87 lines; selected in
`lldrawpoolwater.cpp renderPostDeferred` when `cameraUnderWater()`,
sharing the `waterV` vertex shader with `gWaterProgram`) is the
stripped variant of the water program — no PBR, no atmospherics,
no fresnel, no blur, no reflection probes, no depth/shoreline
fade — just bump distortion, the exclusion mask, the framebuffer
sample (or fog colour) and water fog (`main()` :60-87).

The trunk has no screenTex framebuffer copy and no exclusionTex,
so there is nothing for the bump distortion to distort and no
mask — the trunk variant (`underwater.mat`) has no bump fetch at
all. What remains is the refracted fog colour (the same term
`water.mat` uses, the trunk's analogue of the framebuffer sample)
plus the WaterFog fog term in-shader
(`getWaterFogViewNoClip`, `waterFogF.glsl:40-73`, ported from
`WaterFog.kt`; the eye is always below the plane while this
material is bound, so only that branch is implemented). No
reflection, no glint, no fresnel. The viewer's water pass runs
with blending DISABLED (it overwrites the framebuffer with its
own screen sample); the trunk keeps its transparent blending (it
has no screen sample to overwrite with) and reuses `water.mat`'s
fog-density opacity — recorded deviation.

`lp_water_underwater_resolve` packs the seven `underwater.mat`
uniforms (`uFogColor` / `uFogDensity` / `uFogKS` / `uWaterHeight`
/ `uCameraPos` / `uSurfaceAmbient` / `uLightColor`) from the live
water settings (fog colour + already-modified density + ks +
water height), the live camera position, and the live surface
ambient + light colour (the E-1 snapshot's ambient / diffuse).
The shell pushes the result into the underwater material
instance EVERY sync — so the swap never shows stale values — and
swaps the water entity's material instance to the underwater
variant when `lp_water_fog_camera_under_water(eye_z,
water_height)` flips from the previous sync's value (the
viewer's pool selects `&gUnderWaterProgram` vs `&gWaterProgram`
per frame; the trunk swaps at the ~1/s sync cadence). The swap
decision reuses the cycle-32 detector — NO second under-water
predicate is declared (D-GLINT-L1).

## 2. Where the term lands (viewer-faithful — do not widen it)

- The glint term lands ONLY in the water surface material
  (`water.mat`): the GGX `punctual` term is added after the
  reflection mix (`mix(refracted, skyReflection * radianceScale,
  reflectance) + punctual`), with the roughness floored at 8/255,
  the specular linearised with the trunk's unlit 2.2-gamma pair,
  and `uLightColor` playing the `sunlit_linear` role
  (shadow/atten are 1.0 — no shadows yet, no attenuation).
- The probe mip lands ONLY in the water material's env-map
  sample: `textureLod(uEnvironmentMap, reflectDir,
  uReflectionLod)`. The analytic `atmosphereColor` fallback takes
  no lod.
- The underwater variant lands ONLY on the water entity, and
  ONLY while the eye is below the plane. It is a separate
  material instance, not a flag on the water instance.
- The fog term inside the underwater variant is the cycle-32
  WaterFog formula (`lp_water_fog_view_no_clip` /
  `lp_water_fog_apply` shape), in-shader; the eye-below branch
  only (the ray starts at the eye).

## 3. Qt 6 consumption (specified, not built)

Filament on Vulkan, over the base `linuxX64`/`linuxArm64` shared
library via this C ABI. The Linux shell mirrors the trunk's
`EnvironmentRenderer` sync shape:

- **Per-sync glint bind.** On every environment sync (~1/s),
  resolve the glint values with `lp_water_glint_resolve` from
  the live water setting (`blurMultiplier`) + the live light
  diffuse / direction (the E-1 snapshot) + the cubemap's level
  count (7 for the 64px default). Push the result into the water
  material instance: `uRoughness` (float), `uReflectionLod`
  (float), `uSpecular` (float3, the scaled light colour — the
  shader linearises it with the 2.2-gamma pair).
- **Per-sync underwater bind.** On the same sync, resolve the
  underwater values with `lp_water_underwater_resolve` and push
  all seven into the underwater material instance — every sync,
  whether or not the swap happens, so the swap never shows stale
  values.
- **Swap.** Keep the current variant in shell state (the trunk's
  `waterUnderwater` flag). When
  `lp_water_fog_camera_under_water(eye_z, water_height)` differs
  from the stored value, swap the water entity's material
  instance (Filament `RenderableManager.setMaterialInstanceAt`
  equivalent) and update the flag. The swap happens at the sync
  cadence, not per frame.
- **Linux parameters.** Resizable desktop window; keyboard-first
  (Tab/Enter/Esc navigate the 3D view and its panels); XDG config
  under `~/.config/linkpoint/` — no new key: the blurMultiplier
  arrives with the region water settings, not from a shell
  preference. No Settings row is added by this chunk.
- **Status-bar diagnostics (specified).** The 3D-view status bar
  may show the live glint state (roughness, probe lod) and which
  water variant is bound — a read-only display, never a control.
  No control is specified: nothing here is a knob.

## 4. Test vectors (transliterated from the trunk tests)

All vectors are in `tools/water_glint_harness.cpp` and pass
against the stub (78/78). The trunk's tests are
`WaterGlintTest.kt` (11 tests) + `WaterGlintMaterialTest.kt` (5
tests) + `WaterUnderwaterMaterialTest.kt` (4 tests); the material
tests are contract statements about the `.mat` sources (§6), not
runtime checks.

- **G1** `roughnessIsTwiceTheSetting` — 0.04 → 0.08 (the default
  water setting); 0.0 → 0.0; 0.5 → 1.0.
- **G2** `roughnessClampsNegativeAndAboveOne` — -1.0 → 0.0; 0.6 →
  1.0; 2.0 → 1.0.
- **G3** `probeLodIsRoughnessTimesMaxLevel` — levelsFor(64) = 7,
  levelsFor(1) = 1; probeLod(0.08, 7) = 0.48; (0.0, 7) = 0.0;
  (1.0, 7) = 6.0; (0.5, 1) = 0.0.
- **G4** `specularIsScaledLightColour` — sun (0.7342, 0.7815,
  0.8999) overhead → (0.78672, 0.83740, 0.96427); at the horizon
  → (3.93360, 4.18702, 4.82137). 1.5x overhead, 7.5x at the
  horizon.
- **G5** `zeroLightStaysZero` — zero light stays zero.
- **G6** `punctualNormalFlattensWithDistanceAtGrazing` — grazing
  (viewDirZ 0) at 64 m on (0.6, 0, 0.8) → (0.20953, 0, 0.97780).
- **G7** `punctualNormalIsUnchangedOverhead` — overhead (viewDirZ
  1) at 10 m: the normal is untouched.
- **G8** `ggxSpecOverheadSmooth` — n = v = l = +Z, roughness 0.08,
  white specular: spec = 1942.8094, nl = 1.0 (D = 1/(pi·α⁴),
  spec = D/4).
- **G9** `ggxSpecRough` — roughness 1.0, mid-grey specular: spec
  = 0.039789, nl = 1.0 (D = 1/pi, F = 0.5, G = 1).
- **G10** `ggxSpecAngled` — view 30° off the normal, light
  overhead, roughness 0.08: spec = (0.000670, 0.000586, 0.000503),
  nl = 1.0.
- **G11** `roughnessFloorApplies` — roughness 0.0 floors to
  8/255: identical spec to roughness 8/255.
- **Guards** (harness-only): cubemap levels for 0 / 3 / 63 → -1;
  probe lod with levels 0 → -1.0; specular NULL pointers → 1; a
  zero-length normal overhead → 1 (at grazing the flattening
  term rescues it to (0,0,1) — D-GLINT-L4); a zero l+v half
  vector → 1; resolve with levels 0 or NULL pointers → 1;
  underwater resolve NULL pointers → 1; the swap decision reuses
  the cycle-32 detector (19.9 → under, 20.0 / 20.1 → not).
- **Resolve** (harness-only, no trunk test — the
  EnvironmentRenderer sync shape): (blur 0.04, sun overhead, 7
  levels) → roughness 0.08, lod 0.48, specular the overhead
  WATER_SPECULAR; the underwater resolver packs all seven
  uniforms through unchanged (density 2.0^0.25, ks 1/0.85).

## 5. Gaps, open flags, and what is NOT in this chunk

- **O-FOG-1 (open flag, carried from the trunk, unchanged):**
  the postLighting hook's order vs postLightingColor (the s246
  projector term) inside Filament 1.53.4 is not pinned — a
  textured spot shining on an underwater masked face may escape
  the fog. No symbol is declared to settle it.
- **G-GLINT-1 (recorded deviation, trunk-side):** the effective
  roughness is clamped to [0, 1] although the viewer bind has no
  upper clamp (D-GLINT-L3). A water setting above blurMultiplier
  0.5 saturates at roughness 1.0; no stock water setting does.
- **G-GLINT-2 (recorded deviation, trunk-side):** the trunk keeps
  transparent blending on the underwater variant while the
  viewer's water pass runs with blending DISABLED; the trunk has
  no screen sample to overwrite with. The Linux shell inherits
  the deviation when it ships its own material set.
- **G-GLINT-3 (Linux follow-up):** the water surface itself seen
  from below is the underwater variant — but the framebuffer
  sample that fogs opaque objects (`waterF.glsl:282-283`,
  G-FOG-6) is still a later chunk; this contract covers only the
  object-side fog term + the surface variant.
- **D-GLINT-L1** — pure-only, like D-FOG-L1: no session function,
  no material-instance symbol; the swap decision reuses
  `lp_water_fog_camera_under_water`.
- **D-GLINT-L2** — the glint functions are `double`, mirroring
  WaterGlint.kt's `Double`, so the trunk goldens reproduce
  exactly; the rest of the header is float.
- **D-GLINT-L4** — degenerate inputs are caller errors, except
  the zero-normal rescue: a zero input normal degenerates only
  overhead (factor 0); at any other angle the +z flattening term
  rescues it to (0, 0, 1).
- **D-GLINT-L5** — probe_lod returns -1.0 and cubemap_levels
  returns -1 for an unusable level count / size — sentinels, not
  errors, because both are value functions with no error channel.
- **Freeze delta:** +0 session names (pure-only, D-GLINT-L1);
  the freeze stands at 211 standalone / 221 standing order
  (after the +5 from the script-dialog section this cycle),
  PROPOSED-ONLY (the B8 claim owns the running total). Eight new
  pure function names (`lp_water_glint_roughness`,
  `lp_water_glint_probe_lod`, `lp_water_glint_cubemap_levels`,
  `lp_water_glint_specular`, `lp_water_glint_punctual_normal`,
  `lp_water_glint_punctual_spec`, `lp_water_glint_resolve`,
  `lp_water_underwater_resolve`) + two structs (`LpWaterGlint`,
  `LpWaterUnderwaterParams`) + six constants.

## 6. Material-presence vectors (WaterGlintMaterialTest, WaterUnderwaterMaterialTest, WaterReflectionEnvTest)

These are contract statements about the `.mat` sources, not
runtime checks — Linux ships no `.mat` files, so the harness does
not probe them. They are verified by reading the trunk sources at
95f6a0fc (`git show 95f6a0fc:materials/...`) and recorded here so
the Linux material set, when it ships, can be checked against the
same list:

- **M-G1** `glintUniformsDeclared` — `water.mat` declares
  `uRoughness` (float), `uReflectionLod` (float), `uSpecular`
  (float3).
- **M-G2** `noFixedExponentGlint` — `water.mat` contains no
  `220.0`, no `glint * 3.0`, no `float glint` at all.
- **M-G3** `ggxTermsPresent` — `water.mat` contains the roughness
  floor (`max(materialParams.uRoughness, 8.0 / 255.0)`),
  `float alphaRough = rough * rough;`, the Schlick Fresnel pow 5,
  the GGX distribution (`roughSq / (3.14159265 * fDen * fDen)`),
  the spec denominator `/ (4.0 * nDotL * nDotV)`, the clamp to 10
  (`clamp(nDotL * specTerm, vec3(0.0), vec3(10.0))`), and the
  punctual added to the colour (`+ punctual;`).
- **M-G4** `punctualNormalIsDistanceFlattened` — `water.mat`
  contains `float vdu = clamp(2.0 * viewDir.z, 0.0, 1.0);`, the
  flattened normal (`vec3 puncN = normalize(normal + vec3(0.0,
  0.0, 1.0) * (max(distanceToCamera, 32.0) / 32.0 * (1.0 -
  vdu)));`), and the specular linearised with the unlit 2.2 pair
  (`pow(materialParams.uSpecular, vec3(2.2))`).
- **M-G5** `envMapSampledWithProbeLod` — `water.mat` contains
  `textureLod(materialParams_uEnvironmentMap, reflectDir,
  materialParams.uReflectionLod)` and NO plain
  `texture(materialParams_uEnvironmentMap, reflectDir)` sample.
- **M-U1** `underwaterMaterialIsUnlitTransparent` —
  `underwater.mat` is named `underwater`, `shadingModel : unlit`,
  `blending : transparent`.
- **M-U2** `fogUniformsDeclared` — `underwater.mat` declares
  `uFogColor` (float3), `uFogDensity` (float), `uFogKS` (float),
  `uWaterHeight` (float), `uCameraPos` (float3),
  `uSurfaceAmbient` (float3), `uLightColor` (float3).
- **M-U3** `fogTermPresent` — `underwater.mat` contains the
  NoClip core (`float t1 = -kd * pow(0.98, ks * e0);`,
  `float t3 = pow(0.98, t2 * l) - 1.0;`,
  `pow(min(t1 / t2 * t3, 1.0), 1.0 / 1.7)`,
  `float fogD = pow(0.98, l * kd);`,
  `color = color * fogD + fogLinear * fogL;`) and the refracted
  fog colour (`(materialParams.uSurfaceAmbient +
  materialParams.uLightColor * 0.6)`).
- **M-U4** `strippedVariantHasNoReflectionOrGlint` —
  `underwater.mat` contains no `materialParams_uEnvironmentMap`,
  no `materialParams_uNormalMap`, no `materialParams_uRoughness`,
  no `materialParams_uSpecular`, no `materialParams_uFresnelScale`,
  no `texture(` call at all, and no `textureLod(` call at all.
  (The header comment names the absent features, so a naive word
  check would trip on the comment — the s209 lesson; these
  assertions target code identifiers, not words.)
- **M-R1** (WaterReflectionEnvTest, session 249) — the cubemap
  sample is tone-mapped through the lod form
  (`toneMapSky(textureLod(materialParams_uEnvironmentMap,
  reflectDir, materialParams.uReflectionLod).rgb)`); the GGX
  punctual is added after the mix
  (`vec3 punctual = clamp(nDotL * specTerm, vec3(0.0), vec3(10.0))
  * materialParams.uLightColor;` and `vec3 color = mix(refracted,
  skyReflection * radianceScale, reflectance) + punctual;`); the
  old `glint * 3.0` line is gone.

## 7. Live legs (against the real .so, once the base exports the ABI)

- **L1 glint leg:** the sun glint over the water reads the G8/G9
  goldens at roughness 0.08 (default blurMultiplier 0.04);
  roughening the water (blurMultiplier 0.5) saturates the
  roughness at 1.0 and the probe lod at 6.
- **L2 probe-mip leg:** the reflection sharpens as the roughness
  falls (lod 0 at roughness 0, lod 6 at roughness 1).
- **L3 underwater-swap leg:** the eye crossing the plane swaps
  the water entity to the underwater variant (fog colour
  dominates, nearly opaque); crossing back restores the water
  variant; the underwater uniforms track the live fog state every
  sync.

All three wait on the base `.so` link + a live session + the
Filament 3D view. No live leg is claimed by this cycle.

## 8. Decisions carried

- **K-GLINT-1** — the sun term is GGX `pbrPunctual` with metallic
  1.0 (purely specular). There is NO Blinn-Phong exponent
  anywhere in the water path.
- **K-GLINT-2** — the roughness bind is `2 * max(0,
  blurMultiplier)`, clamped to [0, 1] (D-GLINT-L3).
- **K-GLINT-3** — the probe mip is the class3 rule
  (`lod = (1-gloss) * reflection_lods`); the class2 form has no
  lod and is the probes-disabled form, not copied.
- **K-GLINT-4** — the underwater variant is a separate stripped
  material instance swapped at the sync cadence, not a flag on
  the water instance; its uniforms ride every sync.
- **K-GLINT-5** — the swap decision reuses
  `lp_water_fog_camera_under_water`; no second under-water
  predicate exists.
