# C619 — Rez distance + unpack summary (Linux parameters)

Mirror cycle 619. Source: Apple 6b82ead2..4c632414 (1 commit,
test-compile only): `onRezInventoryItem` closures gain the Float
distance parameter (canonical `(UUID, Float, completion)`), and
`unpackProgress.done(itemName:summary:)` carries two Strings, the
copied count living in `SafeUnpackPolicy.verifiedSummary(
confirmed:copied:boxName:)`. Expectations unchanged (1/1).

Linux probe found the same defect classes live, not just in tests:

- D-C619-1 (rez distance explicit): `lp_inventory_rez_item(item_id)`
  had no distance parameter at all — the canonical distance was
  silently dropped. New `lp_inventory_rez_item_at(item_id,
  distance_metres)` makes it a required argument; the old symbol
  stays for contract completeness. `shopping::RezRequest{itemId,
  distanceMetres}` defaults to `kRezInWorldFrontMetres` (2 m in
  front, Linux desktop placement) only when the caller constructs
  it that way; a supplied distance must be finite and positive
  (`rezDistanceValid`), invalid values are rejected
  (`LP_INVALID_ARGUMENT`), never silently defaulted, and no upper
  cap is invented (none pinned upstream). Empty/null item id is
  likewise rejected. Qt consumption: the inventory "Rez in World"
  action (resizable QDialog/QDockWidget, mouse + keyboard, Enter
  default / Esc cancel) passes the distance explicitly; a future
  distance field binds to `RezRequest.distanceMetres`, it does not
  hide it.
- D-C619-2 (Done = two strings): `UnpackState` Done carries
  `itemName` + `detail` (summary) only. Counts live solely in
  `shopping::verifiedSummary(confirmed, copied, boxName)` —
  "Verified N of M item(s) in \"Box\"." — never as a third Done
  field a caller can destructure stale.
- D-C619-3 (inconsistent counts never delete): `unpackOutcome`
  previously guarded only `confirmed == 0`; negative confirmed,
  non-positive copied, or confirmed > copied produced Done +
  deleteBox + fetch. Now `unpackCountsConsistent` requires
  `0 < confirmed <= copied`; anything else is Unconfirmed, box
  kept in-world, no delete/fetch — no-copy items stay safe.

Defects not copied: test closures binding completion to the Float
parameter; three-value `.done` destructure; silently dropped rez
distance; delete-on-inconsistent-counts.

Pending, labelled honestly: Qt build pending (no Qt 6 on this VM —
Qt/moc compile unproven), base linux .so U-66 pending (stub returns
`LP_NOT_LINKED` for a valid rez; nothing is rezzed), live unpack
vs OpenSim waits on the .so. #776 flag-blocked, untouched.
