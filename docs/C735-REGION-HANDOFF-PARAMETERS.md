# C735 — Region handoff cross-back (Linux)

Mirror cycle 735. Origin: Android `4fb2c978`
"Fix RegionHandoffCoordinator suppressing
genuine cross-back" (in `e9dc65ec..4fb2c978`,
3 commits/13 files; spotless + unit/themed
test fixes are Android-only). Apple
`baa9051d..3e97291b` (@recvim=n notice host
banners, session 1491) is queued.

## Gap

Linux had a `seedCapability` field on the
login/session surface but no handoff
coordinator: no duplicate suppression, and
nothing preventing the Android defect —
suppressing a CrossedRegion handoff back to
the recorded active region while a handoff
away from it is still in flight. The active
record is stale until the in-flight handoff
completes; the reliable packet is acked and
deduped by sequence, never redelivered, so
suppression strands the session.

## Decisions

- **D-C735-1 identity.** Destination key is
  exactly `(ip, port, seedCapability)`. Same
  ip/port with a different seed is a
  different destination. Empty ip, port 0,
  or empty seed never starts. A suppressed
  duplicate never consumes the single-use
  seed capability.
- **D-C735-2 truth table.** Match in-flight
  → suppress `IN_FLIGHT`. Match active with
  nothing in flight → suppress
  `ALREADY_ACTIVE`. Match active while a
  different handoff is in flight → genuine
  cross-back: start, cancelling the
  superseded prior. Different destination →
  start, cancelling any prior.
- **D-C735-3 lifecycle.** Only a started
  handoff's own generation settles the
  in-flight slot. Success promotes the
  target to active; failure/cancel clears
  only its own slot, active untouched, so a
  retry to the same destination proceeds.
  Stale completions from a cancelled prior
  are ignored whole. Generation is int64,
  saturating to refusal, never wrapping.
- **D-C735-4 consumer.** Qt status
  `region_handoff_status`, localization KEY
  only (`shell.region.handoff_status` /
  summary key), polite AT-SPI announce, no
  focus steal. Counters
  started/suppressed/crossBack/cancelled/
  completed/failed/stale. Teardown clears
  slots and counters and refuses submits.

## Linux parameters

Qt6 desktop shell: `SessionController` owns
active/in-flight slots under one mutex in
the real mount, submits base .so
CrossedRegion arrivals through this policy,
cancels the superseded handoff task on
`cancelledPrior`, and only then touches
scene state / the single-use seed URL.
Filament/Vulkan scene switch follows the
started handoff, never a suppressed one.

## Pending

Qt6/moc SessionController mount + base .so
CrossedRegion feed (U-66 contract-only);
arm64 full-suite CI; #776 untouched.
Queued: Apple @recvim=n banners, biometric
mismatch wording, DM-merge, bounded audit.
