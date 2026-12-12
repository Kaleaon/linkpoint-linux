# C490 — Confirm-destructive + 5s Undo (PR #177a)

Mirror cycle 490 (Linux). Target: Android PR #177 merge
`f9413493` (31 files, +17402/-9821, head `ccd47ea5`,
v2.0.0.346), sub-chunk (a) only. PR #177(b) parcel-admin
permission gating (`canManageParcel`, GroupPowers,
read-only banner, simulator-sync) is **excluded** — next
cycle. Only the parcel object-return confirmations ride
here. Credits: c473 InventoryTabs QMessageBox no-copy
confirm, ShoppingSheets buy/remove confirm, c486
shape-editor confirm note, c484 destructive HUD actions.
No reusable confirm/undo policy existed on Linux.

## Landed

`include/linkpoint_linux/DestructiveGuard.h` (Qt-free,
D-C490-1..6), C490 C ABI + stub, this doc,
`destructive_guard_harness`, CMake, manifest/version/
README pins.

- **D-C490-1 confirm catalogue (17 kinds):** world/build
  object delete, parcel return others (flag 8) / group
  (flag 4), logout, cache clear current grid / all grids
  / switch-root wipe / clear bucket / clear saved
  passwords, audio bucket clear, shader cache clear,
  delete AO set, rotate MCP token, clear MCP audit log,
  remove saved account, delete pose preset. Every kind
  confirms before mutating; string keys + test tags
  pinned from the Android diff.
- **D-C490-2 dialog plan:** non-blank title/message/
  labels required, error-styled confirm, ≥48 logical-px
  targets, Cancel is default focus, Esc/close dismisses,
  Enter never confirms by default.
- **D-C490-3 confirm session:** one pending request;
  a second request is rejected (never overwrites the
  pending target); confirm fires exactly once; dismiss
  clears without firing; targetless requests refused.
- **D-C490-4 undo catalogue (6 kinds):** contact delete
  (`saveContact(removed)`), bug-reports clear-all
  (`snapshotReports`/`restoreReports`), controls Clear
  Pad + Reset SL Defaults (previous `InputConfig`),
  shape Reset Neutral (previous wearable/params/dirty),
  poser Reset All (`restoreAvatarPose`). Snapshot before
  mutation; no offer for no-ops or without a host.
- **D-C490-5 undo window:** 5000 ms monotonic deadline,
  generation-tagged (a timer can only dismiss its own
  banner), explicit dismiss, Undo strictly before the
  deadline, non-positive timeouts refused.
- **D-C490-6 snapshot merge:** distinct-by-id restore,
  snapshot order first.

## Classic avatar TE slots (same landing)

Checked linux-seed for classic TE constants: they were
**absent, not swapped** (AppearanceWire carried only the
baked map; WearableLinkFetch `kShirt=4` is the wearable
type, not a TE slot). Pinned canonical ETextureIndex
classic slots in `AppearanceWire.h`: shirt=1, pants=2,
upper bodypaint=5, lower bodypaint=6 (head bodypaint 0,
eyes 3, hair 4, skirt 7), with anti-divergence harness
checks barring the swapped Apple assignment (fixed
s1126).

## Linux parameters (translation, never copy)

QMessageBox window-modal to the invoking
QMainWindow/QDockWidget (multi-window: confirm belongs
to its window), `QMessageBox::Cancel` default button,
destructive button role + error palette, AT-SPI
alertdialog with labelled-by/described-by, keyboard
Esc/Tab order Cancel-first. Undo: shell-level
QStatusBar banner per main window (survives dock/tab
navigation) with Undo button + Ctrl+Z + explicit close,
QTimer on a monotonic clock, focus never stolen.
No Compose Snackbar/AlertDialog, no 48dp touch model —
48 logical px is the desktop minimum target.

## Android defects recorded, not copied

`showUndoSnackbar` dismisses whatever snackbar is
current at timeout (old timer can kill a replacement)
and dismisses the previous banner on entry (its Undo
silently lost); no dismiss action; `timeoutMs`
unvalidated; PoserDrawer has no fallback host
(`snack==null` → reset with no Undo) unlike the other
five surfaces; confirm dialog permits blank
title/message, caller must clear pending state
(double-tap re-fire), dismiss label defaults to a
cache-settings string, no default-focus semantics;
pending target overwritable by a second tap; AO dialog
gated on `sets.size>1` at render; contact Undo can
overwrite a contact recreated in the window; bug-report
file restore is best-effort per file; guard tests are
substring source contracts for most surfaces.

## Pending (honest)

Qt6 build (absent on VM) + QMessageBox/QStatusBar
wiring (no surface in `src/` yet — contract-only,
labelled), base linux .so link, live confirm/undo leg.
PR #177(b) parcel gating and PR #292 remain queued.
