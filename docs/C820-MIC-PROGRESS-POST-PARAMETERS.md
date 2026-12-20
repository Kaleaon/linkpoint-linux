# C820 — Mic progress non-blocking post (Linux parameters)

Origin: queued Android `b6db794e` "fix(core,ui):
skirt bake drain, mic progress deadlock, BoM
picker races, timeout plurals" — MicSoundRecorder
Dialog facet only (skirt/BoM facets queued,
timeout plurals already Linux c817). Newest
Android `c21e085e..31194639` (login timeout
quantity Long/Int call site) and Apple
`88658392..3cbaabb1` (timeout plural `%lld` +
es allowlist) are already c817, duplicate.
Android: capture progress (injected
captureRunner and default capture onProgress)
and playback progress previously suspended the
capture/playback loop on `Dispatchers.Main`
(`withContext`), so a stalled UI wedged
recording past a focus-loss stop. Now each
callback posts via the main executor (`execute`,
never suspends the loop) and the posted body
re-checks `recordingFlag`/`playingFlag` at
delivery time, dropping stale progress.
Linux gap grep-verified: no MicSound/
MicRecorder/mic-progress contract in tree.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over
linkpoint-base linuxX64/linuxArm64 C ABI.
Capture thread (PipeWire/Pulse) posts to the
GUI thread with a queued connection — never
`BlockingQueuedConnection`, never a direct
widget call off-thread. No Android/Compose
parameter is copied.

## Decisions

- D-C820-1 paths: three progress paths share
  one rule — capture-runner and default-capture
  carry (level, elapsedSec, remainingSec),
  playback carries progress alone; no path may
  block/suspend its loop waiting for the UI
  thread, whatever the UI state.
- D-C820-2 post: posting only enqueues (in
  order) and returns immediately; it neither
  applies state on the capture thread nor
  waits for delivery. A stalled GUI thread
  can delay display, never recording.
- D-C820-3 stale guard: the active flag is
  re-checked at delivery on the GUI thread,
  not at post time; progress delivered after
  stop/focus-loss is dropped and never
  overwrites the last applied state. Capture
  and playback flags are independent.
- D-C820-4 consumer: stable unlocalized
  objectNames (`mic_recorder_dialog`,
  `mic_level_meter`, `mic_playback_progress`);
  non-finite level/progress or negative
  elapsed/remaining is invalid and never
  enqueued; counters posted/applied/
  droppedStale/invalid/unknown; teardown
  clears queue, state and counters and refuses.

Defects not copied: suspending the capture
loop on the UI thread, BlockingQueuedConnection,
direct off-thread widget writes, flag checked
only at post time, stale progress applied
after stop, capture/playback flag conflation,
localized objectNames.

Pending: Qt6/moc mic-dialog mount and base .so
feed are U-66 contract-only; arm64 full suite
CI pending; #776 untouched. Verification light
only this cycle (disk 56G, barely above the
55 GB floor): strict ASan+UBSan policy replica
+ stub syntax; full ctest and
build_manifest/count catch-up deferred
(c798-c820). Queued: BoM picker generation
guard + skirt drain (b6db794e remainder),
capture/local-texture l10n, login-failure,
voice-radar, Experiences, object-detail,
NoCapability, GGX, MCP l10n/modal.
