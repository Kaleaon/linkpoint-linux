# C696 — Wearable save snapshot / switch lock (Linux parameters)

Mirror cycle 696. Source: Android `59cccf90..30631c3d`
(71 commits, mostly merge/compile-fix churn), genuine slice
`06d55518` "Fix wearable slot switch during save corrupting
drafts" (`AppearanceEditorTab`). Rest of the burst (GPU cache
invalidation, triplanar cliff, localize presence, themed
dropdown, lookbook outfit actions, ParcelEditDraft) queued.

Linux translation: Qt6 desktop, keyboard/mouse, resizable
multi-window, XDG. Slot selector = QTabBar, stacked layers =
QListWidget, both disabled during save/sync with focus retained
on the dock; Ctrl+S save-in-place, Ctrl+Shift+S save-as-copy,
Esc closes the copy dialog only when not saving; status via
AT-SPI polite live region. Qt6/moc mount + base .so feed
pending U-66 — contract only, not claimed. Arm64 CI pending.

## D-C696-1 — Switch lock
Slot chips and layer chips enabled iff not saving and no
appearance sync active (Android `!savingWearable &&
!isSyncActive` on both). Refused switches never move the
selection or layer choice; they are counted.

## D-C696-2 — Save-in-place snapshot
At click, snapshot slot, item id, display name and an owned
copy of the visual params. Later live edits (params, rename,
programmatic selection moves past the lock) cannot leak into
the in-flight save. Re-entrant begins, sync-active begins and
empty-item begins are refused.

## D-C696-3 — Save-as-copy snapshot
Same snapshot discipline; chosen name is the trimmed draft,
blank falling back to `<snapshot displayName> (Copy)`.

## D-C696-4 — Completion routing + consumer
Completion always routes by snapshot: draft marked for the
snapshot slot/item, layer selection updated under the snapshot
slot (copy only), status names the snapshot
(`Saved <name>` / `Saved and wearing "<new name>"`). Failure
marks no draft, updates no layer, surfaces the error (default
`Could not save wearable`). The lock always releases.
Counters/status key `shell.appearance.wearable_save_status`,
dock `wearable_save_dock`, teardown clears pending + counters.
ABI `lp_c696_wearsave_*`.

Defects not copied: Android shares the wearable object by
reference into the async call (only params copied) — the Linux
snapshot owns params/ids/name by value; no re-entrancy guard
inside Android's click handler beyond button enablement —
`begin*` refuses while pending; copy default name built from
the snapshot name, not the live name.
