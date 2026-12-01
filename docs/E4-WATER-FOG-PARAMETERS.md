# E-4 Water Fog — Linux parameters

Design §6, underwater bullet; mirror cycle 32 (Dec 1, 2026). Landed in
Linkpoint-Android remote main 06997212 (local d137723, tree dec335ab;
parent 1840ac32; Android sessions 247/248, COMPLETE ~09:06 CST).
Pinned official viewer cf58687 (full cf5868712b8a6cad93f7bdca550206a318f6c7fa):
`waterFogF.glsl` (144 lines), `LLSettingsVOWater::applySpecial`
(`llsettingsvo.cpp:1063+`, `:1123`, `:1130-1131`),
`getModifiedWaterFogDensity` (`llsettingswater.cpp:378-401`),
`cameraUnderWater` (`llviewercamera.cpp:700-721`), `DEFAULT_WATER_HEIGHT`
(`indra_constants.h:158`), `WATER_FOG_LIGHT_CLAMP` (`llsettingsvo.h:149`,
defined `llsettingsvo.cpp:916`).

This doc is the Linux consumption spec for the E-4 C ABI contract in
`include/linkpoint_base.h` (the "Water fog" section): `LpWaterFog` +
`lp_water_fog_camera_under_water` / `lp_water_fog_modified_density` /
`lp_water_fog_ks` / `lp_water_fog_view_no_clip` / `lp_water_fog_apply` /
`lp_water_fog_resolve`. The trunk reference was read via
`git show d137723:...` — never the dirty Android working tree (session
249's PBR-glint work is in flight there).

## 1. The model

The viewer fogs objects seen through water with an eye-space computation
(`waterPlane` in eye space, `pos` the eye-space fragment position). The
trunk ports it to world space (Z up): the eye→fragment ray replaces the
eye-space `pos`, the plane is `z = waterHeight`, and `waterPlane.w > 0`
(eye above) becomes the ray–plane intersection while the eye-below case
starts the ray at the eye — the same two branches as the viewer
(`waterFogF.glsl:91`: `int_v = waterPlane.w > 0.0 ? view *
waterPlane.w/es : vec3(0.0)`).

Per fragment (below the plane only):

- `view = normalize(frag - eye)`, `es = -view.z`
- `e0 = max(waterHeight - eyeZ, 0)` — the eye depth below the surface
- `int_v` — the ray–plane intersection when the eye is above, the eye
  itself when below
- `depth = |frag - int_v|`, `l = max(depth, 0.1)`
- `kd` = the (already modified) density, `ks` = `waterFogKS`
- `t1 = -kd * 0.98^(ks * e0)`, `t2 = kd + ks * es`,
  `t3 = 0.98^(t2 * l) - 1`
- `L = min(t1/t2 * t3, 1)^(1/1.7)`, `D = 0.98^(l * kd)`
- the fragment colour is multiplied by `D` and the linear fog colour × `L`
  is added (`applyWaterFogViewLinearNoClip`, `waterFogF.glsl:94-100`).

Constants (all pinned, none a knob):

| Constant | Value | Source |
| --- | --- | --- |
| `LP_WATER_FOG_F` | 0.98 | `waterFogF.glsl:111`, `F = 0.98` |
| `LP_WATER_FOG_LIGHT_CLAMP` | 0.3 | `WATER_FOG_LIGHT_CLAMP`, `llsettingsvo.h:149` |
| `LP_WATER_FOG_DEFAULT_HEIGHT` | 20.0 | `DEFAULT_WATER_HEIGHT`, `indra_constants.h:158` |
| `LP_WATER_FOG_DEFAULT_DENSITY` | 2.0 | `Env.DEFAULT_WATER.fogDensity` |
| `LP_WATER_FOG_DEFAULT_FOG_MOD` | 0.25 | `Env.DEFAULT_WATER.fogMod` |
| `LP_WATER_FOG_DEFAULT_COLOR_*` | (0.0156, 0.149, 0.2509) | `Env.DEFAULT_WATER.fogColor`, parsed sRGB |
| `LP_WATER_FOG_MIN_PATH_LENGTH` | 0.1 | `waterFogF.glsl`: `l = max(depth, 0.1)` |
| `LP_WATER_FOG_LIGHT_EXPONENT` | 1.7 | `waterFogF.glsl`: `L = min(..., 1)^(1/1.7)` |

The default fog colour linearises to (0.001207, 0.019419, 0.051265) under
the sRGB EOTF — so a wrong constant or a swapped branch moves a pinned
value, not just a property.

### 1.1 Camera-under-water detection

`lp_water_fog_camera_under_water(eyeZ, waterHeight)` — `cameraUnderWater`
(`llviewercamera.cpp:700-721`): mirror pass or no region returns false in
the viewer; otherwise `origin.z < region->getWaterHeight()`. The trunk has
no mirror pass, so this is just the height comparison, STRICTLY below
(eyeZ == waterHeight is NOT under water). NOT ported: the viewer's
`updateCameraLocation` keeps the camera 0.2 m (`MIN_DIST_TO_WATER`)
above/below the surface — the trunk camera may sit exactly at the plane.

### 1.2 Modified density

`lp_water_fog_modified_density(density, fogMod, underwater)` —
`getModifiedWaterFogDensity` (`llsettingswater.cpp:378-401`): above water
the raw density is returned unchanged; only when underwater AND
`fogMod > 0` does it modify — the modifier is clamped to [0,10] (:384),
the density is set to 1.0 if it is negative and the modifier is
non-integer (:394, BUG-233797/233798), then `density = pow(density,
fogMod)` (:398). The default fogMod is 0.25, so the default density 2.0
becomes 2.0^0.25 underwater and stays 2.0 above.

### 1.3 waterFogKS

`lp_water_fog_ks(lightDirZ)` — `waterFogKS = 1 / max(light_dir.z, 0.3)`
(`llsettingsvo.cpp:1123`). `light_dir_z` is the Z component of the
normalised sun/moon light direction (`SkyState.lightDirection[2]`, the
same snapshot the E-1 cycle already wires).

### 1.4 The per-sync resolver

`lp_water_fog_resolve(density, fogMod, underwater, lightDirZ, fogColor,
waterHeight, &out)` fills an `LpWaterFog` — the C carrier for the trunk's
`Lighting` fog fields (`Materials.kt`: fogColor / fogDensity / fogKS /
waterHeight) — mirroring the EnvironmentRenderer sync (session 247): the
density is modified for the underwater state here (the viewer's
`getModifiedWaterFogDensity`, applied in
`LLSettingsVOWater::applySpecial`, `llsettingsvo.cpp:1130-1131`) and ks is
`1 / max(lightDirection.z, 0.3)`; the fog colour and water height pass
through unchanged. The eye position itself is NOT part of this struct —
the shell pushes it per frame with the fog parameters (the trunk's
`Materials.refog`), so the fog tracks the live camera rather than the
~1/s sync cadence.

## 2. Where the term lands (viewer-faithful — do not widen it)

The viewer's `applySkyAndWaterFog` is called ONLY in the alpha/blend
passes (`fullbrightF.glsl:92` IS_ALPHA, `materialF.glsl:419` BLEND,
`alphaF.glsl:305`, `pbralphaF.glsl:214`,
`pbrmetallicroughnessF.glsl:318` ALPHA_BLEND) — never on the opaque lit
path, whose objects are fogged through the water surface's framebuffer
sample (`waterF.glsl:282-283`). So the trunk fogs `prim_blend.mat` +
`prim_lit_mask.mat` only; `prim_lit.mat` (opaque), `terrain.mat` and
`prim.mat` get no term. Above-water fragments are unchanged in the trunk
(the viewer would run `atmosFragLighting` there; the trunk has no such
term — E-2 CLOSED).

The two fogged materials apply the term differently, and the difference
is a shader detail, not a second C function:

- `prim_blend.mat` (transparent unlit) is display-encoded end to end (the
  hand-rolled model gamma-encodes with pow 1/2.2), so its fog linearises
  the colour with pow 2.2, applies the viewer formula, and re-encodes —
  a trunk adaptation, not the viewer's exact sRGB EOTF. The fog runs in
  the material function on the final colour:
  `material.baseColor = vec4(waterFog(finalColor, getWorldPosition()),
  c.a)`.
- `prim_lit_mask.mat` (masked lit) fogs in the `postLighting` hook on the
  LINEAR pre-tone-mapping colour, so the viewer formula applies verbatim
  (multiply by D, add the linear fog colour × L). This is the hook
  `postLightingColor` (additive only) cannot express.

`lp_water_fog_apply` is the viewer formula (the trunk's
`WaterFog.applyWaterFog`); the blend gamma pair is shader-side.

## 3. Qt 6 consumption (specified, not built)

Filament on Vulkan, over the base `linuxX64`/`linuxArm64` shared library
via this C ABI. The Linux shell mirrors the trunk's `Materials.refog`
shape:

- **Per-sync parameters.** On every environment sync (~1/s), resolve the
  fog parameters with `lp_water_fog_resolve` from the live water settings
  (density, fogMod, fog colour) + the live light direction (E-1 snapshot)
  + the region water height, with `underwater` from
  `lp_water_fog_camera_under_water` for the live camera. Store the
  resulting `LpWaterFog` in the shell's lighting state (the analogue of
  the trunk's `Lighting.fogColor / fogDensity / fogKS / waterHeight`).
- **Per-frame push.** Every frame, push the resolved parameters + the
  live eye position into every cached blend (transparent unlit) and
  masked-lit Filament material instance — the two materials that carry
  the fog term — and into NO other instance. The instance cache key
  starts with the blend flag, so only blend instances take the fog
  uniforms; setting a parameter a material does not declare would spam
  Filament's log every frame. The opaque lit instances take none: the
  viewer fogs no opaque object directly. Instances created after a push
  start with the material defaults until the next frame's push; the lag
  is at most one frame (the same contract as the trunk's `reproject`).
- **Uniforms per instance** (the `.mat` parameter names, for the Filament
  material definitions the shell ships): `uWaterFogColor` (float3, parsed
  sRGB — the shaders linearise it), `uWaterFogDensity` (float, already
  modified), `uWaterFogKS` (float), `uWaterHeight` (float), `uEyePos`
  (float3, live camera).
- **Linux parameters.** Resizable desktop window; keyboard-first
  (Tab/Enter/Esc navigate the 3D view and its panels); XDG config under
  `~/.config/linkpoint/` — no new key: water settings arrive with the
  region (RegionHandshake water height, default 20) and the water
  settings asset, not from a shell preference. No Settings row is added
  by this chunk: fog density / fogMod / fog colour are region water
  settings, not viewer preferences.
- **Status-bar diagnostics (specified).** When the camera is under water,
  the 3D-view status bar may show the live fog state (density, ks, water
  height) from the resolved `LpWaterFog` — a read-only display, never a
  control. No control is specified: nothing here is a knob.

## 4. Test vectors (transliterated from the trunk tests)

All vectors are in `tools/e4_water_fog_harness.cpp` and pass against the
stub (60/60). The trunk's delta is 0.002; the harness uses it for the
fog goldens and 1e-9 for exact values. The default fog colour is
(0.0156, 0.149, 0.2509) → linear (0.001207, 0.019419, 0.051265); water
height `h` is 20.0 throughout; `kd` is the (already modified) density.

- **T1** `cameraUnderWaterIsStrictlyBelow` — 19.9 → under; 20.0 → not;
  20.1 → not. `DEFAULT_WATER_HEIGHT` is 20.0.
- **T2** `modifiedDensityUnchangedAboveWater` — (2.0, 0.25, above) → 2.0;
  (2.0, 0.0, under) → 2.0; (2.0, -1.0, under) → 2.0.
- **T3** `modifiedDensityIsPowUnderwater` — (2.0, 0.25, under) → 2.0^0.25
  (the default fogMod).
- **T4** `modifiedDensityClampsModifierToTen` — (2.0, 25.0, under) →
  2.0^10 = 1024.
- **T5** `modifiedDensityNegativeDensityNonIntegerModBecomesOne` —
  (-1.0, 0.5, under) → 1.0 (BUG-233797/233798).
- **T6** `modifiedDensityNegativeDensityIntegerModPows` — (-2.0, 2.0,
  under) → 4.0.
- **T7** `waterFogKsClampsLightDirZ` — ks(0.85) = 1/0.85; ks(0.1) = 1/0.3;
  ks(-0.5) = 1/0.3. `WATER_FOG_LIGHT_CLAMP` is 0.3.
- **T8** `eyeAboveFragmentBelowTenMetres` — eye (0,0,30), fragment
  (0,0,10): view (0,0,-1), es 1, e0 0, entry (0,0,20), depth 10, l 10;
  kd 2, ks 1. t1 -2, t2 3, t3 0.98^30-1 ≈ -0.454516, L ≈ 0.495478,
  D = 0.98^20 ≈ 0.667608. Fog rgb ≈ (0.000598, 0.009622, 0.025401).
- **T9** `eyeBelowFragmentBelowFiveMetres` — eye (0,0,15), fragment
  (0,0,10): e0 5, the ray starts at the eye, depth 5, l 5; kd 2, ks 1.
  t1 ≈ -1.807842, t3 ≈ -0.261431, L ≈ 0.337306, D = 0.98^10 ≈ 0.817073.
  Fog rgb ≈ (0.000407, 0.006550, 0.017292).
- **T10** `pathLengthClampsAtPointOne` — eye (0,0,30), fragment (0,0,19.95):
  depth 0.05 → l 0.1; D ≈ 0.995967, L ≈ 0.038985; fog rgb[2] ≈ 0.001999.
- **T11** `denserFogAttenuatesMore` — same geometry at kd 2 vs kd 4:
  thick D < thin D; thick D = 0.98^40 exactly.
- **T12** `applyWaterFogLeavesAboveWaterFragmentsAlone` — colour
  (0.5, 0.25, 0.75), fragment (0,0,25), eye (0,0,30): returned exactly.
- **T13** `applyWaterFogMultipliesAndAddsBelowWater` — white fragment,
  T8 geometry: (0.668206, 0.677230, 0.693009).
- **T14** `applyWaterFogAppliesExactlyAtThePlane` — fragment at z == 20.0
  is NOT above the plane, so the fog applies (depth 0 → l 0.1,
  D ≈ 0.995967, fog rgb[0] ≈ 0.000047); white → out[0] ≈ 0.996014.
- **T15** `resolve` (harness-only, no trunk test — the EnvironmentRenderer
  sync shape): (2.0, 0.25, under, lightDirZ 0.85) → density 2.0^0.25, ks
  1/0.85, colour + height pass through; above water the density stays
  2.0.
- **Guards** (harness-only): NULL pointers → 1; frag == eye → 1 (the
  ray is undefined); a horizontal ray with the eye above the plane → 1
  (it never meets the plane).

## 5. Gaps, open flags, and what is NOT in this chunk

- **O-FOG-1 (open flag, carried from the trunk):** the postLighting
  hook's order vs postLightingColor (the s246 projector term) inside
  Filament 1.53.4 is not pinned — a textured spot shining on an
  underwater masked face may escape the fog. No symbol is declared to
  settle it; the C-ABI claim pins the order when Filament 1.53.4's hook
  order is known.
- **G-FOG-1 (LANDED, mirror cycle 37, Android 95f6a0fc):** the
  gUnderWaterProgram surface variant — `underwater.mat` + the
  EnvironmentRenderer material swap; the C ABI seam is
  `lp_water_underwater_resolve` + the swap rule in
  docs/E4-GLINT-UNDERWATER-PARAMETERS.md §1.4. No symbol is
  declared in the fog section; it lives in the glint section.
- **G-FOG-2 (LANDED, mirror cycle 37, Android 95f6a0fc):** the PBR
  glint (blurMultiplier → roughness, incl. the ×2 bind) —
  `lp_water_glint_*` in the glint section;
  docs/E4-GLINT-UNDERWATER-PARAMETERS.md §1.1–1.3. No symbol is
  declared in the fog section; it lives in the glint section.
- **G-FOG-3 (closed, not a gap):** shoreline/depth fade — SHORELINE_FADE
  was never defined; fade = 1. No symbol is declared, deliberately.
- **G-FOG-4 (closed, not a gap):** above-water fragments are unchanged —
  the viewer would run `atmosFragLighting` there; the trunk has no such
  term (E-2 CLOSED). No symbol is declared.
- **G-FOG-5 (recorded gap, trunk-side):** masked-fullbright faces share
  the opaque unlit `prim.mat`, which carries no fog term — a face that is
  both masked and fullbright is unfogged on the trunk. The Linux shell
  inherits the gap when it ships its own material set; it is not fixed
  by this contract.
- **G-FOG-6 (Linux follow-up):** the water surface itself (the framebuffer
  sample that fogs opaque objects, `waterF.glsl:282-283`) is a later
  chunk — this contract covers only the object-side fog term.
- **D-FOG-L1** — pure-only, like D-MAT-L2: no session function, no refog
  symbol; the per-frame push is shell-side material-instance state.
- **D-FOG-L2** — the fog functions are `double`, mirroring WaterFog.kt's
  `Double`, so the trunk goldens reproduce exactly; the rest of the
  header is float. The fog colour is linearised with the same EOTF as
  `lp_material_srgb_to_linear`; no second srgb symbol is declared.
- **D-FOG-L3** — degenerate inputs are caller errors (return 1): frag ==
  eye, and a horizontal ray with the eye above the plane. The trunk's
  Kotlin divides by zero there (Double inf); the `.mat` clamps the
  denominator (`min(view.z, -1e-6)`) because its mix discards the t
  branch when the eye is below — the C form branches explicitly, so the
  clamp is unnecessary and is NOT carried.
- **D-FOG-L4** — the unlit gamma pair (pow 2.2 / pow 1/2.2) is shader-side
  only: `lp_water_fog_apply` is the viewer formula on the caller's
  working colour; the blend material linearises with pow 2.2 before
  calling it and re-encodes after. No second C function is declared.

## 6. Material-presence vectors (WaterFogMaterialTest, 6 tests)

These are contract statements about the `.mat` sources, not runtime
checks — Linux ships no `.mat` files, so the harness does not probe
them. They are verified by reading the trunk sources at d137723
(`git show d137723:materials/...`) and recorded here so the Linux
material set, when it ships, can be checked against the same list:

- **M1** `fogParametersDeclaredInBothFoggedMaterials` — both
  `prim_blend.mat` and `prim_lit_mask.mat` declare `uWaterFogColor`
  (float3), `uWaterFogDensity` (float), `uWaterFogKS` (float),
  `uWaterHeight` (float), `uEyePos` (float3).
- **M2** `noClipCoreIdenticalInBothFoggedMaterials` — the same five
  lines in both: `t1 = -kd * pow(0.98, ks * e0)`, `t2 = kd + ks * es`,
  `t3 = pow(0.98, t2 * l) - 1.0`, `L = pow(min(t1 / t2 * t3, 1.0),
  1.0 / 1.7)`, `D = pow(0.98, l * kd)`.
- **M3** `planeGateAndEyeTermsInBothFoggedMaterials` — the plane gate
  (`fragPos.z > uWaterHeight`), `es = -view.z`, `e0 = max(uWaterHeight -
  eyePos.z, 0.0)`, the entry mix
  (`mix(eyePos + view * t, eyePos, step(eyePos.z, uWaterHeight))`), the
  path clamp (`l = max(depth, 0.1)`), and the linearised fog colour
  (`srgbToLinear(uWaterFogColor)`) in both.
- **M4** `unlitFogUsesTheMaterialGammaPair` — `prim_blend.mat` linearises
  with `pow(color, vec3(2.2))`, applies `lin * D +
  srgbToLinear(uWaterFogColor) * L`, re-encodes with `pow(lin,
  vec3(1.0 / 2.2))`, and calls it as
  `waterFog(finalColor, getWorldPosition())` on the base colour.
- **M5** `maskedFogIsAPostLightingHookOnTheLinearColour` —
  `prim_lit_mask.mat` declares `void postLighting(inout vec4 color,
  vec2 uv)` with `color.rgb = color.rgb * D +
  srgbToLinear(uWaterFogColor) * L`.
- **M6** `opaqueMaterialsCarryNoFogTerm` — `prim_lit.mat` and `prim.mat`
  contain no `uWaterFogColor` / `uWaterFogDensity` / `uWaterFogKS` /
  `uWaterFogHeight` / `waterFog(` / NoClip core, and `prim_lit.mat` has
  no `postLighting` fog hook. The same rule binds this header: no
  `lp_water_fog_*` symbol names an opaque path (verified by grep in
  `docs/VERIFICATION.md`).

## 7. Live legs (against the real .so, once the base exports the ABI)

- **L1 detection + resolve leg:** eye at 19.9 / 20.0 / 20.1 against the
  live region water height — under-water flips strictly below; the
  resolver returns the modified density (2.0^0.25 underwater, 2.0 above)
  and ks from the live light direction.
- **L2 term leg:** a fragment below the water plane seen through the
  alpha-path materials (blend + masked lit) reads the T8/T9 goldens;
  the same fragment through the opaque lit material reads unfogged.
  A fragment above the plane reads unchanged through either path.
- **L3 refog leg:** the camera moves while under water and the fog
  tracks the live eye position frame by frame — the eye terms (e0, the
  ray–plane entry) move with the camera, so a ~1/s sync cadence would
  lag them visibly.

All three wait on the base `.so` link + a live session + the Filament
3D view. No live leg is claimed by this cycle.

## 8. Decisions carried

- **K-FOG-1** — the fog term lands ONLY in the alpha-path materials
  (trunk `prim_blend.mat` + `prim_lit_mask.mat`); opaque lit, terrain
  and opaque unlit get no term, viewer-faithfully.
- **K-FOG-2** — the unlit path keeps its 2.2 gamma pair (trunk
  adaptation, not the viewer's exact sRGB EOTF); the masked-lit path
  applies the viewer formula verbatim on the linear colour.
- **K-FOG-3** — `UnlitSrgbTest` narrowed, test-only: exactly one
  `srgbToLinear` definition + one call on `uWaterFogColor` in
  `prim_blend.mat`; `prim.mat` keeps the un-narrowed rule.
- **K-FOG-4** — shoreline/depth fade CLOSED as a non-gap (fade = 1).
- **K-FOG-5** — the `.mat` denominator clamp (`min(view.z, -1e-6)`) is
  NOT carried into the C form, which branches explicitly (D-FOG-L3).
- **Freeze delta:** +0 session names (pure-only, D-FOG-L1); the freeze
  stands at 164 standalone / 174 standing order, PROPOSED-ONLY (the
  B8 claim owns the running total). Six new pure function names
  (`lp_water_fog_camera_under_water`, `lp_water_fog_modified_density`,
  `lp_water_fog_ks`, `lp_water_fog_view_no_clip`,
  `lp_water_fog_apply`, `lp_water_fog_resolve`) + one struct
  (`LpWaterFog`) + nine constants.
