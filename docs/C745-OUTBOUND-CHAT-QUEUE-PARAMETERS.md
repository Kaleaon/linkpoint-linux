# C745 — Queued chat current-session-only removal (Linux parameters)

Mirror cycle 745. Origin: Android `33059635` "Queued
chat: only current session may remove entries; toast
test clock" (Android `d2f6a13b..33059635` = 1c/4f
exact via PAT compare; the toast-clock half is
Android test-only). Apple `24bfdda7..a11b8a61` = 1c/4f
(`a11b8a61` session-1509 alert event cue replaces
system sound) queued next — remaining cue seam.
Contributor registration, filamat cache,
fingerprint+breadcrumbs and `@recvim=n` remain queued.

Linux translation (Qt 6, mouse+keyboard, multi-window
panes, base linuxX64/linuxArm64 C ABI) — header-only
policy `include/linkpoint_linux/OutboundChatQueuePolicy.h`,
ABI+stub `lp_c745_outboundchat_*`. Entries and session
identity arrive from base; no wire/session protocol
invented.

- D-C745-1 Unknown scope defers, never discards: only
  a known current grid/account can mismatch. Scoped
  entry + unknown current scope (flush racing
  teardown/reconnect) stays PENDING, counted deferred,
  flushes once identity is known. Unscoped entry into
  a known scope is discarded (cannot be proven to
  belong to that session).
- D-C745-2 Flush only when CONNECTED: stale-collector
  flush on a dead session defers all pending, removes
  nothing. Local chat with a region defers while the
  current region is unknown, discarded only on a known
  different region. Strict FIFO; failed send stops the
  flush, remainder deferred.
- D-C745-3 Superseded disconnect: DISCONNECTED emission
  after a new session is already connecting/connected
  must not drain the queue nor start a competing
  auto-reconnect, and counts as will-reconnect.
  Genuine disconnects keep the was-connected / user-
  wants / auto-reconnect / not-logout / not-kick gates.
- D-C745-4 Bounded queue (256), duplicate ids refused,
  expiry only under caller-supplied TTL; Qt objectName
  `outbound_chat_queue_status` + KEY only, polite
  AT-SPI pending announce, no focus steal, counters
  sent/deferred/discarded, teardown refuses more.

Defects not copied: unknown-scope-as-mismatch discard,
stale flush draining a dead session, superseded
disconnect draining/competing reconnect, unscoped
entry sent into a known session, region-unknown local
chat sent/discarded instead of deferred.

Pending: Qt6/moc composer mount + base .so session/
identity feed (U-66), arm64 full-suite CI. #776
untouched.
