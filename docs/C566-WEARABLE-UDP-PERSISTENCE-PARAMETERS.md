# C566 — Wearable UDP persistence (mirror cycle 566)

Target: Android PR #537, merge
`b66738fdfaf648782fd0c435b6cc3dc6304c8ee4`, head
`5657786917b5d3c347ff3533d86dd46a668706e9`, base
`38d0bdcff8ea3e8409a2938a19d93619e3cd9f92`, 10 files
+2800/-682, read exact via PAT `gh.py pulls/537+files`
(`GH_LIMIT=1000000`). Qt-free contract in
`include/linkpoint_linux/WearableUdpPersistence.h`
(D-C566-1..8), harness `wearable_udp_persistence_harness`,
C ABI `lp_c566_wearable_*`. Qt6 wiring + base linux `.so`
U-66 pending — contract-only, labelled.

## Linux translation (desktop keyboard/mouse, never a copy)

- One `WearableSaveService`: Save / Save As dialogs collect
  name (63) + description (127), Enter confirms, Esc cancels,
  AT-SPI names on every control; a polite atomic status
  region announces saving / saved / retryable failure and
  retry keeps the dialog values.
- Pipeline for every wearable flow (shape sync, worn shape,
  save-as, in-place, copy, public upload):
  CreateInventoryItem (assetType 13 body part / 5 clothing,
  invType 18, exact wearableType code) → AssetUploadRequest
  + outbound Xfer → UpdateInventoryItem → acknowledged by
  UpdateCreateInventoryItem or BulkUpdateInventory, with a
  bounded force folder-refresh fallback (4 polls, 450 ms
  then 600 ms). Wearables never use NewFileAgentInventory.
- No synthetic item ids: creation timeout (1500 ms) or a
  NULL-UUID reply is a retryable failure. Update confirmation
  timeout is min(1500 ms, confirm cap); pending updates match
  by callbackId, transactionId, or (item id, asset id), and
  are cancelled/cleared on logout.
- Fetch is disk-cache backed under the XDG cache dir
  (`wearable_<type>_<assetId>`, shape also `wearable_<id>`,
  traversal-proof keys). An existing shape asset that cannot
  be fetched/parsed aborts retryable — no blank wearable.
- Copies reset permissions (owner full, group/everyone 0,
  next-owner masked 32-bit, last-owner/group NULL) and sale
  info; COF link sync is checked and a failure stops before
  worn-set mutation or appearance/bake triggers.

Defects not copied: synthetic ids, unacknowledged success,
blank-wearable fabrication, unchecked COF result,
permission/sale leakage into copies, unbounded polling,
NULL-folder creation, stale pending entries across logout.

Catch-up: Qt6 dialog/status wiring + base linux `.so` live
UDP proof U-66; camera-bookmark + Linux #549 (c557) still
owed separately.
