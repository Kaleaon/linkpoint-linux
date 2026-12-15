# C624 — Unpack verify deadline + GridWeb orphan reconcile (Linux parameters)

Mirror cycle 624. Origin: Apple `d8a038ab..2883ba3e` = 1 commit
`2883ba3e125a` (4 files +7/-4, exact via PAT compare): the unpack
verification tracker hardcoded the 8000 ms deadline and ignored
`UnpackTimingConfig.verifyDeadlineMs`, so unpack stayed Working
past the configured wait; and GridWeb `reconcileOrphans` gated on
a near-dead `pendingDelete` set, so a known, non-live, present
store reconciled to nothing and leaked.

Linux audit found both gaps real: `verifyStep` took a caller-passed
deadline with no config owner (harness passed a literal 8000), and
the GridWeb `Manager` had no known-grid registry and no orphan
reconcile at all.

## Decisions

- **D-C624-1 — timing config owns the deadline, tracker snapshots
  it.** `UnpackTimingConfig` (default deadline 8000 ms, poll
  250 ms, stable ticks 3) is the single owner;
  `UnpackVerificationTracker(expected, config)` captures the
  deadline at construction. A mid-flight config change does not
  move an in-flight deadline; the next unpack picks it up. A
  non-positive configured deadline is refused — never honoured as
  an immediate stop — falling back to 8000 with
  `deadlineWasRefused` set so the misconfiguration is visible.
  `tick(elapsedMs, arrived)` takes elapsed time, not a wall clock;
  negative elapsed (clock skew) clamps to 0. Order stays the
  Linux/Android while-condition: deadline first, then completion,
  then stable-partial. Qt consumption: the unpack dialog's
  `QTimer` poll reads the tracker; the deadline value itself is
  never re-read from settings mid-unpack. Keyboard-first dialog,
  Esc cancels the wait, never the box deletion decision.
- **D-C624-2 — known-grid registry.** `Manager` tracks known grid
  keys (profile dirs we own): seeded from the persisted XDG
  registry at startup (`seedKnownGridKeys`, sanitized + deduped,
  seeding deletes nothing), inserted on attach, removed when a
  delete completes (non-live delete, last-detach deferred delete,
  clear-all delete, orphan reconcile). Clear-one keeps the
  profile and keeps the grid known (c596 D5, unchanged).
- **D-C624-3 — orphan reconcile, no pending-delete gate.**
  `reconcileOrphans(discoveredProfiles)` plans `DeleteProfileDir`
  only for known grids with no live view whose `grid_<key>`
  profile dir is actually discovered under the XDG data root.
  Foreign discovered dirs and live grids are left alone; a known
  grid not discovered stays known for a later sweep. Sorted by
  grid key, idempotent. Explicit caller-invoked sweep only —
  never automatic on grid switch or attach (switch preserves
  profiles, c596 D4). Qt consumption: Settings → Web storage
  lists known grids with per-grid usage and a keyboard/AT-SPI
  reachable "remove orphaned storage" action behind a destructive
  confirm; the sweep result is reported per grid, never silent.

## Not copied / defects avoided

- Apple's tracker still accepts a non-positive `deadlineMs`
  (immediate stop) and mutating it mid-flight; Linux refuses and
  snapshots instead.
- No automatic reconcile on switch/attach: deleting every
  non-live known store as a side effect of navigation would wipe
  preserved per-grid cookies (the c596 D4 contract).

## Pending (honest)

Qt build pending (no Qt 6 on this VM): QTimer poll wiring and the
Settings web-storage surface are contract-only. Base linux `.so`
(U-66) pending: `lp_c624_deadlineorphan_*` is a labelled stub
contract, not a linked base export. No protocol behaviour invented.
