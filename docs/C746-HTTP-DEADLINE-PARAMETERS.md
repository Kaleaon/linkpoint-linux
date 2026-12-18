# C746 — HTTP deadline: queueing counts, eager TLS (Linux parameters)

Mirror cycle 746. Origin: Android
`33059635..4d898205` = 2c/4f exact via PAT
compare. `16c53341` "HTTP deadline: count IO
queueing, eager TLS factory" is the only
production change (`UrlConnectionHttp.kt`,
testFixtures); `4d898205` "Deterministic waits:
UI sounds cooldown buckets, gesture picker
idle" is test-only (per-effect cooldown-bucket
isolation with diagnostics; picker condition
wait instead of plain idle under an unbounded
spinner). Apple alert cue `a11b8a61`,
contributor registration, filamat cache,
fingerprint+breadcrumbs and `@recvim=n` remain
queued.

Linux translation (Qt 6, mouse+keyboard,
multi-window panes, base linuxX64/linuxArm64
C ABI) — header-only policy
`include/linkpoint_linux/HttpDeadlinePolicy.h`,
ABI+stub `lp_c746_httpdeadline_*`. Transport
and TLS arrive from base/Qt; no wire protocol
invented — this governs only how a caller
timeout budget is spent.

- D-C746-1 Deadline starts at submission,
  before IO-pool queueing: queue wait consumes
  the budget; expired before dispatch is a
  timeout with no socket/TLS work begun.
  `timeoutMs <= 0` is unbounded.
- D-C746-2 TLS factory/context resolved
  eagerly at client construction, outside any
  request deadline, reused thereafter; a
  factory that failed to resolve refuses
  distinctly, never as a timeout.
- D-C746-3 Connect / TLS handshake / read /
  redirect phases arm only the remaining
  budget, never a fresh full timeout; remaining
  clamps at 0; monotonic clock, backwards
  readings never extend the budget.
- D-C746-4 Qt objectName `http_deadline_status`
  + KEY only, polite AT-SPI timeout announce,
  no focus steal; counters
  submitted/queue-expired/timeouts/
  factory-refused, teardown refuses more.
  Proof vectors inject the clock; stalled-
  handshake proof: 1000 ms budget, 2x ceiling,
  >= budget/2 lower bound.

Defects not copied: deadline computed inside
IO dispatch extending the budget by queueing,
first-use TLS init inside a request, full
timeout re-armed per phase/redirect, instant
error masquerading as a deadline timeout,
shared-bucket/unbounded-idle test coupling.

Pending: Qt6/moc network mount + base .so
HTTP/TLS feed (U-66), arm64 full-suite CI.
#776 untouched.
