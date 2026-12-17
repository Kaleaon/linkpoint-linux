# C694 — Awaited staged-sound deletion (Linux parameters)

Mirror cycle 694. Newest Android `3bbd333c..ed7937bb`
(8 commits, 4 files); genuine slice PR #1354 "Await
staged sound deletion and remove duplicate clear calls"
(`AndroidSoundBackend.resetForGridSwitch` /
`clearStagedSounds`, `ViewerHost` cache-clear paths,
lock-order + cache-serialization tests). Apple
`bba72220..17995ec6` is one SwiftFormat fix — no genuine
delta. Linux had no staged-sound clear policy.

## Decisions

- D-C694-1 defaults + single owner (Android verbatim):
  `clearStagedSounds(awaitCompletion=true)` blocks until
  staged `.ogg` deletion finishes, so `stagedBytesUsed()`
  and the cache overview report 0 immediately on return;
  `resetForGridSwitch(awaitClear=false)` does not await
  unless asked. `preserveInUse = (newDir == null)`.
  ViewerHost's duplicate `clearStagedSounds()` calls were
  removed from clear-all and SOUNDS-bucket paths — the
  cache layer is the one clear owner, the host only stops
  the inventory preview. One clear per user action.
- D-C694-2 execution mode: awaited + already on the IO
  executor thread → run inline (submitting and blocking
  on oneself self-deadlocks); otherwise submit, awaited
  callers block on the future, `awaitCompletion=false`
  keeps the old fire-and-forget. IO-thread identity =
  thread-local flag OR last recorded IO worker; the
  worker is recorded only when it differs from the
  caller, and the thread-local flag is restored after
  (nested IO work keeps it).
- D-C694-3 failure + pending-generation cleanup: the
  clear body runs at most once (started-flag CAS).
  Pending generation cleared only when `preserveInUse`
  and the generation still matches — never clobbering a
  newer clear, never touched by dir-switch clears.
  Rejected execution → cleanup. Interrupted while
  awaiting → interrupt flag restored, `cancel(false)`
  (never interrupt a running delete), cleanup only if
  cancelled before starting. Cancellation → cleanup only
  if not started. Execution failure → cleanup on match.
- D-C694-4 consumer: staged bytes + pending generation +
  overview; awaited clear returns at 0 with no drain or
  poll, a following grid switch leaves no orphaned
  `.ogg`; non-awaited clear leaves bytes until the IO
  task runs. Counters/status/teardown.

## Linux parameters

Qt 6 desktop, mouse/keyboard, multi-window: staged
`.ogg` under the XDG cache `sound_stage` dir, IO worker
is a QThreadPool thread, cache overview in a docked
panel `staged_sound_clear_dock`, Alt+S focus, AT-SPI
status `shell.sound.staged_clear_status`, catalogue
label `sound.staged_clear.title`. No new XDG keys.

## Pending (labelled, not claimed)

Qt6/moc panel mount + base .so sound feed: U-66
contract-only. arm64 full-suite CI pending. #776
untouched.
