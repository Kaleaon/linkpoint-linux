# C501 — PR #292 avatar BoM/ARC/VisualParams version cache (Linux)

Android origin: PR #292 merge
`e8b0e8345c960059c8ef5822f6d5e376d58d603c`, head
`5979d95e3c04122b6b37ae9e280ac96e5112d428`, base
`b1aaaf5ac91fbba69e351936caca54246f67ce43`, 10 files
+868/-78, read exact via PAT API. Target selection: the
briefed delta `9173f6b6..bfc2a50d` is 6 commits (PRs
#311/#312/#313), 12 files, all CI/tooling
(`.github/workflows/*`, `tools/ci/*`, `tools/opensim/*`,
`AGENTS.md`, `docs/AUTO-PUBLISH.md`) — no viewer semantics
and Linux has no such workflows — so this leg fell through
to burst PR #292. Credits cycle-454 PoseCoordination (one
coordinator, avatar state, JellyDoll guard), cycle-429 GPU
skinning, cycle-500 inventory batch fetch — none duplicated.
Camera-bookmark Linux leg remains owed separately.

Contract: `include/linkpoint_linux/AvatarVersionCache.h`
(`linkpoint::avcache`), harness
`tools/avatar_version_cache_harness.cpp`, C ABI
`lp_c501_avcache_*`. Qt/Filament/.so/live wiring is
contract-only: no avatar renderer surface exists in `src/`
yet, so the desktop behaviour below is the pinned
translation (Qt 6 multi-window, mouse/keyboard, Filament
Vulkan over the base linuxX64/linuxArm64 `.so`), not a
compiled claim. No live-socket test ran in this leg.

## D-C501-1 Material completion version
`CapabilityAssetCache` gains an `AtomicLong` completion
counter starting at 0, exposed as `completionVersion` and
delegated by `MaterialFetcher`. It increments on: successful
job completion (registered before `job.start()`, so
`peek(id)` is populated first; failure/cancel never), a
`release(id)` that actually removes a completed-success
entry, `trimMemory()` once iff anything was removed, and
`clear()` once iff the snapshot was non-empty. Linux:
`std::atomic<int64_t>` in the base `.so`, release-store
after publishing; render thread reads only.

## D-C501-2 Zero-allocation base-color lookup
`resolveBaseColorTexture(base, override)` = override
`BASE_COLOR` slot if non-null, else base material slot,
else null — same result as `ResolvedPbr.resolve(...)`
without allocating. Renderer form: scene override slot
wins; absent/`NULL_ID` material id → null; else peeked
material slot, never a fetch from the draw loop.

## D-C501-3 Hidden-slot scan gating
`hiddenClassicSlots` gains `baseColorResolver` +
`hasPbrOverrides`. The 8-face PBR scan runs only when a
resolver exists and the attachment has material ids or
overrides (unknown overrides default to scanning); skipped
attachments check explicit faces only. Scan face count is
`max(8, materialIds.size, maxExplicit+1)`; effective face
texture is the resolver result or the TextureEntry texture.

## D-C501-4 Complexity settings version
`maxAvatarComplexity` / `avatarOverrides` setters increment
`complexitySettingsVersion` only on an actual value change.
A Preferences slider landing on the same value does not
invalidate ARC.

## D-C501-5 Per-avatar tokens and dirty rules
Avatar state caches structural (BoM and ARC separately),
settings, material, ready-attachments tokens (all
`Long.MIN_VALUE` initially) plus `cachedIsSelf`. Sentinels:
`-1` unversioned, `-2` no ready filter, `-3` no PBR.
`bomDirty` = structural/ready/material change (a negative
supplied version is always dirty); `arcDirty` =
structural/settings/self/identity change. Attachments are
fetched, hidden slots scanned and ARC evaluated only for
new avatars or dirty tokens — steady-state frames skip all
three.

## D-C501-6 VisualParams and allocation reuse
Shared empty byte array instead of per-frame allocation;
decode only when the array reference changed and its
content hash differs. Seen-sets are coordinator fields
cleared per frame; pruning only when maps are non-empty.

## D-C501-7 Ready-attachments version
The renderer counter (from 0) increments on drawn-entry
signature-destroy, insert, prune and teardown clear.
Post-sync BoM refresh runs only when it changed during
sync, keeping same-frame hiding without steady-state
rescans. The GLES leg translates to the single Linux
Filament renderer; there is no GLES surface here.

## D-C501-8 Defects recorded, not copied
(a) Global completion version invalidates every avatar's
BoM scan on any material event. (b) `bomDirty` omits
identity — a reused localId keeps stale hidden slots.
(c) Reference + 32-bit hash misses in-place mutation and
collisions. (d) Refresh recomputes unconditionally and can
overwrite tokens with `-1`, forcing a rescan. (e) Ready
version counts non-attachment drawn mutations. (f)
Structural version is coarse. (g) GLES passes `0` for a
null fetcher vs the `-1` convention. (h) An explicit null
override slot cannot clear the base texture. (i) Reused
seen-sets are non-reentrant. (j) No completion increment
shown for byte-cap LRU eviction. Linux fixes are pinned
in the header contract.
