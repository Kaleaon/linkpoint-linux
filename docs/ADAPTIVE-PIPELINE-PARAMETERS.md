# Adaptive-optimization pipeline — Linux parameters

Cycle 185 (2026-12-05). Mirrors the pipeline remainder of Android
trunk commit `c6c98df0` ("feat(graphics): add atmospheric aurora
and god rays"). Cycle 181 already mirrored the aurora/god-rays half
of the same commit; this document covers ONLY the pipeline
remainder: `SpatialOctree`, `AdaptiveFrameGovernor`,
`BackgroundFramePrepWorker`, `PriorityTextureLoadQueue`,
`SharedRenderResourcePool`, `SharedTextureStreamer`,
`SharedSceneCuller`, plus the supporting `SceneStore` index,
`FrustumCuller` AABB test, `TextureData` / `TextureEviction` /
`J2kHeader` helpers, `CapabilityAssetCache` / `AssetFetcher` /
`AvatarRig` priority rules, and the `LocalLightBudgeter`.

The contract is in `include/linkpoint_base.h` (the "Adaptive
optimization pipeline" section) and is computed for real in
`tools/linkpoint_base_stub.cpp`. `tools/pipeline_harness.cpp`
reproduces the trunk test goldens (250 checks, all passing).
This is a contract-only landing: there is no base `.so` yet, so
session verbs fail honestly as `LP_NOT_LINKED` and nothing here
is a live renderer.

## What is NOT in this cycle (read before extending)

- **ViewerSession.kt +125 is NOT an adaptive-FPS feed.** The
  brief for this cycle described it that way; the commit object
  says otherwise. It is teleport presentation + hover height:
  `startTeleportSession` gains `TeleportPresentationMode`
  (`BANNER_REMOTE` dismisses after 180 ms, `SILENT_LOCAL` after
  0 ms); the same-region fast path uses `isSameRegionDestination`
  + `teleportLocal` (clamping x/y to 0..256, z to 0..4096); and
  `setLocalHoverHeight` clamps z to [-0.50, +0.50] m and maps onto
  `VisualParams.IDX_HOVER` as `round((clamped + 0.5) * 255)`. That
  work is QUEUED with the TeleportModalSheet rework (cycle 181)
  and is NOT declared here. The adaptive-FPS feed is the
  renderers' per-frame `recordFrameTimeNanos` call, which reaches
  the contract as `lp_frame_governor_record`.
- **No GLES twin.** Linux is Filament on Vulkan only, so the
  trunk's GLES side is recorded, not mirrored: `RetainedGlesDrawCache`,
  `GlesDrawListPlanner`, the `GlesShaderCatalog` FrameUniforms /
  BoneUniforms UBO blocks, VAO support, and the
  `GlesGeometryCache` / `WorldRenderer` / `TextureCache` /
  `EnvironmentPasses` wiring. The pipeline test's GLES draw-cache
  and shader-wiring checks are recorded in the header, not
  declared. (The pool still tracks GLES packed-slab *bytes* —
  `lp_render_pool_attach_gles_packed` — because the pool is
  cross-backend bookkeeping; no GLES draw path is declared.)
- **No 7c1b7849 delta.** The `transformedLength` fix queued
  separately is NOT ported here. The rule it records, for the
  record: `lp_aurora_transform_normal` (cycle 184, already in the
  header) is the inverse-transpose normal via cofactor columns
  with a 1e-5 zero-length guard and a (0, 0, 1) fallback, and NO
  determinant-sign factor — unlike PR #21's
  `lp_normal_transform_inverse_transpose`, which carries the sign
  and refuses singular matrices at 1e-12.
- **LocalLightBudgeter already existed.** `c6c98df0` relocates it
  into `SharedSceneCuller.kt`; the Linux contract already had it
  from cycle 178 (PR #21) as `lp_local_lights_select_top` (plural)
  with `LpLocalLightCandidate` (`pos`, not `position`) and the
  `LP_LOCAL_LIGHT_MAX_FILAMENT` / `MAX_GLES` / `MIN_RADIUS` /
  `MIN_INTENSITY` defines. Nothing was re-declared here; the
  harness exercises the existing functions.
- **No `LpSceneStore` handle.** The store is base-side; the shell
  observes it via the octree + `lp_scene_culler_collect`. No
  `MeshFetcher` / `CapabilityAssetCache` / `AvatarRig` /
  `TextureFetcher` symbols either (base-internal; priority reaches
  the shell as tier ints). No `RenderDebugFilter` symbol (content
  filtering is shell-side until the base exports it);
  `is_mouselook` is carried but unused by the stub's structural
  pass. No login / animesh / E-1 / Radar contract changes.

## Linux parameters

### Desktop window

The pipeline is window-size driven, not fixed-form-factor. The
governor's target FPS is a shell policy, not a contract constant:
the contract coerces it to 24..144 (`lp_frame_governor_record`
takes `target_fps` per call). Suggested Linux defaults: 60 FPS
windowed, 120 FPS when the window is fullscreen on a high-refresh
display, 30 FPS when the window is occluded / minimized (the
shell lowers the target; the governor itself only follows the
number it is given). Resize events re-run the frustum build from
the new aspect ratio; the harness builds planes from
eye/center/fovY/aspect/near/far, and the shell must do the same —
the contract takes pre-built planes (24 floats), never an aspect.

### Keyboard-first

No touch input exists on this platform. The prep worker's
`is_mouselook` flag is the only input-mode signal the pipeline
carries, and it only affects the (shell-side) debug filter, not
the cull. Camera moves are keyboard / mouse driven; the prep
worker's freshness rule (camera within 1.5 m, same scene version
/ draw distance / mouselook / isolated / self id) is tuned for
that: a 1.5 m tolerance absorbs mouse-look jitter without
re-preparing every frame, and a 2 m move invalidates.

### XDG config

The pipeline's tunable knobs live in the shell's XDG config, not
in the contract:

- `vram_budget_mb` — drives `lp_render_pool_update_vram_budget`
  (clamped 64..1024; texture cap = clamp(mb/2, 32, 256) MiB,
  geometry cap = clamp(mb/3, 32, 192) MiB). Default 256 MB on a
  desktop with a discrete GPU; 128 MB is a reasonable floor for
  integrated graphics.
- `target_fps` — see "Desktop window" above.
- `draw_distance_m` — the culler / octree query radius; the
  trunk test uses 64 m, the octree test 45 m.
- `governor_step_down` / `governor_step_up` — the hysteresis
  frame counts (trunk test: 4 down / 6 up; production defaults
  10 down / 45 up; pass 0 to `lp_frame_governor_init` for the
  defaults).

None of these are read by the contract itself; the shell passes
them in per call.

### Filament / Vulkan consumption

- The pool is cross-backend bookkeeping: it persists across
  render-backend swaps so a backend toggle rebuilds the scene
  from RAM without re-decoding. On Linux there is one backend
  (Filament/Vulkan), so the practical value is the byte budgets,
  the LRU eviction, and the top-down level-0 slabs
  (`lp_render_pool_attach_top_down`) that Filament reuses across
  swaps without re-allocating or row-flipping.
- The streamer has NO fetcher in the stub: a pumped track stays
  `LP_STREAM_STREAMING` and the completion counters stay 0. In
  the real base, decode completion arrives from the base's
  `TextureFetcher`; the shell must never mistake a stub
  `STREAMING` track for a decoded texture.
- The prep worker prepares SYNCHRONOUSLY on `schedule()` in the
  stub (no thread exists there). In the real base it runs on its
  own daemon thread ("linkpoint-frame-prep") and `schedule()`
  drops duplicate work while busy; the busy-drop rule is
  recorded, not verified, by the harness.
- Packed slabs are tracked by byte totals only; the slabs
  themselves are owned by the backend upload path. The caller
  folds the per-face packed overhead into the totals it passes
  (GLES 96 bytes/face, Filament 112 bytes/face).
- Geometry keys: `{kind, asset_id[37], lod[16], mirror_mask,
  sculpt_type, max_bone_index, prim_params_hash}`. The prim hash
  is the shell's stable hash (FNV-1a over the packed PrimParams);
  a collision is a shell bug, not pool behaviour.
- Texture ids are UUID strings (`char[37]`), matching the
  existing header convention.

## Pinned numbers (trunk, exact)

- **Octree:** region box X/Y -128..384, Z -64..4096; `MAX_DEPTH`
  6; `MAX_NODE_ENTRIES` 16; `MIN_NODE_SPAN` 4 m; `MIN_RADIUS`
  0.25 m; `EPSILON` 0.05 m; default near-guard 64 (8 m²).
  Entries live in the deepest octant fully enclosing their
  sphere; out-of-region entries go to the overflow bucket;
  straddling entries stay in the parent; `totalCount` counts the
  subtree. A large mesh whose centre is past draw distance is
  still returned when its radius reaches inside
  (reach = maxDistance + radius).
- **Governor:** EMA alpha 0.14; pressure ratio 1.08; relax ratio
  0.78; step-down 10 frames, step-up 45 (defaults); samples
  outside 1 ns..250 ms are ignored for the EMA; target FPS
  coerced 24..144; EMA starts 16.0 ms. Tier table — FULL:
  4,000,000 ns upload, 8 uploads, 4 preloads, 4 MiB, 28 creates,
  LOD 1.00, 1536 particles, divisor 1, discard boost 0, RGB565
  off, preloads on. BALANCED: 1,800,000 ns, 4, 2, 2 MiB, 14, LOD
  0.84, 768, div 2, boost 1, RGB565 off, preloads on. CONSERVE:
  900,000 ns, 2, 0, 1 MiB, 8, LOD 0.68, 384, div 3, boost 2,
  RGB565 on, preloads off. Battery Saver forces CONSERVE at once
  and zeroes both counters. In-between frames decay both counters
  by 1 (floor 0).
- **Queue tiers:** 0 self avatar, 1 other avatar/HUD, 2 world
  near, 3 world distant, 4 preview mip. Dedupe: keep the existing
  entry when its tier <= new tier AND distance <= 1.15x new
  distance AND target >= new target; else merge to min tier, NEW
  distance, max target, high-priority OR, new generation. Stale
  generations are skipped on drain; `poll` returns 0 (without
  removing) when the minimum tier exceeds `max_tier`.
- **Streamer:** `DEFAULT_MAX_DISPATCHES` 16;
  `DEFAULT_MAX_CONCURRENT_PREFETCH_ACTIVE` 6 (a prefetch pauses
  while 6 are active — re-enqueued, pump breaks). States
  QUEUED / STREAMING / POOLED_PREVIEW / POOLED_FULL / FAILED.
  Prefetch never duplicates pooled / tracked / fetcher-known ids.
  The top-down level-0 slab is a row-flipped RGBA8 buffer. Drain
  ready-for-GPU in (tier, distSq) order, capped by `max_tier`
  (visible <= 3 first; prefetch tier 4 stays queued).
- **Pool:** budgets default 128 MiB textures / 96 MiB geometry,
  minimum 1024 B; texture bytes = 128 + sum of level sizes;
  geometry bytes = 64 + per face (64 + 4 x (positions + normals +
  uvs + indices + skinJoints + skinWeights)); packed GLES
  overhead 96, Filament 112; staging pool 4 KiB / 4 MiB / 12 MiB;
  scratch pool 4 KiB / 2 MiB / 8 MiB. Full-res entries are never
  downgraded to preview; an oversize entry is returned but NOT
  stored; eviction is LRU with the just-put entry protected;
  gentle trim drops top-down slabs first then evicts to half
  budget; aggressive trim empties everything. `peek` refreshes
  LRU order (the trunk's access-order `get`) but not hit/miss
  stats; `get` counts a hit.
- **TextureFetcher:** `MIN_PRELOAD_MIP_DIM` 32,
  `DEFAULT_PRELOAD_MIP_DIM` 64, `AVATAR_PRELOAD_MIP_DIM` 128.
- **Culler:** `NEAR_GUARD_DIST_SQ` 64, `AVATAR_FRUSTUM_RADIUS`
  2.5 m, `PRIORITY_AVATAR_RANGE` 32 m (tier 0 self, tier 1 other
  avatar/attachment within 32 m, else 2); sync intervals 120 ms
  streaming / 500 ms idle; HUD attachment points 31..38
  (`CENTER_2` 31, `TOP_RIGHT` 32, `TOP` 33, `TOP_LEFT` 34,
  `CENTER` 35, `BOTTOM_LEFT` 36, `BOTTOM` 37, `BOTTOM_RIGHT` 38);
  octree/world radius = max(0.5 * |scale|, 1.0); avatars and
  attachments are NOT in the octree. Prep-worker freshness:
  camera within 1.5 m (2.25 m²), same scene version / draw
  distance / mouselook / filter / self id.
- **Light budgeter:** gates radius > 0.05, intensity > 0.001;
  reach (maxRange + radius)²; score =
  max(0, distSq - 0.5 * r²) / max(intensity, 0.1), lower wins;
  order by score then id; caps Filament 24 / GLES 8.
- **Texture helpers:** `expectedGpuMipLevels` =
  floor(log2(max(w, h))) + 1, min 1; `gpuBytes`: levels > 1 or
  1x1 -> sum of level sizes, else the hardware pyramid w*h*4
  halving to 1x1; `packRgb565`: r >> 3, g >> 2, b >> 3,
  (r << 11) | (g << 5) | b, little-endian;
  `recommendedTargetDimension`: avatar/attachment <= 28 m -> max;
  else angular = radius / max(dist, 1); shift 0 if dist <= 14 or
  angular >= 0.30, 1 if dist <= 38 or angular >= 0.10, 2 if
  dist <= 85 or angular >= 0.04, else 3; +discardBoost (clamped
  0..2) when dist > 16; result (max >> shift) clamped to
  [32, max]; radius clamped >= 0.25; maxDimension clamped >= 32.
  Correction to the cycle notes: the trunk test asserts only that
  the far case (100 m, r 1, 512, boost 2) is `<= 64`; the exact
  value is 32 (512 >> 5 = 16, floored to the 32 px preload
  minimum) — not 16 as an earlier reading of the test had it.
- **FrustumCuller.intersectsAabb:** positive p-vertex test
  against all 6 planes (inside when n.p + d >= 0).
- **SceneStore index:** O(1) `findByFullId`; typed buckets
  avatars / lightObjects / particleObjects / animeshObjects
  (animesh = non-attachment MESH sculpts with isAnimesh);
  `wornHudCandidates` (direct HUD roots); `bodyAttachmentsOf`
  (roots + linked children, linkset subtree depth cap 8);
  `updateObjectLocal` strips a light from its bucket when
  cleared; `setAvatarHoverHeight` clamps ±0.50 m and bumps the
  version.
- **MeshFetcher:** maxConcurrent 4 -> 6; `request` gains
  `preferredLod` + `highPriority`; `peekNonBlocking` returns a
  decoded LOD or kicks an async decode when raw bytes landed;
  `CapabilityAssetCache` priority gate semaphore maxConcurrent/2
  (min 2). **AvatarRig MeshSkinner:** alias BACK -> UPPER_BACK;
  affine row-3 enforcement (0, 0, 0, 1); unit-scale inference
  (median mean-row-norm of standard skeleton joints — 1.0 m /
  0.01 cm / 0.0254 in, collision-volume fallback);
  collision-volume inverse-bind row norms above 1.5x reference
  scale (or above 1.5 with combined-bind fallback when no
  reference scale) post-multiply the joint by
  diag(jointDef.scale).

## Known trunk asymmetry (recorded, not hidden)

The indexed culler path counts attachments before the JellyDoll
skip and counts a frustum-culled avatar's whole attachment set
as culled; the flat path counts attachments only past the
JellyDoll / culled-owner gates and counts each culled-owner
attachment singly. The indexed path admits large prims whose
centre is past draw distance when their radius reaches inside;
the flat path drops them on distance alone. The two paths agree
on candidates, avatars and attachments when no owner is
JellyDolled and no avatar is culled — that is the trunk's own
flat-vs-indexed test, and the harness asserts both the agreement
and the per-path asymmetry counts.

## Harness goldens (trunk tests, reproduced)

- Governor (stepDown 4, stepUp 6): 8x28 ms -> BALANCED; +10x28 ms
  -> CONSERVE; 16x8 ms -> BALANCED; +20x8 ms -> FULL; battery
  saver -> immediate CONSERVE.
- Queue: enqueue far(3, 900, 128), near(2, 25, 512), otherAv(1,
  64, 512), self(0, 4, 512), then far promoted to (2, 9, 512);
  pendingCount 4; drain 3 -> [self, otherAv, far]; poll last =
  near; pendingCount 0.
- Octree: insert 1 (128, 128, 25, r 1.5), 2 (128, 150, 25), 3
  (128, 80, 25), 4 (128, 240, 25), 5 (5000, 5000, 5000, r 2,
  overflow), 6 (128, 95, 25); size 6; query cam (128, 120, 25),
  maxDist 45, frustum (eye 128, 120, 25; center 128, 150, 25;
  fovY 60°, aspect 1.5, near 0.1, far 45) -> 1, 2 in; 3, 4, 5, 6
  out; culled >= 2. Move 4 to (128, 132, 25) -> in; move 5 to
  (128, 135, 25) -> in; remove 5 -> size 5, out of query.
- Pool: 16x16 RGBA = 1024 + 128 = 1152 B/entry; budget 2500:
  A+B = 2304, +C -> evict LRU B after touching A (A+C = 2304 <=
  2500); gentle trim -> <= 1250 B, 1 texture; aggressive trim ->
  0. Sample triangle face counts positions 9, normals 9, uvs 6,
  indices 3, skinJoints 12, skinWeights 12 -> geometry bytes
  64 + 268 = 332 for one face.
- J2K: (18 m, r 0.8, 512, boost 2, avatar) -> 512; (8, 1, 512,
  0, false) -> 512; (30, 1, 512, 0, false) -> 256; (100, 1, 512,
  2, false) -> 32 (trunk asserts <= 64; see the correction above).
- RGB565: red 0xF800, green 0x07E0, blue 0x001F, white 0xFFFF;
  4x4 single-level -> 3 mip levels, gpuBytes 84.
- Culler scenario (flat vs indexed must agree): self avatar 10
  at (128, 128, 25); HUD 11 (point 35, parent 10) skipped; shirt
  12 (point 5 Chest, parent 10) attachment; nearPrim 20 at
  (128, 136, 25) visible; behindPrim 21 at (128, 90, 25) culled;
  cam (128, 120, 25), draw 64, frustum fovY 60° / aspect 1.5 /
  near 0.1 / far 64 -> candidates [10, 12, 20].
- Streamer (trunk test, async via real fetcher — stub-adapted):
  prefetch first, self avatar wins first dispatch (pump
  maxDispatches 1 -> STREAMING self); prefetch is preview mip;
  drain visible tiers first (self, worldNear), prefetch stays;
  trunk asserts asyncStreamsCompleted >= 2 and
  asyncPrefetchesCompleted == 1 — the stub asserts dispatch
  order/counts and tier caps instead; completion counters stay 0
  (no fetcher).
- VRAM budget: 256 MB -> tex 128 MiB, geom 85 MiB; 64 MB -> tex
  32, geom 32; 1024 -> tex 256, geom 192.

## Verification

`tools/pipeline_harness.cpp`, 250 checks, all passing
(`g++ -std=c++17 -Wall -Wextra`, zero warnings). Full-suite
re-run: see `docs/VERIFICATION.md` (cycle 185).

Pending (not this cycle): Qt 6 shell build (Qt 6 is not on this
VM), the real base `.so` link (contract-only until it exists),
live legs against a running grid (OpenSim on
`http://127.0.0.1:9000/` answers; no live-socket tests here).
