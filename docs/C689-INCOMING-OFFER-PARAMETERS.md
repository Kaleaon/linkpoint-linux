# C689 — Incoming offer policy (Linux parameters)

Mirror cycle 689. Queued parity (Windows c688 / iOS class):
the receiving side of ImprovedInstantMessage offers.
Linux already had the offer queue (c470 SystemDialog) and
outgoing give (dialog 4); this pins classification, bucket
parsing, reply dialogs, and the mute/DND/duplicate/stale
gates. LocalizedMessage banner stays queued (not in any
local tree; no protocol invented).

- D-C689-1 classify: inventory 4, task inventory 9, group
  invitation 3, friendship 38, lure 22, godlike lure 25,
  teleport request 26, group notice 27 are offers; plain
  IM 0, message box 1, typing 41/42, unknown codes are not.
- D-C689-2 bucket: inventory/task/group-notice = asset-type
  byte + 16-byte item UUID (17 bytes); group invitation =
  16-byte group UUID; friendship empty; lure/teleport
  bucket opaque pass-through, echoed verbatim. Zero UUID
  or wrong length refused as malformed.
- D-C689-3 gate: muted/blocked sender auto-declines with
  the decline reply dialog planned, never surfaced; DND
  queues without surfacing except godlike lure; duplicate
  pending id dedupes; respond re-checks still-pending.
- D-C689-4 consumer: pending registry, accept/decline
  reply plans (inventory 5/6, task 10/11, group 30/31,
  friendship 39/40, lure 23/24, group notice 28/29;
  teleport request/godlike lure have no IM reply),
  counters, status key, teardown refuses work.

Qt parameters: non-modal `incoming_offer_dock`, Alt+O
focus, Enter accept, Esc decline, AT-SPI label
`im.incoming_offer`, status `shell.im.incoming_offer_status`.
Qt6/moc + base .so IM feed U-66 pending, labelled.
