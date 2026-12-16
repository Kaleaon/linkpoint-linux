# C681 — Empty Lost and Found (Linux parameters)

Mirror cycle 681. Origin: Linkpoint-Android
19c87d5a..ba6ec021 (68 commits / 184 files) and
Linkpoint-Apple 514dde99..dc303ceb (14 / 109), exact via
PAT compare. Genuine bounded delta: Android 61cf359f
"Add Empty Lost and Found to inventory toolbar and action
sheet". The rest of both bursts stays queued (inventory
creator/UUID search, haptics, offline hub, L$ ledger,
radar/group/friends search-sort, Apple spatial audio,
base write verbs, Revyl recipe, ...).

## Gap

Linux CofTrashGuards knew `canEmptyTrash` only. Lost And
Found was bulk-delete protected with no empty action, and
no FT16 identity resolution excluding Library folders.

## Decisions

- D-C681-1 Identity + caps: `lostAndFoundFolderId` is the
  first typeDefault-16 folder outside Library (Android
  verbatim). Root iff non-library and (type 16 or id
  matches the resolved id); subfolders, Trash, custom and
  Library type-16 folders never qualify. The root stays
  protected — no rename/move/move-to-trash/permanent
  delete, bulk-delete protected — yet may create
  subfolders and empty itself with confirmation.
- D-C681-2 Tab context: toolbar Empty action only in a
  direct personal folder view (All tab, not global
  search, not recent) on the root. Search keeps root
  identity but hides the action; recent/Library expose
  neither identity nor action. Create-in-folder is
  preserved on the root.
- D-C681-3 Execution guard: non-root/Library rejection
  happens before the connected check and the purge seam
  is never invoked. An unconfirmed request only opens
  the confirm dialog. Purge uses the Lost And Found
  folder's own id, never Trash's. Stale dispatch
  re-resolves identity before purging.
- D-C681-4 Consumer: toolbar/action-sheet/dialog
  projection (destructive confirm, cancel is a no-op),
  counters, `shell.inventory.empty_lost_and_found_status`
  status line, teardown refuses work.

## Linux / Qt parameters

Inventory panel QToolBar action
`inventory_empty_lost_and_found` plus context-menu entry,
destructive QMessageBox confirm
(`inventory_empty_lost_and_found_dialog`), keyboard-first
(Tab, Menu key / Shift+F10, Esc cancels), AT-SPI label
"Empty Lost and Found". Desktop mouse + keyboard,
multi-window; no touch targets.

## Pending (labelled, not faked)

Qt6/moc build and the real base .so purge feed are
U-66 pending; this is a Qt-free policy header verified by
the build-manifest harness against the labelled stub.
arm64 full-suite CI pending.
