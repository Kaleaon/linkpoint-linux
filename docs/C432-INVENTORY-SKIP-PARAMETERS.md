# C432 — ID-less inventory records skipped, not fatal; bug title normalised

Mirror cycle 432 (Dec 10, 2026). Target: Android
`4c662201f22ef8ec7eb7eeae84860309bdd7b9d6`
`fix(inventory): skip ID-less inventory records instead of failing
the fetch` (parent `d51a1c1951203e99bb7db9a1a4cc79b89e9739df`,
3 files +101/-17: core `ViewerSession.kt` +34/-16, shell
`ViewerHost.kt` +4/-1, test `SessionRobustnessTest.kt` +63), read
exact via the PAT route (`gh.py GET`, `GH_LIMIT=1000000`, uppercase
method). Root fact: one malformed `FetchInventoryDescendents2`
record threw `IOException` out of the whole folder load — the
2.0.36 fatal, fingerprint `5f65089e`.

Linux translation: there is **no Qt inventory surface in `src/`**
(`LoginDialog.cpp`, `SessionController.cpp`, `main.cpp` only), so
this lands as a pure C ABI contract for the future Qt inventory
model (a `QAbstractItemModel` over the base `.so`) plus the
diagnostics log. Contract-only, honestly labelled (D-C432-1); no
Qt/session/HTTP/socket verb is declared. The skip policy is a
linkpoint-base candidate (inventory parsing is core work); base
untouched (U-67).

## Contract (`include/linkpoint_base.h`, stub computes for real)

- **Per-record skip** (`lp_inv_skip_record`): at parse time in
  `fetchInventoryFolder`, an aggregate `skippedRecords` counter
  replaces the old fatal `IOException`s. Skipped (+1 each, never
  throws): a top folder record that is non-map or whose
  `folder_id` is missing/non-UUID; a child folder that is non-map,
  whose `category_id` is missing/non-UUID, or whose `parent_id` is
  a valid UUID != the enclosing folder; an item likewise
  (`item_id`, wrong parent). A skipped folder record's
  categories/items are not examined and add no further skips.
  Missing/non-UUID `parent_id` defaults to the enclosing folder —
  **not** a skip (pre-existing rule). A zero-UUID `parent_id` is a
  valid UUID != enclosing, so it *is* a wrong-parent skip.
- **Lists `orEmpty`** (`lp_inv_skip_list_count`): `categories` /
  `items` missing or non-list now read as empty; the old
  "incomplete folder listing" throw is gone and nothing is
  counted. **Gap mirrored as-is (D-C432-2):** a malformed list
  silently clears/prunes that folder's children/items on merge.
- **IDs** (`lp_inv_skip_id_accepted`): only absent/non-UUID IDs
  skip. **Gap mirrored as-is (D-C432-3):** a zero UUID is accepted
  as a folder/category/item ID. Partial-field defaults unchanged;
  an item with missing/zero `asset_id` is kept with a null asset
  (`lp_inv_skip_asset_id`).
- **No dedupe** (`lp_inv_skip_duplicate_folder`, D-C432-4):
  duplicate folder record — last record's items win, child-folder
  updates append; duplicate `category_id` last-wins; duplicate
  `item_id` keeps both items.
- **Still fatal** (`lp_inv_skip_fetch_outcome`): no
  `FetchInventoryDescendents2` cap, HTTP error, non-map response,
  or `folders` absent/non-list ("Inventory service returned no
  folder list.") — all before the loop, no telemetry. Requested
  folder absent from the parsed result (including when its own
  record was skipped) throws "Inventory service did not return
  the requested folder." **before any store update** — sibling
  records in the same response do not land.
- **Merge on success**: the folder's item list is replaced (never
  appended), the folder is marked loaded, child-folder updates
  apply, and known children not returned are **pruned** — so a
  skipped known child is removed. No UI notice in any case.
- **Telemetry** (`lp_inv_skip_telemetry[_message]`, D-C432-5):
  exactly one aggregate call per fetch iff count > 0, fired
  *before* the requested-folder check (a missing requested folder
  still telemeters, then throws):
  `logTelemetry("inventory", "INVENTORY_RECORD_SKIPPED",
  "Skipped N malformed inventory record(s) without a usable
  ID/parent")`. Silent when the recovery manager is null. On
  Linux this maps to the diagnostics log, not a desktop
  notification.
- **Second change — bug-report title** (`lp_inv_skip_bug_title`,
  D-C432-6): the ViewerHost active-error capture title drops its
  `: <message.take(72)>` suffix, becoming `"[<code>] <category>"`
  only, matching `ErrorRecoveryComponents`; the suffix split one
  failure into two fingerprints (`[CAPS_FETCH] caps` vs
  `[CAPS_FETCH] caps: Operation failed…`). Severity
  (`NETWORK_ERROR`), message, and details
  (`attempts=..; details=..`) are unchanged. The message is not an
  input to the resolver by construction. Untested on Android;
  pinned here by harness.

## Decisions

- D-C432-1 contract-only: no Qt inventory surface to live-wire;
  wiring is catch-up, never faked.
- D-C432-2 `orEmpty` silent-clear gap mirrored as-is, flagged.
- D-C432-3 zero-UUID record IDs accepted, mirrored as-is, flagged.
- D-C432-4 no-dedupe semantics mirrored as-is.
- D-C432-5 telemetry aggregate-once, before requested check,
  null-manager silent, no UI notice.
- D-C432-6 bug title is code+category only; message excluded by
  construction.

## Verification

`tools/inventory_skip_harness.cpp` — 156 checks, including the
Android vector `malformedInventoryRecordsAreSkippedNotFatal`
(good child/item land, folder loaded, telemetry code present;
true skip count 4, which Android does not assert — asserted
here), the full kind × defect × parent matrix, `orEmpty`,
duplicates, asset-id, fetch outcomes, telemetry strings, and
title vectors. Android gaps not covered by its test (non-map
records, wrong-parent child, `orEmpty` lists, requested-folder
skipped, title change) are pinned from the diff text.

PENDING (honest): Qt 6 build, base `.so` link, Qt inventory model
wiring (skip surfacing in the diagnostics view), live
malformed-record leg against a real region.
