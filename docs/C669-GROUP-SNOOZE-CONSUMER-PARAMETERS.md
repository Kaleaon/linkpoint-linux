# C669 — Group snooze consumer (Linux parameters)

Mirror cycle 669. Origin: Apple `ffed02da..d03a3008` is one
commit (d03a3008, ungate group snooze + gate UIKit key capture
+ SwiftFormat wrap). The genuine contract: group snooze is not
platform-gated — per-account load and prune on account bind,
`isGroupSnoozed` consulted by both unread paths (new-entry
increment and visible count), snooze/unsnooze persist per
account. The UIKit key-capture gate and format wrap are
Apple-internal. Linux audit: the `lp_chat_snooze_*` ABI
contract existed with no consumer in `src/` — no account bind,
no unread suppression, nothing persisted. Policy:
`include/linkpoint_linux/GroupSnoozeConsumerPolicy.h`.

## Decisions

- **D-C669-1 account bind + load/prune.** Binding resets unread
  counts and the entry cursor, loads the persisted v1 text
  (`# linkpoint-group-snooze v1`, `uuid=until-ms` lines) fail-open
  — blank/comment/no-`=`/bad-UUID/bad-expiry lines skipped, a
  duplicate id keeps first position and takes the last value —
  and prunes expired timed snoozes; indefinite survives.
  Rebinding is a fresh load, never a merge. Empty grid key or
  name refuses the bind and changes nothing. Serialisation is
  sorted by group id. A snooze is live while `now < until`, dead
  AT the expiry instant.
- **D-C669-2 unread suppression.** A new group entry raises
  unread only when incoming, not history, and not snoozed at
  that instant; the transcript entry is always delivered
  (snooze silences unread/notification surfaces, never chat).
  The entry cursor is monotonic — duplicate/out-of-order ids
  deliver but never re-count. Visible count is raw, or zero
  while snoozed; negative raw clamps to zero.
- **D-C669-3 snooze/unsnooze verbs.** Only the pinned Catznip
  durations (1h, 8h, indefinite) are accepted; zero/negative/
  arbitrary durations are refused, never rounded. Re-snoozing
  replaces the expiry — one entry, never a duplicate (expiry
  saturates instead of overflowing into the past). Unsnoozing
  an unsnoozed group is a no-op. A persist plan (full v1 text
  for the XDG per-account file) is produced only when the map
  changed AND an account is bound.
- **D-C669-4 consumer aggregate.** Owns snooze map, raw unread,
  cursor and bound account; counters distinguish counted,
  snooze-suppressed and stale entries. Teardown unbinds and
  clears, persisting nothing.

## Wiring (main.cpp)

Consumer constructed beside the c668 cue consumer. Account
bind, group panel and the base .so group-chat feed are U-66
pending — constructed, not faked as live; no live traffic yet.

## Pending (honest, not faked)

Qt6/moc compile; base .so group-chat feed, Qt group panel with
snooze menu and unread badges, XDG file write of the persist
plan (U-66); arm64 full-suite CI; #776 untouched.
