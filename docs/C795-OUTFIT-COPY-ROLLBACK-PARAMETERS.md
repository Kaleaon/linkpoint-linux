# C795 — FT_OUTFIT outfit-copy rollback (Linux parameters)

Mirror cycle 795. Origin: Android `1aa7509a`
"Fix Library outfit folder type and roll back failed
copies" (exact commit read via PAT; 2 files:
`ViewerSession.kt` + `LibraryAutoCopyBeforeWearTest.kt`;
the c794 queue head).

## What Android did

Library outfit auto-copy before wear created the
personal folder under My Outfits with the default
folder type. It now calls
`createInventoryFolderAsync(personalParentId,
sourceFolderName, folderType = 47)` — FT_OUTFIT — and
the created folder's `typeDefault` is 47. When
materialization reports a `failureMessage` and a fixed
destination folder was created for the copy, it
best-effort purges then removes that folder (each step
swallowing `Throwable` but rethrowing
`CancellationException`) and returns the original copy
failure. Partial copy success keeps the folder; total
success never purges or deletes.

## Linux translation (Qt6 desktop parameters)

- Qt6 inventory/outfits window (mouse + keyboard,
  multi-window, AT-SPI polite announcement, no focus
  steal). Filament/Vulkan untouched; AIS folder
  create/purge/remove are base-session effects over
  the linuxX64/linuxArm64 C ABI — the shell owns this
  plan contract only.
- D-C795-1 create: exactly one folder under the
  personal My Outfits parent, source name verbatim,
  folder type FT_OUTFIT = 47 (never the default type),
  stored `typeDefault` 47; blank parent/name invalid.
- D-C795-2 rollback gate: purge + remove iff total
  failure (failure present, zero items copied) AND the
  destination was newly created fixed for this copy.
  Success and partial success keep the folder; a
  pre-existing destination is never purged/removed.
- D-C795-3 best-effort order: purge strictly before
  remove, each once on exactly the created folder; a
  purge failure still attempts remove; a remove
  failure is swallowed; the original failure is always
  reported. Cancellation propagates and stops later
  steps.
- D-C795-4 consumer: objectName + KEY only, reasons
  ok/kept/rollback/invalid/cancelled, per-reason
  counters, teardown clears and refuses; folder
  id/name and failure text never announced.

## Defects not copied

Default-typed outfit folder; empty folder left behind
on total failure; purging on partial success; purging
a pre-existing folder; remove before purge; purge
failure skipping remove; rollback error masking the
original failure; swallowing cancellation; English
literals in announcements.
