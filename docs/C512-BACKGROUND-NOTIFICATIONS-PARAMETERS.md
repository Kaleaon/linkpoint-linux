# C512 — Background notifications (Android PR #382)

Mirror cycle 512 (Linux). Android origin: PR #382 merge
`fea8865c9b9f31272fa3ee10196a6c05cac631ca`, head
`45702e846a94ec01b2c925e20e2f1cf883e6f9d7`, base
`3bb6ed93c20416397c8834dbabe09b0ec6b39301`, 7 files +584/-71,
read exact via PAT (`gh.py GET pulls/382` + `pulls/382/files`,
GH_LIMIT=1000000, uppercase). Contract:
`include/linkpoint_linux/BackgroundNotifications.h`
(D-C512-1..7), harness `background_notifications_harness`,
C ABI `lp_c512_notify_*` + labelled stub. Credits c497
live regions/panel focus, SystemDialog DND/zen, c507
disconnect/reconnect. Camera-bookmark Linux leg still owed.

## Linux translation (not a copy)

- Four canonical channels `private_im`, `group_chat`,
  `local_chat`, `world_alerts` map to freedesktop
  Notifications categories (`im.received`, world alerts
  `presence`, urgency critical only for world alerts);
  retired legacy ids `localChat`/`groupChat`/`privateIM`
  are dropped after canonical registration.
- Group-chat freshness is by entry id, not list size:
  first-emission baseline, newly active group's first
  message posts, sliding window past the 500 cap posts.
  Trackers retain state across empty emissions (hardened;
  Android clears and replays).
- Group notices post once per notice id on `group_chat`
  with `showNotices=true`; chat-log persistence is a
  separate always-on path that never posts — the
  notification manager is the single posting owner.
- Guards for all six kinds (private/object IM, local
  chat, group chat, group notice, world alert): owning
  window focused (multi-window, not a single foreground
  boolean), Do Not Disturb, outgoing, per-kind preference
  (local chat opt-in, default off). Suppression records
  unread for the StatusNotifier tray badge; nothing
  replays when DND lifts.
- Deep-link activation (notification default action /
  tray) raises the owning window without stealing
  keyboard focus; local chat selects sub-view mode 0;
  group notices set the notice target; reconnect retries
  only while reconnecting. AT-SPI announcements go
  through the c497 live-region coalescer. Fallback
  labels are catalogue keys, not hardcoded English.

## Defects not copied

PR body claims deletions absent from the 7-file diff (diff
is truth); duplicate legacy-id lists / two register
helpers; tracker clear-on-empty replay; duplicate/
backfill id handling; boolean-extra form for showNotices
only; logger forwarding beside the new observer
(double-post risk); unrelated bake-mutex +
wearablesRequestSent CAS bundled in #382 (not mirrored
here; CAS never reset in diff, separate queue); DND drop
losing unread; hardcoded English fallbacks; single
foreground boolean on a multi-window desktop.

## Pending (contract-only, labelled)

Qt6 / D-Bus freedesktop Notifications + StatusNotifier
wiring, base linuxX64/linuxArm64 `.so` link, and a live
background-notification leg are pending — no Qt/live
claim is made from this contract + harness.
