# Mesh/Sculpt Prim Supply — Linux Parameters (mirror cycle 104)

Mirror target: the mesh/sculpt prim supply (LlMesh→PrimMesh), landed
on Kaleaon/Linkpoint-Android remote main `3b0b7c70` (parent `1e778827`,
committed 2026-12-03T14:15:41Z = 08:15:41 CST; 4 files +200/-34).
Source pinned from the trunk files at that commit (read via
raw.githubusercontent.com this cycle; the unauthenticated GitHub API
rate-limited after the commit-message verification, so the files were
fetched raw — saved in goal
`hidden_files/scratch-c104/`).

## 1. What the supply does

Sculpt-map and mesh prims stop returning NotWater. The app resolves
the prim's asset through `cpuFacesForPick` (MeshFetcher/SculptFetcher,
already cached, request-once) and hands `planFor` the triangulated
mesh, so the per-face surface test works per triangle — one LlMesh
submesh face, and a sculpt map's single grid face even more so, spans
the whole shape. While the asset is still downloading the prim is
planned on a later sync. `planFor`'s sculpt guard is gone; only the
finite-box rule stays parametric (a mesh/sculpt prim's default params
would false-positive). Sculpt/mesh displacers resolve through the same
supply (bounds-based). Trunk tests: WaterPrimRenderTest 39/39 (6 new,
2 removed). Unverified until a device/CI run proves it.

## 2. The C ABI surface (all in `include/linkpoint_base.h`, MESH/SCULPT SUPPLY section)

Pure verbs (the stub computes them for real — see §6):

- `LpMeshFace` — one face of a prim's local-frame mesh, concrete form:
  `face_index`, `vertex_count`, `positions` / `normals` (3 per vertex),
  `uvs` (2 per vertex), `index_count`, `indices`. Empty indices mean
  identity (0..vertex_count-1), as everywhere in the trunk. No skin
  fields exist: `triangulated()` drops skin data, and the C ABI never
  transports it.
- `LpPrimTriangle` — one triangulated triangle: `triangle_id` (fresh
  sequential id, output order) + 9 positions + 9 normals + 6 uvs.
- `lp_prim_mesh_face_triangle_count(face)` — triangles one face yields.
- `lp_prim_mesh_triangulate_face(face, first_id, out, capacity, &count)`
  — one face, ids from `first_id`. Capacity too small is
  `LP_INVALID_ARGUMENT` with `*count` set to the needed size and
  nothing written (size the buffer first).
- `lp_prim_mesh_triangulate(faces, face_count, out, capacity, &count)`
  — whole mesh, ids sequential across faces.
- `lp_prim_mesh_bounds(triangles, count, bounds[6])` — `PrimMesh.bounds()`
  over triangulated triangles; no triangles is `LP_INVALID_ARGUMENT`
  (bounds undefined, like `bounds()` returning null).
- `lp_prim_mesh_supply_kind(has_sculpt, sculpt_type)` — PARAMETRIC /
  MESH (type 5 only) / SCULPT (any other sculpt type).
- `lp_water_prim_supply_decision(has_sculpt, sculpt_type, asset_ready)`
  — the syncWaterPrims branch: PENDING while the asset downloads
  (plan on a later sync, never NotWater), MESH / SCULPT once arrived.
- `lp_water_prim_is_finite_box_for_supply(has_sculpt, params, quat)` —
  the finite-box rule stays parametric: sculpt prims are never finite
  boxes, whatever their params say.
- `LP_SCULPT_TYPE_SCULPT` (1), `LP_SCULPT_TYPE_MESH` (5).

Session verb (fails honestly as `LP_NOT_LINKED` until the base exports
the ABI):

- `lp_water_prim_supply_mesh(asset_id, sculpt_type, distance, &out)` —
  `cpuFacesForPick` for the water supply: resolve a mesh/sculpt prim's
  asset to its local-frame faces through the base's cached request-once
  fetchers. On the real implementation a NULL `*out` with `LP_OK` means
  "asset still downloading — plan this prim on a later sync".

Updated in this cycle (KDoc only, no signature change):

- `lp_water_prim_plan_for` — the sculpt guard is gone; `mesh` is
  `PrimVolume.build` for parametric prims and the triangulated supply
  for mesh/sculpt prims; the asset-not-arrived case is planned on a
  later sync by the caller. Decision order is now: displacer first,
  then empty surface → NotWater, else Water.
- `LpWaterPrimPlan` — NOT_WATER is now "unmarked, or no surface faces".
- `LpWaterPrimMesh` — the supply has landed in contract; the type stays
  opaque (the shell receives the mesh, never constructs one).
- The cycle-85 "no LlMesh→PrimMesh conversion symbol" bullet and the
  cycle-89 "no sculpt-displacer symbol" bullet are struck (UPDATE
  cycle 104 notes in place).

## 3. The supply, piece by piece (trunk, WorldRenderer.kt :591-613, :917-928)

- `cpuFacesForPick(o, distance)` — thread-safe CPU triangle faces for
  exact ray-picking; the water supply reuses the pick path, no second
  fetch. Non-avatar, pcode PRIM only, else null. Sculpt, non-MESH kind:
  cache key `"assetId:type"` (64-entry LRU); a hit returns at once; else
  `sculpts.request(assetId)` — false means already in flight, return
  null; `sculpts.peek(assetId)` — null means still downloading, return
  null; `Sculpt.build(image, type)` — the sculpt map's SINGLE grid face
  — cached, returned. Sculpt, MESH kind: LOD by
  `MeshLod.selectLodName(distance, meshRadius(o), lodFactor)`;
  `meshes.request(assetId)` (fire-and-forget);
  `meshes.peek(assetId, lod)?.faces` — null while downloading.
  Parametric (no sculpt): `WorldPicker.primFaces(o.params)`.
- `syncWaterPrims` — `mesh = sculpt != null ?
  PrimMesh(cpuFacesForPick(o, eye-distance) ?: continue).triangulated()
  : PrimVolume.build(o.params)`. Displacers take `displacerCut(o,
  settings, mesh, ...)` with the SAME triangulated mesh — the cut is
  bounds-based. Attachments never carry a marker; child prims resolve
  their world transform through the linkset chain.

## 4. `PrimMesh.triangulated()` (PrimVolume.kt +52)

One `MeshFace` per triangle, each with a fresh sequential `faceIndex`
and indices (0, 1, 2). The triangle is the unit whose normal points up
or not (water-prims-format.md §4). The sequential indices are triangle
ids, NOT the source SL face numbers — `WaterPrimRender` treats them as
the surface units, and nothing downstream reads them as SL faces
(face-0 colour comes from the `TextureEntry`, hiding is by localId).
Skin joints/weights are dropped: a water plan is computed on the bind
pose, and rigged water is out of scope. Triangles with an out-of-range
index are dropped (the decoders already filter, this is defence in
depth); degenerate (zero-area) triangles are kept — they contribute no
area to a footprint and their vertices are real mesh vertices. Empty
indices mean identity; a trailing 1–2 indices (an incomplete triple)
are dropped by the `while (i + 2 < idx.size)` loop.

## 5. The six trunk tests (WaterPrimRenderTest.kt at 3b0b7c70)

`boxObj`: scale (2,4,1) at (10,20,30), identity rotation, `PrimParams()`
defaults. The two removed tests are `sculptPrimIsNotWater` and
`meshPrimIsNotWater` (the pre-supply behaviour).

- `triangulatedSplitsOneFaceIntoTriangles` — the trunk's
  `singleFaceBoxMesh` (all `PrimVolume.build` faces merged into ONE
  `MeshFace(0)`) triangulates to one face per source triangle, ids
  0..expected-1 sequential, each vertexCount 3, indices (0,1,2),
  bounds equal to the source bounds.
- `triangulatedDropsOutOfRangeTriangles` — one `MeshFace`, 3 vertices,
  indices (0,1,7, 0,1,2) → exactly 1 triangle.
- `sculptPrimIsWaterFromTriangulatedMesh` — sculpt type 1,
  `singleFaceBoxMesh().triangulated()` → Water; surfaceFaceIndices.size
  == topTriangles (face 0's indices/3); waterLevel 30.5; isFiniteBox
  false; boxBounds null; footprint indexCount == topTriangles * 3.
- `meshPrimIsWaterNotFiniteBox` — sculpt type 5, the parametric box's
  faces triangulated → Water; waterLevel 30.5; isFiniteBox false;
  boxBounds null.
- `sculptPrimWithNoSurfaceIsNotWater` — a single vertical quad (normals
  (0,-1,0), indices (0,1,2, 0,2,3)), triangulated → NotWater.
- `sculptDisplacerCutFromTriangulatedMesh` — sculpt type 5, description
  "d xp k2", triangulated parametric box → cut rect (9,18,11,22), zMin
  29.5, zMax 30.5, cut PRIMS, wakeStrength 2.

The trunk's `topTriangles` is face 0 of `PrimVolume.build(PrimParams())`
— its exact count depends on the build detail and is NOT pinned here.
The Linux harness pins the same INVARIANTS with its own fixture whose
counts are known (single-face unit box: top quad = 2 triangles, whole
box = 12; see the harness header).

## 6. Qt 6 consumption (Linux parameters)

- The supply is base-side: the Qt 6 shell never builds a mesh, never
  decodes an asset, never re-requests per sync. Its observable end is
  the draw set the base hands it through the existing water-prims
  sections (cycle 85 decision, cycle 87 draw, cycle 88 walls, cycle 89
  displacers) — the supply changes WHAT mesh `planFor` sees, not how
  the shell draws it.
- While a mesh/sculpt water prim's asset downloads, the prim simply has
  no water entry yet this sync: the shell must NOT draw a stale entry
  and must NOT mark the prim non-water. The entry appears on a later
  sync — no user-visible state change, no placeholder.
- The finite-box walls (cycle 88) never appear for a mesh/sculpt prim:
  `isFiniteBox` is false for them by construction. A sculpt water prim
  is surface-only.
- Keyboard-first Tab/Enter/Esc, resizable window, XDG config
  (`~/.config/linkpoint/`) — unchanged; no new preference, no new UI
  for the supply.

## 7. Traps (do not "fix" them)

- The triangulated ids are triangle ids, NOT SL face numbers. Nothing
  downstream may read them as SL faces.
- The finite-box rule is parametric-only by an explicit `sculpt == null`
  gate, not by params: a mesh/sculpt prim's params are defaults and
  would false-positive as an untortured box.
- While the asset downloads the prim is SKIPPED for this sync
  (`?: continue`), not planned as NotWater.
- The fetchers request each asset ONCE. The shell never re-requests per
  sync.
- Skin data is DROPPED by `triangulated()`: a water plan is computed on
  the bind pose. Rigged water is out of scope.
- Degenerate (zero-area) triangles are KEPT: dropping them would change
  the triangle ids.
- The sculpt cache key is `"assetId:type"`, not the asset id alone.
- MESH kind takes an LOD (by distance); the sculpt-map kind does NOT —
  `Sculpt.build` has no LOD.
- `planFor`'s surface test is per FACE (mean normal) — the triangulated
  mesh makes each face ONE triangle, which is what makes the test
  per-triangle. A non-triangulated mesh handed to `planFor` would test
  whole submesh faces again: the caller must ALWAYS triangulate a
  fetched mesh before `planFor`.

## 8. Verification

`tools/mesh_sculpt_supply_harness.cpp` (71 checks, all `[ok]`, zero
warnings, g++ -std=c++17 -Wall -Wextra): S1 constants 3, S2 counts 7,
S3 triangulate-face 16, S4 whole-mesh + bounds 8, S5 kind/decision 9,
S6 finite-box gate 8, S7 sculpt-water model 5, S8 no-surface model 2,
S9 sculpt-displacer model 5, S10 session verb 3. The S7/S8 plan vectors
are harness-local models of `planFor`'s surface test (mean normal per
triangle, inverse-transpose scaled, z > 0.5), level rule (world z of the
top of the surface triangles), and footprint count — `planFor` itself
is a session verb and fails honestly as `LP_NOT_LINKED`. The S9 cut
goes through the existing pure `lp_displacer_cut_from_bounds`, fed with
the triangulated mesh's bounds. Full-suite re-run totals are in
`docs/VERIFICATION.md` (cycle-104 record).

## 9. Honest limits / pending

- Qt 6 build: no Qt 6 on this VM — label pending, do not attempt an
  install.
- Base `.so` link: the base has NO exported C ABI yet (no `@CName`
  exports, no `.so`). The header REMAINS a target contract — label it
  so, never claim a live link.
- Live legs L-WPD-1–L-WPD-37 wait on the `.so` (+ Qt 6 + the Filament 3D
  view + a live session with scripted water prims). The sculpt-water
  live leg (a sculpt-map water prim + a mesh water prim vs the local
  OpenSim, asset download → later-sync plan → Water with level 30.5
  and no finite-box walls) is defined by the trunk tests in §5.
- Base follow-ups BF-WPD-1..BF-WPD-8 / BF-87-1 / BF-91-1 / BF-91-2 are
  the base sessions' work. Base-seed untouched this cycle (U-67 in
  flight there; Session 2 flag stands). No WORK-QUEUE claim.
- Disk: 53 GB free — BELOW the 55 GB floor throughout (no downloads
  anywhere until headroom returns or Joe calls it).
