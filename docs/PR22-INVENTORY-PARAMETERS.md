# PR #22 Inventory Consistency / Mutations — Linux Parameters

Mirror cycle 179 (Dec 5, 2026). Source: Android PR #22, merge
`e70ddb41f7be1b935d86599eabf8c7f04abe2933` (parents `81ff505b` +
`b8257bad`, 2026-12-05T18:36:57Z; 7 files +392/−102; CI #77/#78 +
Publish #96 SUCCESS; release v2.0.0.96 LIVE). The full diff was
read this cycle via the GitHub API (compare `81ff505b...e70ddb41`,
saved in goal hidden_files `scratch-c179-linux/`) and
cross-checked against the s462 audit
(`hidden_files/s462-pr22-inventory-audit.md`). Every value below
is transcribed from that diff; nothing is invented.

## 1. What PR #22 changes (trunk behaviour)

Inventory becomes server-authoritative end to end:

1. **Strict fetch.** `fetchInventoryFolder` FAILS LOUDLY on a
   malformed `FetchInventoryDescendents2` response instead of
   silently skipping records. Missing/invalid folder, missing
   folder list, missing categories, missing items, missing IDs,
   or a child folder/item under the wrong parent all throw
   `IOException`. The requested folder absent from the reply is
   also an error.
2. **Type parsing.** Type fields accept numeric or string form
   (`parseInventoryType` + Aurora-style name tables, with a
   `defaultInventoryType` fallback). `inventoryAssetId` resolves
   `linked_id` → `asset_id` → `shadow_id` XOR the SL link key
   `3c115e51-04f4-523c-9fa6-98aff1034730`.
3. **Stale-descendant purge.** A refresh now PURGES stale
   descendants: folders present locally under a refreshed parent
   but absent from the server reply are removed with their whole
   subtree (`subtreeFolderIds`) — cached items and `loaded`
   entries go too. Previously the folder's contents were replaced
   wholesale but stale child folders survived.
4. **No invented IDs on create.** `createInventoryFolder` /
   `createInventoryFolderAsync` no longer fall back to a
   locally-generated UUID when the service returns garbage:
   `UUID.fromString` throws, and `require(newId != parentId)`.
   The sync variant now `check`s that InventoryAPIv3 is NOT
   available ("Use createInventoryFolderAsync when
   InventoryAPIv3 is available").
5. **Outfit save.** `saveOutfit` switched to
   `createInventoryFolderAsync` (server-assigned folder ID) and
   no longer fabricates linked items with random UUIDs in local
   state; it clears the new folder from local items/loaded so
   the next open re-fetches from the server.
6. **UDP copy is a 501.** `UdpInventoryDataSource.copyFolder`
   throws `AisCapabilityUnavailableException` 501 instead of
   sending a move and returning a fabricated `"udp-copy-..."`
   ID (UDP has no folder copy). `deleteFolder` purges
   descendants first (`PurgeInventoryDescendents`, then
   `RemoveInventoryFolder`).
7. **Strict UUIDs everywhere in UDP.** All UUID parsing is
   strict (`parseUuid` throws `IllegalArgumentException` with
   the bad value) instead of silently skipping the packet;
   `renameFolder` no longer defaults a bad parent to the zero
   UUID.
8. **AIS create validation.** `AisClient.createFolder` requires
   a non-blank server-assigned ID different from the parent,
   else `AisHttpException`.
9. **Retry UI.** Inventory load failures get a Retry button
   (`inventoryLoadAttempt` re-triggers the fetch effect);
   `CancellationException` is rethrown, not swallowed.

## 2. Type tables (verbatim from ViewerSession.kt)

### 2.1 `inventoryAssetType` (asset-name table)

| name | value | name | value | name | value |
|---|---|---|---|---|---|
| texture | 0 | sound | 1 | callcard | 2 |
| landmark | 3 | clothing | 5 | object | 6 |
| notecard | 7 | category | 8 | lsltext | 10 |
| lslbyte | 11 | txtr_tga | 12 | bodypart | 13 |
| snapshot | 15 | jpeg | 19 | animatn | 20 |
| gesture | 21 | simstate | 22 | link | 24 |
| link_f | 25 | mesh | 49 | settings | 56 |
| material | 57 | | | | |

Anything else → −1.

### 2.2 `inventoryType` (inventory-name table)

| name | value | name | value | name | value |
|---|---|---|---|---|---|
| texture | 0 | sound | 1 | callcard | 2 |
| landmark | 3 | object | 6 | notecard | 7 |
| category | 8 | root | 9 | script | 10 |
| snapshot | 15 | attach | 17 | wearable | 18 |
| animation | 19 | gesture | 20 | mesh | 22 |
| settings | 25 | material | 26 | | |

Anything else → −1.

**The two tables DISAGREE on purpose.** `gesture` is asset 21
but inventory type 20; `mesh` is asset 49 but inventory type
22; `animation` is asset 20 but inventory type 19; `settings`
is asset 56 but inventory type 25; `material` is asset 57 but
inventory type 26. Never use one table for the other field.
`wearable` / `root` / `script` are inventory-type names only;
`txtr_tga` / `lsltext` / `link` / `link_f` / `simstate` are
asset names only.

### 2.3 `parseInventoryType(value, nameToType)`

- A Number → its int.
- A String → trim, `toIntOrNull` else the name table
  (lowercased).
- Anything else → −1.

### 2.4 `defaultInventoryType(assetType)`

| assetType | result |
|---|---|
| 0, 12 | 0 |
| 1, 17 | 1 |
| 2, 3, 6, 7 | assetType |
| 4, 10, 11 | 10 |
| 5, 13 | 18 |
| 8..16 | 8 |
| 20 | 19 |
| 21 | 20 |
| 40 | 23 |
| 45 | 24 |
| 49 | 22 |
| 56 | 25 |
| 57 | 26 |
| 58 | 27 |
| 59 | 28 |
| anything else | −1 |

Kotlin `when` matches in order: 10/11 → 10, 12 → 0, 13 → 18
win over the `8..16 → 8` arm; 9, 14, 15, 16 reach it (so
`defaultInventoryType(9) == 8`, not −1). Used when the fetch
reply carries no usable `inv_type`: a parse returning −1
falls back here. Session-test golden: a landmark item with
`type` `"landmark"` and NO `inv_type` resolves to assetType 3,
invType 3.

### 2.5 `inventoryAssetId(item)`

1. `linked_id` present → it (must be a UUID).
2. Else `asset_id` present → it.
3. Else `shadow_id` present and NOT the zero UUID → it XOR the
   SL link key `3c115e51-04f4-523c-9fa6-98aff1034730`.
4. A zero result is dropped (→ no asset id).

**Trunk quirk, pinned:** when `linked_id` is present but zero,
the result is NONE — there is NO fallback to `asset_id` (the
`when` picks the `linked_id` branch, then `takeUnless` zeroes
it). Session-test golden: the landmark item carries
`shadow_id` = `1c115e51-04f4-123c-1fa6-98aff1034731`, which XORs
back to asset `20000000-0000-4000-8000-000000000001`.

## 3. Fetch strictness (lp_inventory_fetch_folder)

Requires a live session + the `FetchInventoryDescendents2`
capability (absent → `IOException` "This region does not offer
inventory fetching"); non-OK HTTP → `IOException` ("Inventory
service answered HTTP `<status>`"). Then, in order:

| condition | error |
|---|---|
| response not a map | "Inventory service returned an invalid response." |
| no folder list | "Inventory service returned no folder list." |
| a record not a map | "Inventory service returned an invalid folder." |
| a folder without an ID | "Inventory service returned a folder without an ID." |
| missing categories or items | "Inventory service returned an incomplete folder listing." |
| a child folder without an ID | "Inventory service returned a child folder without an ID." |
| a child folder under the wrong parent | "Inventory service returned a child folder under the wrong parent." |
| an item without an ID | "Inventory service returned an item without an ID." |
| an item under the wrong parent | "Inventory service returned an item under the wrong parent." |
| requested folder absent from the reply | "Inventory service did not return the requested folder." |

A missing `parent_id` on a child defaults to the requested
folder id (it belongs); a present-but-different parent fails.
`type_default` prefers `"type_default"`, else
`"preferred_type"`. The PR #15 skeleton-merge rule still
stands: when a fetch reports `type_default` −1 for an
already-known system folder, the skeleton's `typeDefault` is
preserved (Trash stays 14, Textures stays 0).

**Deliberate tradeoff (s462 finding 2):** a region returning a
malformed response now fails the WHOLE folder load instead of
showing a partial listing. That is the Aurora-alignment intent
(fail loudly vs silent staleness) and the new retry UI (§7)
mitigates it — but a region with a quirky-but-tolerable
response shape will now read as a hard inventory failure where
it previously half-worked. The Linux shell surfaces the
failure + Retry, never a partial listing.

## 4. Stale-descendant purge (lp_inventory_stale_descendant_ids)

After a refresh, every folder present locally under a
refreshed parent but ABSENT from the server reply is removed
with its WHOLE subtree (`subtreeFolderIds`) — cached items and
`loaded` entries go too. Session-test golden:
refreshing the root while "Projects" is hidden removes
Projects AND its child Drafts, and clears both from `loaded`
and `items`.

## 5. Create rules (lp_inventory_validate_created_folder_id, lp_inventory_sync_create_must_use_async)

- The service reply MUST carry a new folder id: non-blank AND
  different from the parent (case-insensitive). AIS failure is
  `AisHttpException` (status of the response — the session-test
  golden is 201 — "AIS folder creation response did not include
  a new folder ID"); session failure is `require(newId !=
  parentId)` ("Inventory service returned the parent as the new
  folder ID.").
- `extractIdFromResponse` is now called with a BLANK fallback
  (`""`), so a reply with no id yields `""` and fails — it no
  longer silently falls back to the parent id. The PR #15
  pending-id fallback is GONE (superseded; see the header note
  in the PR #15 section).
- The sync `createInventoryFolder` checks that
  InventoryAPIv3 is NOT available ("Use
  `createInventoryFolderAsync` when InventoryAPIv3 is
  available."). The check fires before any packet is built. It
  cannot fire on any existing path (s462 verified: the only
  sync call site is the packet builder + outfit save, and
  outfit save is async now); it only routes future callers.

## 6. UDP rules (lp_inventory_copy_folder, delete order, strict UUIDs)

- **Copy is a 501.** UDP has no folder copy:
  `lp_inventory_copy_folder` MUST fail with 501
  (`AisCapabilityUnavailableException` "Cannot copy inventory
  folder `<id>` to `<target>` over UDP; UDP only supports
  moving folders.") and MUST NOT enqueue a
  `MoveInventoryFolder` packet — the repository test asserts
  the operation log is EMPTY after a rejected copy. No id is
  returned on this path, fabricated or otherwise. The old
  `"udp-copy-..."` fabrication is gone at the source.
- **Delete purges first.** `deleteFolder` sends
  `PurgeInventoryDescendents` FIRST, then
  `RemoveInventoryFolder` (repository-test log order:
  `MoveInventoryFolder`, `CreateInventoryFolder`,
  `PurgeInventoryDescendents`, `RemoveInventoryFolder`,
  `RemoveInventoryItem`).
- **Strict UUIDs.** Every UDP op parses ids with
  `lp_inventory_parse_uuid` (strict 8-4-4-4-12 hex); an invalid
  id throws before any packet is sent (repository-test golden:
  `moveCategory("not-a-uuid", ...)` throws
  `IllegalArgumentException`). `renameFolder` no longer
  defaults a bad parent to the zero UUID.

### 6.1 RESIDUAL invented-ID path (known gap, NOT a symbol)

`UdpInventoryDataSource.createFolder` still returns a
fabricated `"udp-folder-$name-$parentId"` when `packetSender ==
null` (the no-sender / test-offline path only — no packet can
be sent there, so the ID is a local placeholder). Same class of
invented ID this PR removes everywhere else. Any caller
treating it as server-assigned would be wrong. The Linux shell
detects such ids with `lp_inventory_id_is_fabricated_udp`
(also matches the removed `"udp-copy-..."` prefix) and must
refuse them; the base export must never emit one on a live
path. No symbol is declared for the fabrication itself.

## 7. Outfit save (lp_inventory_save_outfit)

Creates the outfit folder via the ASYNC create
(server-assigned id), links each worn item into it with
`LinkInventoryItem` (`linkInvType`: assetType 5 or 13 →
invType 18, else the item's invType), then CLEARS the new
folder from local items/loaded so the next open re-fetches
from the server. NO linked items with random UUIDs are
fabricated in local state anymore. Session-test golden: saving
returns the server folder id
(`00000000-0000-4000-8000-0000000000dd`), its parent is My
Outfits (`00000000-0000-4000-8000-000000000048`), items for it
are null, it is not in `loaded`, and a `LinkInventoryItem`
packet is observed.

## 8. Retry UI (lp_inventory_load_retry_offered) — Linux parameters

Qt 6 `InventoryScreen` (no Qt 6 on this VM — specified, not
built):

- The error area shows the load error text plus a `QPushButton`
  "Retry" (testTag `inventory_retry_load`, right-aligned under
  the error text) exactly when a folder load FAILED and the
  folder is NOT loaded and the failure was NOT a cancellation.
- Clicking Retry bumps the load-attempt counter, which
  re-runs the fetch effect for the same folder — no new state
  is invented.
- A cancellation (thread interruption / session teardown)
  rethrows: it never sets an error, never offers Retry.
- A successful load clears the retry offer (folder in
  `loaded`).
- Keyboard-first: Tab reaches the Retry button, Enter
  activates it, Esc closes the inventory panel. Resizable
  desktop window; no new XDG file (retry state is session
  memory).

## 9. Contract table

| C ABI symbol | kind | trunk source |
|---|---|---|
| `lp_inventory_parse_uuid` | pure | `UdpInventoryDataSource.parseUuid` |
| `lp_inventory_id_is_fabricated_udp` | pure | residual detector (§6.1) |
| `lp_inventory_asset_type_from_name` | pure | `ViewerSession.inventoryAssetType` |
| `lp_inventory_type_from_name` | pure | `ViewerSession.inventoryType` |
| `lp_inventory_parse_type_value` | pure | `ViewerSession.parseInventoryType` |
| `lp_inventory_default_type` | pure | `ViewerSession.defaultInventoryType` |
| `lp_inventory_resolve_asset_id` | pure | `ViewerSession.inventoryAssetId` |
| `lp_inventory_validate_created_folder_id` | pure | `AisClient.createFolder` + `ViewerSession.createInventoryFolderAsync` |
| `lp_inventory_sync_create_must_use_async` | pure | `ViewerSession.createInventoryFolder` check |
| `lp_inventory_fetch_child_parent_matches` | pure | `ViewerSession.fetchInventoryFolder` parent rule |
| `lp_inventory_stale_descendant_ids` | pure | `ViewerSession.fetchInventoryFolder` purge |
| `lp_inventory_delete_folder_packet_order` | pure | `UdpInventoryDataSource.deleteFolder` |
| `lp_inventory_load_retry_offered` | pure | `InfoScreens.InventoryScreen` retry rule |
| `lp_inventory_fetch_folder` | session (LP_NOT_LINKED) | `ViewerSession.fetchInventoryFolder` |
| `lp_inventory_copy_folder` | session (LP_NOT_LINKED; real export: 501) | `UdpInventoryDataSource.copyFolder` |
| `lp_inventory_save_outfit` | session (LP_NOT_LINKED) | `ViewerSession.saveCurrentOutfitAs` |

## 10. Deliberately NOT declared

- No UDP createFolder fabricated-id symbol (the residual,
  §6.1 — detected, never declared).
- No per-folder fetch cache symbol (fetch state IS
  `InventoryState.items` / `loaded`, owned by the PR #15
  section).
- No AIS `createLink` / `updateItem` / `updateCategory`
  symbol (base U-22 verbs, BF-PR15-1 — unchanged by PR #22).
- No inventory-screen widget symbol (the Retry button is Qt
  6 widgets; layout, keyboard-first Tab/Enter/Esc, and the
  resizable window live in §8).
- No Filament/renderer symbol; no wear/attach verb symbol.

## 11. Test vectors (harness)

`tools/pr22_inventory_harness.cpp` — 146 checks, all passing
against the stub:

- V-UUID-1..11: strict parse (canonicalisation, rejections).
- V-FAB-1..5: fabricated-id detection.
- V-TYPE-A1..11 / V-TYPE-I1..11: both name tables, including
  the deliberate disagreements.
- V-PARSE-1..12: numeric-or-name parsing, trim, overflow.
- V-DEFAULT (27 rows): the full `defaultInventoryType` table,
  including the `when`-order subtlety (9 → 8).
- V-ASSETID-1..10: resolution priority, shadow XOR round-trip
  (`1c115e51-04f4-123c-1fa6-98aff1034731` →
  `20000000-0000-4000-8000-000000000001`), zero-linked quirk.
- V-CREATEID-1..6: blank / parent-equal (case-insensitive) /
  valid.
- V-SYNC-1..2: async-required guard.
- V-STALE-1..7: the session-test purge golden (Projects +
  Drafts) and edge cases.
- V-PARENT-1..4: wrong-parent vs missing-parent default.
- V-DELETE-1..4: purge-before-remove packet order.
- V-RETRY-1..5: Retry offered exactly on failed + unloaded +
  not-cancelled.
- V-AIS-1..4: the `AisClientTest` golden (blank fallback,
  extracted parent id rejected).
- V-LANDMARK-1..5: the session-test landmark chain end to
  end (string type, missing `inv_type`, shadow XOR).
- V-SESSION-1..4: session verbs LP_NOT_LINKED.
- V-CONST-1..3: link key, 501 status, 501 equality.

## 12. Live legs (pending — need the .so + Qt 6 + a live session)

- L-PR22-1: strict fetch vs the local OpenSim — malformed
  `FetchInventoryDescendents2` shapes fail the whole load
  (missing folder list, missing categories, child under wrong
  parent, requested folder absent), each with the Retry button
  offered and the retry re-fetching.
- L-PR22-2: stale-descendant purge live — delete a folder on
  the grid, refresh its parent, confirm it and its subtree
  vanish from folders/items/`loaded`.
- L-PR22-3: create folder live — server-assigned id returned,
  never the parent, never a pending id; AIS 201 without a new
  id fails.
- L-PR22-4: UDP copy live — attempt a folder copy with no AIS
  cap, confirm the 501 and an empty operation log.
- L-PR22-5: outfit save live — server folder id, parent My
  Outfits, folder not in `loaded` until re-opened.
- L-PR22-6: Qt 6 build proof (Retry button in the real
  InventoryScreen).
