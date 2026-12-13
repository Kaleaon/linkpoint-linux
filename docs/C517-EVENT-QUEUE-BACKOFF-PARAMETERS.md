# C517 — EventQueue duration-gated backoff (Android PR #378 slice)

Mirror cycle 517, Linux leg. Android origin: PR #378
"Add duration-gated EventQueue backoff and watchdog
liveness supervision", merge
`4d6b9f65d89ce55e1e03776508bd6e72abe76e0c`, head
`607d996601ebdc56df7beb180bbf7d1b9c68efbb`, base
`dbda1e280d9b738d1e0c9e4ce3e8c982eea79fa3`, 5 files
+930/-82 (exact via PAT `gh.py pulls/378` + files;
the briefed `aaf71c41` is a later main head containing
the merge, not the PR head). This cycle mirrors ONE
bounded slice: the `Caps.kt` duration-gated
classification + transient backoff. The seed-retry and
watchdog remainder is recorded exact in
`EventQueueBackoff.h` D-C517-6 and remains unmirrored
on Linux. Camera-bookmark Linux leg still owed.

Credits: c430 caps-gone (404/410, `CAPS_FETCH_GONE`),
c431 seed-reuse (single-use seed, ack preserved), c481
monotonic-clock discipline. No duplicate contract.

## Contract (D-C517-1..7 in the header)

- Elapsed POST duration on a monotonic clock
  (`steady_clock` on Linux), clamped ≥ 0.
- 404/410 → GONE exit at any duration.
- 499/502 held ≥ `minHeldPollMs` (default 5000) →
  idle: failures reset, poll-success, ack kept.
- 499/502 immediate and all 503/504 → transient.
- Backoff `min(base·2^clamp(failures-1,0,10),
  min(base·30, 30000))`, default base 1000 ms;
  saturating arithmetic (Android overflows on absurd
  injected bases — not copied).
- 15 consecutive transient failures (default) →
  MAX_FAILURES exit; success and offline waits reset
  the budget; cancellation never counts.
- Read timeout = success + `min(base,250)` ms delay;
  connect timeout = transient.
- `minHeldPollMs ≤ 0` falls back to 5000 (Android
  silently defeats its own gate — not copied).

## Linux parameters

The poll loop lives in linkpoint-base behind the
linuxX64/linuxArm64 `.so` C ABI; the Qt6 shell does
not re-implement classification. Shell duties:
monotonic clock, NetworkManager online signal for the
offline pause, read-only diagnostics (last status,
consecutive failures, next backoff), session notices
on GONE/MAX_FAILURES. One session = one poll loop;
multi-window views observe, never each poll. No user
toggle (Android exposes none), no Filament surface.

## Verification / pending

`event_queue_backoff_harness` (Qt-free, ASan+UBSan)
covers classification boundaries, the backoff table,
supervisor accounting, guards, and the C517 C ABI
against the labelled stub. PENDING, contract-only
labelled: Qt6 shell wiring, base linux `.so` link,
live EventQueue leg against a grid. Remainder
(seed retries, permanent-4xx escalation, watchdog
liveness, texture-budget plumbing) recorded in
D-C517-6 for later cycles.
