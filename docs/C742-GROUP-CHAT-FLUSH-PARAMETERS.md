# C742 — Group-chat flush level-trigger (Linux parameters)

Mirror cycle 742. Origin: Android `0eeddf93` group-chat flush
level-trigger, queued at c741; Android `0eeddf93..59ac8a84` /
Apple `11f02dcb..242692cf` carry no newer Linux-absent contract
outranking it. Contributor registration, filamat cache,
fingerprint+breadcrumbs and `@recvim=n` remain queued.

Linux translation (Qt 6, mouse+keyboard, multi-window docked
panes, base linuxX64/linuxArm64 C ABI) — header-only policy
`include/linkpoint_linux/GroupChatFlushPolicy.h`, ABI+stub
`lp_c742_groupflush_*`. Governs only movement of
already-received group lines from shell buffer to pane; no
wire/session protocol behaviour is invented.

- D-C742-1 Level, not edge: flush due whenever
  `ready && !suspended && pending>0`, re-evaluated every
  tick/enqueue/ready change. Pre-ready arrivals and
  post-ready arrivals with no further transition both flush;
  a missed edge never strands the buffer.
- D-C742-2 Bounded FIFO batches: ≤64 lines/flush, oldest
  first, remainder due again next tick; buffer capped at
  512, overflow drops oldest and counts it.
- D-C742-3 Epoch + dedup: new session epoch discards
  (counts) prior pending; stale-epoch enqueues refused
  whole; duplicate `(group,seq)` suppressed+counted;
  epoch saturates, never wraps.
- D-C742-4 Consumer: Qt objectName `group_chat_flush_status`
  + localization KEY only, polite AT-SPI announce, no focus
  steal (unfocused dock badges), counters
  enqueued/flushed/dropped/stale/dup, teardown refuses more.

Defects not copied: edge-only flush stranding pre-ready
lines; unbounded pending growth; stale-epoch lines flushing
into a reconnected session; wrapping counters.

Pending: Qt6/moc dock mount + base .so group-line feed
(U-66), arm64 full-suite CI. #776 untouched.
