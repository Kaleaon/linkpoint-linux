# C693 — Media VRAM accounting, tier caps, foreground trim (Linux parameters)

Mirror cycle 693. Newest Android `f43db517..3bbd333c`
(56 commits); genuine slice `61f9a66e` / PR #1369
"Enforce media VRAM accounting, tier caps, and foreground
trim" (`DeviceTier.kt`, `ViewerSession.kt` media frame
queue, `SharedTextureCacheCoordinator.kt`). Linux had
ObjectMedia fetch/playback and the c688 HUD sheet, but no
tier media caps, frame-queue byte budget, media VRAM
eviction accounting, or trim policy. Rest of the burst
(terrain PBR, HUD disclosure, group-notice picker, outfit
refresh, filamat generation, radar/tabs) stays queued.

## Decisions

- D-C693-1 tier caps (Android verbatim): max media texture
  dimension 256 / 1024 / 2048 and media frame-queue budget
  4 / 16 / 32 MiB for constrained / standard / high-end.
  Backend cap coerced into [1, tier cap]; target dims
  coerced into [1, cap], never upscaled. Estimate =
  w·h·4·variants. Dirty rect must fit the clamped texture
  with payload ≥ dirtyW·dirtyH·4 (overflow-safe).
- D-C693-2 frame queue: bounded by count AND RGBA bytes,
  drop-oldest; a frame larger than the whole budget is
  refused without disturbing queued frames; tier shrink
  drops oldest until within budget; drain is FIFO and
  resets byte accounting; clear (logout/reset) zeroes it.
- D-C693-3 VRAM accounting: replacement evicts only the
  positive delta (estimated new − old, floored at 0)
  before creation, protecting the replaced entry and
  bound/active ids from self-eviction; actual-over-estimate
  excess evicted after. Candidates unbound + unprotected,
  oldest last-used first, until within budget.
- D-C693-4 trim + consumer: targets moderate 75% / normal
  50% / aggressive 0 of budget. Aggressive foreground
  prunes unbound media immediately regardless of idle age,
  bound kept; aggressive background prunes all;
  moderate/normal prune only media idle >30 s, bound
  refreshed. Then evict to target. Counters/status/teardown.

## Linux parameters

Qt 6 desktop, mouse/keyboard, multi-window: bound = media
visible in any window; trim driven by desktop memory
pressure / minimise, never killing bound foreground media.
Docked diagnostics panel `media_vram_dock`, Alt+M focus,
AT-SPI status `shell.media.vram_status`, catalogue label
`media.vram.title`. No new XDG keys; tier from base.

## Pending (labelled, not claimed)

Qt6/moc panel mount + Filament/Vulkan texture store +
base .so media feed: U-66 contract-only. arm64 full-suite
CI pending. #776 untouched.
