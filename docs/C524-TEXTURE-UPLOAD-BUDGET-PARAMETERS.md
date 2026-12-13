# C524 — Texture upload budget nanoClock (mirror cycle 524)

Origin: Android PR #359 merge
`0f22728e2e18968f51ffc98b3bbe05e2b630a98f`, head
`ed5033764d0f984c0a0815eb844c86f1c0acadc3`, base
`fea8865c9b9f31272fa3ee10196a6c05cac631ca` (13 files
+272/-32). This is the stray slice recorded as
remainder in cycle 523: `NativeBufferPool.kt`
TextureUploadBudget nanoClock injection (+5/-4),
`SharedTextureCacheCoordinator.kt` clock forwarding
(+1), `SharedTextureCacheCoordinatorTest.kt` (+8/-4).
Inspected merge commit + both sources at merge via
PAT gh.py. No prior Linux TextureUploadBudget /
nanoClock contract (only c513/c523 remainder
records). Credits c442, c481, c517. Camera-bookmark
Linux leg still owed, not displacing.

## Decisions (D-C524-1..7, in TextureUploadBudget.h)

1. Injected monotonic nano clock, default
   `System::nanoTime` → Linux `steady_clock`
   (CLOCK_MONOTONIC / QElapsedTimer family). All
   default-now sites (beginFrame, canUpload,
   canPreload, elapsedFrameNanos) use it; explicit
   now remains a test seam.
2. Coordinator forwards its single clockNs as
   nanoClock at construction — one clock source,
   fixing fake-clock desync from budget defaults.
3. Defaults 8 uploads / 4 preload / 4 MiB /
   4,000,000 ns per frame; clamps maxUploads>=1,
   preload>=0, bytes>=64 KiB, time>=0; beginFrame
   stamps frame start and resets counters/deferred.
4. canUpload first-upload starvation guard, then
   count/time(>0, elapsed>=budget)/byte caps,
   negative estimates coerced 0. canPreload: no
   exemption, preload count + same time/byte caps.
   elapsed clamps 0; recordUpload/markDeferred;
   canAccept = !deferred && (uploads==0 || canUpload(0)).
5. Slow-upload vector: fake upload advances clock
   DEFAULT_MAX_TIME_BUDGET_NS+1 via super.upload
   (open FakeBackend); second texture defers,
   canAccept false; next frame +16 ms resets,
   canAccept true, deferred uploads/resident.
6. Linux: budget on Filament Vulkan render thread,
   Qt6 shell supplies steady clock, governor
   supplies per-frame caps. Base linux .so C ABI
   constants/decision/plan only here; live .so
   clock callback + Qt wiring PENDING,
   contract-only labelled. No XDG keys invented.
7. Saturating arithmetic; backwards clock elapsed
   0, no time-cap trip.

## Defects not copied

Bundled-in-a11y-PR process; explicit-now clock
mixing (test seam only); configure() mid-frame
without reset (between-frames only); Long overflow
(saturated); non-monotonic clock unvalidated;
thread-safety unstated (render-thread pinned); no
direct budget unit tests in origin (harness covers
defaults/clamps/preload/byte cap directly).

## Verification

texture_upload_budget_harness 69/69 [ok] ASan+UBSan,
build_manifest +7, version_metadata 122, zero
warnings; total 48197 [ok]/246 exact delta
(48121+69+7). Qt6/Filament/base .so live wiring
pending, contract-only labelled.
