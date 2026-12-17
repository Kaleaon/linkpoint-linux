# C700 — Reconnect transient preserve (Linux parameters)

Mirror cycle 700. Origin: Android delta
`72a653c3..896ee84b` (34 commits, PAT compare),
PR #1546 — preserve metered audio overrides and
until-relog group snoozes on auto-reconnect
(`0bcd6087`, guard `9a0daeee`). Policy:
`include/linkpoint_linux/ReconnectTransientPreservePolicy.h`,
decisions D-C700-1..4. Remaining delta (cockpit
drag-drop/stylus hover, commerce confirmation
dialog) stays queued for later cycles.

## Behaviour mirrored

- A transient disconnect that will auto-reconnect
  preserves the parcel metered-audio override and
  until-relog group snoozes; the initial
  DISCONNECTED before any live session is a no-op
  (never resets state that was never set by a
  session).
- Login preserves only for a same-grid/same-account
  auto-reconnect (`shouldClear = !auto || changed`,
  Android verbatim). Manual relog — even to the same
  grid and account — clears both, because
  "until relog" means exactly that.
- Transient reconnect retry preserves; MFA abort,
  permanent failure, exhausted attempts, and
  timeout cleanup clear both.
- Grid switch: snooze clear is effective when
  requested OR the target grid key differs from the
  active one; the metered override always resets on
  an explicit switch (parcel audio is released).
- Logout, kick, account switch, clear-account, and
  manual login start clear both.
- Persisted snoozes (c669 store) are a different
  store and are never touched by these plans.

## Linux parameters

- Qt6 desktop, mouse+keyboard, resizable
  multi-window: the session controller owns one
  `Consumer`; until-relog snoozes and the metered
  override are in-memory only, never written to
  QSettings/XDG, so a process restart is a relog
  by construction.
- Status surfaces on the connection status widget
  (`objectName reconnect_transient_status`,
  key `shell.session.reconnect_transient_status`)
  via accessibleName for AT-SPI, never colour
  alone; a preserved transient drop raises no
  dialog and steals no focus.
- In-memory snooze set is bounded (512) with
  trimmed, deduplicated group ids; empty ids are
  refused.

## Defects not copied

- Android preserves on auto-reconnect when prior
  grid/self are unknown (treated as unchanged).
  Linux requires proven identity — at least one
  axis known-equal and neither changed — otherwise
  it clears.
- Android resets the metered override twice on a
  changed-session login; Linux applies one plan.
- Android's timeout-cleanup clear was untested;
  Linux pins it in D-C700-3.

## Pending (honest labels)

Qt6/moc mount + base .so session feed are U-66
contract-only; arm64 full suite is CI pending;
#776 untouched. No protocol behaviour invented —
this is shell session-state policy only.
