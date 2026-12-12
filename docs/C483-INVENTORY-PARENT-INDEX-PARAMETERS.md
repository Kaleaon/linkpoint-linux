# C483 — Inventory parent index + batch sort (PR #194)

Mirror cycle 483 (Linux), Dec 12, 2026. Android PR #197
(merge 75b2f526, rulesets/Dependabot, 7f +472/-33) is
tooling-only; fell through to PR #194 merge
c47f9d334563624a5cbebebb3e553052fe1aa066, head ee0b345c,
base 16132805, 4 files +462/-73 (exact via PAT gh.py,
GH_LIMIT=1000000): ViewerSession.kt +165/-69,
CofSyncCoordinator.kt +15/-4, SharedTextureStreamer.kt
+7/-0 (stray), InventoryLiveMergeTest.kt +275.

Credits: c461 InventoryStreaming.h (pre-#194 live merge:
scan every folder per item, sort destination per item),
c473/c474 InventoryTabs.h (tab filtering/sorting),
c480 AisBatchCof.h (COF sync surface).

## Semantics (exact)

- `itemParentIndex: HashMap<UUID,UUID>` beside the
  inventory StateFlow; all mutations go through
  `updateInventoryState` under `inventoryLock`
  (synchronized), index and state change atomically.
  Cleared on login reset.
- `mergeLiveInventoryUpdate(folders, items,
  replaceItemIds)`: empty+empty returns, no event.
  Folders first (null id skipped; typeDefault -1, null
  parent, blank name, version 0, descendents <0 inherit
  prior; touched += folder and effective parent).
  replaceItemIds next: index entry removed, item removed
  from indexed folder only, touched only if actually
  removed. Items in order: null id or null parent
  skipped; crc32==0 recomputed; prior folder from index
  O(1), removed there if different; same-folder replace
  in place at first match, otherwise append; index set.
  After the loop, each touched destination folder sorted
  ONCE: stable sort by `name.lowercase()` only — no
  tie-break, equal folded names keep pre-sort order.
  Source folders not re-sorted. No batch-size cap.
  Delivery event: touched folder ids (insertion-ordered
  set) + raw folders/items (nulls included).
- Index maintenance across every path: synthetic
  landmark + favourite, move, copy, link, upload, shape
  upload, created item set it; remove and rezzed-no-copy
  delete it; delete-folder subtree, purge, fetched-
  replace and COF-remove delete only if index still
  points at that folder; COF add/remove via callbacks
  invoked inside the state transform; fetched-items
  merge removes from indexed prior folder, appends and
  sorts per item (that path unchanged). Rename, property
  update and folder-meta paths need no index change.
- Benchmark in PR test: 200 folders x 100 = 20,000
  items; 100-item batch (30 cross-folder moves, 30
  same-folder updates, 40 new); 50 warmup, 25 samples;
  claimed median 0.613 ms (was 25-47 ms), test bound
  median < 10 ms; every folder sorted, no duplicate ids.
- Stray SharedTextureStreamer hunk: if pool stored a
  different instance than decoded, release (mip variant
  for preview), drop from activeIds if prefetch or
  full-res, early return.

## Linux translation (Qt desktop, multi-window)

Qt-free contract in
`include/linkpoint_linux/InventoryParentIndex.h`
(D-C483-1..6) + C483 C ABI. One inventory model shared
by all windows; merge under QMutex on a worker (or
GUI-thread only), publish once per batch via queued
signal; QAbstractItemModel row insert/remove/move
brackets per touched folder once, AT-SPI notifications
coalesced. Ordering key stays the contract lowercased
name; QString::toCaseFolded only for display search
(Kotlin lowercase() is Unicode locale-invariant; the
header's ASCII fold is a documented subset).

## Defects not copied

(a) Duplicates in other folders no longer cleaned —
stale index leaves duplicates or hides items.
(b) Fetched-replace overwrites index without removing
the item from a non-refetched prior folder list.
(c) COF callbacks fire inside the transform (side
effects under lock; removed-callback fires even when
the item is absent). (d) Pre-existing same-folder
duplicates: only first replaced. (e) replaceId index
entry dropped even if item absent from indexed list.
(f) No index validation/rebuild — Linux header adds
validateIndex/rebuildIndex.
(h) Empty folders+items returns before replaceItemIds
run — a replace-only batch silently does nothing. (g) Texture dedup hunk is
unrelated scope in an inventory PR; decision function
only, no surface here.

## Pending (honest)

Qt6 build absent on VM; no inventory model/session
surface in src/ yet, so contract-only; base .so link
and live BulkUpdateInventory leg owed. PR #292 queued.
