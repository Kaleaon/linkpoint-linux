# C562 — Inventory sheet/give consolidation (Android PR #508)

Mirror cycle 562 (Linux leg), Dec 14, 2026. Android PR #508
"Consolidate inventory sheet actions and ViewerSession give
paths", merge `e00c5c5b5cd744d1fb92a841f964a781e8c071d5`, head
`30318f5f112a59fbe44f0ed680b73592e9b7945f`, base
`4d6b86a5ef6d717b5b34014e34e2fb1596a3f75e`, 21 files
+163/-122, 11 commits, read exact via PAT `gh.py`
pulls/508 + files (`GH_LIMIT=1000000`, uppercase).

Landed: `include/linkpoint_linux/InventoryGiveConsolidation.h`
(D-C562-1..8), C562 ABI (`lp_c562_give_*`) + stub,
`tools/inventory_give_consolidation_harness.cpp`, CMake target,
manifest/version/README pins.

- D-C562-1: one canonical `shareInventoryItem` sender;
  `giveInventoryItem` thin delegate; `giveInventory` removed.
  Linux: single session-layer share service, typed result.
- D-C562-2: guard order connected → recipient → item → link →
  owner-transfer → trash → circuit, unified messages exact,
  no force-unwrap. Qt: reason tooltip + AT-SPI announcement.
- D-C562-3: fresh random transaction UUID per offer, never
  item id / null, distinct across offers (supersedes c499
  session=item-id). Linux: injected `QUuid::createUuid()`,
  collision rejected/regenerated.
- D-C562-4: offer fields — INVENTORY_OFFERED, text=item name,
  bucket (assetType, itemId), fromName login ?: self ?: "",
  txn UUID returned to caller.
- D-C562-5: no-copy removal after send keyed on owner mask
  (`!canOwnerCopy`, PERM_COPY 0x8000); copyable stays; send
  failure keeps item; pending-offer marking (c499) stands.
- D-C562-6: attach tag ownership — inventory sheet must not
  own `attach_picker_mode_add/wear`; picker dialog owns
  add/replace; sheet keeps attach_slot/add/wear tags.
  Linux: one owner per objectName, harness-asserted.
- D-C562-7: localized `inventory_properties_copied_uuid`
  "Copied %1$s to clipboard." (9 locales); Qt `tr()` %1,
  QClipboard, status-bar/AT-SPI polite notice.
- D-C562-8: unrelated churn excluded (prefs reorder,
  ShellChrome composed, test-only); defects not copied
  (discarded txn UUID, unused recipientName, pre-accept
  removal, unchecked UUID collision, %s template rewrite).

Credits: c499 RecentGive, c473 InventoryTabs, c547, c493.
Pending/catch-up: Qt6 QMenu/QDialog/QClipboard/AT-SPI wiring
+ base linux .so + live grid U-66 (contract-only labelled);
camera-bookmark and Linux #549 (c557) still owed separately.
