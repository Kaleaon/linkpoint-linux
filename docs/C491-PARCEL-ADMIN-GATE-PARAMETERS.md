# C491 — Parcel-admin permission gating (PR #177b)

Mirror cycle 491 (Linux). Target: Android PR #177 merge
`f9413493` (31 files, +17402/-9821, head `ccd47ea5`,
v2.0.0.346), sub-chunk (b). Cycle 490 landed (a)
confirm/Undo. Semantics read exact via PAT route:
`Models.kt` ParcelGroupPowers/canManageParcel,
`ViewerSession` parcel gate/mutations/revision,
`ParcelAdminScreen` banner/readOnly/enabled/save-wait,
`ParcelPermissionsAndSyncTest` (5 tests). Credits: c490
return confirms, c464 parcel actions, U-62/c419 voice
moderation group powers, c433 parcel derivation.

## Landed

`include/linkpoint_linux/ParcelAdminGate.h` (Qt-free,
D-C491-1..6), C491 C ABI + stub, this doc,
`parcel_admin_gate_harness`, CMake, manifest/version/
README pins.

- **D-C491-1 powers:** 18 named `llgroupmgr.h` bits
  (15–23, 25–29, 33, 34, 37, 48); MANAGE_PARCEL_MASK =
  17 of them — SESSION_MODERATOR (37) excluded.
- **D-C491-2 canManageParcel exact order:** no parcel /
  localId<0 → false; godlike → true; self null/nil →
  false; estate owner == self → true; owner null/nil →
  false; owner == self → true; else group looked up by
  owner id holding ANY mask power. Reason enum returned.
  Session form passes self/groups/estate-covenant owner
  and (Android) never godlike — pinned visibly.
- **D-C491-3 mutation gate:** properties, access list
  (allow=1/ban=2), return objects (owner=2/group=4/
  other=8) denied → no send, no state change. Access
  request is a read, ungated. Terraform gated on Linux
  (Android session-ungated). Disconnected returns a
  result, never throws.
- **D-C491-4 panel plan:** no parcel → waiting, no
  banner; parcel + !canManage → `parcel_readonly_banner`
  (`settings_parcel_admin_readonly_notice`), fields
  read-only, mutating controls disabled, 5 tabs still
  navigable; save also disabled while saving; denied
  save surfaces `settings_parcel_admin_not_authorized`.
- **D-C491-5 simulator sync:** revision starts 0, ++ per
  authoritative ParcelProperties; save captures
  revBefore, waits ≤5000 ms for rev>revBefore →
  confirmed, else timeout status, saving cleared.
  Linux: confirmation must match the saved localId;
  dirty drafts survive same-parcel refresh.
- **D-C491-6 group source:** AgentGroupDataUpdate
  decodes groups[{id, powers U64, acceptNotices,
  contribution, name}]; apply = blank-name fallback,
  distinctBy id first-wins, sorted by lowercased name.

## Linux parameters (translation, never copy)

QDockWidget/QTabWidget parcel panel (multi-window:
gate is per-session, panel per window), read-only
QLineEdit/QTextEdit, disabled QPushButton/QCheckBox
with AT-SPI labelled-by the banner QLabel
(role=status, polite), keyboard-first tab order,
Ctrl+S save only when enabled. No Compose chips/
Snackbar, no touch model.

## Android defects recorded, not copied

Any one mask power grants all management (identity
power authorizes return/access); group lookup by owner
id ignores groupId/ownerIsGroup; godlike bypasses
null self in pure fn yet session never passes it;
terraformLand session-ungated; authorized-but-
disconnected throws; save confirmation accepts any
parcel's revision bump; draft fields reset on simulator
refresh, overwriting unsaved edits; empty
AgentGroupDataUpdate ignored so stale powers survive
leaving all groups; banner omits estate owner.

## Pending (honest)

Qt6 build (absent on VM) + parcel dock wiring (no
surface in `src/` yet — contract-only, labelled), base
linux .so link, live parcel-admin leg. PR #292 queued.
