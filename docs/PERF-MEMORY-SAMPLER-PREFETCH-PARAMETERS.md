# PERF — Memory Pressure + Clamp Sampler + Avatar Prefetch — Parameters

Mirror cycle 136 (Dec 4, 2026). Trunk: Kaleaon/Linkpoint-Android
remote main `a3349b9a` (parent `8b9d7f38`, "perf: optimize memory
management and texture sampling", committed 2026-12-04T16:11:19Z).
Contract: `include/linkpoint_base.h`, MEMORY PRESSURE + CLAMP
SAMPLER + AVATAR PREFETCH (PERF) section. Harness:
`tools/perf_harness.cpp` (V-PERF-1..V-PERF-8). This doc is the
Linux-parameters translation; the header section is the contract.

## §1 — Source (what landed on the trunk)

Commit `a3349b9a`, 21 files, +647/−137. Commit record + every patch
fetched via the GitHub API PAT route this cycle (the patches were
read from the fetched JSON, not from the stale local Android tree).

- `app/src/main/AndroidManifest.xml` +1: `android:largeHeap="true"`.
- `gradle.properties` +1: `org.gradle.configuration-cache=true`
  (build-only; no Linux symbol).
- `app/.../viewer/LinkpointApp.kt` +12: `onTrimMemory` — trims when
  level >= `TRIM_MEMORY_UI_HIDDEN` (20) or level == 10
  (`RUNNING_LOW`, the API < 34 literal — the trunk references no
  deprecated constants); aggressive when level >=
  `TRIM_MEMORY_BACKGROUND` (40) or level == 15
  (`RUNNING_CRITICAL`).
- `app/.../viewer/ViewerHost.kt` +17/−1: `trimMemory(aggressive)` —
  textures + sculpts always, meshes + materials + sounds when
  aggressive; avatar `requestTexture` becomes
  `requestMip(it, TextureFetcher.AVATAR_PRELOAD_MIP_DIM)` (128).
- `app/.../world/Materials.kt` +7: `clampLinearSampler =
  TextureSampler(LINEAR, LINEAR, CLAMP_TO_EDGE)`.
- `app/.../world/EnvironmentRenderer.kt` +3/−3: all three
  `uRefractionMap` binds (initial white, bind, unbind) move to
  `clampLinearSampler`.
- `app/.../world/WaterPrimRenderer.kt` +2/−2:
  `applyRefractionMapBind` moves to `clampLinearSampler`.
- `app/.../world/WorldRenderer.kt` +6: `surfaceChanged` unbinds
  (`bindWaterRefractionMap(null)`) before `refractionPass.resize`,
  rebinds (`bindWaterRefractionMap(refractionPass.texture)`) after
  the per-eye resizes.
- `app/.../world/WaterRefractionMaterialTest.kt` +44: 2 new tests.
- `core/.../ViewerSession.kt` +23/−18: `checkObjectMedia` /
  `checkWaterPrimMarkers` / `pruneMediaImpls` rewritten from
  `scene.snapshot()` loops to `scene.forEachObject` + `findByFullId`
  (the OOM fix — §5).
- `core/.../audio/SoundFetcher.kt` +14: `trimMemory()`.
- `core/.../audio/SoundScene.kt` +88/−86: re-indent of `tick()`
  under one `synchronized(lock)` block — no behaviour change, no
  symbol.
- `core/.../cache/BackgroundAssetCache.kt` +15/−4,
  `core/.../env/DynamicCubemap.kt` +26/−11,
  `core/.../scene/SceneStore.kt` +4: trunk-vendored core changes in
  the same commit — NOT part of the three mirrorable parts; the
  header is a documented target contract the base-side export must
  satisfy.
- `core/.../image/TextureData.kt` +129/−4: bounded LRU decoded
  caches + `trimMemory()` + `decodedFullBytes` / `decodedMipBytes`.
- `core/.../net/CapabilityAssetCache.kt` +65/−3: `maxCachedBytes` +
  `sizeOf` + `trimMemory()`.
- `core/.../scene/AssetFetcher.kt` +72/−5: mesh raw/decoded budgets
  + `trimMemory()` on MeshFetcher / MaterialFetcher / SculptFetcher.
- `core/.../TextureTest.kt` +46: `fetcherEnforcesDecodedByteBudget-
  AndTrimMemory` + `faceDirectionIntoMatchesFaceDirection` (the
  second test belongs to the DynamicCubemap change, not this doc).
- `public/assets/aistudio/linkpoint-bug-6d6e08bb48b02b7682022019_
  f394fe64.md` +72: Joe's OOM bug report — NOT mirrored as a file;
  tracked as L-PERF-OOM-1 (§5).

## §2 — Trunk vectors (translated, not copied)

`refractionSamplerClampsToEdgeWithoutMipmaps`
(WaterRefractionMaterialTest.kt): `Materials` defines
`clampLinearSampler` as `TextureSampler(LINEAR, LINEAR,
CLAMP_TO_EDGE)`; EnvironmentRenderer binds `uRefractionMap` with
it (texture + white fallback) and NEVER with `materials.sampler`;
WaterPrimRenderer binds it the same way and NEVER with
`materials.sampler`. Harness: V-PERF-5 (descriptor + both
predicates + the wrap-matters discriminator).

`surfaceChangedUnbindsAndRebindsRefractionMap`
(WaterRefractionMaterialTest.kt): in `surfaceChanged`, the unbind
sits before `refractionPass.resize(width, height)` and the rebind
after `refractionPassRight.resize(width - width / 2, height)`.
Harness: V-PERF-6 (ordered step list UNBIND, PASS, REBIND).

`fetcherEnforcesDecodedByteBudgetAndTrimMemory` (TextureTest.kt):
`rev5.j2k` (61×37, ~12 KB decoded with mips), cap 16 KB so only
one texture fits in RAM; the second request evicts the first;
`decodedFullBytes` stays ≤ 16 KB; `trimMemory()` drops the second
and both byte counters return to 0. Harness: V-PERF-3 (the
12 KB / 16 KB numbers as the eviction vector) + V-PERF-1/2/4
(trim order, budgets, prune scan).

## §3 — Android levels → Linux levels (the mapping table)

| Android `onTrimMemory` level | Meaning | Linux level |
|---|---|---|
| 10 (`RUNNING_LOW`) | foreground, running low | MODERATE |
| 20 (`TRIM_MEMORY_UI_HIDDEN`) | UI hidden | MODERATE |
| 15 (`RUNNING_CRITICAL`) | foreground, running critical | AGGRESSIVE |
| 40 (`TRIM_MEMORY_BACKGROUND`) | background | AGGRESSIVE |
| 60 (`TRIM_MEMORY_MODERATE`) | background, moderate | AGGRESSIVE |
| 80 (`TRIM_MEMORY_COMPLETE`) | background, complete | AGGRESSIVE |

Linux has no `onTrimMemory` and no `largeHeap`. The shell observes
pressure from `/proc/meminfo` + PSI (`memory.pressure`) or the
desktop session's low-memory signal and calls `lp_memory_trim`
with the mapped level. The contract is WHAT is released in WHAT
order, never the Android lifecycle call. The heap ceiling does not
exist to raise on Linux: the budgets in §4 ARE the Linux ceiling.

G-PERF-1 (open): the PSI stall percentages / meminfo thresholds
that map to MODERATE vs AGGRESSIVE are unpinned — a Linkpoint
choice until measured on a real Linux desktop under load. The
claim session measures them; do not present any threshold as the
viewer's value.

## §4 — Trim order + budgets

Trim order (`lp_memory_trim_caches`, V-PERF-1):

| Step | Cache kind | Moderate | Aggressive |
|---|---|---|---|
| 1 | texture-full (decoded full-res) | yes | yes |
| 2 | texture-mip (preview mips) | yes | yes |
| 3 | sculpt (decoded sculpt maps) | yes | yes |
| 4 | mesh-raw (raw mesh bytes) | no | yes |
| 5 | mesh-decoded (decoded meshes) | no | yes |
| 6 | material (decoded materials) | no | yes |
| 7 | sound (decoded sounds) | no | yes |

Budgets (`lp_memory_budget_bytes` / `lp_memory_budget_entries`,
V-PERF-2):

| Kind | Budget | Trunk source |
|---|---|---|
| texture-full | 24 MiB | `DEFAULT_MAX_DECODED_CACHE_BYTES` |
| texture-mip | 6 MiB (separate pool) | `DEFAULT_MAX_MIP_CACHE_BYTES` |
| mesh-raw | 12 MiB | `DEFAULT_MAX_RAW_MESH_CACHE_BYTES` |
| sculpt | 4 MiB | `DEFAULT_MAX_SCULPT_CACHE_BYTES` |
| mesh-decoded | 192 entries (count, not bytes) | `DEFAULT_MAX_DECODED_MESH_ENTRIES` |
| material | unbounded until trim | `CapabilityAssetCache` default (`Long.MAX_VALUE`) |
| sound | unbounded until trim | `SoundFetcher` (no cap in this commit) |

Eviction (`lp_memory_lru_evict`, V-PERF-3): LRU, oldest first,
evict the minimum that fits the new entry; the just-added entry
is NEVER evicted by its own insert (the trunk's
`if (entry.key == id) continue`); if even evicting everything
cannot fit the new entry, evict everything — the new entry
still lands. Raw bytes are NEVER dropped by trim: the disk
cache retains them, so a visible asset re-decodes without
re-downloading. A trim that clears the disk cache is a bug,
not a saving.

## §5 — L-PERF-OOM-1 (tracked, from Joe's bug report f394fe64)

- **Report:** `OutOfMemoryError`, `DefaultDispatcher-worker-19`,
  2026-12-04T15:40:09Z, app 2.0.0 (Filament 1.81.0), Android 15,
  region Pailistia, theme polished/ink. "Failed to allocate a 32
  byte allocation with 1792 free bytes and 1792B until OOM, target
  footprint 201326592" — the 192 MiB heap limit.
- **Stack:** `ViewerSession.pruneMediaImpls` (ViewerSession.kt:652)
  ← `checkObjectMedia` (:389) ← `onMessage` (:1265) — building a
  `HashSet` of EVERY object id (`snapshot().toSet()`) on a hot path.
- **Trunk fix (in this same commit):** `pruneMediaImpls`
  early-returns when `mediaImpls` is empty and looks each
  remaining impl up by fullId (`scene.findByFullId(id)`) instead
  of materialising the scene into a set. `checkObjectMedia` /
  `checkWaterPrimMarkers` got the same `forEachObject` rewrite.
- **Linux rule (pinned by `lp_memory_prune_scan`, V-PERF-4):**
  NEVER materialise a full object-id set to prune; per-key lookup
  only. Empty impl map: NO work at all — 0 snapshots, 0 lookups
  (the early return IS the fix). The Linux leg does NOT mirror
  the bug-report file itself.
- **Live proof:** L-PERF-7 (a large scene under pressure prunes
  without a full-id-set allocation).

## §6 — Clamp sampler

`clampLinearSampler = TextureSampler(MinFilter.LINEAR,
MagFilter.LINEAR, WrapMode.CLAMP_TO_EDGE)` (Materials.kt).
LINEAR, not LINEAR_MIPMAP_LINEAR, because the RefractionPass
target is single-level with no mipmap chain; CLAMP_TO_EDGE
because refracted UVs near the viewport edge must not wrap to
the opposite side of the screen. It binds `uRefractionMap`
(sampler binding 4 in the compiled water.filamat v81, per the
cycle-118 readback) in exactly three places: EnvironmentRenderer
initial white bind, bind, and unbind; WaterPrimRenderer
`applyRefractionMapBind` (bind + white fallback). The repeating
mipmap sampler (`materials.sampler`) must NEVER bind
`uRefractionMap` again. Harness: V-PERF-5.

Linux parameters: the ABI carries the sampler DESCRIPTOR
(`LpTextureSampler`); the Filament `TextureSampler` object
itself stays shell-side, as with every other Filament handle.
No Qt symbol — Qt 6 owns only the surrounding UI.

## §7 — Resize sequence

`WorldRenderer.surfaceChanged` (a3349b9a): unbind FIRST
(`bindWaterRefractionMap(null)`) so no water MaterialInstance
retains a reference to a texture destroyed inside
`RefractionPass.resize()`, resize the mono + both per-eye
passes, then rebind the new mono target immediately instead of
waiting up to ~1 s for the next throttled `syncEnvironment()`.
Harness: V-PERF-6 (ordered steps UNBIND, PASS, REBIND).

## §8 — Avatar prefetch at lower mips

Off-screen avatars: `requestMip(id, AVATAR_PRELOAD_MIP_DIM = 128)`
instead of a full 512px RGBA8 decode. Raw J2K warms the disk
cache; only the 128px preview decodes into heap. Mip dims
(`TextureFetcher` companion): MIN 32, DEFAULT 64, AVATAR 128.
A source already <= the target dimension promotes directly to
the full cache — entering the viewport never triggers a
redundant second decode (`lp_prefetch_promotes_to_full`,
V-PERF-7). Heap per texture: 128²×4 = 64 KiB vs 512²×4 = 1 MiB
— 16× (`lp_prefetch_preview_bytes`, V-PERF-7).

## §9 — Live legs (wait on the .so + Qt 6 + a live session)

- L-PERF-1: moderate trim under real pressure releases
  texture + mip + sculpt decoded bytes; heap drops by the
  tracked amount; visible textures re-decode from disk cache
  without re-downloading.
- L-PERF-2: aggressive trim additionally releases meshes,
  materials, sounds.
- L-PERF-3: decoded budgets enforced live (24/6/12/4 MiB, 192
  entries) — oldest evicted first, just-added never evicted.
- L-PERF-4: refraction map bound with the clamp-linear sampler
  shows no UV wrap at viewport edges; the repeating-sampler
  regression check (V-PERF-5's negative half) holds live.
- L-PERF-5: surface resize unbinds then rebinds — no stale
  texture reference, no crash on resize.
- L-PERF-6: off-screen avatar prefetch decodes 128px previews
  only (~64 KiB heap per texture, not 1 MiB); entering the
  viewport promotes without a second decode.
- L-PERF-7: prune path with a large scene never allocates a
  full id set (L-PERF-OOM-1 live proof — the Pailistia OOM
  scenario).

## §10 — Gaps / open items

- G-PERF-1: Linux pressure thresholds (PSI / meminfo) unpinned
  (§3).
- G-PERF-2: `largeHeap` has no Linux analogue (§3).
- G-PERF-3: `gradle.properties` configuration-cache is build-only
  (§1).
- G-PERF-4: DynamicCubemap / BackgroundAssetCache / SceneStore
  changes in `a3349b9a` are trunk-vendored core, not mirrored here
  — the base-side export must satisfy them (§1).
- G-PERF-5: `SoundScene.tick` re-indent — no behaviour change, no
  symbol (§1).
- G-PERF-6: the 192 MiB Android heap limit that the OOM hit is an
  Android number; the Linux heap budget is the §4 table, not 192 MiB.
