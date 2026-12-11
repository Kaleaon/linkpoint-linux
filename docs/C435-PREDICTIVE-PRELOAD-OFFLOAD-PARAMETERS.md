# C435 — Predictive preload offload + spatial index (Linux parameters)

Mirror cycle 435 (Dec 10, 2026). Target: Android PR #77 merge
`74c8420eb8b5c0303100fd5f3fb90d590f748a28` "Offload and spatially
index PredictiveTexturePreloader off the UI thread" (parents
c3eb5403 + ff4bd2cf, 11 files +930/-163), read exact via the PAT
route (gh.py GET, GH_LIMIT=1000000, uppercase).

Linux translation: `src/` has no Qt world renderer (LoginDialog/
SessionController/main only), so this is a pure C ABI contract in
`include/linkpoint_base.h` + stub resolvers + harness,
contract-only labelled (D-C435-1). The future Qt 6 + Filament/
Vulkan shell expresses it in desktop parameters: one named worker
thread (`linkpoint-frame-prep`) for planning, GPU preview-mip
warming strictly on the render thread, resizable window, mouse/
keyboard; never touch gestures. No Qt/thread/session/HTTP/socket/
GPU verb is declared.

## Contract summary (full text in the header block)

- Core thread-safety: one stateLock guards enabled-setter
  telemetry, camera motion + throttle + lastPassMs, resetMotion,
  final telemetry (`totalMipsQueued += queued.size` under lock);
  planning + requestMip outside the lock; decoded/upgraded read
  outside, published under lock; final `enabled` re-read live.
  Disabled tick zeroes queuedThisPass, refreshes decoded/upgraded,
  leaves lastPassMs. Significant move (speed >= 1.5 m/s or
  turnDot < 0.992) halves the interval.
- Indexed planning, no `scene.snapshot()`: `avatars()` +
  `bodyAttachmentsOf()`, three `queryVisibleWorldObjects` passes
  all excluding the viewport frustum — near halo (no culler, so
  behind-camera octants survive), outer, look-ahead; localId
  dedupe; outer/look-ahead hits guaranteed, near-halo re-tested;
  `parentId == 0` position fast path. Top-K cutoff once
  maxRequests distinct textures seen (new texture over cutoff
  skipped, equal admitted; existing always merges dim=max/
  score=min/avatar|outer OR, copy only on change; world early
  skip only at MIN_PRELOAD_MIP_DIM 32). Approach bonus: velocity
  >= 0.4 m/s weight 18 (dot clamped >= 0), turnDot < 0.997
  weight 22.
- FrustumCuller: flat 24-float planes (near, far, left, right,
  top, bottom), allocation-free sphere test, radius clamped >= 0.
- Octree `excludeCuller`: emit order distance (centre beyond
  maxDist admitted within maxDist+radius) -> culler (near-guard
  exempt, rejection counted) -> exclude (no near-guard exemption,
  rejection not counted). Descendant BFS generations 1..9.
- Worker: separate preloadBusy CAS on the single daemon executor;
  overlap dropped never queued; submit failure clears busy;
  closed re-checked before tick/pump/enqueue; pump only with pool
  + fetcher; ids buffered only if still enabled at completion,
  ring cap 128 evict-first; FIFO drain (max <= 0 empty); clear on
  toggle-off/invalidate/shutdown (shutdown stops executor).
- Renderers: never tick on the UI/render thread; snapshot pose/
  aspect (>= 0.2)/fov/draw distance/battery/self; non-structural
  frames throttled to 100 ms, structural sync schedules every time
  (overlap drop limits); Filament warm cap 48 + top-down slab +
  material peek, GLES cap 128, no slab, null peek; warming on
  render thread, 2/frame minus streamer-warmed; disabling clears
  warm queue + buffered ids.
- Resident-full: concurrent set is the thread-safe source; media
  or full-res adds, preview does not; media removal/eviction
  remove only when the other residency is absent; destroy clears.
  Linux: shared_mutex-guarded set.
- Test vectors mirrored: no-tick/no-snapshot source assertions,
  worker offload/drop/drain/terminate, dispatch p95 < 0.1 ms at
  15,000 objects, concurrent tick+reset 4x80, plan median < 1 ms
  at 5,292 and 15,000 objects.

Decisions: D-C435-1 contract-only (no Qt/thread/GPU verb);
D-C435-2 mid-pass disable discards buffered ids but mips already
requested (Android as-is); D-C435-3 exclude rejection not counted
as culled and has no near-guard exemption (as-is); D-C435-4 final
telemetry enabled re-read live under lock (as-is); D-C435-5 GLES
warm cap 128 vs Filament 48 kept distinct, Linux Filament/Vulkan
takes 48; D-C435-6 core preloader/culler/octree are base
candidates, base untouched (U-67).

Base untouched (U-67 in progress). Catch-up: Qt worker/render
wiring, live preload leg against a region, dispatch/plan timing
proof on Linux hardware.
