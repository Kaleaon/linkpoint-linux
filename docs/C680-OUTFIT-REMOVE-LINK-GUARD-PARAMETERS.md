# C680 — Outfit remove link guard (Linux parameters)

Mirror cycle 680. Origin: Linkpoint-Android
124577fc..07351bd1 (57 commits / 139 files) and
Linkpoint-Apple d755a055..f4762078 (20 / 35), exact via PAT
compare. Genuine bounded delta: Android 285b678f "Restrict
saved outfit item removal to ASSET_LINK entries". The rest
of both bursts stays queued (Apple burst remainder, Find
Original, reminders, data-saver, outfit-swap serialization,
group roster, device-tier propagation, ...).

## Gap

c678 `OutfitItemActionsPolicy` set
`canRemoveFromOutfit = true` unconditionally and always
showed the overflow button. An original asset placed
directly inside an outfit folder (not a link) could be
permanently deleted by "Remove from outfit", and a row with
zero actions showed an empty overflow menu.

## Decisions

- D-C680-1 Classification + resolution: removal iff the
  outfit entry itself is `ASSET_LINK` (24). The resolved
  target's asset type never authorises removal. Link
  folders (25) are structure, not removable contents.
  c678 amended: `ItemInputs.entryAssetType` (defaults to
  link for legacy callers), `resolve()` derives
  `canRemoveFromOutfit` from it, `planDispatch(Remove)`
  re-checks it.
- D-C680-2 Overflow visibility:
  `hasOverflowActions = canAdd || canWearReplace || isWorn
  || canRemoveFromOutfit` (Android verbatim). Empty
  overflow button is hidden, not disabled. A non-link
  wearable keeps Add / Wear (Replace) overflow without the
  destructive Remove entry; a non-link notecard shows
  neither primary nor overflow.
- D-C680-3 Execution guard: non-link rejection happens
  before the connected check and the remove seam is never
  invoked for originals. Link removal uses the link's own
  id, never the resolved target id. Empty id is refused.
- D-C680-4 Consumer: row/removal/rejection counters,
  `shell.outfits.remove_status` status line, stale-row
  re-check (`dispatchStillValid`), teardown refuses work.

## Linux / Qt parameters

Expanded outfit child rows in the outfits panel
(QTreeWidget/QListWidget), primary QPushButton, overflow
QToolButton + QMenu hidden when `hasOverflowActions` is
false, Remove action (`outfit_item_menu_remove`) present
only for link entries, keyboard-first (Tab, Menu key /
Shift+F10, Esc), AT-SPI action labels "<action> <item>".
Desktop mouse + keyboard, multi-window; no touch targets.

## Pending (labelled, not faked)

Qt6/moc build and the real base .so inventory feed are
U-66 pending; this is a Qt-free policy header verified by
the build-manifest harness against the labelled stub.
arm64 full-suite CI pending.
