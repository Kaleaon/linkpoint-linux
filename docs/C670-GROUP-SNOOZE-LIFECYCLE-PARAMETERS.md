# C670 — Group snooze lifecycle (Linux parameters)

Mirror cycle 670. Origin: queued parity, next cue-site/snooze
consumer slice after c669 `GroupSnoozeConsumerPolicy`
(b93bb83a+1f99674c). Audit gaps in c669: `pruneExpired`
returns a bare count — which groups expired is unknown, no
persist plan follows a prune (stale entries stay in the XDG
file until the next snooze verb), no next-expiry wake is
scheduled, and raw unread hidden by a snooze resurfaces
silently with no cue decision. No snooze-menu projection and
no atomic-write consumer existed either. Policy:
`include/linkpoint_linux/GroupSnoozeLifecyclePolicy.h`,
wrapping the c669 consumer (its map stays encapsulated;
entries are read through its own serialised form).

## Decisions

- **D-C670-1 expiry tick.** One tick prunes every expired
  timed snooze exactly once and reports which groups expired
  (earliest expiry first, id tie-break), how much raw unread
  resurfaces per group, and a persist plan when the map
  changed AND an account is bound — pruned state reaches disk
  without waiting for the next snooze verb. Next wake is the
  earliest live timed expiry, delay clamped to one hour so a
  wall-clock step is noticed; indefinite-only or empty means
  no timer. Resurfaced unread raises exactly one `ToggleOn`
  cue (c667 rising direction); expiry with nothing
  resurfaced cues nothing. A repeat tick expires and cues
  nothing.
- **D-C670-2 snooze-menu projection.** Per group/instant:
  snooze items enabled only with a bound account and a valid
  group id (an unbound verb would never persist, so the menu
  must not offer it), unsnooze enabled exactly while snoozed,
  remaining bucket honest about elapsed time (a 1h snooze 30
  minutes in is `under_hour`, never still "1 hour"),
  catalogue status keys, object names `group_snooze_menu` /
  `group_snooze_unsnooze_action`. Expired-but-unpruned
  projects as not snoozed.
- **D-C670-3 atomic persist writer.** Per-account file name
  follows the existing `lp_chat_snooze_*` contract
  (`linkpoint-group-snooze-<safe>.properties`, safe =
  gridKey + "-" + username, bytes outside `[A-Za-z0-9_.-]`
  become `_`); empty grid/name refuses. Writes are
  temp-in-same-directory + fsync + rename (`QSaveFile` in Qt
  parameters). A newer queued text supersedes an older
  pending one; a completion for a superseded generation
  mutates nothing. Failure retains the pending text with
  capped exponential backoff (1s doubling to 60s); success
  clears it and resets retries. Empty text is refused.
- **D-C670-4 lifecycle aggregate.** Owns the c669 consumer
  and the writer; snooze/unsnooze forward and queue their
  persist plan (a no-op unsnooze queues nothing); tick as
  D1. A backwards clock prunes and cues nothing, only
  re-arms the wake; the first tick is never backwards.
  Teardown clears consumer and writer, persisting nothing.

## Wiring (main.cpp)

Lifecycle constructed in place of the bare c669 consumer
(c669 construction pin moved). QTimer wake, Qt group-panel
snooze menu and the XDG/QSaveFile write are U-66 pending —
constructed, not faked as live; no live traffic yet.

## Pending (honest, not faked)

Qt6/moc compile; base .so group-chat feed, Qt group panel
with snooze menu/unread badges, QTimer + QSaveFile call
sites (U-66); arm64 full-suite CI; #776 untouched.
