# C471 — Async material preload / staged renderer init (PR #295)

Target: Android PR #295 merge
`fbc7976cd05bc816a5fb1b6bd09f411a126312a3`, head
`3b31ef6e0d08d3e5273809a0c03c684da5be0313`, base
`1cf86c091fa79ee770cbce799b2a791463962d47`, 11 files +1478/-286,
read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase).

Credits cycle-435 predictive preload offload/index (texture/mesh
warming, worker overlap-drop, 2/frame warming): that warms resident
assets; PR #295 stages *material payloads* and renderer init. The
2/frame budget is shared vocabulary, not duplicated logic.

## Android contract (exact)

- Core materials (13, first frame): prim, prim_blend, prim_lit,
  prim_lit_mask, particle, particle_add, flat, terrain, sky, water,
  underwater, clouds, stars.
- Optional materials (7, staged): beacon, prim_lit_skinned,
  prim_lit_skinned_mask, prim_unlit_skinned, aurora_sky, god_rays,
  weather_precip. Disjoint from core; together all 20.
- `PreparedMaterialPayload(name, bytes?, source, elapsedMs,
  cacheFilePath?, error?)`; sources `Asset (.filamat)`,
  `Mobile Cache (.filamat)`, `Mobile Compiled (filamat-android)`,
  `Missing`, `Fallback`.
- Prepare order: bundled `.filamat` (unless preferSourceOverAsset) →
  `.mat` source (absent ⇒ Missing, elapsed 0, exact error) → disk
  cache `<name>_v1.81.0_<sha256short>.filamat` in `filamat_cache`
  (hit only if file >32 B and read nonempty, unless skipDiskCache) →
  compile (failure ⇒ Fallback `Type: message`; CancellationException
  rethrown, never swallowed). Hash input `1.81.0|<targetApi>|<source>`.
- Atomic cache write: mkdirs, delete old `<name>_v*` hashes, write
  `<file>.tmp`, rename; on rename failure direct-write + delete tmp;
  all errors swallowed (runCatching).
- Threading: core payloads + asset/cache I/O on Dispatchers.IO,
  `.mat` compilation on Dispatchers.Default, Filament
  `Material.Builder` build + attach on the main thread only.
- `buildPreparedMaterial`: empty bytes ⇒ record (source, size 0,
  elapsed, error), no build; success ⇒ record elapsed+buildMs;
  failure ⇒ Fallback record + failure callback, and a cache-sourced
  payload's cache file is deleted. `loadOrCompile` then retries
  exactly once with skipDiskCache (corrupted-cache recovery).
- Staged coordinator: [check active → preload core] → check active →
  create engine (main) → publish → per optional [check active →
  prepare → check active → attach]. Cancellation keeps
  already-attached optionals; backend switch / leaving the screen
  cancels in-flight work. Core preload only when the active backend
  is Filament; optional staging only for the Filament renderer.
- `attachOptionalMaterial`: false when destroyed, unknown name,
  already loaded, or payload builds to null. Optional fields start
  null when deferring (default: defer iff core payloads preloaded);
  destroy() nulls all seven. Skinned attach re-syncs meshes
  (forceSync=true); beacon attach upgrades the fallback; aurora /
  god-rays material instances are created lazily.
- Deferred GPU: WeatherRenderer buffers/renderable only when
  precipitation is active AND weather_precip material present;
  stereo RefractionPass pair only when stereoPreviewEnabled AND
  viewportWidth >= 2 (half-width split).
- GLES staging: compileCore = SKY, TERRAIN, PRIM_LIT, PRIM_UNLIT (4);
  deferred 9 (WATER, RIGGED_MESH, HUD, PARTICLE, SHADOW_DEPTH,
  SHADOW_RIGGED, POST_BLOOM, GOD_RAYS, WEATHER_PRECIP); total 13.
  beginFrame budget default 2, warmUpNext default 1, lazy get
  compiles on demand within budget, attempted-set memoizes failures,
  peek never compiles, maxBonesForRiggedMesh never forces the rigged
  compile (catalog ES3/ES2 default). compileAll skips attempted.

## Linux desktop translation (never Android copy)

- D-C471-1: Qt lanes replace coroutines — QThreadPool I/O lane for
  asset/cache reads, CPU lane for matc compilation, GUI thread only
  for Filament Engine/Material build and attach (Filament is not
  thread-safe). Cancellation is a generation token checked at the
  same four checkpoints; closing a window bumps the generation.
- D-C471-2: multi-window — payloads are shared read-only across
  windows; each window's Engine builds its own Materials from them.
  Optional attach is per-window; a second window never re-reads disk.
- D-C471-3: desktop-Vulkan `.filamat` only (cycle-466 freshness);
  cache under `$XDG_CACHE_HOME/linkpoint/filamat_cache`, hash input
  target `VULKAN`, labels say Desktop, never Mobile. No
  filamat-android, no noBackupFilesDir.
- D-C471-4: no new UI — staging is invisible; status-bar diagnostics
  may show source/elapsed records (existing MaterialCompileRecord
  analogue), keyboard/mouse interaction unchanged during preload.
- D-C471-5: Linux renders Filament-Vulkan, not GLES — the GLES
  staging contract is pinned as policy only; its desktop analogue is
  Vulkan pipeline/material warm-up under the same 2/frame + 1 warm-up
  budget, layered on cycle-435 warming.
- D-C471-6: deferred GPU gates carry over verbatim (weather,
  stereo refraction width>=2) as renderer policy; headless/minimized
  windows defer all optional attach until first expose.

## Verification / PENDING

Qt-free `AsyncMaterialPreload.h` + C471 C ABI + stub +
`async_material_preload_harness`. PENDING (honest, not faked): Qt6
build (absent on VM), QThreadPool/GUI-thread wiring, Filament
material build/attach, base .so link, live first-frame timing leg.
Contract-only; no Qt surface in src/ claimed.
