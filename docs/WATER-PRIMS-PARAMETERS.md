# WATER-PRIMS-PARAMETERS.md — Killer Frost water prims (mirror cycle 85)

Mirror cycle 85, Dec 2, 2026. Mirror target: the Killer Frost
water-prims render-decision half, landed on Kaleaon/Linkpoint-Android
remote main `0fb524a8` (commit `0fb524a8f02df3c08520afb84b7bda44a147d68b`,
parent `474f28cf`, tree `2e574e9c`, 2026-12-03T02:46:33Z; 2 files
+443/−0: `WaterPrimRender.kt` +254, `WaterPrimRenderTest.kt` +189;
`WaterPrimRenderTest` 13/13). The marker detection + description
parser half is v2.0.0.53 (commit `d24b2cb3`, `WaterPrim.kt`) — read
its diff too, since `planFor` consumes `WaterPrimSettings` from it.
Both files were read in full via the GitHub API this cycle and saved
in goal `hidden_files/scratch-c85/` (`WaterPrimRender-0fb524a8.kt`,
`WaterPrimRenderTest-0fb524a8.kt`, `WaterPrim-d24b2cb3.kt`).
`Env.DEFAULT_WATER` was pinned from `Environment.kt` at the same
ref (also saved in scratch-c85).

Design truth: `studio-plan/water-prims-format.md` §4 as cited by the
commit. **NEW-VERSION-DESIGN.md carries NO water-prims treatment**
(grep for "water prim" / "killer frost" finds nothing) — the trunk
files are the design truth for this surface. Nothing here invents
protocol behaviour; every rule below is copied from the trunk files.

## 1. What a water prim is (spec §1–§2)

An in-world prim whose hover text is exactly one U+2800 BRAILLE
PATTERN BLANK is water — its description carries the water settings,
its face 0 colour is the water colour, its face 0 alpha is the
clarity. Other viewers just see a normal prim, so the plain prim
stays a fair stand-in for the water.

- Marker: `WaterPrim.isWaterMarker` — the hover text, trimmed, is
  exactly one U+2800. C form: `lp_water_prim_is_marker`.
- Colour: face 0 RGB, or white when the object has no texture entry
  yet (`faceZeroRgb`). C form: `lp_water_prim_face_zero_rgb`.
- Clarity: face 0 alpha; lower alpha means clearer water.
  `clarityFromFaceAlpha(alpha) = max((25 − 25·clamp(alpha,0,1))/2,
  0.05)`. Alpha 1 (opaque, or no entry) is the murkiest at the
  0.05 floor. C form: `lp_water_prim_clarity_from_face_alpha`,
  `lp_water_prim_clarity_from_entry`.
- Fog density: SL fog is `0.98^(distance·density)`, so
  `fogDensityFromClarity(clarity) = −1 / (max(clarity, 0.05) ·
  ln(0.98))`. C form: `lp_water_prim_fog_density_from_clarity`.

## 2. The description parser (spec §3)

Space-separated tokens, each a one-letter key followed directly by
its value (no `=`, no space between them); vectors comma-separated
with no spaces; numbers use period decimals. Unknown tokens and bad
values are ignored; values are clamped to the spec's ranges; a
setting left out is null, meaning "follow the region's or parcel's
EEP water". Old keys `c`/`f`/`t`/`q` were removed — colour and
clarity now come from face 0 — and are ignored as unknown. An empty
description means plain water (all nulls, not a displacer). Later
tokens win over earlier ones for the same key.

| Key | Field | Value | Clamp / rule |
|-----|-------|-------|--------------|
| `d` | isDisplacer | bare token | marks a displacer (not water) |
| `x` | displacerCut | `r`/`p`/`rp`/`0` | REGION / PRIMS / BOTH / NONE; anything else ignored, cut unchanged; default BOTH |
| `k` | wakeStrength | float | [0, 10] |
| `u` | underwaterFogModifier | float | [0, 20] |
| `n` | waveletNormalScale | vec3 | each [0, 10] |
| `w` | largeWaveDirection | vec2 | each [−20, 20] |
| `v` | smallWaveDirection | vec2 | each [−20, 20] |
| `r` | fresnel | vec2 | each [0, 1] |
| `a` | refractionAbove | float | [0, 3] |
| `b` | refractionBelow | float | [0, 3] |
| `l` | blurMultiplier | float | [−0.5, 0.5] |
| `m` | normalMapId | UUID | zero UUID rejected, like a bad value |
| `R` | refractionMode | `i`/`s` | IOR / SIMPLE; anything else ignored |
| `D` | refractionDepth | float | [0.1, 50] |
| `P` | dispersion | float | [0, 1] |
| `W` | windSpeed | float | [0.1, 50] |
| `O` | windRotation | float | wraps mod 360 into [0, 360) |
| `T` | turbulence | float | [0, 1] |
| `S` | timeScale | float | [0, 4] |
| `C` | caustics | float | [0, 10] |
| `V` | volumetricLighting | `0`/`1` | anything else ignored |
| `Y` | dynamicWaves | `0`/`1` | anything else ignored |
| `U` | underwaterEffect | `0`/`1` | anything else ignored |

C form: `lp_water_prim_parse_description` (pure — the stub computes
it for real; the harness checks every key, every clamp, the bad-value
rules, and later-wins). One C-side strictness note, recorded not
hidden: the stub's float parser rejects hex floats (`0x10`) and
`nan`/`inf`, matching Kotlin's `toFloatOrNull` + `takeIf finite`;
a plain C `strtof` would have accepted the hex form.

## 3. The render decision (spec §4)

`WaterPrimRender.planFor(obj, settings, mesh, eep, worldPosition,
worldRotation)` — C form: `lp_water_prim_plan_for`. Decision order,
pinned for the real implementation: displacer first, then
mesh/sculpt → NotWater, then empty surface → NotWater, else Water.

- **Surface faces**: faces whose scaled normal z > 0.5 (local frame).
  "Scaled normal" is the face normal transformed by the
  inverse-transpose of the prim's (diagonal) scale, then normalised;
  for uniform scale this reduces to the raw local normal. The face
  normal is the MEAN of the face's vertex normals (null when the face
  has no vertices). STRICTLY greater than 0.5 — exactly 0.5 is not a
  surface face. C form: `lp_water_prim_is_surface_face` (pure).
- **Water level**: the top (max world Z) of the surface faces'
  vertices — local vertex, scaled, rotated by the world rotation,
  translated by the world position.
- **Finite box**: untortured box AND yaw-only rotation. Untortured
  box = square profile (profileCurve 1, no hole), line path
  (pathCurve 0x10), everything else at default (pathBegin 0,
  pathEnd 1, pathScale 1,1, shear 0,0, twist 0, twistBegin 0,
  radiusOffset 0, taper 0,0, revolutions 1, skew 0, profileBegin 0,
  profileEnd 1, profileHollow 0). Yaw-only = the rotation is about
  the vertical (Z) axis only: |x| < 1e-4 and |y| < 1e-4. C forms:
  `lp_water_prim_is_untortured_box`, `lp_water_prim_is_yaw_only`
  (pure). `LpPrimParams` carries the 17 fields; defaults are the
  untortured box (`lp_water_prim_default_prim_params`).
- **World AABB** (finite box only): the 8 corners of the mesh's
  local bounds, scaled, rotated, translated — (minX, minY, minZ,
  maxX, maxY, maxZ).
- **Displacer plan**: cut + wake strength (`d xp k2.5` → PRIMS, 2.5;
  bare `d` → BOTH, no wake).
- **Flexibility**: `isFlexible` is `obj.hasFlexible`; the level is
  from the undeformed mesh until the flexi deform lands.
- **Mesh/sculpt prims stay NotWater** until the LlMesh→PrimMesh
  supply lands (base follow-up). The surface/level math is
  shape-agnostic once the mesh arrives.
- **Camera-inside parity stays with the underwater renderer work.**
  `planFor` does not compute it (ray parity against the mesh); the
  trunk has no per-prim underwater path yet and the spec marks it
  best-effort. No camera-inside symbol is declared here.
- **Root vs child**: `worldPosition`/`worldRotation` are the prim's
  region-space transform — for a root prim they are the object's own
  position/rotation; for a child prim the caller must resolve the
  linkset chain first, because the object fields are parent-relative.

## 4. Parameter resolution (spec §2–§3)

`WaterPrimRender.resolveParams(settings, eep, entry)` — C form:
`lp_water_prim_resolve_params` (pure — the stub computes it for
real; the shell passes the EEP values in as `LpWaterPrimEepWater`,
never a live EEP handle).

- Colour = face-0 RGB (white with no entry); clarity = face-0 alpha
  formula; fogDensity = the clarity formula above.
- fogModifier / waveletNormalScale / largeWaveDirection /
  smallWaveDirection / fresnel (scale = element 0, offset =
  element 1) / refractionAbove / refractionBelow / blurMultiplier /
  normalMapId = the description setting when present, else the EEP
  value.
- The renderer-specific keys (refractionMode, refractionDepth,
  dispersion, windSpeed, windRotation, turbulence, timeScale,
  caustics, volumetricLighting, dynamicWaves, underwaterEffect)
  pass through as-is; the trunk `water.mat` does not consume them
  yet — they are recorded so the renderer can grow into them
  without a second parse.

`Env.DEFAULT_WATER` (pinned this cycle from `Environment.kt`):
fogColor (0.0156, 0.149, 0.2509), fogDensity 2.0, fogMod 0.25,
fresnelOffset 0.5, fresnelScale 0.3999, blurMultiplier 0.04,
normalScale (1.75, 1.75, 1.75), scaleAbove 0.0299, scaleBelow 0.2,
wave1 (1.04999, −0.42), wave2 (1.10999, −1.16), normalMap
`822ded49-9a6c-f61c-cb89-6df54f42cdf4`. C form:
`lp_water_prim_default_eep_water`. Note the normal-scale trap the
trunk file records: (1.75, 1.75, 1.75) is the position-0 value of
LLSettingsWater::defaults — a PLAIN vector, not cubed; the old
"(2+offset)³" reading was wrong.

## 5. The fetch tracker (spec §1)

`WaterPrimTracker` — which marked prims still need their description
fetched. Viewers only re-read the description when the marker
appears. `note` fires Fetch once per marker appearance; the session
calls `markFetched` when the `RequestObjectPropertiesFamily` actually
goes out, so a batch bound leaves the fetch pending for the next
batch instead of dropping it. Clearing the marker fires Clear so the
settings drop; a later re-appearance fetches again. `prune` drops
tracked ids for objects that left the region. C forms:
`lp_water_prim_tracker_*` (opaque, one per session; create returns
NULL and the verbs fail honestly until the export lands — the
session owns the network send; `note` only REPORTS that a fetch or
a clear is due).

## 6. Trunk test vectors (WaterPrimRenderTest.kt, 13/13)

Recorded as real-.so expectations — the harness checks the pure
helpers against them; the surface/level/bounds vectors wait on the
mesh supply + the export.

- `defaultBoxIsUntortured`: `PrimParams()` is untortured.
- `torturedBoxIsNotUntortured`: twist 0.5, taperX 0.5,
  profileHollow 0.5, profileCurve 0, pathCurve 0x20 each break it.
- `yawOnlyRotation`: identity and 45° about Z pass; quat x or y 0.1
  fails.
- `boxSurfaceIsTopFaceOnly`: box scale (2,4,1) → surface is face 0
  only.
- `boxWaterLevelIsTopOfTopFace`: pos (10,20,30), scale z 1 → level
  30.5; finite box; bounds (9,18,29.5)–(11,22,30.5); not flexible.
- `yawRotatedBoxStaysFiniteWithSameLevel`: 45° yaw → still finite,
  level still 30.5; AABB widens in x/y, half-extents (1+2)/√2 each
  way (bounds x: 10 ∓ 3/√2).
- `pitchedBoxIsWaterButNotFinite`: 30° pitch about X → still water,
  surface still face 0, but NOT a finite box, bounds NULL.
- `cylinderSurfaceIsTopFaceOnly`: profileCurve 0 → surface face 0,
  level 30.5, NOT a finite box (not a square profile).
- `flatWideBoxKeepsTopFace`: scale (20,20,0.1) → top face kept by
  the inverse-transpose rule; level 30.05.
- `displacerPlan`: `"d xp k2.5"` → cut PRIMS, wake 2.5.
- `displacerDefaultsToBoth`: `"d"` → cut BOTH, wake NULL.
- `emptyDescriptionFallsBackToEep`: no texture entry → colour
  white; clarity from face alpha 1; fogModifier/fresnel/
  refraction/blur/normalMap/normalScale/wave1/wave2 all EEP;
  refractionMode NULL, windSpeed NULL.
- `descriptionOverridesEep`: `"w0.5,-0.3 v1.2,0.8 a0.04 b0.2 C1.5
  Ri D2.5"` → large wave (0.5,−0.3), small wave (1.2,0.8),
  refractionAbove 0.04, refractionBelow 0.2, caustics 1.5,
  refractionMode IOR, refractionDepth 2.5.

## 7. Qt 6 consumption (Linux parameters)

Resizable desktop window, keyboard-first Tab/Enter/Esc, XDG config
`~/.config/linkpoint/`, password never stored, per-install device id
hashed by base (see `docs/LINUX-PARAMETERS.md`).

- The Filament/Vulkan renderer consumes `LpWaterPrimPlan.Water`:
  hide the marked prim's own faces, draw water on the surface faces
  at `waterLevel`, and — for a finite box — draw the finite water box
  with visible side walls down to the prim's bottom (`boxBounds`
  minZ). The prim itself stays in the scene graph for picking
  (touch/edit/right-click still hit it); only its faces are hidden.
- The renderer draw is the NEXT chunk, specified here, not built —
  it is still owed on Android itself, and no Filament entity exists
  for a water prim yet on any platform.
- The water surface reuses the E-4 water-fog term and the water-glint
  underwater variant for its material; the plan's `fogDensity` /
  `fogModifier` feed the E-4 resolver, and the plan's colour /
  clarity feed the material's face-0 values. No second fog symbol
  is declared here.
- The tracker drives the session's `RequestObjectPropertiesFamily`
  batching: Fetch events queue a description fetch; Clear events
  drop the settings. No fetch symbol is declared — the session owns
  the send.
- No water-prim UI is specified in this chunk (no floater, no
  settings page): the prim's description is the settings surface,
  edited in-world like any prim description. A future chunk may add
  a Qt 6 water-prim inspector; it is not declared here.

## 8. Deliberately NOT declared

- No Filament implementation, no live water draw, no water-material
  symbol (renderer remainder — LANDED on the trunk in 7e523fd1
  and contracted in docs/WATER-PRIMS-DRAW-PARAMETERS.md,
  mirror cycle 87; the finite-box side walls are NOT in that
  commit either — water.mat flattens z).
- No camera-inside/underwater symbol (stays with the underwater
  renderer work).
- No LlMesh→PrimMesh conversion symbol (base follow-up — mesh/sculpt
  prims are NotWater until it lands).
- No flexi-deform symbol (the level is from the undeformed mesh
  until the flexi deform lands).
- No description-fetch symbol, no hover-text setter, no EEP Water
  fetch symbol (the shell passes EEP values in).
- No per-prim underwater-program symbol (E-4 / water-glint
  territory).
- No Qt symbol (any future water-prim UI is Qt 6 widgets).

## 9. Live legs (wait on the base C ABI export → link real .so)

- L-WP-1 — marker: a prim with hover text U+2800 is detected;
  any other hover text is not; clearing the marker clears the
  settings (tracker Fetch/Clear vs the local OpenSim).
- L-WP-2 — parser round-trip: a scripted description (the §3 keys,
  clamps, unknown keys, removed keys) parses to the pinned
  settings on the live session.
- L-WP-3 — surface + level: a scripted untortured box prim
  (scale 2,4,1 at a known position) plans to surface face 0,
  level 30.5, finite box with the pinned AABB.
- L-WP-4 — yaw/pitch: a 45°-yaw box stays finite with the widened
  AABB; a 30°-pitch box stays water but not finite.
- L-WP-5 — displacer: a `d xp k2.5` prim plans to cut PRIMS with
  wake 2.5; a bare `d` plans to BOTH with no wake.
- L-WP-6 — resolution: empty description vs the region EEP falls
  back everywhere; the override vector wins where present; face-0
  colour/alpha drive colour/clarity/fog density.
- L-WP-7 — renderer remainder: the marked prim's faces hide, water
  draws on the surface faces at waterLevel (contracted in
  docs/WATER-PRIMS-DRAW-PARAMETERS.md, mirror cycle 87 — live
  legs L-WPD-1–L-WPD-6 there); finite-box side walls draw to
  the prim's bottom only once BF-WPD-3 lands (L-WPD-7).

## 10. Traps pinned (do not "fix" them)

- The surface test is STRICTLY z > 0.5; exactly 0.5 is not a
  surface face.
- The clarity floor is 0.05: alpha 1 and alpha 0.998 both land
  there; only alpha below ~0.998 rises above it.
- The parser never invents a setting: a field left out stays null
  and falls back to EEP; unknown tokens and bad values are ignored,
  never errors.
- A bad `x` value leaves the cut whatever it was (default BOTH) —
  it does not reset the cut.
- A zero UUID is a bad normal-map value, like garbage — it does
  not clear or set the map.
- Wind rotation wraps mod 360 into [0, 360): 370 → 10, −10 → 350.
- `fresnel` is ONE token with two values (scale, offset) — the
  parser's `r` key fills both from one vector; there is no separate
  fresnel-scale or fresnel-offset token.
- The water level is the top of the SURFACE faces only, not the top
  of the prim — a pitched box's level comes from its top face's
  vertices, and a tortured prim's level ignores non-surface faces.
- The 3.0 threshold in the LOD policy has nothing to do with this
  surface; do not confuse the two.
- `NEW-VERSION-DESIGN.md` has no water-prims treatment — the trunk
  files + `studio-plan/water-prims-format.md` §4 govern; if the
  design doc gains a water-prims section later, re-pin this doc
  against it.
