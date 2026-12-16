# C678 — Outfit inline item actions (Linux parameters)

Mirror cycle 678. Origin: Linkpoint-Android
`400e4663..9319d16e` (75 commits/176 files, exact via PAT
compare), genuine user-facing delta `aaa7cce2` "Add inline
per-item actions and overflow menu to expanded outfits"
(`resolveSavedOutfitItemActions` + shared
`SavedOutfitContentsList`). The rest of the burst (calendar
reminders, cellular data saver, mesh/animesh size-cull
exemption, PBR terrain, notification channels, ...) stays
queued for later cycles. Find Original (#1086) stays queued.

Linux gap was real: `OutfitActions.h` owns whole-outfit
wear/take-off results, but an expanded saved outfit had no
per-item primary toggle, overflow menu, worn badge, or
mandatory body-part guard.

## D-C678-1 — Per-item resolution (Android verbatim)

Resolved name falls back to the link name when blank.
Attachment = attachable and not wearable; worn reads the
worn-wearable match for wearables, the attached set for
attachments, false otherwise. Mandatory body part: the
wearable type says so, or a wearable with no type whose
effective asset type is body part (13). Layering: always
for attachments; the type's allows-multiple for wearables,
else effective type is not body part. Take-off/detach needs
worn + not mandatory + wearable-or-attachment. Add needs
layering; Wear (Replace) needs not-worn or layering.
Primary: None / Detach (worn attachment) / Take Off (worn)
/ Add (layering) / Wear. Remove from outfit always offered.

## D-C678-2 — Row projection

Mutations gate = connected and no outfit swap busy; it
disables primary, overflow button, and every menu entry.
Unequip primary/menu additionally need canTakeOffOrDetach,
so a mandatory shape shows Take Off disabled with the
required-body-part state announced (AT-SPI), never hidden.
Worn badge shows exactly while worn. Overflow order: Add,
Wear or Wear (Replace) when layering, Take Off/Detach only
while worn, Remove from outfit (destructive styling).
Qt parameters: `outfit_contents_list` rows, primary
`outfit_item_primary` QPushButton, overflow
`outfit_item_overflow` QToolButton + QMenu (Menu key /
Shift+F10, Esc closes), badge `outfit_item_worn_badge`,
36px desktop targets, action labels "<action> <item>".

## D-C678-3 — Contents list

One shared list for both outfit surfaces (appearance panel
and lookbook), never a per-surface copy. Link-folder
entries (asset type 25) are structure and filtered out.
States: Loading, Empty, Rows — loading wins over empty.

## D-C678-4 — Consumer dispatch

Dispatch plans refuse while the mutations gate is closed
or the action is unavailable, so a stale row cannot fire
past disconnect/swap-busy. Remove targets the outfit
link's own id, never the resolved target UUID. Outcome
banner: non-blank detail wins, else "Wearing X" /
"Added X" / "Detached X" / "Took off X".

## Pending (honest)

Qt6/moc compile of the panel rows, U-63 catalogue
resolution of the outfit item keys, and the base
linuxX64/linuxArm64 `.so` inventory/worn-state feed are
U-66 pending, labelled — no dispatch is faked here.
Arm64 full-suite CI pending. #776 untouched.
