# C584 — Global multi-grid cache quota (Linux parameters)

Mirror cycle 584. Source: Android PR #677, merge
`3bce7eca0055df315963410839052bc54916dd97`, head
`16ebc536b80f2a7bced3d8dd32d0ddddeef2418b`, base
`906752ac59808d556857972eed1b54d83dc83da7` (7 files, +802/-44).
Range `764e98e0..3bce7eca` ahead 161; #677 is the newest
substantive landing. Not shipped: latest Android release
v2.0.0.574 predates it. Contract:
`include/linkpoint_linux/MultiGridCacheQuota.h` (D-C584-1..8),
harness `tools/multi_grid_cache_quota_harness.cpp`. Prior
bucket contract in `docs/CACHE-PARAMETERS.md` credited, not
duplicated. Qt6 wiring + base linux .so (U-66) pending —
contract-only, labelled.

## Semantics mirrored

- **Global quota (D1):** usage counts every grid under
  `grids/<gridKey>/` (isolation preserved) against
  `totalLimitBytes`; high-water sweep above
  `round(limit*highRatio)`, or forced above
  `round(limit*lowRatio)`, trimming to low water.
  `enforceGlobalBudget` recomputes limits, then reclaims the
  over-limit excess under the purge lock.
- **Three tiers (D2):** inactive grids → active external
  caches → active managed buckets, each only while bytes
  remain; active textures/glTF survive when tiers 1+2 suffice.
  Tiers run outside the manager lock.
- **Tier 1 (D3):** inactive grids least-recently-modified
  first (newest file mtime, ties by key; active re-checked per
  grid), files in purge-priority order DOWNLOADS, SOUNDS,
  STREAMING, MESHES_ASSETS, TEXTURES, GLTF_ASSETS with subdirs
  `downloads{,_http,_coil}`, `sounds`+`sound_stage`, oldest
  first per bucket, unclaimed files last; deletions invalidate
  the inactive summary. Stale-age sweep: inactive stale first.
- **Tier 2 (D4):** external reclaimer per bucket in priority
  order; only DOWNLOADS (http then coil extra) and STREAMING
  wired; failures count empty. Streaming uses key-level
  oldest-`lastTouch` removal, never cache release; directory
  trim defers while media plays.
- **Downloads thirds (D5):** managed / `downloads_http` /
  `downloads_coil` never exceed 100% of the DOWNLOADS bucket
  (was 166.7%); external shares are `floor(total/3)`, zero
  below 1 MiB or when disabled.
- **Sweep trigger (D6):** one counting point for async and
  synchronous `putImmediate` writes; 8 MiB threshold signals a
  non-force sweep; hooks cleared on detach; grid switch
  requests a non-force sweep.
- **Low disk (D7):** deficit plus `min(minFree/6, 128 MiB)`
  headroom, reclaimed tiered; reason precedence low-disk >
  high-water > forced.
- **Qt6/XDG (D8):** cache root under
  `QStandardPaths::CacheLocation`, quota spinbox + per-grid
  tree in Settings with AT-SPI names, purge on a worker thread,
  status-bar result, Esc never cancels a running purge, no
  control deletes the active grid. Keys
  `cache_total_limit_bytes`, `cache_bucket_<name>_enabled`.

## Defects not copied

- Coil reclaim `clear()`s the whole cache regardless of bytes
  requested → Linux caps at remaining, oldest-first.
- OkHttp `urls()` iteration is not oldest-first → Linux orders
  by entry mtime.
- SimpleCache keys removed during active media → Linux
  protects active-stream keys, defers if unknown.
- Sub-1 MiB external shares strand 2/3 of DOWNLOADS → managed
  share reclaims unused shares; shares always sum to total.
- Sweep counter resets to 0, discarding overshoot → Linux
  carries the remainder.
