# C473 — Inventory tabs/filters, sharing, properties, crawler (PR #190)

Mirror cycle 473 (Linux). Android PR #190 merge
`1878bf86046526e2c07fdd06578894fa37484ec4`, head
`3fb5388a9a39c3d11a0ed7071205fdc9670a97ba`, base
`4fba852fbf97b1c7f738f32adf3ff05a16d25a43`, 13 files +3306/-411,
read exact via PAT route (gh.py GET, GH_LIMIT=1000000).

Credits: cycle-461 InventoryStreaming (live merge, folder types,
CRC, buy/delivery), cycle-463 ShoppingSheets, PR15/PR22 inventory,
favourites/streaming/skip harnesses. This chunk fills only the
PR #190 policy gap; nothing credited is duplicated.

Contract: `include/linkpoint_linux/InventoryTabs.h` (Qt-free,
D-C473-1..6), C473 C ABI + stub, `tools/inventory_tabs_harness.cpp`.

## Exact behaviour mirrored

- Tabs All/Recent/Worn/Inbox (Inbox badge); asset chips Clothing
  {5,13}, Objects {6,49}, Landmarks {3}, Notecards {7}, Textures
  {0}, Animations {20,21}; permission chips Transfer/Copy/Modify
  ANDed over the resolved owner mask; trimmed case-insensitive
  query over name+description (item and link target).
- Resolution: All browse vs global search (folders only for
  query-without-item-filter), Recent links-excluded creation-desc,
  Worn wearables-then-COF(46) deduped, Inbox FT 50 direct children
  creation-desc, absent inbox = empty. Trash excluded unless
  includeTrash. Distinct-id loaded count.
- Permissions: TRANSFER 0x2000, MODIFY 0x4000, COPY 0x8000,
  MOVE 0x80000, ALL 0x7FFFFFFF, CMT union;
  effectiveAllowedMask = ownerMask & baseMask (never widened);
  summary "Copy · Mod · Trans" form. Sale types 0..3.
- Sharing: item needs connected, non-null recipient, found,
  non-link, owner PERM_TRANSFER; folder needs non-protected
  (root or typeDefault != -1 && != 47 blocked); INVENTORY_OFFERED
  bucket (assetType / AT_CATEGORY 8); no-copy transfer confirm.
- Properties intent: name trim/63/empty-unchanged, description
  127, masks clamped `(requested & allowed) | (current & ~CMT)`,
  saleType 0..3, salePrice >= 0; AISv3 PATCH /item/{id} first,
  UDP UpdateInventoryItem Low 266 fallback; immediate local update.
- Crawler: batch 8 / concurrency 2 / delay 50 ms defaults,
  coerced 1..8 / 1..2 (2x8 cap), start guards (connected,
  FetchInventoryDescendents2 cap, not active), priority Inbox >
  COF > other > Trash, failed batch skipped, progress snapshot,
  stop on teardown/disconnect/leaving Inventory.

## Linux desktop translation (never Compose)

QTabBar tabs (keyboard + AT-SPI), checkable QToolButton filter
chips, QLineEdit search (Esc clears), QTreeView/QListView model,
QMenu Share.../Properties actions, resident-picker and properties
QDialogs (switches enabled only within effectiveAllowedMask),
no-copy QMessageBox confirm, QThreadPool maxThreadCount=2 crawler
with generation-token cancellation and status-bar progress.
Mouse+keyboard, resizable multi-window; no touch bottom sheets,
no PrimaryTabRow/FilterChip idioms copied.

## PENDING (honest, not faked)

Qt6 build PENDING (absent on VM) + QTabBar/model/dialog/crawler
wiring (no inventory surface in src/, contract-only), base .so
link, live share/properties/crawl leg against a grid.
