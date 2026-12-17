# C706 — Open-thread IM announcer (Linux parameters)

Mirror cycle 706. Android `b3fb4308..db400e9c` is
three commits: the RLVa share confirm re-check
(Linux c705 already), a Spotless one-liner, and
`db400e9c` announcing incoming IMs in the open
thread to TalkBack. Apple `2ffeeeb0..a0d7bff4` is
the world drop verb host (c705 already), SwiftFormat
conformance, and the Pencil hover reticle host (c702
stylus policy; Qt tablet mount stays U-66). Linux
had the c497 coalescer and the c695 announcer
lifecycle, but nothing identity-bound to the open
thread; this chunk is that host, in Linux parameters.
Contract only — Qt6/moc dock mount and the base .so
IM feed stay U-66 pending, not claimed.

## Linux translation

Qt6 desktop, keyboard-first, resizable multi-window,
AT-SPI: the IM dock and any detached IM window own
one `openthreadim::Announcer` bound to the open
partner. The live region is a hidden 1px polite
status widget (`im_chat_live_region`) present only
while an announcement is non-blank; it never takes
keyboard focus. Announcements ride AT-SPI polite
live regions, never assertive.

## Decisions

- **D-C706-1 identity binding**: opening the same
  partner preserves the coalescer (pending burst
  survives re-render/re-open); switching partner or
  closing replaces it — pending burst dropped and
  counted, announcement cleared, next snapshot is
  silent scrollback baseline. Blank me/partner never
  opens.
- **D-C706-2 session bucket**: lines are read only
  from the `im:<me>:<partner>` bucket (Android
  `imSessionId` analogue, opaque pair key); muted
  senders are filtered on top of the coalescer's
  outgoing/blank filtering. Conference threads are a
  distinct type and are not wired (Android parity) —
  a conference open is refused, never treated as 1:1.
- **D-C706-3 ingest/flush/timer**: ingest flushes
  immediately when the c497 throttle allows,
  otherwise bumps `pendingVersion` and arms the
  timer for `remainingDelayMs`; timer fire
  force-flushes the coalesced burst. Live-region
  plan: present only non-blank, polite, 1px,
  non-focusable.
- **D-C706-4 counters/teardown**: switches,
  announced, dropped-pending, conference-refused;
  status key
  `shell.chat.open_thread_im_announcer_status`;
  teardown closes first so no timer outlives the
  window.

## Pending / catch-up

Qt6/moc IM dock mount + AT-SPI live-region wiring +
base .so IM feed U-66 contract-only; conference
announcer unwired (Android parity); Pencil hover
Qt tablet mount U-66; arm64 full suite CI pending;
#776 untouched.
