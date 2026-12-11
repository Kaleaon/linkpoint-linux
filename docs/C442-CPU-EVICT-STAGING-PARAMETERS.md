# C442 — Evict uploaded CPU copies + stage flips (PR60)

Target: Android PR60 merge `0cb897023a3392d11f330dcbca6a900cabd64475`
(parents cd40b9cb + f3e0a05f, 12 files +807/-156), read exact via PAT.
Linux: no Qt/Filament renderer surface in `src/` — pure C ABI contract
for the future Qt6 + Filament/Vulkan shell, contract-only labelled.
Not re-mirrored: c427 (e258-B), c435 (PR77), c439 (PR58). Base untouched.

## Decisions
- D-C442-1: no Qt/Filament/Vulkan/GLES verb declared. GLES half is
  intent only: scratch-slab geometry staging + consume-after-upload,
  re-expressed for Filament/Vulkan, never copied GL calls.
- D-C442-2 DEFECT FLAGGED, NOT COPIED: at 0cb89702 `GpuTextures.upload()`
  calls `t.setImage(engine,0,descriptor)` then
  `t.uploadImage(engine,0,buf,...)` where `buf` no longer exists
  (unresolved reference). Linux contract: ONE upload, via descriptor.
- D-C442-3: preview mips are not consumed on upload (callers gate
  `!isPreviewMip` in both GpuTextures and GlesTextureCache); full-res are.
- D-C442-4: ready-queue eviction excludes the just-enqueued id, so a
  single oversize entry leaves `readyForGpuBytes > cap`. Dispatch gate
  is `ready >= cap` (raw cap), enqueue cap floored at MIN_POOL_BYTES.
- D-C442-5: `consumeGeometryAfterGpuUpload(keepCpu=true)` returns true
  whether the entry survives or is removed for exceeding the rigged cap
  `min(maxGeometry, maxRigged)`; pinned/absent return false.
- D-C442-6: `prepareTopDownSlab`/`wantTopDown` are now no-ops; no
  permanent `filamentTopDownLevel0` slab is retained. `SharedTextureEntry
  .totalBytes == dataBytes` (128 + sum of level sizes).

## Exact constants
MIN_POOL_BYTES 1024; texture pool 128 MiB; geometry pool 96 MiB;
rigged geometry pool 24 MiB (new); ready-for-GPU cap 32 MiB (new,
`maxReadyForGpuBytes` volatile, test-settable); textureStagingPool
min slab 4 KiB / max retained slab 4 MiB / max total 12 MiB (same for
GpuTextures' private fallback pool); geometryScratchPool 4 KiB / 2 MiB /
8 MiB; texture overhead 128 B; geometry estimate 64 + per-face
64 + 4*(positions+normals+uvs+indices+skinJoints+skinWeights counts);
STATIC_STRIDE 32, RIGGED_STRIDE 64; uint indices iff ES3 && verts>65535;
tiers self 0 / other+HUD 1 / near 2 / distant 3 / preview 4;
DEFAULT_MAX_DISPATCHES 16, prefetch active 6; uploads/frame 8,
preload 4, bytes/frame 4 MiB.

## Behaviour
- Backend-swap pin: AtomicInteger depth; begin +1, end floors at 0.
  While pinned: consume/evictUnpinned return false, and every
  put/attach call site stores; unpinned, call sites skip storing.
- consumeAfterGpuUpload: remove + subtract bytes (clamp 0), then
  `textureStreamer.onTextureConsumed` even if absent (queue remove +
  untrack bytes + track remove iff not active). evictUnpinnedTexture:
  same removal, no streamer notify.
- putTexture: full-res never downgraded by preview; oversize candidate
  returned unstored (cache not wiped).
- Ready queue: byte-tracked per id (replace on re-enqueue); while over
  cap evict lowest priority (highest tier, farthest distanceSq, oldest
  generation — Request compareTo order) excluding new id; victims leave
  the pool via evictUnpinnedTexture (pin blocks pool eviction, queue
  entry still drops) and tracks drop iff not active. Poll untracks;
  requeue re-derives bytes from pooled entry (0 if absent); clear zeroes.
  Stats gain readyForGpuBytes in streamer + pool stats.
- Streamer no longer pre-builds top-down slabs off-thread
  (scheduleTopDownPreparation deleted); flips happen at upload from a
  borrowed staging slab: acquire(level0 size), flip rows iff
  height>1 && size == width*4*height, else copy as-is.
- Descriptor: direct RGBA/UBYTE, direct executor (callback runs inline),
  slab released ONLY in completion callback, or on setImage throw
  (storage cast, rethrow). Mipmaps generated iff levels>1. Destroy
  clears staging pool only when it is the private fallback.
- Geometry staging (GLES intent): acquire vert+idx scratch, fill,
  VBO (dynamic iff static+dynamicUsage; rigged always static), IBO
  always static, VAO iff ES3; ibo failure deletes vbo; finally release
  idx then vert. updateStaticVertices via withScratch, bounds updated.
  Rigged fill: joints clamp 0..max(0,maxBone), weights clamp >=0,
  normalize iff sum>1e-5 else (1,0,0,0); rigged bounds half x/y
  max(1, span/2+0.5), z max(1.2, span/2+1.2); static half max(1e-4, span/2);
  ushort indices clamp 0..65535.
- trimMemory: clears both slab pools; aggressive also streamer + both
  LRUs zeroed; else evict to half budgets (no more top-down pre-drop).

## Call sites (23, lp_cpu_evict_callsite_plan)
0-3 GpuTextures preload/promote/shared/normal (put iff pinned, consume
in upload); 4-7 GlesTextureCache same; 8 Avatar packed hit, 9 Avatar
fresh (attach iff pinned else consume before upload), 10 World prim,
11 World packed hit, 12 World entry fresh (attach iff pinned, consume
always), 13 World provider (put iff pinned, no consume), 14 GLES flex,
15 GLES packed hit, 16 GLES entry fresh, 17 GLES provider, 18 GLES mesh
hit, 19 GLES mesh fresh, 20 HUD hit, 21 HUD entry, 22 HUD provider.
Unpinned GLES fresh paths upload via geometryScratchPool instead of
packing retained slabs.

## Android test vectors replayed
2x2 flip + callback recycle + slab reuse; pin retain/release;
24x24 (2432 B) ready-cap eviction order; 200x512x512 textures +
250x8000-vert meshes steady-state 0 retained (<24 MiB); rigged packed
dropped, CPU faces <=24 MiB; guard source assertions.

## Catch-up
Qt6 build (absent), base .so link, CpuEvictStaging.cpp + Qt/Filament
renderer wiring, live upload/eviction/memory leg. Android defect
D-C442-2 needs an Android-side fix; Linux must not copy it.
