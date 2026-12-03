# Killer Frost water prims — DRAW half (mirror cycle 87, Dec 2, 2026)

MIRROR TARGET: the draw half, landed on Kaleaon/Linkpoint-Android
remote main **7e523fd1** (commit
7e523fd1ed6e6c5c991bd3c61cf251af612d8de0, parent 36ff94f7, tree
49d47df30c31509dd3ad6c2efacfc32488e3209d, committed 2026-12-03T04:05:43Z;
5 files +453/−21), read in FULL via the GitHub API this cycle
(compare 36ff94f7...7e523fd1, ahead 1, behind 0; saved in goal
hidden_files/scratch-c87/draw-half.diff; Math.kt at 7e523fd1 saved
as Math-7e523fd1.kt). The render-decision half is cycle 85
(0fb524a8) — see docs/WATER-PRIMS-PARAMETERS.md; this doc mirrors
ONLY the draw-half DELTA on top of it. Design source:
studio-plan/water-prims-format.md §4 as cited by the commit
(NEW-VERSION-DESIGN.md carries NO water-prims treatment — the
trunk files are the design truth). PR #6 content is NOT fetched,
checked out, read, or mirrored in any form (s287 flag — merge
9d206282 has no Joe go-ahead yet); PR #12 and PR #19 are NOT
mirrored this cycle.

## 1. What the draw half is

One water entity per marked prim: its surface footprint (the
surface faces' triangles in world XY at z = 0 — the water
material's vertex stage lifts every vertex to uWaterHeight,
exactly like the region water quad) with its own water material
instance, driven by the plan's resolved parameters. The prim's
own faces are hidden (INVISIBLE_APPEARANCE via refreshTextures);
the prim entity itself stays in the scene graph, so picking
still hits it — touch, edit and right-click keep working.

Files on the trunk:

- `app/.../world/WaterPrimRenderer.kt` (+260, NEW) — the draw.
- `app/.../world/WorldRenderer.kt` (+74) — syncWaterPrims
  integration, WorldStats.waterPrims, the hide in
  refreshTextures, destroy().
- `app/.../world/EnvironmentRenderer.kt` (+24/−16) — the
  private `atmosphere()` lifted to top-level internal
  `setAtmosphereUniforms`, shared by sky/cloud/region water/
  prim water.
- `core/.../scene/WaterPrimRender.kt` (+42/−5) — planFor's
  sculpt gate widened + NEW `surfaceFootprint`.
- `core/.../WaterPrimRenderTest.kt` (+53) — 4 new tests; the
  suite is now 17 tests.

## 2. The core delta (WaterPrimRender.kt)

### 2.1 Sculpt gate: ANY sculpt → NotWater (D1/F85-3 answered)

Cycle 85 gated only sculpt kind MESH (`obj.sculpt?.kind ==
SculptKind.MESH`). 7e523fd1 widens it to `obj.sculpt != null`:
the drawn shape is the sculpt, not the parametric volume, so
the parametric surface math does not apply. This answers the
cycle-85 D1/F85-3 sculpt-gate gap. Both new trunk tests pin
it: `SculptInfo(uuid, 1)` (SCULPT) → NotWater, and
`SculptInfo(uuid, 5)` (MESH) → NotWater.

C ABI consequence: `lp_water_prim_plan_for`'s parameter was
renamed `is_mesh_sculpt` → `has_sculpt` (1 when
`obj.sculpt != null`, any kind). The signature is otherwise
unchanged; the cycle-85 harness passes positional args and
still compiles and passes. The pure helper
`lp_water_prim_sculpt_is_not_water(has_sculpt)` pins the
gate: 1 → NotWater, 0 → water.

### 2.2 surfaceFootprint (NEW)

```kotlin
fun surfaceFootprint(
    plan: Plan.Water, mesh: PrimMesh,
    worldPosition: Vec3, worldRotation: Quat, scale: Vec3,
): SurfaceGeometry  // (positions: FloatArray, indexCount: Int)
```

The surface faces' triangles in world space, projected to
the XY plane at z = 0: a de-indexed triangle soup
(`indexCount = positions.size / 3`). Per vertex:

```
world = worldPosition + worldRotation.rotate(scaled(local, scale))
positions += world.x; positions += world.y; positions += 0f
```

- Only faces in `plan.surfaceFaceIndices` are emitted.
- Empty face indices fall back to the face's vertex order
  (`IntArray(face.vertexCount) { it }`).
- `scaled(local, scale)` is component-wise multiply.
- `Quat.rotate` (Math.kt): `v + 2w(u × v) + u × (2(u × v))`,
  `u = (x, y, z)` — a positive angle is counter-clockwise
  about +Z, so a 90° yaw maps (x, y) to (−y, x).
- A tilted top face projects to its footprint: the water
  surface is flat at the plan's level by the spec's rule,
  whatever the prim's tilt; overlapping projected triangles
  blend like the region water's single quad.
- The entity transform stays identity (the region water quad
  works the same way).

C ABI: `lp_water_prim_surface_footprint` is a SESSION verb
(needs the PrimMesh from the base) — LP_NOT_LINKED until
the export lands. The per-vertex projection is PURE and is
contracted separately as `lp_water_prim_footprint_vertex`
(computed for real by the stub); the footprint bounds are
PURE as `lp_water_prim_footprint_bounds`.

## 3. The draw (WaterPrimRenderer.kt)

### 3.1 sync — the cadence and the keep set

`sync(entries, sample, camera, timeSeconds, pixelAngle)` runs
on the object-sync cadence (scene version change or 500 ms),
like the region water's ~1/s cadence. Per entry:

- Skip when `plan.objectId` is null, or `geometry.indexCount`
  is 0 or > 65535 (the index buffer is USHORT — a 65536-vertex
  footprint is skipped, not truncated).
- New prim → `create`; changed footprint positions →
  `rebuildGeometry`; prims that fell out of the keep set →
  `destroyPrim`.
- `updateUniforms` runs for every kept prim, every sync.

C ABI: `lp_water_prim_draw_sync` (SESSION verb, LP_NOT_LINKED
until the export lands); `lp_water_prim_draw_index_guard`
pins the skip rule as a pure helper (0 < count ≤ 65535 draws).

### 3.2 create — one water entity per prim

- A fresh water material instance (`materials.water.
  createInstance()`).
- The analytic wave tables, from the web renderer
  (`WATER_WAVES` in sky.ts) — the same constants
  EnvironmentRenderer sets on the region water instance;
  the analytic fallback path needs them:

  | uniform | values |
  |---|---|
  | uFrequency | 17.951958, 12.566371, 8.975979, 15.707963 |
  | uPhase | 1.73, 0.64, 1.27, 0.9 |
  | uAmplitude | 0.5, 0.5, 0.3, 0.4 |
  | uDirection01 | 1, 0.3, 0.4, 0.75 |
  | uDirection23 | −0.5, 0.7, 0.63, −0.3 |
  | uNormalScale | 0.06 |

  C ABI: `lp_water_prim_wave_tables` (pure getter).
- `uNormalMap` / `uNormalMap2` bound white until the fetch
  lands; `uUseNormalMap` 0. `uWaterBlend` 0.
- `uEnvironmentMap` whiteCubemap (never sampled);
  `uUseEnvironmentMap` 0 — analytic atmosphereColor until
  the cubemap bind lands (follow-up, §8).
- Vertex buffer: POSITION FLOAT3, vertexCount = indexCount.
  Index buffer: USHORT, values 0..indexCount−1 (de-indexed).
- Renderable: bounding box from `footprintBounds`,
  TRIANGLES, `culling(false)`, `castShadows(false)`,
  `receiveShadows(false)`; `scene.addEntity`.

### 3.3 footprintBounds

The XY min/max of the footprint positions:

```
Box(centreX, centreY, waterLevel,
    (maxX − minX)/2, (maxY − minY)/2, 1.0f)
```

C ABI: `lp_water_prim_footprint_bounds` (pure). Note the
trunk never resets this box on a rebuild: the entity is
built with `culling(false)`, so the stale box is never
consulted — there is no `setBoundingBox` on
RenderableManager.

### 3.4 rebuildGeometry / destroyPrim

- Rebuild: destroy the old vertex + index buffers, build new
  ones, `setGeometryAt(inst, 0, TRIANGLES, vb, ib, 0,
  geometry.indexCount)`; update the stored positions.
- Destroy: `scene.remove` + `destroyEntity` + `EntityManager.
  destroy` + destroy both buffers + `destroyMaterialInstance`.
- `destroy()` destroys every prim.

### 3.5 updateUniforms — the per-sync uniform set

Unconditional per sync (the region water does the same);
only the normal-map bind is applied-id gated.

| uniform | source |
|---|---|
| atmosphere block (13, §4) | `setAtmosphereUniforms(mi, sample)` |
| uFogColor | plan params' colour (face-0 colour, spec §2) |
| uFogDensity | clarity-derived fog density |
| uFresnelScale / uFresnelOffset | plan params |
| uLightDir / uLightColor | EnvSample.state lightDirection / lightDiffuse |
| uSurfaceAmbient | RAISED sunAmbient when sunUp, else moonAmbient (design §6, E-6, session 259 — the trunk's flat analogue of the viewer's raised amblit for water) |
| uCameraPos / uTime / uPixelAngle | camera / elapsedSeconds / radians(60)/viewportHeight |
| uWaterHeight | plan.waterLevel |
| uWaveDir1 / uWaveDir2 | description's prim-local wave dirs rotated into world frame by the prim's yaw (the shader scrolls on world XY) |
| uNormalScaleMap | params.waveletNormalScale |
| uWaterBlend | 0 |
| uNormalMap / uNormalMap2 / uUseNormalMap | the description's single normal map in BOTH slots, no cross-fade, blend stays 0; a map that has not landed yet keeps the analytic waves; applied-id gated |
| uRoughness | `WaterGlint.glintRoughness(blurMultiplier)` |
| uReflectionLod | `WaterGlint.probeLod(rough, DynamicCubemap.levelsFor())` |
| uSpecular | `WaterGlint.waterSpecular(lightDiffuse, lightDirection)` |

The glint trio reuses the E-4 glint surface already
contracted as `lp_water_glint_*` — not redeclared here.
The wave-direction rotation is PURE as
`lp_water_prim_rotate_wave_direction` (rotate (x, y, 0),
take x/y).

## 4. Shared atmosphere (EnvironmentRenderer.kt)

The private `atmosphere()` method + `f3` helper are lifted
to a top-level internal `setAtmosphereUniforms(mi, s)` with
the same 13 uniforms: uBlueHorizon, uBlueDensity, uAmbient,
uSunlight, uGlow, uLightNorm (state.lightDirection),
uHazeHorizon, uHazeDensity, uDensityMultiplier, uMaxY,
uCloudShadow, uSunUp (1/0), uSunMoonGlow
(state.sunMoonGlowFactor). The sky, cloud and region-water
instances call it — and the prim-water instances call it
too — so the four can never disagree.

Linux note: the header has no EnvSample type, so there is
no atmosphere struct in the C ABI. The shell binds this
block from its own environment sample (the E-1/E-4 surface)
through the same shared call; `LpWaterPrimDrawFrame`
carries only the per-sync state the draw needs beyond that
block (light direction/diffuse, sun/moon ambient, sunUp,
camera, time, pixelAngle).

## 5. World integration (WorldRenderer.kt)

- `syncWaterPrims` runs inside `syncObjects`, BEFORE the
  candidate loop, so the hide is in place when the prims'
  faces refresh. `sample =
  session.environment.value.sample(now seconds)`.
- Only parametric prims reach the plan: skip the object when
  it is missing from the region, `isAvatar`, has a sculpt
  (`sculpt != null`), or has an attachment root
  (ViewerSession ignores attachments at detection); skip
  when the linkset world transform is null. Child prims
  resolve their world transform through the linkset chain.
- `mesh = PrimVolume.build(o.params)`; `plan = planFor(o,
  settings, mesh, sample.water, wt.first, wt.second)`; only
  `Plan.Water` continues. Displacers are tracked by the
  plan but not drawn yet (the region-water cut is the next
  chunk).
- `geometry = surfaceFootprint(water, mesh, wt.first,
  wt.second, o.scale)`; entries += `Entry(water, geometry,
  wt.second)`; hidden += `o.localId`. Then
  `waterPrimRenderer.sync(entries, sample, camPos,
  elapsedSeconds, pixelAngle)` with `pixelAngle =
  radians(60) / viewportHeight` (min 1).
- `WorldStats` gains `waterPrims =
  waterHiddenLocalIds.size` (marked water prims currently
  drawn). C ABI: `lp_water_prim_draw_count` (−1 until the
  export lands).
- `refreshTextures`: a localId in `waterHiddenLocalIds` gets
  every not-yet-hidden face set to
  `materials.faceLitMasked(INVISIBLE_APPEARANCE, null,
  cutoff 1.0f)`, `applied[]` cleared to null,
  `appliedHidden` true, `appliedIsBom` false,
  `appliedNormal` / `appliedMr` / `appliedEmissive` null,
  `pbrFp` reset to the never-applied sentinel
  (`Int.MIN_VALUE`) — so un-hiding re-applies through the
  normal path. Then return (the normal texture path is
  skipped for hidden prims). C ABI:
  `lp_water_prim_draw_is_hidden` (−1 until the export
  lands; 1 hidden, 0 not).
- `destroy()`: `waterPrimRenderer.destroy()` runs with the
  other renderers' destroy calls.

## 6. Trunk test vectors (WaterPrimRenderTest.kt, now 17 tests)

Recorded as real-.so expectations; the harness checks the
pure helpers against them and the session verbs fail
honestly.

- `boxFootprintIsTopFaceAtZeroZ`: the box top face is a
  swept grid, not one quad — assert the shape, not the
  triangle count: indexCount > 0, % 3 == 0,
  positions.size == indexCount * 3, every z == 0,
  x in [9, 11], y in [18, 22] (box scale 2,4,1 at
  10,20,30, identity).
- `yawRotatedBoxFootprintRotates`: 90° yaw swaps the 2×4
  footprint — x in [8, 12], y in [19, 21].
- `sculptPrimIsNotWater`: `SculptInfo(uuid, 1)` → NotWater
  (only type 5 is MESH; type 1 is SCULPT).
- `meshPrimIsNotWater`: `SculptInfo(uuid, 5)` → NotWater.

The harness checks these ranges through the pure vertex +
bounds helpers, which are the exact math the session verb
applies per face vertex (D2 corners (11,22,0)/(9,18,0),
yawed corners (8,21,0)/(12,19,0); D3 bounds centre
(10,20,30.5) half-extents (1,2,1) / yawed (2,1,1)).

## 7. Qt 6 consumption (Linux parameters)

- The draw is Filament/Vulkan in the 3D view, not Qt
  widgets: one water renderable per marked prim (footprint
  geometry + own water material instance), hidden prim
  faces via the INVISIBLE_APPEARANCE equivalent, the
  entity kept in the scene graph so picking still hits
  the prim (touch/edit/right-click keep working).
- Sync runs on the object-sync cadence (scene version
  change or 500 ms); the time/camera uniforms ride every
  sync so the waves keep moving.
- The per-sync frame (light dir/diffuse, raised sun/moon
  ambient, sunUp, camera, time, pixelAngle) comes from
  the shell's environment sample; the 13-uniform
  atmosphere block is shared with the sky/cloud/region
  water so the four can never disagree.
- The status bar shows `waterPrims` (marked water prims
  currently drawn) alongside the other WorldStats counts.
- Keyboard-first Tab/Enter/Esc, resizable window, XDG
  config `~/.config/linkpoint/` — unchanged by this chunk;
  no new preference, no new dialog.
- The live legs (§9) wait on the base C ABI export → link
  real .so → Qt 6 + the Filament 3D view.

## 8. Deliberately NOT declared

- No finite-box side-wall symbol — NOT in 7e523fd1
  (water.mat flattens z; the walls need their own
  material, a follow-up on the trunk first). The plan
  still carries `is_finite_box` + `box_bounds` (cycle
  85), but nothing draws the walls yet. The brief's
  "finite-box side walls" is therefore NOT part of this
  cycle's landing — recorded, not hidden.
- No displacer-cut symbol (the region-water / other-prim
  cut is the next chunk on the trunk).
- No reflections-cubemap bind symbol (`uUseEnvironmentMap`
  stays 0 until the bind lands).
- No underwater-variant symbol (the eye below a prim's
  level stays with the underwater renderer work).
- No Filament entity / material-instance / vertex-buffer /
  index-buffer symbol (the renderer owns those; the
  shell's observable end is the draw set + the hidden
  query).
- No Materials / GpuTextures symbol (the shell's texture
  store, not the base).
- No per-frame tick symbol beyond the sync (the sync IS
  the cadence).
- No INVISIBLE_APPEARANCE material symbol (the Android
  `Materials.faceLitMasked` path; the Linux hide is
  expressed through `lp_water_prim_draw_is_hidden`).
- No verify-plan.sh equivalent (an Android build-script
  change).
- No Qt symbol (the draw is Filament/Vulkan in the 3D
  view; Qt 6 owns only the surrounding UI).

## 9. Base follow-ups (the base sessions' work, not this repo's)

- **BF-WPD-1** — base C ABI export for the draw half:
  `lp_water_prim_surface_footprint` + the draw set
  (`lp_water_prim_draw_create/destroy/sync/count/is_hidden`)
  so the Linux shell can link the real .so and run the
  live legs. Until it lands, the header stays a
  documented target contract.
- **BF-WPD-2** — LlMesh→PrimMesh supply (already a
  cycle-85 follow-up): until it lands, every sculpt prim
  is NotWater and no sculpt ever draws water.
- **BF-WPD-3** — finite-box side walls: TRUNK HALF DONE
  (cycle 88: `b8e4fb27`, "finite-box side walls" — the new
  material is `prim_blend`, not water.mat; the Linux
  contract is in `docs/WATER-WALL-PARAMETERS.md`).
  The base-export half is still owed:
  `lp_water_prim_wall_geometry` + the draw sync carrying
  the `wall_*` entry fields.
- **BF-WPD-4** — displacer cuts of the region water /
  other prim water (trunk next chunk).
- **BF-WPD-5** — reflections cubemap bind
  (`uUseEnvironmentMap` 0 → 1) and the underwater
  variant (eye below a prim's level).

## 10. Live legs (wait on the base C ABI export → link real .so)

- L-WPD-1 — footprint: a scripted untortured box prim
  (scale 2,4,1 at a known position) footprints to x
  [9,11] / y [18,22] at z 0; a 90°-yaw box footprints to
  x [8,12] / y [19,21].
- L-WPD-2 — sculpt gate: scripted sculpt (type 1) and
  mesh (type 5) prims both plan to NotWater and draw
  nothing.
- L-WPD-3 — hide: a marked prim's faces hide
  (INVISIBLE_APPEARANCE) while the entity stays
  pickable — touch/edit/right-click still hit it.
- L-WPD-4 — draw: water draws on the surface faces at
  waterLevel with the plan's resolved params (face-0
  colour fog, clarity fog density, description fresnel /
  wave dirs / normal scale / blur, normal map when
  landed, analytic waves until then); the shared
  atmosphere block matches the region water's.
- L-WPD-5 — sync: unmarking a prim destroys its water
  entity and un-hides its faces through the normal
  texture path; changing the footprint rebuilds the
  geometry; indexCount 0 / > 65535 entries are skipped.
- L-WPD-6 — glint: the per-sync glint uniforms
  (roughness from blurMultiplier, probe LOD, specular)
  match the E-4 glint surface.
- L-WPD-7 — side walls (UNBLOCKED cycle 88 — BF-WPD-3
  landed on the trunk as `b8e4fb27`; the leg is defined in
  `docs/WATER-WALL-PARAMETERS.md` §7 and waits on the base
  C ABI export → link real .so): finite-box side walls
  draw down to the prim's bottom.

## 11. Traps pinned (do not "fix" them)

- The footprint z is ALWAYS 0, even for a vertex below
  the prim's centre — water.mat lifts every vertex to
  uWaterHeight; a footprint with real z values would
  double-lift.
- The index guard is 0 < count ≤ 65535 — an empty
  footprint draws nothing and a 65536-vertex footprint
  is skipped, not truncated (the index buffer is USHORT).
- A 90° yaw maps (x, y) to (−y, x), not (y, −x) — a
  positive angle is counter-clockwise about +Z
  (`Quat.rotate`, Math.kt).
- The wave tables are the sky.ts WATER_WAVES constants,
  NOT the description's wave directions — those rotate
  per prim by yaw and reach the shader as uWaveDir1/2.
- The sculpt gate is ANY sculpt — type 1 (SCULPT) gates
  exactly like type 5 (MESH); the cycle-85 MESH-only
  reading is superseded.
- The finite-box side walls are NOT drawn by this commit
  — the plan's `is_finite_box` + `box_bounds` describe
  a box nothing draws yet; do not present the draw half
  as including them.
- The uniform sets are unconditional per sync; only the
  normal-map bind is applied-id gated — a "dirty flag"
  optimisation would break the wave motion.
- The footprint bounds are NOT reset on a rebuild — the
  entity is built with `culling(false)`, so the stale
  box is never consulted.
- `NEW-VERSION-DESIGN.md` has no water-prims treatment —
  the trunk files + `studio-plan/water-prims-format.md`
  §4 govern; if the design doc gains a water-prims
  section later, re-pin this doc against it.
