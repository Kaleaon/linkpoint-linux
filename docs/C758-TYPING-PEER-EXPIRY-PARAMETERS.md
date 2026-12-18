# C758 — Inbound IM typing expiry (Linux)

Origin: Android `55f6db85` "Expire inbound IM typing
indicators whose stop never arrives" (range
`157b9324..21d097e0`, 3c/9f exact via PAT compare;
`e37d1790` test determinism, `21d097e0` toast
coalescing queued next). Apple `4747d5d4..0ed2d705`
(`@fartouch` notice l10n) queued. Linux had the
typingPeers contract only — no expiry tracker
(grep-verified).

Desktop translation: Qt6 keyboard/mouse multi-window
IM panes over the base linuxX64/linuxArm64 C ABI.
Peer ids are opaque strings; the clock is a
caller-supplied monotonic ms; the shell arms one
QTimer to the next deadline (delay at least 1 ms)
and re-arms from each result. No protocol behaviour
invented — dialog kinds arrive as inputs.

## Decisions

- **D-C758-1 deadline.** A 1-to-1 start sets
  `deadline = now + 20000` ms, saturating on
  overflow; a repeated start refreshes it.
  `expireDue` drops peers at or before now, peers
  expire independently, expired peers never
  re-expire.
- **D-C758-2 gating, exact.** Start counts only when
  not group and not offline; stop and a delivered
  message clear only when not group (an offline
  stop still clears, as Android). Null-UUID, blank
  and self senders are always ignored. Ignored and
  unknown signals are identity.
- **D-C758-3 reset safety.** `clear()` (session
  reset/disconnect) empties the set and bumps a
  generation; an expiry carrying a stale generation
  is refused, so a pre-reset timer can never drop
  or resurrect a peer in the new session. Results
  carry outcome, membership-changed, refreshed,
  deadline, delay and the sorted peer snapshot.
- **D-C758-4 consumer.** Qt objectName + KEY only
  (`typing_peer_status` /
  `shell.chat.typing_peer_status`), polite AT-SPI,
  no focus steal; counters started/refreshed/
  stopped/expired/ignored/cleared/unchanged;
  teardown clears the tracker and refuses more.

## Defects not copied

Typing stuck for the session on a lost stop;
group/offline start admitted; self/null shown
typing; stale timer acting after reset; deadline
wrapping on overflow; English literal labels.

## Pending (U-66)

Qt6/moc IM-pane mount, base .so typing feed and
catalogue keys are contract-only until the base
C ABI exports them. arm64 full suite CI pending.
#776 untouched. Queued: toast coalescing
`21d097e0`, settings subtitle l10n search,
Apple `@fartouch` l10n / merge train, contributor.
