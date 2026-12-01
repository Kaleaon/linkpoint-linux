# Material Pass (postLighting Term + Spot-Entity Suppression) — Linux Parameters (design §6, E-3 remainder)

Mirror cycle 31 (Dec 1, 2026). Source of truth: Android session 246
(Kaleaon/Linkpoint-Android remote main `1840ac32`, local `6175a1d`,
tree `6fe3c806`; session 246 COMPLETE ~07:12 CST Dec 1, 2026).
This document is the Linux shell-side contract for the material pass
ONLY — the `postLighting` term that CONSUMES the cycle-29 projector
pass, the bound-projector selection, and the Filament spot-entity
suppression. It closes the s244 open flag G-SPOT-PROJ-1 (GpuTextures
remembers the fetched width for PROJECTOR_LOD).

## 0. What the material pass is

The viewer runs one deferred pass per spot (`spotLightF.glsl` +
`deferredUtil.glsl` at cf58687). The trunk is forward, so the single
bound projector's contribution is added in the lit materials as
Filament's `postLightingColor` — after the lit BRDF, before tone
mapping — the forward analogue of the viewer's additive light-buffer
pass. The term is diffuse + ambiance only: the viewer's pbrPunctual
specular lobe has no forward analogue here yet (open gap G-MAT-L1).

The two lit materials carry the IDENTICAL term
(`SpotProjectorMaterialTest.maskedAndOpaqueCarryTheIdenticalTerm`):
`prim_lit.mat` (opaque) and `prim_lit_mask.mat` (masked — the mask
discard only touches the base-colour alpha). The Qt 6 shell mirrors
both materials with the same term.

The term, in shader order (prim_lit.mat, the `uUseProjector` block):

1. Clip (`clipProjectedLightVars`, deferredUtil:254-285): discard when
   the center-based distance is >= size or the point lies before the
   near plane. There is deliberately NO far clip — the viewer never
   tests `z > 1`.
2. Projected coords from the origin + basis (the viewer's `proj_mat`):
   `tc = 0.5 + 0.5 * (x / (z * tanHalfFov * aspect), y / (z * tanHalfFov))`.
3. Cone test (spotLightF:295-297): `proj_tc.x/y` in (0,1), strict.
4. Focus ramp (`getProjectedLightDiffuseColor`, deferredUtil:454-467):
   lod 0 while `l_dist <= focus`, ramping to `projLod` at
   `focus + range`. `l_dist = dot(pos - center, axis)` — the signed
   distance along the beam from the LIGHT CENTER, not the projector
   origin.
5. Diffuse sample (`getTexture2DLodDiffuse`, :384-413): fetched at
   the ramped lod, decoded sRGB→linear in-shader (the projection
   texture is uploaded linear, like every other PBR texture).
   Edge fade: `det = min(lod / (projLod * 0.5), 1)`,
   `edge = 0.25 * det`, `fade = clamp(d / edge, 0, 1)` where
   `d = min(0.5 - |tc.x - 0.5|, 0.5 - |tc.y - 0.5|)`. lod 0 is the
   sharpest — no fade — so an edge of 0 returns 1.0 (the viewer's
   d/0 limit); `projLod <= 0` likewise.
   `dlit = projColor * plcol.rgb * plcol.a * edgeFade`.
6. Distance attenuation (`calcLegacyDistanceAttenuation`,
   deferredUtil:173-189): `(1 - clamp((d + falloff) / (1 + falloff)))^2 * 2.0`,
   with `d` the center-based distance normalized by size.
7. Diffuse (spotLightF:319): `dlit * 3.25 * dist_atten * shadow *
   (albedo / pi) * NdotL`. The half-vector light direction uses the
   ORIGIN (spotLightF:245): `L = normalize(origin - pos)`,
   `NdotL = max(dot(normal, L), 0)`.
8. Ambiance (`getProjectedLightAmbiance`, :423-442): sampled at FULL
   `projLod`, NO focus ramp; radial falloff
   (`getTexture2DLodAmbient`, :355-380):
   `radial = clamp((0.25 - |tc - 0.5|^2) / 0.25, 0, 1)`;
   `amb_rgb = tex.rgb * tex.a * radial`;
   `amb_da = ambiance * (1 + nl^2 * 0.5 + 0.5)`, attenuated by
   `dist_atten`, capped at `1 - lit` (the trunk's lit proxy is
   `NdotL`, so ambiance adds nothing where the diffuse term already
   lights the fragment). Noise is 1.0 (no dither texture in the
   trunk).
9. Ambiance (spotLightF:330): `amb_da * projColor * amb_rgb * 3.25 *
   (albedo / pi)`, UNSHADOWED — the shadow uniform must not appear
   in the ambiance line.
10. Output: `material.postLightingColor = vec4(diffuse + ambiance, 1.0)`.

The shadow factor is always 1.0 in this chunk: the bound projector
is excluded from the spot shadow slots, so no shadow map exists for
it yet (O-MAT-1).

The C ABI surface (all in `include/linkpoint_base.h`, section
"Material pass"):

- Types: `LpMaterialProjector` (mirrors the 19 material uniforms +
  texture UUID — the C carrier for `Materials.reproject`),
  `LpProjectorCandidate` (mirrors `ProjectorCandidate`).
- Constants: `LP_MATERIAL_PROJECTOR_INTENSITY` (3.25),
  `LP_MATERIAL_PROJECTOR_SHADOW` (1.0),
  `LP_MATERIAL_PROJECTOR_PI` (3.14159265, the shader literal),
  `LP_MATERIAL_PROJECTOR_QUARTER` (0.25 — the edge factor AND the
  radial quarter), `LP_MATERIAL_SRGB_THRESHOLD` (0.04045, the EOTF
  knee).
- Pure functions (the stub computes them for real):
  `lp_material_srgb_to_linear`, `lp_material_distance_attenuation`,
  `lp_material_dlit`, `lp_material_projector_diffuse`,
  `lp_material_amb_rgb`, `lp_material_amb_da`,
  `lp_material_projector_ambiance`, `lp_material_projector_term`
  (the composed term), `lp_material_projector_select`,
  `lp_material_projector_suppressed`,
  `lp_material_projector_from_resolved`,
  `lp_material_projector_clear`.
- Session functions: NONE (D-MAT-L2). The prefetch +
  texture-width session pair from cycle 29 is the only session
  surface this pass needs. Freeze delta +0 names — freeze STANDS
  at 164 standalone / 174 standing order (PROPOSED-ONLY; the B8
  claim owns the running total).

## 1. Selection + suppression (the per-frame sync)

Per frame, the Qt shell's light sync (the `WorldRenderer.syncLights`
analogue) does, in order:

1. Prefetch each textured spot's projection texture
   (`lp_projector_prefetch_texture` — residency only; null while
   downloading / decoding / failed, retries next sync).
2. Remember residency + widths (`lp_projector_texture_width` —
   G-SPOT-PROJ-1 is closed on Android: `GpuTexture` remembers the
   fetched width alongside the uploaded texture; the fetcher
   releases decoded pixels after upload).
3. Select the bound projector (`lp_material_projector_select` over
   the shell's candidate array in selection order + the parallel
   widths array, -1 = not resident): the FIRST candidate whose
   texture is resident. The function returns the INDEX; the shell
   resolves it with `lp_spot_projector_resolve`.
4. Build the uniform block (`lp_material_projector_from_resolved`:
   use 1, shadow 1.0, texture copied) and bind it into every lit
   material instance (the Qt `reproject` analogue). When no textured
   spot is resident, clear (`lp_material_projector_clear`: use 0 —
   the term adds nothing; other uniforms stay stale, never read).
5. Suppress the bound projector's Filament entity
   (`lp_material_projector_suppressed`: localId == bound localId):
   skip it in the entity loop — the light IS the material term, so
   keeping the entity would double-count it — leave it out of the
   stale sweep (any entity it had is destroyed), and exclude it
   from the spot shadow slots. The other textured spots keep their
   Filament spot entities (plain cone — a documented deviation,
   better than dark).

## 2. Qt 6 consumption

- Filament on Vulkan. The Qt shell's lit materials mirror
  `prim_lit.mat` (opaque) and `prim_lit_mask.mat` (masked) with the
  identical `postLighting` term (same GLSL, `postLightingColor`
  output). The masked variant keeps `blending : masked` +
  `maskThreshold` from the resolved alpha cutoff; the term itself
  is untouched by the mask.
- Per-frame reproject: after the sync selects + resolves the bound
  projector, the shell binds the 19 uniforms + the projection
  texture into every lit material instance (one `reproject` call
  per frame covers all instances — the same shape as Android's
  `materials.reproject(projector, projectorTexture)`). A new
  material instance starts unbound (`uUseProjector` 0) until the
  next frame's reproject call.
- Diagnostics: a MATERIAL section (display-only until the .so
  lands) showing the bound projector's local id, texture UUID,
  `projLod`, and whether the term is bound or cleared this frame.
  No new Settings rows this chunk — the term needs no persisted
  settings; the bound projector is per-frame state, and no new
  files land under `~/.config/linkpoint/` for it.
- Keyboard-first: no new UI this chunk — the term is renderer-side.
  The material inspector (if built later) reads the bound
  projector from the shell's own state, not from the base.
- The composed term (`lp_material_projector_term`) is the Qt
  shell's CPU-side reference implementation: it takes the two
  texels as inputs (the C side cannot sample textures — the
  caller samples the diffuse texel at the ramped lod and the
  ambiance texel at full `projLod`) and decodes both sRGB→linear
  itself, matching the shader. It is also the harness's oracle
  for the per-fragment math.

## 3. Test vectors T1–T20

Setup (the Android test's projector): origin (0,0,-1), axis
(0,0,-1), right (1,0,0), up (0,1,0), tan 1, aspect 1, near 2,
far 11, range 9, focus 2, ambiance 0.25, projLod 8, colour 0.5,
falloff 0.375, size 15, center (0,0,0). Candidates use the
ProjectorSelectTest spec (localId, spot, pos 0, colour 1,
colorA 1, intensity 10, falloff 15, lightFalloff 0.375,
radius 10, spot cone 0.7853982, scale (2,4,6), fov pi/2).

- T1 first resident textured spot wins: candidates 1 (texA) + 2
  (texB), widths 256/128 → index 0.
- T2 non-resident first spot is skipped: widths -1/128 → index 1.
- T3 point lights and textureless spots are skipped: point/no-tex,
  spot/no-tex, spot/texB, widths 64/64/64 → index 2.
- T4 no resident texture means no projector: widths -1/-1 → 1,
  index -1.
- T5 empty list means no projector: count 0 → 1, index -1.
- T6 resolved projector carries the viewer frustum (select +
  resolve composition): identity rotation, scale (2,4,6), fov pi/2,
  width 256 → origin (0,0,-1), axis (0,0,-1), near 2, range 9,
  size 15, focus 2, ambiance 0.25, projLod 8.
- T7 projector parameters declared in both materials: the 19
  uniforms (`uUseProjector`, `uProjOrigin`, `uProjAxis`,
  `uProjRight`, `uProjUp`, `uProjTanHalfFov`, `uProjAspect`,
  `uProjNear`, `uProjRange`, `uProjFocus`, `uProjAmbiance`,
  `uProjLod`, `uProjColor`, `uProjFalloff`, `uProjSize`,
  `uProjCenter`, `uProjShadow`, `uProjMap`) in `prim_lit.mat`
  AND `prim_lit_mask.mat`.
- T8 masked and opaque carry the identical term (same text from
  the `uUseProjector` gate to the `postLightingColor`
  assignment).
- T9 term gated on the use flag; output is
  `material.postLightingColor = vec4(projDiffuse + projAmb, 1.0);`.
- T10 clip and cone test match the viewer: size clip
  (`projCenterDist < uProjSize && projZ >= uProjNear`), NO far
  clip (no `uProjFar`), cone test strict on (0,1), tc from the
  origin + basis.
- T11 focus ramp matches the viewer: `l_dist` from the CENTER,
  `projDiff = clamp((l_dist - focus) / range, 0, 1)`,
  `projLod = projDiff * uProjLod`.
- T12 diffuse sample decoded and edge faded: fetch at the ramped
  lod, `srgbToLinear` on the sample, `det = min(lod / (projLod *
  0.5), 1)`, `edge = 0.25 * det`,
  `fade = clamp(dmin / edge, 0, 1)`,
  `dlit = color * tex.rgb * tex.a * edgeFade`.
- T13 distance attenuation matches the viewer: `distN =
  centerDist / size`, `(1 - clamp((distN + falloff) / (1 +
  falloff)))^2 * 2.0`.
- T14 diffuse term uses the origin direction and 3.25:
  `L = normalize(origin - pos)`, `NdotL = max(dot(normal, L), 0)`,
  `diffuse = dlit * 3.25 * distAtten * shadow * (albedo / pi) * NdotL`.
- T15 ambiance matches the viewer: sampled at FULL projLod, NO
  focus ramp, decoded, radial falloff
  `(0.25 - |tc - 0.5|^2) / 0.25`,
  `amb_da = ambiance * (1 + (nl^2 * 0.5 + 0.5))`, attenuated,
  capped at `1 - nl`; `amb = amb_da * color * amb_rgb * 3.25 *
  (albedo / pi)`, UNSHADOWED.
- T16 composed term, on-beam: fragment (0,0,-5), normal (0,0,1),
  albedo 1, white texels, shadow 1 → 0.2431899 per channel
  (diffuse 0.2431899 + ambiance 0 — the cap).
- T17 composed term, tilted: same fragment, normal (0,0.6,0.8)
  (nl 0.8) → 0.2980027 (diffuse 0.1945519 + ambiance 0.1034507,
  amb_da 0.2 — the cap).
- T18 composed term, off-center: fragment (0,3.6,-5), normal
  (0,0,1) → 0.0583959 (edge fade 0.3, dist_atten 0.3673092,
  nl 0.7432941, amb_da 0.1631076).
- T19 composed term, guards: fragment (0,0,-16) beyond size,
  (0,9,-5) out of cone (tc.v 1.625), (0,0,-2.5) before the near
  plane (z 1.5 < near 2) → not applied, out zeroed.
- T20 composed term, grey texel: 0.5-grey texels decoded in-term
  (0.2140411) → 0.0520526 per channel. Pins the in-shader decode
  (a double decode would read 0.0091560 — far outside the
  harness's 1e-4 tolerance).

Step goldens (harness sections, same setup): sRGB EOTF 0 → 0,
1 → 1, 0.04045 → 0.0031308 (low branch), 0.04046 → 0.0031316
(high branch), 0.5 → 0.2140411, 0.25 → 0.0508761; distance
attenuation d=0 → 1.0578512, d=7.5 → 0.2644628, d=size → 0,
d beyond size → 0, falloff 0 d=0 → 2.0, size 0 → 0; dlit
0.5 / 0.15 (fade 0.3) / 0.25 (alpha 0.5); amb_rgb center 1,
(0.5,0.95) 0.19, corner 0; amb_da nl 1 → 0, nl 0.8 → 0.2,
nl 0 → 0.375.

## 4. Decisions

- D-MAT-L1 header placement: after the spot-projector section
  (physical order follows the dependency: projector → material
  term). The U-65 "before U-68" note is claim standing order,
  not physical order (D-U65-L7 precedent).
- D-MAT-L2 every function in this section is PURE; there is NO
  session getter/action — the bound-projector state is
  shell-side material-instance state, the base holds none. The
  prefetch + texture-width session pair from cycle 29 is the
  only session surface this pass needs.
- D-MAT-L3 `LpMaterialProjector` mirrors the 19 material
  uniforms + texture UUID — the C carrier for
  `Materials.reproject`'s two paths (bind / unbind).
- D-MAT-L4 selection takes parallel arrays (candidates +
  widths, -1 = not resident) instead of a texture-width
  callback — C has no closures; the shell builds the widths
  array from `lp_projector_texture_width` calls. The function
  returns the INDEX; the shell resolves it with
  `lp_spot_projector_resolve` (one resolver, no duplicate).
- D-MAT-L5 the composed term takes the two texels as inputs —
  the C side cannot sample textures. The caller samples the
  diffuse texel at the ramped lod and the ambiance texel at
  full `projLod`; the function decodes both sRGB→linear
  itself, matching the shader, and derives the ramped lod
  from `l_dist` internally.
- D-MAT-L6 the sRGB EOTF is exposed per channel
  (`lp_material_srgb_to_linear`) — the texture-upload path
  stays linear-upload + in-shader decode (no SRGB8_ALPHA8
  upload); there is no upload-format symbol.
- D-MAT-L7 no specular-lobe symbol, no V-flip symbol, no
  far-clip symbol, no per-spot shadow symbol (see §5).
- Carried: D-U65-L6 session-global signature adaptation (no
  session handle anywhere — moot here, there is no session
  function); the cycle-29 projector decisions (basis form, not
  4x4 `proj_mat`; `l_dist` center-based; light direction from
  the origin; no far clip; lod 0 = sharpest, no fade).

## 5. Gaps + deliberately NOT declared

- G-MAT-L1 specular lobe: the viewer's pbrPunctual specular
  lobe has no forward analogue here yet. The term is diffuse +
  ambiance only.
- G-MAT-L2 texture V orientation unconfirmed on screen
  (G-SPOT-PROJ-2 carried — the shader samples `projTc` as-is;
  a flip would show as an upside-down projection).
- G-MAT-L3 on-screen look unverified (no device; no Filament
  3D view on Linux yet).
- G-MAT-L4 single projector only: other textured spots keep
  plain-cone Filament entities (documented deviation, better
  than dark).
- O-MAT-1 shadow factor 1.0 until the bound projector gets a
  shadow slot (the bound projector is excluded from the spot
  shadow slots — no shadow map exists for it yet).
- O-MAT-2 the per-spot shadow exclusion lives in the shell's
  sync — the suppression rule is the contract, not a base
  call.
- Deliberately NOT declared: no specular-lobe symbol, no
  V-flip symbol, no far-clip symbol, no per-spot shadow
  symbol, no texture-upload / fetch symbol (prefetch is a
  residency probe only — cycle 29), no material-instance
  management symbol (instances are shell-side), no session
  getter/action (D-MAT-L2). The s238/s241 pipeline.cpp /
  llvovolume.cpp line pins are STRUCK — cited nowhere in this
  cycle's work.

## 6. Live legs (need the .so + the Filament 3D view + scripted traffic)

- L1 selection leg: two textured spots in view, only the
  nearer one's texture resident — the bound projector is the
  nearer one; when its texture finishes, the bound projector
  follows; the farther spot keeps its Filament entity.
- L2 suppression leg: the bound projector's entity is absent
  from the light list and from the spot shadow slots; the next
  spots still win shadows; when no textured spot is resident
  the term is unbound and every spot has an entity again.
- L3 term leg: a fragment on the beam at (0,0,-5) reads the
  T16 golden; a fragment at (0,3.6,-5) reads the T18 golden; a
  fragment past the influence size reads nothing. OpenSim sends
  no PARAMS_LIGHT in normal traffic, so the live legs need
  scripted traffic.
- All three wait on the base C ABI export (link the real
  `liblinkpoint-base.so`), a live session, and the Filament 3D
  view (M3). Joe-gated.

## 7. What is NOT this cycle

- Qt 6 build (no Qt 6 on VM — the Filament lit-material
  application + per-frame reproject + suppression in the light
  sync are specified here, not built).
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract; the material section adds +0
  session names to the freeze).
- The specular lobe (G-MAT-L1), the V-flip decision
  (G-SPOT-PROJ-2), the on-screen look (G-MAT-L3), the
  multi-projector case (G-MAT-L4), the shadow slot for the
  bound projector (O-MAT-1).
- `animesh_harness.cpp` still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
