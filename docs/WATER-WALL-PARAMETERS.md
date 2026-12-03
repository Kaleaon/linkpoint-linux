# WATER-WALL-PARAMETERS.md — Killer Frost water prims: finite-box side walls (Linux)

Mirror cycle 88 (Dec 2, 2026). Trunk source: Linkpoint-Android
remote main `b8e4fb27e052b7c0338d402544640d9562e0dd33`
("feat(app): Killer Frost water prims — finite-box side
walls", parent `7e523fd1`, 2026-12-03T04:46:13Z; 5 files,
+329/−14; WaterPrimRenderTest 22/22, 5 new). Full diff read
via the GitHub API this cycle (compare 7e523fd1...b8e4fb27,
ahead 1, behind 0; saved in
`hidden_files/scratch-c88/walls.diff`). This doc is the
Linux parameters note for that delta on top of the cycle-87
draw half (`docs/WATER-PRIMS-DRAW-PARAMETERS.md`).

L-WPD-7 (finite-box side walls) was waiting on the trunk
BF-WPD-3 — `b8e4fb27` IS that landing, so L-WPD-7 is now
UNBLOCKED (its live leg is §7 below).

## 1. Model (WaterPrimRender.wallGeometry, :core)

The four vertical side walls of an untortured yaw-only
water box, as a de-indexed triangle soup in world space
(`LpWaterPrimWallGeometry`: positions / normals / uvs /
index_count, a VERTEX count — T87-4, same as the surface
geometry).

- Only `Plan.Water.isFiniteBox` plans have walls. Any other
  shape returns an empty geometry (indexCount 0): non-finite
  plans, pitched boxes and cylinders get NO walls. The
  finiteness decision lives in `planFor` (a session verb);
  the geometry math never re-decides it.
- The walls are built from the mesh's LOCAL bounds, NOT the
  plan's world AABB: a yaw-rotated box's AABB is wider than
  the box itself, so AABB walls would float outside the
  prim. Corners are `(minX,minY)`, `(maxX,minY)`,
  `(maxX,maxY)`, `(minX,maxY)` from the local bounds,
  scaled, yaw-rotated, translated, at local z = 0.
- Top edge at the plan's water level; bottom edge at the
  box's world-space bottom:
  `bottomZ = worldPosition.z + localBounds[2] * scale.z`
  (the LOCAL minZ, unrotated — yaw-only rotation leaves z
  alone). A box whose bottom is at or above its water level
  (a mirrored box) has no walls at all.
- Each wall is two triangles (6 vertices, 24 total); uvs run
  0..1 across each wall and 0 at the bottom to 1 at the top.
  Wall order is fixed — y=min, y=max, x=max, x=min — so the
  four outward normals are −Y, +Y, +X, −X in that order.
  Normals point outward from the box centre
  (midpoint-minus-centre, normalised), so the lighting stays
  right under a mirrored (negative-scale) box too.
- Degenerate walls are SKIPPED, never padded: squared wall
  length < 1e-12 (zero width), or centre-distance < 1e-6
  (undefined normal). A zero-width / zero-height box
  therefore yields an empty geometry.
- `mesh.bounds()` NULL returns empty, like a non-finite plan.

## 2. wallAlpha (ResolvedWaterParams.wallAlpha)

`LpWaterPrimParams.wall_alpha` is the face-0 alpha
(`WaterPrim.faceZeroAlpha`). The wall entity's `uColor` is
the face-0 colour + wallAlpha — the plain prim's own side
faces, as other viewers see them (spec §2). Trunk vector:
face-0 RGBA (0.2, 0.4, 0.6, 0.5) → colour (0.2, 0.4, 0.6),
wallAlpha 0.5, clarity = `clarityFromFaceAlpha(0.5)`.

## 3. Wall entity (WaterPrimRenderer.syncWall)

One `prim_blend` entity per finite-box prim, reconciled by
the same draw sync that owns the surface entity
(`lp_water_prim_draw_sync`, `LpWaterPrimDrawEntry.wall_*`):

- Create on the first sync that carries walls; rebuild when
  the wall positions change; destroy when the plan stops
  being a finite box (wall_index_count 0 or > 65535 — the
  same USHORT guard as `lp_water_prim_draw_index_guard`,
  never a truncation); destroy with the prim.
- The walls reuse the plain-prim material, NOT water.mat —
  water.mat's vertex stage flattens z to uWaterHeight, so it
  cannot draw vertical faces. Uniforms on create:
  `uColor` = face-0 RGB + wallAlpha, `uGlow` 0,
  `uFullbright` 0, `uUseTexture` 0, `uUvXform` (1,1,0,0),
  `uRotation` 0, white texture; the live lighting is
  applied (`materials.applyLight`). Culling and shadows off,
  like the surface entity. The wall triangle soup is packed
  into the prim vertex layout (position + tangent frame +
  UV), world space, identity transform, de-indexed indices
  0..indexCount−1.
- Per-sync uniforms: the live lighting plus the prim's own
  water-fog parameters (§4).

## 4. Wall fog (Materials.applyPrimWaterFog)

Unlike `applyFogParams`, which takes the region's
`Lighting` fog, a prim's walls are fogged by the prim's OWN
water — its face-0 colour, its clarity-derived density, its
water level — because the eye→fragment ray passes through
that prim's water. `fogKS` is `1 / max(lightDir.z, 0.3)`
(`llsettingsvo.cpp:1123`), the same formula
`Lighting.fogKS` uses; the caller passes the live light
direction's value. Mirrored as `lp_water_prim_wall_fog_ks`
(pure) + the wall fog terms in the draw-sync comment.

| Uniform | Wall value |
|---|---|
| `uWaterFogColor` | face-0 colour (params.colour) |
| `uWaterFogDensity` | clarity fog density (params.fog_density) |
| `uWaterFogKS` | `1 / max(lightDir.z, 0.3)` (live light) |
| `uWaterHeight` | plan water level |
| `uEyePos` | camera (eye) position |

The old `applyFogParams` body now delegates to
`applyPrimWaterFog` with the region Lighting values — the
region-water path is unchanged, only refactored.

## 5. Qt 6 consumption (Linux parameters)

- The walls draw in the Filament/Vulkan 3D view, on the
  object-sync cadence (scene version change or 500 ms) —
  the same sync that owns the surface entity. No Qt widget
  owns the walls; Qt 6 owns only the surrounding UI
  (world view, status-bar diagnostics: water-prim count
  already includes the wall-carrying prims via
  `lp_water_prim_draw_count`).
- Resizable desktop window, keyboard-first Tab/Enter/Esc,
  XDG config `~/.config/linkpoint/` — unchanged by this
  chunk; no new preference, no new settings file. The wall
  toggle, if one ever lands, is a renderer debug pref, not
  a per-prim setting — the trunk has no such knob either.
- The sculpt gate is unchanged: `planFor` returns NotWater
  for ANY sculpt, so a sculpt prim never reaches the wall
  path at all.

## 6. Trunk vectors pinned (WaterPrimRenderTest.kt, 22 tests)

- `boxWallsSpanBottomToLevel`: box scale (2,4,1) at
  (10,20,30), identity — 24 vertices; z [29.5, 30.5], top ==
  waterLevel; x [9,11], y [18,22]; normals outward,
  horizontal, unit, one per wall; −Y, +Y, +X, −X in wall
  order; uvs in [0,1], each wall 0→1 across, 0→1
  bottom→top.
- `yawRotatedBoxWallsFollowTheBoxNotTheAabb`: 45° yaw — 24
  vertices; every vertex, rotated back by −45°, sits on
  local x = ±1 or y = ±2. An AABB wall would put vertices
  strictly inside that rectangle.
- `pitchedBoxHasNoWalls`: Quat(0.25881905, 0, 0, 0.9659258)
  — 0 walls.
- `cylinderHasNoWalls`: PrimParams(profileCurve = 0) — 0
  walls.
- `wallAlphaComesFromFaceZero`: §2 above.

## 7. Live leg L-WPD-7 (UNBLOCKED — waits on the base C ABI export → link real .so)

A scripted finite water box (scale 2,4,1 at a known
position) draws four side walls from its bottom to its
water level, tinted with the face-0 colour/alpha and fogged
by the prim's own water; a 45°-yaw box's walls follow the
box, not the AABB; a pitched box and a cylinder draw no
walls; unmarking the prim destroys its wall entity with
the surface entity; changing the wall geometry rebuilds
it. Waits on the .so (+ Qt 6 + the Filament 3D view + a
live session with scripted water prims), like L-WPD-1–6.

## 8. Base follow-ups (the base sessions' work, not this repo's)

- **BF-WPD-3** — finite-box side walls: TRUNK HALF DONE
  (`b8e4fb27`). The base-export half is still owed:
  `lp_water_prim_wall_geometry` + the draw sync carrying
  the `wall_*` entry fields, so the Linux shell can link
  the real .so and run L-WPD-7.
- **BF-WPD-1** — base C ABI export for the draw half
  (unchanged): `lp_water_prim_surface_footprint` + the draw
  set.
- **BF-WPD-2** — LlMesh→PrimMesh supply (unchanged): until
  it lands, every sculpt prim is NotWater and no sculpt
  ever draws water — or walls.
- **BF-WPD-4** — displacer cuts of the region water /
  other prim water: TRUNK HALF DONE (`dedb0723`,
  cycle 89 — see `docs/WATER-PRIMS-DISPLACER-
  PARAMETERS.md`). The base-export half
  (`lp_displacer_cut_resolve` + the draw sync carrying
  the displacers) is still owed.
- **BF-WPD-5** — reflections cubemap bind
  (`uUseEnvironmentMap` 0 → 1) and the underwater variant
  (eye below a prim's level).
- **BF-87-1** — base Water stale, no normalMap,
  DEFAULT_WATER normal scale (2,2,2) vs trunk
  (1.75,1.75,1.75) (recorded only; base sessions' work).

## 9. Traps pinned (do not "fix" them)

- Local bounds, NOT the world AABB — a yaw-rotated box's
  AABB is wider than the box; AABB walls float outside the
  prim. The 45°-yaw test is the proof: every vertex sits on
  the box boundary.
- The bottom edge uses the UNROTATED local minZ
  (`localBounds[2] * scale.z`); rotating the minZ through
  the full quat would be wrong for the yaw-only plan.
- Wall order is fixed (y=min, y=max, x=max, x=min) — the
  −Y, +Y, +X, −X normal sequence is a contract constant,
  not an accident of iteration order.
- The wall indexCount is a VERTEX count (T87-4):
  positions.size / 3. The USHORT guard (0 < count ≤ 65535)
  is shared with the surface; a wall set over the guard is
  destroyed, never truncated.
- Degenerate walls are skipped, never zero-area quads —
  a zero-width wall's outward normal is undefined.
- The wall fog is the prim's OWN water, never the region's
  — a wall seen through another prim's water still fogs by
  its own prim (the trunk's stated rule; cross-prim fog is
  not modelled).
- `fogKS` clamps at lightDir.z = 0.3 — the 0.3 floor is the
  `llsettingsvo.cpp:1123` formula, not a tunable.
- Carry-overs from cycle 87, still true at `b8e4fb27`:
  T87-4 (indexCount is a vertex count), T87-5 (wave dirs
  rotate by the FULL world rotation, not yaw only — the wall
  corners rotate by the full `Quat.rotate` too, which is why
  the yaw-only restriction lives in the PLAN, not in the
  geometry math), T87-2/T87-3 (sculpt-displacer
  ordering/registry gaps).

## 10. Deliberately NOT declared

- No reflections-cubemap bind symbol, no
  underwater-variant symbol (follow-ups, same
  as the draw half). The displacer-cut surface IS
  declared now — see `docs/WATER-PRIMS-DISPLACER-
  PARAMETERS.md` (mirror cycle 89).
- No Filament entity / material-instance / vertex-buffer /
  index-buffer symbol for the wall (the renderer owns
  those; the shell's observable end is the `wall_*` fields
  of `LpWaterPrimDrawEntry` + the draw sync).
- No Materials / GpuTextures symbol (the shell's material
  store, not the base — `applyPrimWaterFog` is a shell-side
  Materials method, modelled here only as the fogKS
  formula + the wall fog terms in the draw-sync comment).
- No per-frame tick symbol beyond the sync (the sync IS
  the cadence).
- No Qt symbol (the walls draw in the Filament/Vulkan 3D
  view; Qt 6 owns only the surrounding UI).
