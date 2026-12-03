# WATER-PRIMS-DISPLACER-PARAMETERS.md — Killer Frost water prims: displacer cuts (Linux)

Mirror cycle 89 (Dec 2, 2026). Trunk source: Linkpoint-Android
remote main `dedb0723809d329594ec1ca9cd5e55e1ada68dcb`
("feat(app): Killer Frost water prims — displacer cuts of
region + prim water", parent `b8e4fb27`, 2026-12-03T05:49:32Z
= 23:49:32 CST Dec 2; 9 files, +415/−17;
WaterPrimRenderTest 29/29, 7 new; WaterDisplacerMaterialTest
5/5; matc water.mat OK, v81 unlit, 9 displacer uniforms).
Full diff read via the GitHub API this cycle (commit
`dedb0723`, compare ahead 1 / behind 0, merge_base
`b8e4fb27`; saved in `hidden_files/scratch-c89/`
— `trunk-commit.json`, per-file `.patch` files,
`WaterPrimRender.kt` / `WaterPrim.kt` at `dedb0723`). This
doc is the Linux parameters note for that delta on top of
the cycle-85 render decision (`docs/WATER-PRIMS-
PARAMETERS.md`), the cycle-87 draw half
(`docs/WATER-PRIMS-DRAW-PARAMETERS.md`), and the cycle-88
side walls (`docs/WATER-WALL-PARAMETERS.md`).

BF-WPD-4 (displacer cuts) was waiting on the trunk —
`dedb0723` IS that landing, so the trunk half of BF-WPD-4
is DONE. L-WPD-8–L-WPD-11 (the live legs, §7 below) are
now UNBLOCKED on the trunk side; their base-export half
(`lp_displacer_cut_resolve` + the draw sync carrying the
displacers) is still owed by the base sessions.

## 1. Model (WaterPrimRender.displacerCut / cutsForLevel, :core)

A displacer is a marked prim with the `d` token (spec §3
`d`/`x`/`k`) — NOT water. It cuts the water surface inside
its world-XY footprint, with the wake strength `k` (0..10)
rippling the edge.

- `LpDisplacerCut` (trunk `DisplacerCutGeometry`): the
  prim's world-space XY footprint as an AABB (`rect` =
  minX, minY, maxX, maxY), its world Z range (`z_min`,
  `z_max`), what it cuts (`cut`, the cycle-85
  `LpWaterPrimDisplacerCut` — REGION, PRIMS, BOTH, NONE),
  and its wake strength (`wake_strength`, `k`).
- The footprint is the world AABB of the prim's mesh
  bounds — `worldBounds`: the 8 corners of the local
  bounds, scaled, rotated, translated, then the AABB
  (mirrored as `lp_displacer_cut_from_bounds`, pure).
  For a yaw-rotated box that AABB is wider than the box
  itself, so the cut covers a slightly larger rectangle
  than the prim — the SAME caveat as
  `Plan.Water.boxBounds`; the cycle-88 walls are built
  from the true corners instead. `mesh.bounds()` NULL
  means no cut at all (trunk returns null).
- `lp_displacer_cut_resolve` is the session verb (needs
  the PrimMesh bounds + the SimObject — LP_NOT_LINKED
  until the export lands). The world transform is the
  linkset-resolved world transform
  (`WorldRenderer.syncWaterPrims` passes `wt.first` /
  `wt.second` / `o.scale`); the defaults are the
  object's own position / rotation.
- The cut applies to a water surface at level L only
  when the prim's Z range straddles L — STRICTLY
  (`z_min < L < z_max`): a hull sitting in the water
  cuts it, a prim floating above it or sunk below it
  does not, and exactly at the top or the bottom does
  NOT straddle.
- `lp_displacer_cuts_for_level` (trunk `cutsForLevel`):
  the cuts for one water level, largest footprint area
  first (stable sort — ties keep input order), capped
  at `LP_WATER_PRIM_MAX_DISPLACERS` (4, the water.mat
  uniform slots). `want` is the water kind: REGION
  takes REGION/BOTH, PRIMS takes PRIMS/BOTH — BOTH and
  NONE are NOT valid `want` values and match nothing.
- The `k` token is coerced 0..10 at parse time
  (`WaterPrim.kt` :88); `d` with no `k` means wake 0
  (`displacerCut` uses `settings.wakeStrength ?: 0f`).
  The `x` token defaults to BOTH (`r` → REGION, `p` →
  PRIMS, `rp` → BOTH, `0` → NONE).

## 2. water.mat (9 displacer uniforms)

`uDisplacerCount` (float) + `uDisplacerRect0..3`
(float4, minX/minY/maxX/maxY) + `uDisplacerWake0..3`
(float, `k`). Unused slots keep their defaults and are
never read — `uDisplacerCount` gates every slot
(`> 0.5`, `> 1.5`, `> 2.5`, `> 3.5`). The Z-range
straddle test is CPU-side (`cutsForLevel`), so the
shader tests XY only and carries NO Z range at all
(trunk `WaterDisplacerMaterialTest.noZRangeTestInTheShader`:
no `uDisplacerZ`, no `zMin`/`zMax` in water.mat).

- The cut is a `discard` BEFORE the normal fetch, so cut
  fragments skip the texture work. The helper returns
  true inside the footprint (`sd <= 0.0`, where `sd` is
  the distance from the fragment to the footprint edge).
- The wake perturbs BOTH normals after they are computed
  — the surface normal AND the IBL reflection normal —
  so reflection and glint both feel the ripple:
  `normal = normalize(vec3(normal.xy + wakeSlope,
  normal.z))` and the same for `normalIbl`.
- **TRUNK CHOICE — the spec gives no wake formula.**
  The 1 m band, the slope cap (0.15 at `k` = 10), and
  the ripple (`sin(sd * 6.0 - time * 3.0)`) are pinned
  here so a later change is deliberate, not a viewer
  behaviour. Mirrored as `lp_displacer_wake_slope`
  (pure): slope = `(wake / 10.0) * 0.15 * (1.0 - sd) *
  sin(sd * 6.0 - time * 3.0)` for wake > 0 and
  0 < sd < 1.0; 0 otherwise (inside the footprint the
  fragment is discarded, not rippled; at or beyond the
  band there is no wake). The shader adds the slope
  along the outward unit direction (`toEdge / max(sd,
  1e-4)`).

## 3. Slot packing (Materials.applyDisplacers)

`lp_displacer_apply_slots` (trunk
`Materials.applyDisplacers`): pack the cuts already
selected for one water's level (`cutsForLevel`) into
the 4 slots, in order. `n = min(cut_count, 4)`; slots
beyond `n` are zeroed (rect 0,0,0,0, wake 0), and
`out_count` is `n` — the shader's `uDisplacerCount`
gates every slot, so a stale slot is never read. Set
unconditionally per sync, like the other water uniforms
— the same contract as `applyPrimWaterFog`. The
Filament side (a `MaterialInstance` per water surface)
is the renderer's job; this verb is the packing only.

## 4. Routing (EnvironmentRenderer / WaterPrimRenderer / WorldRenderer.syncWaterPrims)

- `WorldRenderer.syncWaterPrims` collects the
  displacers into world-space cut geometries alongside
  the water entries: `Plan.Displacer` plans resolve
  via `displacerCut` (sculpt displacers are skipped
  with the other sculpt prims — their footprint needs
  the same LlMesh→PrimMesh supply as sculpt water);
  `Plan.Water` plans become entries as before;
  `Plan.NotWater` is skipped. The displacer prim's
  own faces stay drawn — it is a normal prim, not
  water — and it stays pickable (it is NOT added to
  the hidden set).
- The region water takes its cuts in
  `EnvironmentRenderer.update`, filtered by the LIVE
  region water level (`cutsForLevel(regionDisplacers,
  waterHeight, REGION)`) — the stored list is never
  applied stale, because `update()` re-filters every
  sync. `setRegionWaterDisplacers` is called from
  `syncWaterPrims` on the object-sync cadence.
- Each prim water instance takes its cuts in
  `WaterPrimRenderer.updateUniforms`, filtered by its
  OWN water level (`cutsForLevel(displacers,
  entry.plan.waterLevel, PRIMS)`), set unconditionally
  every sync like the other water uniforms — so a
  displacer that moves or leaves takes effect on the
  next sync.
- On the Linux side there is NO new draw-sync verb for
  the displacers: they ride the existing
  `lp_water_prim_draw_sync` (the sync IS the cadence),
  and the resolve + selection + packing are the three
  verbs in §1–§3. The base-export half (the resolve
  reading a live PrimMesh + the sync carrying the
  displacers to the two water materials) is BF-WPD-4's
  remaining work.

## 5. Qt 6 consumption (Linux parameters)

- The cuts draw in the Filament/Vulkan 3D view, on the
  object-sync cadence (scene version change or 500 ms)
  — the same sync that owns the surface and wall
  entities. No Qt widget owns the cuts; Qt 6 owns only
  the surrounding UI (world view, status-bar
  diagnostics: water-prim count already includes the
  displacer prims via `lp_water_prim_draw_count` —
  displacers are normal prims, so they are counted as
  prims, not as water).
- Resizable desktop window, keyboard-first Tab/Enter/Esc,
  XDG config `~/.config/linkpoint/` — unchanged by this
  chunk; no new preference, no new settings file. There
  is no displacer toggle anywhere — the trunk has no
  such knob either; a `d` prim cuts, a non-`d` prim
  does not.
- The sculpt gate is unchanged: `planFor` returns
  NotWater for ANY sculpt, so a sculpt displacer never
  reaches the cut path at all.

## 6. Trunk vectors pinned (WaterPrimRenderTest.kt 7 new + WaterDisplacerMaterialTest.kt 5)

- `displacerCutIsWorldAabb`: box scale (2,4,1) at
  (10,20,30), `"d xr k2.5"` → REGION, wake 2.5, rect
  (9,18,11,22), z (29.5,30.5).
- `displacerCutDefaultsWakeZero`: `"d"` → BOTH, wake 0.
- `displacerCutYawRotatedBoxWidensRect`: 45° yaw →
  rect 10/20 ± 3/√2, z (29.5,30.5) — the same AABB
  widening as the water box bounds.
- `displacerCutNullWithoutBounds`: empty PrimMesh →
  null (in C: NULL local bounds → LP_INVALID_ARGUMENT).
- `cutsForLevelNeedsStraddlingZ`: rect (0,0,2,2), z
  (29.5,30.5), BOTH — level 30 → 1; 31 / 29 / 30.5 /
  29.5 → 0.
- `cutsForLevelFiltersByKind`: REGION/PRIMS/BOTH/NONE
  at level 30 — REGION want → [REGION, BOTH]; PRIMS
  want → [PRIMS, BOTH].
- `cutsForLevelLargestFirstAndCapped`: six straddling
  displacers, areas 1,4,9,16,25,36 → the four largest,
  largest first (36,25,16,9).
- `displacerUniformsDeclared`: 9 uniforms, rects as
  float4, wakes as float.
- `cutDiscardsInsideTheFootprint`: helper returns true
  inside (`sd <= 0.0`); slots 0 and 3 discard when
  inside, gated by the count.
- `cutHappensBeforeTheNormalFetch`: the displacer block
  sits above the normal branch (`uUseNormalMap`).
- `wakeRipplesBothNormals`: 1 m band, slope
  `(wake / 10.0) * 0.15 * falloff * sin(sd * 6.0 -
  time * 3.0)`, perturbs `normal` and `normalIbl`.
- `noZRangeTestInTheShader`: no `uDisplacerZ`, no
  `zMin`/`zMax` in water.mat.

## 7. Live legs L-WPD-8–L-WPD-11 (UNBLOCKED on the trunk side — wait on the base C ABI export → link real .so)

- **L-WPD-8** — a scripted displacer hull (marked `d`,
  straddling the region water level) cuts a hole in
  the region water inside its world-XY footprint; a
  prim floating above the level and one sunk below it
  cut nothing; a displacer exactly at the level
  boundary cuts nothing (strict straddle).
- **L-WPD-9** — a `d xr k5` displacer ripples the
  region-water edge within 1 m of the footprint, the
  ripple moving with time; a `d` with no `k` cuts with
  no ripple; the displacer prim's own faces stay drawn
  and it stays pickable (touch/edit/right-click).
- **L-WPD-10** — a `d p` displacer cuts a prim water
  surface at its level but NOT the region water; a
  `d r` displacer cuts the region water but NOT prim
  water; a `d` (BOTH) cuts both. Six straddling
  displacers: only the four largest cut (cap 4).
- **L-WPD-11** — a displacer that moves or leaves
  takes effect on the next sync (no stale cut); a
  sculpt displacer draws no cut (waits on the
  LlMesh→PrimMesh supply). All wait on the .so (+ Qt 6
  + the Filament 3D view + a live session with
  scripted water/displacer prims), like L-WPD-1–7.

## 8. Base follow-ups (the base sessions' work, not this repo's)

- **BF-WPD-4** — displacer cuts: TRUNK HALF DONE
  (`dedb0723`). The base-export half is still owed:
  `lp_displacer_cut_resolve` + the draw sync carrying
  the displacers to the region and prim water materials,
  so the Linux shell can link the real .so and run
  L-WPD-8–L-WPD-11.
- **BF-WPD-1** — base C ABI export for the draw half
  (unchanged): `lp_water_prim_surface_footprint` + the
  draw set.
- **BF-WPD-2** — LlMesh→PrimMesh supply (unchanged):
  until it lands, every sculpt prim is NotWater and no
  sculpt ever draws water — or cuts it.
- **BF-WPD-3** — finite-box side walls: TRUNK HALF DONE
  (`b8e4fb27`, cycle 88). The base-export half is still
  owed: `lp_water_prim_wall_geometry` + the draw sync
  carrying the `wall_*` entry fields.
- **BF-WPD-5** — reflections cubemap bind
  (`uUseEnvironmentMap` 0 → 1) and the underwater variant
  (eye below a prim's level). NOT folded in here.
- **BF-87-1** — base Water stale, no normalMap,
  DEFAULT_WATER normal scale (2,2,2) vs trunk
  (1.75,1.75,1.75) (recorded only; base sessions' work).

## 9. Traps pinned (do not "fix" them)

- The footprint is the world AABB, NOT the prim's true
  outline — a yaw-rotated box's AABB is wider than the
  box, so the cut covers a slightly larger rectangle
  than the prim. The 45°-yaw test is the proof (rect
  10/20 ± 3/√2). The walls (cycle 88) are built from
  the true corners instead — do not "fix" the cut to
  match the walls; the trunk chose the AABB for the cut
  on purpose.
- The straddle test is STRICT (`zMin < L < zMax`) —
  exactly at the top or bottom does NOT straddle. A
  displacer whose top sits exactly at the water level
  cuts nothing.
- BOTH and NONE are not valid `want` values — passing
  them to `cutsForLevel` matches nothing, by design
  (the trunk's filter has no branch for them).
- The sort is largest first and STABLE — ties keep
  input order. The cap is 4 and drops the SMALLEST,
  never the first-listed.
- Unused slots are zeroed and `uDisplacerCount` gates
  every slot — a stale slot is never read. The packing
  is set unconditionally per sync, so a moved or
  departed displacer takes effect on the next sync.
- The wake slope is 0 inside the footprint — the
  fragment is discarded there, not rippled — and 0 at
  or beyond the 1 m band. The wake is a TRUNK CHOICE
  (no viewer formula in the spec): 1 m band, 0.15 cap,
  `sin(sd*6 - time*3)`. Do not "correct" it against
  the viewer — there is nothing to correct it against.
- The shader carries NO Z range — the straddle test is
  CPU-side. Any `uDisplacerZ` / `zMin` / `zMax` in a
  water material is a bug, not an extension.
- The displacer prim's own faces stay drawn and it
  stays pickable — it is a normal prim, not water. Do
  not add it to the hidden set.
- Carry-overs from cycle 87/88, still true at
  `dedb0723`: T87-4 (indexCount is a vertex count),
  T87-5 (wave dirs rotate by the FULL world rotation,
  not yaw only — the displacer AABB corners rotate by
  the full `Quat.rotate` too), T87-2/T87-3
  (sculpt-displacer ordering/registry gaps).

## 10. Deliberately NOT declared

- No reflections-cubemap bind symbol, no
  underwater-variant symbol (follow-ups BF-WPD-5, same
  as the draw half — NOT folded in here).
- No Filament material-instance / engine symbol
  (`applyDisplacers` takes a `MaterialInstance` on the
  trunk — the renderer owns it; the shell's observable
  end is the packing from `lp_displacer_apply_slots`).
- No water.mat GLSL symbol (the shader is
  Filament-side; the C ABI carries the packed slots,
  never the source).
- No sculpt-displacer symbol (sculpt displacers wait
  on the LlMesh→PrimMesh supply like sculpt water —
  `planFor` returns NotWater for them, so they never
  reach `lp_displacer_cut_resolve`).
- No per-frame tick symbol beyond the sync (the sync IS
  the cadence — the displacers are re-selected and
  re-packed every sync).
- No Qt symbol (the cuts draw in the Filament/Vulkan 3D
  view; Qt 6 owns only the surrounding UI).
