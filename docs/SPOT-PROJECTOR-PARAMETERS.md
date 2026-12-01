# Spot Projector Pass — Linux Parameters (design §6, E-3 remainder)

Mirror cycle 29 (Dec 1, 2026). Source of truth: Android sessions
244/245 (Kaleaon/Linkpoint-Android remote main `5831c426`, local
`d4b2c77`, tree `99e6ffba`), capture note
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/spot-projector-s244.md`.
This document is the Linux shell-side contract for the projector
pass ONLY — the resolver + the texture-coordinate math + the
prefetch/residency surface. The material-side `postLighting` term
that CONSUMES them is Android session 246, IN FLIGHT — it is NOT
this cycle and NOT this document's contract.

## 0. What the projector is

The viewer builds a 4×4 projector matrix (`proj_mat`) from the
prim's rotation, scale and image-block FOV. The trunk keeps the
same frustum as an origin + orthonormal basis + `tan(fov/2)` +
aspect, which is what the material-side `postLighting` term needs
per fragment. `projectToTc` mirrors `clipProjectedLightVars`
(`deferredUtil.glsl:254-285`) in world space; the focus ramp, edge
fade and radial falloff mirror `getProjectedLightDiffuseColor`
(`:454-467`), `getTexture2DLodDiffuse` (`:384-413`) and
`getTexture2DLodAmbient` (`:355-380`).

The C ABI surface (all in `include/linkpoint_base.h`, section
"Spot projector pass"):

- Types: `LpSpotProjector` (mirrors `SpotProjector`), `LpProjectedTc`
  (mirrors `ProjectedTc`).
- Constants: `LP_PROJECTOR_HALF_FOV_MAX_RAD` (cone max − 1e-3),
  `LP_PROJECTOR_MIN_SCALE` (1e-6), `LP_PROJECTOR_MIN_RANGE` (1e-3),
  `LP_DEFERRED_LIGHT_FALLOFF` (0.5).
- Pure functions (the stub computes them for real):
  `lp_projector_origin`, `lp_projector_range`,
  `lp_projector_to_tc`, `lp_projector_inside_cone`,
  `lp_projector_focus_lod`, `lp_projector_diffuse_edge_fade`,
  `lp_projector_ambient_radial_falloff`, `lp_projector_lod`,
  `lp_spot_projector_resolve`.
- Session functions (fail honestly as `LP_NOT_LINKED` vs the stub):
  `lp_projector_prefetch_texture`, `lp_projector_texture_width`.
- `LpFilamentLightSpec` gains `color_a` (colour alpha = intensity;
  the projector's linear colour is colour RGB × `color_a`) and
  `light_falloff` (stored falloff × 0.5, the deferred shader
  uniform; distinct from `falloff`, Filament's falloff distance).

## 1. The mapping, rule by rule

### 1.1 Origin

`at_axis` = (0,0,−scaleZ/2) rotated by the prim rotation;
`np` = position + `at_axis`; `dist` = (scaleY/2)/tan(fov/2);
origin = `np` − `at_axis`.normalized() × `dist`. Scale components
coerce to ≥ 1e-6; fov/2 coerces into the Filament cone range
(`LP_SPOT_CONE_MIN_RAD`..`LP_PROJECTOR_HALF_FOV_MAX_RAD`).

### 1.2 Range

far − near where near = dist and far = radius × 1.5 + dist −
scaleZ, so `dist` cancels and the range is radius × 1.5 − scaleZ,
clamped to ≥ 1e-3 (far ≤ near is degenerate in the viewer).

### 1.3 Texture coordinates

`projectToTc` clips when the center-based distance is ≥ size or
the point lies before the near plane (depth < near — the viewer's
`projected_point.z < 0`). There is deliberately NO far clip: the
viewer never tests `z > 1`; the size clip bounds the region
instead. The cone test (u/v ∈ (0,1), strict) is separate —
`lp_projector_inside_cone` (the shader test,
`spotLightF.glsl:295-297`).

### 1.4 The three distance rules (do not mix them up)

- `l_dist` for the focus ramp is `dot(pos − center, axis)` — the
  signed distance along the beam from the LIGHT CENTER, not the
  projector origin (`clipProjectedLightVars`:
  `l_dist = −dot(center − pos, proj_n)`).
- The half-vector light direction uses the ORIGIN
  (`spotLightF.glsl:245`: `lv = proj_origin − pos`).
- Distance attenuation uses the center-based distance, as in
  `clipProjectedLightVars`.

### 1.5 Focus ramp / edge fade / radial falloff

- Focus ramp: lod 0 while lightDistance ≤ focus, ramping linearly
  to projLod at focus + range. A non-positive range is degenerate
  (the viewer divides by it); the limit is 1 when past focus, 0
  when not.
- Diffuse edge fade: `ret *= clamp(d/edge, 0, 1)` with
  `dist = 0.5 − |tc−0.5|`, `det = min(lod/(projLod·0.5), 1)`,
  `d = min(dist.x, dist.y)`, `edge = 0.25·det`. lod 0 is the
  sharpest — no fade — so an edge of 0 returns 1.0 (the viewer's
  d/0 limit for d > 0); projLod ≤ 0 likewise.
- Ambient radial falloff:
  `ret *= min(clamp((0.25−d)/0.25, 0, 1), 1)` where
  `d = dot(tc−0.5, tc−0.5)`.
- `PROJECTOR_LOD` = log2(texture width); 0 for widths ≤ 1.

### 1.6 Resolve

Returns NULL (rc 1 on the C ABI) when the light is not a spot,
carries no projection texture, or the texture has not been
fetched yet (`textureWidth == null` — projLod needs the fetched
width, and the material pass can only bind a resident texture
anyway). Basis: right = rotation × (1,0,0), up = rotation ×
(0,1,0), axis = rotation × (0,0,−1), each normalised; aspect =
scale.x / scale.y (coerced scales); colour = spec colour RGB ×
`color_a`; falloff = spec `light_falloff`; center = spec position.

### 1.7 Prefetch / residency

`syncLights` calls `gpuTextures.get` for each textured spot's
projection texture (residency only; null while downloading /
decoding / failed, retries next sync — the same no-back-off
policy as the other binds; a resident texture marks it
used-this-frame, i.e. eviction protection). Residency is
remembered so the bound-projector resolve costs no second fetch.
On the C ABI: `lp_projector_prefetch_texture` (LP_OK when
resident) and `lp_projector_texture_width` (the remembered
fetched width — see G-SPOT-PROJ-1). There is no separate
"downloading" status: the material pass only ever needs
resident-or-not.

## 2. Guards (deliberate trunk deviations)

- D-SPOT-PROJ-L1 — fov/2 coerced into the Filament cone range,
  the same clamp as `lp_spot_cone_angles`.
- D-SPOT-PROJ-L2 — half-angle capped just below π/2
  (`LP_SPOT_CONE_MAX_RAD − 1e-3`) so the float `tan(π/2)`
  sign-flip cannot make `dist` negative.
- D-SPOT-PROJ-L3 — scale components coerced to ≥ 1e-6; a zero
  scale is degenerate in the viewer.
- D-SPOT-PROJ-L4 — range clamped to ≥ 1e-3.
- D-SPOT-PROJ-L5 — `diffuseEdgeFade` with projLod ≤ 0 / edge ≤ 0
  returns 1.0 (lod 0 = sharpest, no fade — the viewer's d/0
  limit).
- D-SPOT-PROJ-L6 — the trunk's `Vec3.normalized()` returns
  (0,0,1) for a near-zero vector (length ≤ 1e-12); the stub
  follows it, so a degenerate rotation never yields NaN.
- D-SPOT-PROJ-L7 — pure functions are computed by the stub for
  real (the cycles 2–28 precedent: LOD / fade / candela /
  spot-shadow priority); session calls fail honestly as
  `LP_NOT_LINKED`. A caller that mistakes the stub's projectors
  for live projected light is wrong about every pixel.

## 3. Qt 6 consumption (specified, not built)

- No Settings UI in this chunk: the projector has no user-facing
  preference (no detail level, no toggle). The spot-shadow detail
  preference (cycle 25) already gates the shadow slots; the
  projector rides on the same textured spots.
- Filament consumption (specified, not built — the material pass
  is Android session 246): the resolved `LpSpotProjector` feeds
  the material-side `postLighting` term in `prim_lit.mat` (+
  masked sibling) — `dlit × 3.25 × dist_atten × shadow` diffuse
  + `amb_rgb × 3.25` ambiance, with the focus ramp, diffuse edge
  fade and ambient radial falloff. The Filament projector
  application (binding the resident texture + the resolved
  basis as material uniforms) is specified here, not built.
- The shell calls `lp_projector_prefetch_texture` once per sync
  per textured spot (the `syncLights` cadence: scene version
  change or 500 ms), then `lp_projector_texture_width`, then
  `lp_spot_projector_resolve` for the bound projector only.
  Linux parameters: resizable desktop window, keyboard-first
  Tab/Enter/Esc, XDG config `~/.config/linkpoint/`, password
  never stored, per-install device id hashed by base.
- Diagnostics: a future Graphics diagnostics row may show the
  bound projector's localId + texture UUID + resident width;
  not in this chunk.

## 4. Test vectors (all 19 Android vectors reproduced)

From `SpotProjectorTest.kt`, hand-computed from the viewer's
`setupSpotLight` frustum math and the deferredUtil helpers —
not from the trunk's own code, so a wrong resolver fails.
The harness adds guard / session vectors of its own.

- Origin: identity (scale 2/4/6, fov π/2) → (0,0,−1); narrow
  (scale 2/2/2, fov π/3) → z 0.7320508; rotated 90° about Y →
  (−1,0,0).
- Range: (10, 6) → 9; (10, 20) → 1e-3; (0, 6) → 1e-3.
- Projection (projector: origin (0,0,−1), tan 1, aspect 1, near 2,
  far 11, range 9, size 15, center (0,0,0)): on-axis (0,0,−5) →
  (0.5, 0.5) inside; off-axis (2,0,−5) → u 0.75; aspect 0.5 →
  u 1.0 on the edge, outside the cone; the light center itself
  (0,0,0) → clipped; (0,0,−16) and exactly (0,0,−15) at size 15
  → clipped.
- Cone test is strict on 0 and 1 (all four edges → outside;
  (0.999, 0.001) → inside; clipped centre → outside).
- Focus lod: 0 at focus, projLod at focus + range, half at
  mid-range, 0 before focus, clamped past focus + range;
  degenerate range takes the limit (past focus → projLod,
  before focus → 0). Center-based l_dist vector: l_dist 5 →
  2.6667.
- Diffuse edge fade: centre → 1; lod 0 → 1; (0.05, 0.5, lod 8)
  → 0.2; at the edge → 0; projLod 0 → 1; lod 4 → 0.2; lod 2 →
  0.4.
- Ambient radial falloff: centre → 1; top edge → 0; corner → 0;
  (0.75, 0.5) → 0.75.
- Projector lod: 256 → 8; 1024 → 10; 1 → 0; 0 → 0.
- Resolve identity spot (localId 7, colour 1, colorA 0.5,
  lightFalloff 0.375, radius 10, fov π/2, focus 2, ambiance
  0.25, scale 2/4/6, width 256): origin (0,0,−1), axis (0,0,−1),
  right (1,0,0), up (0,1,0), tan 1, aspect 0.5, near 2, far 11,
  range 9, projLod 8, colour 0.5, falloff 0.375, size 15,
  center (0,0,0). Rotated 90° about Y: origin (−1,0,0), axis
  (−1,0,0), right (0,0,−1), up (0,1,0).
- Resolve returns non-zero: point light, no texture, width 0,
  width −1, and every NULL pointer. Width 1 succeeds with
  projLod 0.
- Harness-only guards: zero scale coerces (origin (0,0,0),
  finite); fov π clamps (origin finite, z < −1); no far clip —
  (0,0,−13) beyond far 11 but inside size 15 still projects.
- Session honesty: prefetch / texture_width with a valid UUID →
  `LP_NOT_LINKED` (width out untouched); NULL / empty UUID or
  NULL out → `LP_INVALID_ARGUMENT`.

## 5. Traps (do not "fix" them)

- T-SPOT-PROJ-1 — `l_dist` is center-based; an origin-based
  distance reads 4 where the viewer reads 5 on the on-axis
  vector. The harness's 2.6667 vector pins it.
- T-SPOT-PROJ-2 — there is NO far clip. A point beyond `far`
  but inside `size` still projects; the viewer never tests
  `z > 1`.
- T-SPOT-PROJ-3 — the cone test is STRICT: u or v exactly 0 or
  1 is outside.
- T-SPOT-PROJ-4 — the s238/s241 `pipeline.cpp` /
  `llvovolume.cpp` line pins are STRUCK pending a re-pinning
  pass — do NOT cite them anywhere. The shader pins
  (`spotLightF`, `pointLightF`, `deferredUtil`) and the
  `llprimitive.cpp` pins are raw-verified session 244.
- T-SPOT-PROJ-5 — `color_a` is the intensity; the projector's
  linear colour is colour RGB × `color_a`. Do not pass RGB ×
  alpha as the Filament colour (the candela split already
  un-bakes it — see the E-3 remainder section).
- T-SPOT-PROJ-6 — `light_falloff` is stored falloff × 0.5, the
  deferred shader uniform; it is NOT Filament's falloff
  distance (`LpFilamentLightSpec.falloff` = radius × 1.5).
- T-SPOT-PROJ-7 — resolve without a fetched width is NULL by
  design. A missing width is "not resident yet", never 0-width
  texture data.

## 6. Deliberately NOT declared

- No `selectBoundProjector` symbol (the FIRST candidate in
  selection order whose texture is resident) and NO Filament
  spot-entity suppression symbol: both belong to the
  material-side `postLighting` term (Android session 246, IN
  FLIGHT) — keeping the entity AND adding the term would
  double-count; suppressing without the term would make
  textured spots dark.
- No `postLighting` / material symbol of any kind.
- No texture-upload / fetch symbol: the fetcher is the
  eviction cycle's GpuTextures surface; prefetch here is a
  residency probe only.
- No V-flip symbol (see G-SPOT-PROJ-2).
- No sun-shadow symbol (4 splits, separate/later — cycle 25).

## 7. Gaps and open flags

- G-SPOT-PROJ-1 — projLod needs the fetched texture width
  remembered: GpuTextures must remember the width alongside
  the uploaded texture (the fetcher releases decoded pixels
  after upload). `lp_projector_texture_width` is the shell's
  read-back of that remembered width; until the base remembers
  it, the width is unknown and resolve returns NULL.
- G-SPOT-PROJ-2 — texture V orientation unconfirmed on screen
  (same caveat as the moon texture, s214): `v` increases with
  +up in the rotated prim frame, matching the viewer's GL
  convention, but the fetch path has not been proven against a
  real projected texture yet.
- G-SPOT-PROJ-3 — on-screen look unverified (no device); live
  OpenSim proof unattempted.
- G-SPOT-PROJ-4 — the material-side `postLighting` term is
  Android session 246 (in flight): `dlit × 3.25 × dist_atten ×
  shadow` diffuse + `amb_rgb × 3.25` ambiance in `prim_lit.mat`
  (+ masked sibling), with the focus ramp, diffuse edge fade
  and ambient radial falloff — AND suppression of the Filament
  spot entity for textured spots in the same chunk.

## 8. Live legs (real-.so checks, not run this cycle)

- L1 prefetch leg: one textured spot in view; after one sync
  `lp_projector_prefetch_texture` returns LP_OK and
  `lp_projector_texture_width` returns the fetched width (256
  for the scripted texture); before the fetch completes both
  report not-resident, and resolve returns 1.
- L2 resolve leg: the same spot, texture resident — the
  resolved projector matches the §4 goldens field for field;
  a point light and a spot with no texture both resolve to 1.
- L3 projection leg: a fragment at (0,0,−5) on the beam
  projects to (0.5, 0.5) unclipped and inside the cone; the
  light center itself clips; a point at size clips; the focus
  ramp reads 0 at focus and projLod at focus + range (l_dist
  is center-based).
- All three need scripted ObjectUpdate traffic carrying
  PARAMS_LIGHT (0x20) / PARAMS_LIGHT_IMAGE (0x40) ExtraParams
  — OpenSim sends no PARAMS_LIGHT in normal traffic — plus the
  real `.so` and the Filament 3D view.

## 9. Verification (cycle 29)

See `docs/VERIFICATION.md`, cycle-29 record. Summary: the new
harness compiles clean (`g++ -std=c++17 -Wall -Wextra`, zero
warnings) and runs 98/98 stub checks; all 24 prior harnesses
re-run after the stub change and still pass with zero `[FAIL]`
markers; local OpenSim answers on 127.0.0.1:9000 (HTTP 404 =
grid listening); nothing downloaded; `/tmp` harness binaries
removed. Honest limits unchanged: Qt 6 build pending (no Qt 6
on VM); base `.so` link pending (the base exports no C ABI yet
— the header remains a documented target contract); live legs
L1–L3 wait on the `.so` + scripted traffic + the Filament 3D
view.
