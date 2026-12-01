# Mesh LOD parameters — Linux (mirror cycle 13)

Mirror of the LOD policy (design §6), landed in
Linkpoint-Android remote main `122e8a05` (local `040245d`,
tree `aa2d4d28`; Android sessions 234/235, COMPLETE ~22:50
CST Nov 30, 2026). Linux shell-side piece: the C ABI
contract in `include/linkpoint_base.h` (mesh LOD section),
the `tools/mesh_lod_harness.cpp` check, and this doc. The
Qt 6 / Filament mesh-LOD switch is follow-up, specified
below, not built here.

## Source of truth

- Design: `NEW-VERSION-DESIGN.md` §6, session 231
  spec-capture (browser-task:e1b3487a, pinned official
  viewer `cf58687`) + session 235 landed-port treatment.
- Android: `core/scene/MeshLod.kt` (pure resolver),
  `core/scene/AssetFetcher.kt` `MeshFetcher`
  (download-once / decode-per-LOD), `app/.../world/
  WorldRenderer.kt` (LOD in the draw signature, `meshCache`
  keyed by (asset, LOD), `meshRadius`, `lodFactor` field).
- Viewer: `LLVOVolume::calcLOD()` (`llvovolume.cpp:~1525-
  1670`), `LLVolumeLODGroup::getDetailFromTan()`
  (`indra/llmath/llvolumemgr.cpp:328`),
  `RenderVolumeLODFactor` (`settings.xml:10285-10294`,
  clamp `llappviewer.cpp:570`).

## The model

An object's mesh LOD is picked from its apparent angle:

```
tan = round(lod_factor * radius / distance * 100) / 100   // ll_round(tan, 0.01f)
tan <= 0.03 -> 0 (lowest_lod)
tan <= 0.06 -> 1 (low_lod)
tan <= 0.24 -> 2 (medium_lod)
else       -> 3 (high_lod)
```

- `lod_factor` is `RenderVolumeLODFactor`, default 1.0,
  clamped >= 0.01. **No upper clamp** — `MAX_LOD_FACTOR`
  is unpinned.
- `distance` is the camera-to-object distance in metres
  (`mDrawable->mDistanceWRTCamera` in the viewer);
  `radius` is the bounding-sphere radius in metres.
- **No hysteresis**: the same thresholds + 0.01 rounding
  apply both directions; a level change applies as soon as
  the detail changes. The viewer's only hysteresis-like
  behaviour is the 0.9/1.1 octree-bin rebinning, which is
  NOT modelled here.
- The 0.01 rounding moves the effective boundaries: tan
  0.0345 rounds to 0.03 (detail 0 holds a little past the
  raw 0.03 threshold); tan 0.0357 rounds to 0.04 (detail
  1). Rounding ties are HALF-UP — the viewer's `ll_round`
  is `floor(x + 0.5)`, half away from zero (cycle 15 settled
  this; the cycle-13/14 half-to-even `rintf` form was the
  Kotlin `round()` shape, not the viewer's). Pinned tie
  vectors (T3b, float-exact under the stub's evaluation
  order, probed): tan 0.065 -> 0.07 (detail 2, not 1), tan
  0.245 -> 0.25 (detail 3, not 2).
- The 3.0 threshold never binds — detail 3 is the else
  branch (tan > 0.24). It is named in the contract only so
  the pinned table is complete.
- Degenerate inputs are safe: distance <= 0 or NaN
  (camera inside the object) -> 3; radius <= 0 or NaN
  (subtends nothing) -> 0.

### Radius — trunk choice, carry it

`radius = 0.5 * |scale|`, the bounding sphere of the
scaled unit prim (`WorldRenderer.meshRadius`). The viewer's
radius is
`getVolume()->mLODScaleBias.scaledVec(getScale()).length()`
(`llvovolume.cpp:calcLOD`), whose `mLODScaleBias` the trunk
does not model. Avatars never reach this (they draw as
prims). Do not re-decide the 0.5 factor.

### MeshFetcher — download once, decode per LOD

One asset carries all four LOD blocks, so:

- The raw asset downloads **once per id** (one
  `GetMesh2` GET, `?mesh_id=<uuid>`, `Accept:
  application/vnd.ll.mesh`).
- `peek(id, preferredLod)` decodes the requested LOD on
  first use into a per-(id, LOD) cache; a missing LOD falls
  back via `LlMesh.decode`'s preferred-first order — a peek
  for a LOD the asset does not carry still returns a mesh.
- `request(id)` still returns the default (highest-first)
  decode job, so existing callers are unchanged.
- `failure(id)` reports a download failure **or** any
  per-LOD decode failure for that id.
- `clear()` drops both caches.

### WorldRenderer — LOD in the draw signature

- Each frame, for each mesh object: `lod =
  selectLodName(distance, meshRadius(object), lodFactor)`.
- `meshCache` is keyed by **(asset, LOD)**; the selected
  LOD is part of the draw signature, so approaching an
  object rebuilds it at a higher LOD and retreating drops
  it again — no hysteresis, viewer-faithful.
- `lodFactor` is a `WorldRenderer` field (default 1.0).
  Prefs wiring is a follow-up.
- Culling stays distance-only in this chunk:
  `MAX_DISTANCE` 192, no AABB test. Frustum culling is a
  later chunk.

## Test vectors (ported from Android MeshLodTest 8/8)

Radius 1, lodFactor 1 unless noted; tan = 1/distance.

| # | Vector | Expect |
|---|--------|--------|
| T1 | detail(1, 1); detail(4, 1); name(4, 1) | 3; 3 (tan 0.25 > 0.24); "high_lod" |
| T2 | detail(4.2, 1); (15, 1); (16, 1); (16.7, 1); (100, 1); name(100, 1) | 2; 2; 1; 1; 0; "lowest_lod" |
| T3 | detail(29, 1); (28, 1); (16, 1) | 0 (tan 0.0345 -> 0.03); 1 (tan 0.0357 -> 0.04); 1 (0.0625 -> 0.06) |
| T4 | detail(8, 1, 1); (8, 1, 2); (8, 1, 0.1) | 2; 3; 0 |
| T5 | detail(40, 10); (40, 1) | 3; 0 |
| T6 | detail(0, 1); (-5, 1); (NaN, 1); (10, 0); (10, -1); (1, 1, 0); (1, 1, -3) | 3; 3; 3; 0; 0; 0; 0 |
| T7 | lodName(0..3, -1, 99) | lowest/low/medium/high_lod; -1 -> lowest_lod; 99 -> high_lod |
| T8 | defaults | factor 1.0; thresholds {0.03, 0.06, 0.24, 3.0} |
| R1 | radius(1,0,0); (2,2,2); (0,0,0) | 0.5; 1.7320508; 0 |

Fetcher shape (Android MeshFetcherTest 4/4, real-.so leg):
default request decodes highest; per-LOD decode from the
same single download (one GET, two decodes); missing-LOD
fallback; peek-before-request is NULL; failed download
reports via `failure(id)`.

## Qt 6 consumption (specified, not built)

- Render loop, per frame per visible mesh object:
  `lod = lp_mesh_lod_select_name(distance, radius,
  lodFactor, buf, sizeof buf)`; `radius =
  lp_mesh_lod_radius(scale.x, scale.y, scale.z)`.
- Cache Filament `GpuFace` uploads keyed by (asset UUID,
  LOD name); include the LOD name in the drawn-object
  signature so a LOD change rebuilds the drawn object.
- `lodFactor` lives on the renderer object (default 1.0);
  no Preferences UI in this chunk (follow-up).
- `lp_mesh_fetcher_request(id)` every frame for visible
  meshes (cheap once started); `lp_mesh_fetcher_peek(id,
  lod)` for the upload; `lp_mesh_fetcher_failure(id, ...)`
  feeds the meshes-failed counter, not a popup.
- Keyboard-first, resizable desktop window, XDG config
  `~/.config/linkpoint/` — the standard Linux parameters;
  no LOD-specific settings file in this chunk.

## Deliberately NOT declared / NOT modelled

- No Filament/renderer symbol and no face-data upload
  accessor: the decoded mesh stays base-side; the shell's
  observable end is `lp_mesh_decoded_face_count` plus
  peek null-ness. A face-data upload path is follow-up.
- No `sDistanceFactor` / `rampDist` squared-scale / `F_PI/3`
  distance shaping (values unpinned, no trunk camera model
  yet).
- No FOV factor (`DEFAULT_FIELD_OF_VIEW / getDefaultFOV()`
  unless `IgnoreFOVZoomForLODs`).
- No HUD detail 3 (HUD volumes force detail 3 in the
  viewer).
- No rigged-volume rule (avatar distance + dynamic-box
  radius).
- No `lodFactor` Prefs wiring (follow-up).
- No frustum culling (later chunk; distance-only cull,
  `MAX_DISTANCE` 192).

## Traps (do not "fix" them)

- The 0.01 rounding moves the boundaries (T3) — detail 0
  holds past tan 0.03, detail 1 holds tan 0.0625.
- `lodFactor` clamps only at the bottom (>= 0.01); there
  is no upper clamp — do not invent one from
  `MAX_LOD_FACTOR` (unpinned).
- The 3.0 threshold never binds; detail 3 is the else
  branch.
- Radius is `0.5 * |scale|`, NOT the viewer's
  `mLODScaleBias` form.
- No hysteresis anywhere: approach rebuilds up, retreat
  drops down, immediately.
- A missing LOD is a fallback, not a failure — peek
  still returns a mesh.

## Verification

`tools/mesh_lod_harness.cpp` compiles clean
(`g++ -std=c++17 -Wall -Wextra`, zero warnings) and runs
against the stub: the pure resolver vectors T1–T8 + R1
pass (computed by the stub, same standing as
`lp_light_fade_visibility`); every stateful fetcher call
fails honestly as `base_not_linked`. See
`docs/VERIFICATION.md` (cycle-13 record).

Pending (honest, not faked): Qt 6 build (no Qt 6 on VM);
base `.so` link (no C ABI export yet); the live LOD leg
(T1–T8 + F1 + S1 against the real `.so` + local OpenSim
with a mesh object in view, checking the LOD actually
switches on approach) waits on the `.so` + the Filament
3D view.
