# C743 — Payment event cue (Linux parameters)

Mirror cycle 743. Origin: Apple `80b05631` session-1505
payment event cue (Apple `8913d969..80b05631` = 1c/4f
exact via PAT compare). Android `59ac8a84..17b7da91`
= 1c/2f (`17b7da91` region-restart: don't clear warning
on same-region handshake) — Linux c729 `onHandshake`
already preserves the same-region countdown, so no
duplicate. Contributor registration, filamat cache,
fingerprint+breadcrumbs and `@recvim=n` remain queued;
remaining Apple cue seams (groupNotice, inventory-
Unpacked, snapshotShutter, alert, keywordAlert) queued.

Linux translation (Qt 6, mouse+keyboard, multi-window
panes, base linuxX64/linuxArm64 C ABI) — header-only
policy `include/linkpoint_linux/UiSoundEventCuePolicy.h`,
ABI+stub `lp_c743_eventcue_*`. The Payment effect is
c740; settings gate + per-effect cooldown stay in the
c740 player. No wire/session protocol invented.

- D-C743-1 Silent seed: first emission after login/
  reset seeds the seen set, never cues — login ledger
  backlog is not news.
- D-C743-2 Cue rule: after seed, cue iff emission has
  a successful, non-zero, previously-unseen row.
  Failed silent (alert seam), zero silent, direction
  does not gate (outgoing + incoming both cue), at
  most one cue per emission.
- D-C743-3 Content keys (timestamp/amount/type/
  counterpart/balance-after/success), never positional
  ids; seen bounded 1024, past it intersected with
  current ledger keys.
- D-C743-4 Reset on logout reseeds silently; Qt
  objectName `ui_sound_event_cue_status` + KEY only,
  polite AT-SPI, no focus steal, counters
  seeded/cued/suppressed, teardown refuses more.

Defects not copied: backlog cueing, positional-id
identity, failed/zero sounding payment, per-row burst
cues, unbounded seen set, status-blind key.

Pending: Qt6/moc ledger mount + base .so transaction
feed (U-66), arm64 full-suite CI. #776 untouched.
