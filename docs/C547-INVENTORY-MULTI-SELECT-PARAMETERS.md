# C547 — Inventory multi-select + bulk actions (Linux)

Mirror cycle 547, Android PR #356 "feat(inventory): add
multi-select mode and bulk actions" (merge b281bbdf, head
e39e1992, base bfc2a50d, 1 commit, 7 files +2054/-641).
Contract: `include/linkpoint_linux/InventoryMultiSelect.h`,
harness `tools/inventory_multi_select_harness.cpp`, C547 ABI
in `include/linkpoint_base.h` + labelled stub. Credits c473
InventoryTabs, c493 OutfitActions, c499 RecentGive,
c461/c483/c500 inventory streaming/parent/batch-fetch.

## Decisions

- D-C547-1 Constants exact: Trash folder typeDefault 14,
  Lost & Found 16, UDP bulk throttle 50 ms, AIS cap
  `InventoryAPIv3`, wear asset types 5/13, attach 6/49.
- D-C547-2 Selection: ordered unique ids + anchor. Enter with
  optional initial id, toggle forces mode on and keeps mode
  when the last id is removed, clear keeps mode, exit clears,
  retainValid prunes stale ids. Qt translation:
  QItemSelectionModel ExtendedSelection — Ctrl+click toggle,
  Shift+click range from anchor, Ctrl+Shift additive,
  Ctrl+A selects exactly the visible rows, current index
  distinct from selection.
- D-C547-3 Protected for bulk delete/move/share: protected
  system folder, root, Trash root, typeDefault 14 or 16.
  Resolution preserves selection order, drops stale/duplicate
  ids, flags folder/item id ambiguity.
- D-C547-4 Capability intersection over deduped targets:
  Move / Delete-to-Trash / Wear-Add / Detach / Share. Any
  folder kills Wear-Add+Detach; protected kills
  Move+Trash+Share; trashed/non-wearable kills Wear-Add;
  Detach needs worn non-body-part or attached for every item;
  no-copy transfer confirm only when Share survives.
- D-C547-5 Bulk-move destinations exclude Trash subtree and
  every selected folder + descendants; current-parent-of-all
  flagged as no-op.
- D-C547-6 Execution plan folders-then-items, deduped across
  both lists, 50 ms between items never after the last;
  move/trash throttle only on UDP fallback (AIS cap
  absent/blank or AIS disabled), wear/detach/share always.
  In-session guards for every op: protected, unknown folder,
  destination in own subtree, non-transferable, no recipient,
  unsupported wear asset type.
- D-C547-7 BulkResult + exact summary strings ("Moved 1
  item.", partial "(N failed)", all-failed, none). Partial
  failure keeps failed ids selected for retry; full success
  exits mode.
- D-C547-8 Linux shell: bulk bar + Edit/context menus share
  one enablement source, busy disables all actions with
  status-bar progress, Delete/Esc/Ctrl+A/Ctrl+Space keys,
  ONE Trash confirm for the whole selection, move picker and
  share resident picker gated on caps, one AT-SPI summary
  announcement from the owner window.

## Defects not copied (8)

selectAll unioning off-screen ids into unseen bulk ops;
Set-order bulk order with folder/item collision silently
folder-first; duplicate targets inflating selectedCount; same
id in folder+item lists executing twice; move/share bulk with
no in-session protected/destination/recipient guard (UI caps
only); unknown folder reported as protected in the trash op;
mode exited and selection dropped even when every item
failed; empty bulk throwing when disconnected instead of a
zero result, and cancellation discarding the partial result.

## Pending

Qt6 wiring (QItemSelectionModel, menus, dialogs, AT-SPI),
base linuxX64/linuxArm64 .so and live inventory proof are
U-66 pending; this is a labelled contract only. Selection/
bulk policy is a base candidate (U-67 note only, base
untouched).
