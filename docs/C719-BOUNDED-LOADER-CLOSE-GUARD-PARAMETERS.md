# C719 — Bounded loader + live close guard (Linux parameters)

Mirror cycle 719. Source: Android `41a8f836..ffd685ee`
(2 commits / 3 files, exact via PAT compare).
`86662729` is test-compile / lint-heap internal.
`ffd685ee` "Bound Body Shape Studio loaders and read
live state in sheet close guard" is the genuine
contract. Apple `6486d58c..7eac7e3f` (EventReminder
saturating time math `a9887600`, Destination Guide
clamped conversions `7eac7e3f`) is queued — distinct
from the c718 accessible-value formatter, not a
duplicate of it.

## Contract mirrored

- All three Body Shape CrystalLoader sites — sync
  button, hydrating banner, sync progress banner —
  sit beside the interactive slider list, so they
  run **bounded**: a single cycle under 4.5 s
  (Crystal convergence cycle 2600 ms) settling in
  the converged frame, never the unbounded
  `while(true)` loop (WCAG 2.2 SC 2.2.2). The
  window can go idle beside the sliders.
- Sheet close reads **live** state at request time,
  not a captured snapshot: sync active → blocked;
  else dirty shape layer → discard confirm; else
  close. Sync outranks dirty.

## Linux translation (Qt6 desktop parameters)

- `include/linkpoint_linux/BoundedLoaderCloseGuardPolicy.h`,
  header-only, mouse + keyboard, resizable
  multi-window, AT-SPI. The Body Shape dock/dialog
  loaders are `QPropertyAnimation`s planned by
  `planLoader`; close requests (title-bar X, Esc,
  Ctrl+W) call `requestClose` with state re-read
  from the live sync/draft objects at that moment.
- Reduced motion: no animation, converged frame
  immediately.
- Qt6/moc mount + base `.so` appearance feed are
  pending U-66 — contract only, not claimed. No
  protocol invented.

## Decisions

- D-C719-1 loader site plan: the three Android
  sites (and any beside-interactive or persistent
  site) are bounded by plan; unbounded looping is
  reserved for an explicitly non-interactive,
  non-persistent splash. Cycle clamped to
  1..4499 ms for bounded plans.
- D-C719-2 bounded run lifecycle: one run per
  generation, settles exactly once, restart only
  on a new generation, idle afterwards.
- D-C719-3 live close guard: sync > dirty > close
  on live values; a stale snapshot that disagrees
  is ignored and counted; a second request while
  the discard confirm is pending dedupes.
- D-C719-4 consumer: counters, status string
  (`shell.appearance.bounded_loader_close_guard_status`),
  teardown; torn-down consumer refuses plans/close.

## Defects not copied

- D1: upstream `bounded` is opt-in per call site
  over an unbounded default — the next banner
  reintroduces the perpetual loop. Linux bounds by
  site context by default.
- D2: upstream sync-blocked close is a silent
  no-op. Linux returns a named, counted
  `blocked_sync_active` outcome the shell can
  announce politely via AT-SPI.
- D3: upstream has no dedupe for a second close
  request while the discard confirm is up. Linux
  returns `confirm_already_pending`, counted.

## Catch-up

Qt6/moc Body Shape dock mount + base `.so`
appearance/sync feed (U-66); Apple reminder /
Destination Guide saturation hardening queued;
arm64 full-suite CI pending; #776 untouched.
