# WATER-PRIMS-UNDERWATER-PARAMETERS.md — Killer Frost water prims: underwater variant (Linux)

Mirror cycle 92, Dec 3, 2026. Trunk: Linkpoint-Android remote main
`84017d5186b488c86e1a2e8d1dc0f9f67353d60f` ("feat(app): Killer Frost
water prims — underwater variant when the eye drops below a prim's
level", single parent `0985e441`, tree `993924d9`, committed
2026-12-03T07:34:27Z = 01:34:27 CST; compare ahead 1 / behind 0;
4 files, +189/−20). Full diff read via the GitHub API this cycle
and saved in the Linux goal's `hidden_files/scratch-c92/`
(`compare.json`, per-file `.patch` files, and the full
`WaterPrimRender.kt` / `WaterPrimRenderer.kt` /
`WaterPrimRenderTest.kt` / `WaterPrim.kt` at `84017d51`).
This cycle mirrors ONLY the underwater-variant DELTA on top of
cycle 91's reflections bind (`0985e441`).

BF-WPD-5 (the underwater variant) was waiting on the trunk —
`84017d51` IS that landing, so the trunk half of BF-WPD-5 is DONE.
L-WPD-16–L-WPD-20 (the live legs, §7 below) are now UNBLOCKED on
the trunk side; their base-export half
(`lp_water_prim_eye_inside_mesh` + `lp_water_prim_swap_underwater`
+ the draw sync carrying the plan-time flag) is still owed by the
base sessions.

## 1. Model (WaterPrimRender.kt :core + WaterPrimRenderer.kt :app)

The eye drops below a prim's water level and the prim's surface
stops being a surface: it becomes the water the eye is swimming
in. Three pieces, in the order the trunk lands them:

**The test** — `WaterPrimRender.isEyeInsideVolume(mesh, eye,
waterLevel, worldPosition, worldRotation, scale)` (spec §4,
best-effort): the eye is in the prim's water when it is inside
the closed mesh (ray parity) AND below the water level. The eye
at or above the level is never inside, whatever the mesh says —
the water only fills up to the level. Otherwise a ray is cast
from the eye along one FIXED tilted direction, `(1, 0.317,
0.113)` normalised, and the triangle crossings counted
(Möller–Trumbore per triangle of the mesh's faces, fan order,
indices when present else sequential); an odd count means inside.
The tilt keeps the ray off the axis-aligned face planes and away
from shared edges, where a ray through an edge would count twice
and flip the parity. A hollow prim's core reads as outside (the
ray crosses the inner wall and the outer wall: even parity). A
yawed box is tested by parity against its rotated triangles, NOT
its AABB. Each vertex is local → scaled → rotated → translated
(`worldVertex`: `worldPosition + worldRotation.rotate(scaled(local,
scale))`).

Möller–Trumbore (`rayHitsTriangle`): `e1 = b - a`, `e2 = c - a`,
`p = dir × e2`, `det = e1 · p`; `|det| < 1e-8` is a miss (ray
parallel to the triangle); `u = (origin - a) · p / det` must lie
in `[0, 1]`; `v = dir · ((origin - a) × e1) / det` must be `>= 0`
with `u + v <= 1`; the hit counts only when the forward distance
`e2 · q / det` exceeds `1e-4` (a hit AT the eye does not count).

**The swap** — `WaterPrimRenderer` gives each prim its OWN
underwater material instance (`materials.underwater.
createInstance()`, destroyed with the prim). Every sync the uwMi
rides with the prim's fog — `uFogColor` = face-0 colour,
`uFogDensity` = `modifiedWaterFogDensity(fogDensity, fogModifier,
true)` — ALWAYS the underwater branch, because this instance is
only bound while the eye is inside — `uFogKS` =
`waterFogKS(lightDir.z)`, `uWaterHeight` = the prim's level,
`uCameraPos`, the raised `uSurfaceAmbient`, `uLightColor` — so
the swap never shows stale values. The entity swaps material
instances (`setMaterialInstanceAt` slot 0) only when the wanted
state changes (`wantUnderwater != pw.underwater`); the region
water's swap in `EnvironmentRenderer`, per prim.

**The gate** — `isUnderwaterEffect(entry) = entry.underwater &&
entry.plan.params.underwaterEffect != false`: the eye is inside
AND the description does NOT set `U0`. An ABSENT `U` leaves the
effect ON; only an explicit `U0` turns it off. There is no
region/parcel EEP water toggle to fall back to. The `U` key
parses as a bool 0/1 only (`WaterPrim.kt`, `parseBool01`); `u`
parses the fog modifier as a float clamped to `[0, 20]`.

**The walls** — `updateWallUniforms` takes the SAME modified fog
density while underwater —
`modifiedWaterFogDensity(fogDensity, fogModifier,
isUnderwaterEffect(entry))` — through the prim's own
`applyPrimWaterFog` (face-0 colour, clarity density, water
level). Above water the raw density is returned unchanged, so
the above-water look is identical.

**Plan time** — `WorldRenderer.syncWaterPrims` computes the flag
at plan time, while the mesh is in hand: eye = the camera
position, the plan's water level, the object's world position /
rotation / scale — and carries it on the `Entry` (`Entry.
underwater`). The renderer never re-decides it per frame.

The modified density is the E-4 `WaterFog.
getModifiedWaterFogDensity` (`lp_water_fog_modified_density`,
already declared): density = `pow(density, fog_mod)` only when
underwater AND `fog_mod > 0`. No new density symbol is needed.

## 2. Trunk test vectors (WaterPrimRenderTest, 6 new, 35/35)

The box is `boxObj()`: scale `(2,4,1)`, position `(10,20,30)`,
identity rotation, `PrimParams()` default — water level 30.5,
bounds `(9,18,29.5)-(11,22,30.5)`:

- `eyeInsideBoxBelowLevel`: eye `(10,20,30)` → inside.
- `eyeAboveLevelIsNotInside`: eye `(10,20,31)` → outside (the
  level gate fires before any ray is cast).
- `eyeOutsideFootprintBelowLevelIsNotInside`: eye `(13,20,30)` →
  outside (below the level but outside the mesh).
- `eyeInsideYawRotatedBoxButNotAabbCorner`: 45° yaw about Z; eye
  `(10,20,30)` → inside; eye `(11.5,21.5,30)` → OUTSIDE —
  inside the yawed box's AABB (half-extent `3/√2 ≈ 2.12`) but
  outside the box itself (local x 2.12 > half-width 1 after
  rotating back): parity, not an AABB test.
- `eyeInHollowCoreIsNotInside`: `profileHollow 0.5`; eye
  `(10,20,30)` → outside (the ray crosses the inner wall and
  the outer wall: even parity).
- `eyeInsidePitchedBoxBelowLevel`: 30° pitch about X, Quat
  `(0.25881905, 0, 0, 0.9659258)`; eye `(10,20,30)` → inside.

Harness extras (not trunk vectors, pinned here): the eye exactly
AT the level (`30.5`) reads outside (the gate is `>=`); an eye
inside the hollow WALL material — world `(10.75, 20.5, 30)`,
local `(0.375, 0.125, 0)` between the inner `0.25` and outer
`0.5` half-widths — reads INSIDE (the core is outside the solid,
the wall is not).

## 3. Why the mesh reaches the C ABI as triangle soup

The trunk's `PrimMesh` is opaque here (`LpWaterPrimMesh` — the
base supplies it from its scene graph; the shell never builds
one), so the eye test has TWO forms, like the wall geometry
(from-bounds pure / from-plan session): the PURE form
(`lp_water_prim_eye_inside_volume`) takes the mesh as explicit
local-frame triangle soup (9 floats per triangle, fan order as
stored) plus the transform, and is computed for real by the stub;
the SESSION form (`lp_water_prim_eye_inside_mesh`) takes the
opaque mesh and fails honestly until the export lands. The mesh
the harness builds is the trunk's `PrimVolume.build` UNIT box —
local half-extents `(0.5, 0.5, 0.5)`; scale `(2,4,1)` stretches
it to the world half-extents `(1, 2, 0.5)` the trunk's vectors
assume. The hollow inner box is local `(0.25, 0.25, 0.5)` — the
hollow is 0.5 of the profile in x/y, full height in z.

## 4. Qt 6 consumption (Linux parameters)

- The draw entry carries the plan-time `underwater` flag
  (`LpWaterPrimDrawEntry.underwater`); the draw sync performs
  the swap from it, and `lp_water_prim_swap_underwater` is the
  standalone verb for a shell that drives the swap itself. The
  swap is per prim, on the object-sync cadence — no per-frame
  tick, no eye polling: the flag is computed at plan time and
  re-checked every sync, so an eye crossing into/out of a prim's
  water takes effect on the next sync.
- The uwMi is one `underwater.mat` instance per water prim,
  created with the prim and destroyed with it (the same lifetime
  rule as the region water's underwater instance). Its seven
  uniforms are the region-water `lp_water_underwater_resolve`
  block, fed with the PRIM's inputs: fog colour = face-0 colour,
  fog density = `pow(clarity density, 'u')` via
  `lp_water_fog_modified_density` (underwater = 1, always),
  height = the prim's level. No new uniform struct is declared.
- The walls take the same modified density while underwater
  through the prim's own `applyPrimWaterFog` — the wall entity
  keeps drawing while underwater (it is the box the eye is
  inside); above water the raw density stands.
- `U0` is a per-prim description opt-out, surfaced in the prim
  inspector / description editor as the underwater-effect toggle
  (default ON when absent — the toggle shows "on" for a prim with
  no `U` key, "off" only for an explicit `U0`).
- The `u` fog modifier is the description's underwater-fog
  modifier (`[0, 20]`), falling back to the EEP `fogMod`
  (`DEFAULT_WATER` 0.25) — the same resolved `fog_modifier` the
  plan already carries (`LpWaterPrimParams.fog_modifier`).

## 5. Traps (do not "fix" them)

- The eye at or above the level is NEVER inside, whatever the
  mesh says — the level gate fires before any ray is cast, and
  the gate is `>=` (exactly AT the level is outside).
- The test is ray PARITY, not an AABB test — a point inside the
  yawed box's AABB but outside the box reads outside. Do not
  "optimise" it into a bounds check.
- A hollow prim's core reads OUTSIDE (even parity) — but an eye
  inside the wall material reads INSIDE. The core and the wall
  are different places; a test that only checks the centre
  cannot tell them apart.
- An absent `U` leaves the effect ON — only an explicit `U0`
  turns it off. A parser that defaults a missing `U` to off
  inverts the trunk.
- The uwMi ALWAYS takes the underwater branch of the modified
  density (`underwater = true` in the call) — it is only bound
  while the eye is inside. The walls take the modified density
  only while underwater (`isUnderwaterEffect(entry)`), raw above
  water. Swapping the two branches makes the above-water walls
  fogged and the underwater surface raw.
- The tilted ray avoids shared edges IN GENERAL, not for every
  point: an eye whose ray passes through a face's shared
  diagonal is rejected by BOTH triangles on that edge (the
  harness's first wall-material eye hit exactly this). A
  failing parity check on one eye position is not proof the
  mesh is wrong — move the eye off the diagonal first.
- The swap happens ONLY on a state change (`wantUnderwater !=
  pw.underwater`) — re-setting the material instance every sync
  would churn the Filament renderable for no reason. The uwMi
  uniforms, by contrast, ARE set unconditionally every sync, so
  the swap never shows stale values.
- The flag is computed at PLAN time, while the mesh is in hand
  — never per frame, never from a cached mesh the plan no
  longer holds. A shell that re-decides it per frame from stale
  geometry will swap on a prim that moved.
- `t > 1e-4`, not `t > 0`: a hit AT the eye does not count. And
  `|det| < 1e-8` is a miss, not a hit — a ray parallel to a
  triangle crosses nothing.
- Winding is irrelevant: the trunk's Möller–Trumbore accepts
  either sign of `det` (the `u`/`v` checks flip with it). A
  harness mesh triangulated with the opposite winding is still
  a valid mesh for this test.

## 6. What is NOT in this cycle

- No Filament material-instance / engine symbol — the renderer
  owns those; the shell's observable end is the draw set + the
  swap verb.
- No underwater.mat GLSL symbol — the shader is Filament-side;
  the C ABI carries the fog inputs and the swap decision, never
  the source.
- No separate per-prim underwater-uniform struct — the
  region-water `lp_water_underwater_resolve` already carries the
  seven uniforms; the prim form differs only in the fog inputs.
- No region-water swap verb — `EnvironmentRenderer`'s swap is
  the same policy inline on the region instance; the resolver
  and the gate ARE the shared pieces.
- No per-frame tick symbol beyond the sync — the sync IS the
  cadence.
- No sculpt underwater path — planFor returns NotWater for any
  sculpt, so a sculpt prim never reaches the eye test (same
  gate as the draw half).
- No displacer-cut change: the displacer cuts of a prim's water
  are unaffected by the swap (the `cutsForLevel` selection runs
  on the water instance either way); the wake still perturbs
  both normals while underwater.

## 7. Live legs (wait on the .so + Qt 6 + the Filament 3D view)

- L-WPD-16 — the six trunk vectors live: scripted water prims
  (box, yawed box, hollow box, pitched box) against the local
  OpenSim; the eye driven below each prim's level and the
  `lp_water_prim_eye_inside_mesh` result read back per prim.
- L-WPD-17 — the swap live: the surface entity's material
  instance flips to the prim's own uwMi on entry and back to
  water.mat on exit, only on state change (no per-sync churn);
  the uwMi uniforms track the prim's fog every sync.
- L-WPD-18 — U0 live: a prim with `U0` in its description keeps
  its surface while the eye is inside; a prim with no `U` key
  swaps; a prim with `U1` swaps.
- L-WPD-19 — walls live: the finite-box walls take the modified
  fog density while the eye is inside the box and the raw
  density above water; the above-water look is identical with
  and without the cycle.
- L-WPD-20 — plan-time flag live: a prim that moves (or whose
  mesh is rebuilt) recomputes the flag at the next plan; the
  swap follows on the next sync, never from stale geometry.

## 8. Base follow-ups

- BF-WPD-5 (underwater variant): trunk half DONE (`84017d51`,
  this cycle). Base half owed: export `lp_water_prim_eye_inside_
  mesh` + `lp_water_prim_swap_underwater` and carry the
  plan-time flag through the draw sync.
- BF-WPD-1..BF-WPD-4 / BF-WPD-6 / BF-87-1 are the base sessions'
  work (recorded in the earlier water-prims docs, not
  re-litigated here).
- The trunk's `verify-plan.sh` scoped ALL RUNS OK (141 core
  tests + 5 material tests) + world compile OK is trunk-side
  only — the Linux leg is labelled unverified until a device/CI
  run proves it, like the trunk.
