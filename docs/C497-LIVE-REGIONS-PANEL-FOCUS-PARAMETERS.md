# C497 — Live regions + non-modal panel focus (PR #268)

Target: Android PR #268 merge f3131b1c (20f +1455/-92, head 4495b736,
base 5bdff57c). Genuine a11y feature, not tooling; camera-bookmark
Linux catch-up remains owed (not this cycle). Prior Linux credit:
LP_A11Y_* PR7 a11y (throttle 1500ms), c434, WorldHudSlots.

## Contract (Qt-free, `LiveRegionsPanelFocus.h`)
- D-C497-1 Coalescer: baseline scrollback silent; per-group
  high-water marks; suppress (chat input focused / chat screen
  visible) advances marks and drops pending with no stale replay;
  outgoing/muted/blank filtered; 1500ms throttle; group formats
  `Incoming in <group> from <sender>: …` / burst variants; mixed
  chat+group burst uses generic latest format.
- D-C497-2 Slash result Ignored/ChatSent/Status/Error: Status
  polite + clear input, Error assertive + keep input (clearInput
  variant for teleport-could-not-start), unmatched resident error.
- D-C497-3 Autopilot/waypoint transition-keyed announcer: 10Hz
  distance ticks share a key and never re-announce; stop speaks
  last stopped/arrived text.
- D-C497-4 MCP HUD: approval request assertive on mount, single
  10s expiry warning (tracker keyed by pending.id), kill-switch
  assertive, pending-count polite.
- D-C497-5 Silent-local teleport polite arrival; 26-surface
  catalogue (15 polite / 8 assertive / paneTitle / heading /
  merged-row / loading) incl. script dialog, post-crash banner,
  SLURL error, local-region status/clipboard/error, render-engine
  status, quick-touch banner, hover popover, loading states.
- D-C497-6 Non-modal panel focus: transfer to header on mount,
  restore to trigger on close, nested panels reset ambient header
  requester, Esc closes, no focus trap (non-modal).

## Linux translation (not copy)
QAccessible polite/status vs alert roles via AT-SPI; paneTitle =
accessibleName on QDockWidget/QDialog; heading role on panel
title; merged sender+body row in chat model; keyboard-first
Tab/Shift-Tab/Esc; restore focus only if focus still inside the
closing panel and trigger alive. Qt6 wiring PENDING (no Qt6 on
VM, no surface in src/ yet) — contract-only, labelled honestly.
Base linux .so pending.

## Defects not copied
(a) PR body says 17 NavChrome packs, test says 21 — count not
pinned. (b) Hardcoded English announcement strings, not localized.
(c) Focus restore unconditional on dispose — steals focus if user
already moved; Linux restores only-if-inside. (d) Source-string
tests assert tags exist, not behaviour. (e) Suppress clears shared
pending, dropping other-source announcements. (f) Mixed burst
loses group label. (g) Slash Status announced before async
teleport completes. (h) Full-suite 595/598 + lint claims are
PR-body only, 3 pre-existing failures noted there.
