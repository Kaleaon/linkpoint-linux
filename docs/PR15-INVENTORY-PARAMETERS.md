# PR #15 — AISv3 Inventory Mutations + Item Actions: Linux Parameters

Mirror cycle 83 (Dec 2, 2026). Source: Linkpoint-Android remote
main, PR #15 merged `e2a91ee2` (2026-12-03T01:27:39Z,
"feat(inventory): wire AISv3 inventory mutations and item
actions in InventoryScreen", 20 files, +2961/-418 vs first
parent `03109733`). The full diff is saved in the goal
hidden_files `scratch-c83/pr15.diff`. PR #6 content is
EXCLUDED from this cycle (s287 flag still pending — no PR #6
fetch, checkout, build, or mirror).

## What PR #15 does

InventoryScreen becomes a daily inventory workspace. The
session gains an AISv3 mutation path (rename / move / purge
over the `InventoryAPIv3` capability, with a UDP fallback for
grids that refuse or lack it — OpenSim offers no
`InventoryAPIv3` at all) and a matching UDP packet sender
for the live circuit; the HTTP seam gains a generic
`request()` verb (PATCH/MOVE/COPY ride a raw TCP/TLS
fallback on the JVM actual); the inventory model gains
Trash / subtree / breadcrumb / search / move-target
helpers; notecards gain a byte-exact Linden-text parser;
and the screen gains global search, a long-press action
sheet (rename / move / move-to-Trash / delete-permanently /
empty-Trash, all guarded by protected-system-folder rules),
a landmark teleport confirmation, and a UTF-8 notecard
reader with SLurl extraction.

## Qt 6 consumption (Linux parameters)

- **Surface:** an Inventory dock/panel in the Qt 6 shell —
  resizable desktop window, keyboard-first Tab/Enter/Esc,
  XDG config under `~/.config/linkpoint/`. Password is
  never stored (standing Linux rule).
- **Search field:** placeholder "Search loaded folders &
  items…", leading search icon, clear button. Blank query
  shows the current folder's children + items; a non-blank
  query searches ALL loaded folders and items (global
  search, breadcrumb shown per hit as its location).
- **Breadcrumb:** "My Inventory / Builds / Skyboxes" header
  with a back affordance; in global search the header reads
  "Search Results". Navigation path state is the list of
  folder ids from below the root down (root itself = empty
  path); if a parent folder is moved or deleted the path is
  re-validated (drops to the nearest surviving ancestor).
- **Action sheet (long-press / context menu):** entries are
  gated by `lp_inventory_capabilities_for_*` — Rename,
  Move to Folder…, Move to Trash, Delete Permanently…
  (error colour, confirmation dialog), Empty Trash…
  (Trash root only, error colour, confirmation dialog),
  plus primary-tap entries: Teleport to Landmark…
  (landmarks), Read Notecard (notecards), Wear / Attach
  (objects), Wear (clothing / body parts). Protected system
  folders show the note "Protected system folders cannot
  be renamed, moved, or deleted."
- **Rename dialog:** single-line input, prefilled with the
  current name, 63-char cap, blank rejected. **Move
  dialog:** destination picker with its own search field
  (filters by breadcrumb), current folder marked
  "· Current folder", Trash and self/descendants never
  listed.
- **Landmark confirm dialog:** "Teleport to Landmark?",
  name + description, "This landmark has no destination
  asset ID." when the asset id is missing (confirm disabled
  then), "Confirm to start teleporting to this landmark."
- **Notecard reader modal:** loading spinner, error + Retry,
  body text, embedded SLurls extracted as tappable links,
  "This notecard is empty." for an empty body, Close.
  Fetch goes through `ViewerAsset ?notecard_id=<assetId>`
  (25 s timeout, cache key `notecard_<assetId>`).
- **Trash banner:** when viewing Trash, an "Empty Trash"
  affordance; deleting a user folder/item moves it to
  Trash first (when Trash exists and it is not already
  there) — permanent deletion is offered only once in
  Trash or when the grid has no Trash folder.

## Contract map (header → trunk source)

- `LP_CAP_INVENTORY_API_V3` — `Caps.WANTED +=
  "InventoryAPIv3"` (Caps.kt). Absent on OpenSim.
- `lp_http_method_kind` / `lp_http_method_needs_raw_socket`
  — `Http.request()` dispatch (Http.kt): GET/POST/PUT/
  DELETE route to the matching verb, anything else throws
  `UnsupportedOperationException` on the interface default;
  `UrlConnectionHttp` routes all verbs through
  `HttpURLConnection` and catches `ProtocolException` for
  PATCH/MOVE/COPY, re-running them over a raw TCP/TLS
  socket (HTTP/1.1, `Host:` + `Connection: close`,
  Content-Length always sent, chunked + Content-Length +
  204/304 bodies read). `CachingHttp.request` routes
  GET/POST/PUT/DELETE to cached verbs, delegates the rest.
- `lp_ais_category_url` / `lp_ais_item_url` /
  `lp_ais_category_children_url` / `lp_ais_destination_url`
  — `AisClient` (baseUrl = capabilityUrl.trimEnd('/')):
  `POST <base>/category/<parent>` (create, JSON body with
  `name`/`folder_type`/`type_default`/`parent_id` —
  JSON-built, so quotes/backslashes in names are escaped),
  `PATCH <base>/category/<id> {"name": ...}` (rename
  folder), `PATCH <base>/item/<id> {"name": ...}` (rename
  item), `MOVE <base>/item/<id>` with `Destination:
  <base>/category/<target>` (move item, then an optional
  rename when a new name is given), `MOVE
  <base>/category/<id>` with Destination (move folder),
  `COPY <base>/category/<id>` with Destination (copy
  folder), `DELETE <base>/category/<id>` (delete folder),
  `DELETE <base>/category/<id>/children` (purge),
  `DELETE <base>/item/<id>` (delete item).
- `lp_ais_extract_id` — `AisClient.extractIdFromResponse`:
  LLSD-XML first when the body starts with `<`
  (category_id/item_id/folder_id/id, then _embedded
  groups), else JSON (top-level item_id, category_id, id;
  then _embedded items/links/categories; then the
  _embedded map form; empty strings skipped; asset_id as
  map-form last resort). Blank body → fallback id.
- `lp_inventory_*` state helpers — `InventoryState`
  (Models.kt): `isProtectedDefault` (typeDefault != -1),
  `isProtectedFolder` (root or protected), `trashFolderId`
  (typeDefault == 14), `isInSubtree` (cycle-safe),
  `isItemInTrash` / `isFolderInTrash` (strictly below the
  Trash root for folders), `subtreeFolderIds`,
  `folderBreadcrumb` ("—" when unknown, blank name →
  "Folder"), `navigationPathTo`, `children` (name-sorted),
  `searchFolders` / `searchItems` (case-insensitive,
  blank query matches nothing), `eligibleMoveTargets`
  (excludes Trash subtree + self/descendants, root first
  then breadcrumb order).
- `lp_inventory_primary_tap_decision` /
  `lp_inventory_asset_type_label` /
  `lp_inventory_capabilities_for_*` /
  `lp_inventory_visible_is_global_search` /
  `lp_inventory_clean_name` — `InventoryActionLogic`
  (pure, testable UI rules) + `ViewerSession` name rule
  (trim, blank create → "New Folder", blank rename →
  error, take(63)).
- `lp_notecard_extract_body_text` /
  `lp_notecard_encode_linden` — `NotecardParser`
  (inventory/): byte-level scan, "Text length" is a UTF-8
  BYTE count, outer header only at braceDepth <= 1,
  trailing NULs stripped, CRLF → LF, no-header input
  returned whole (BOM skipped).
- `lp_inventory_*` session verbs — `ViewerSession` Async
  surface + fire-and-forget wrappers
  (create/rename/move/trash/remove folder; rename/move/
  trash/remove item; purge folder; fetch notecard text).
  Per verb the session rebuilds the repository (AIS URL
  from capabilities, UDP sender over the live circuit);
  fallback is `AisCapabilityUnavailableException` or an
  `AisHttpException` with status 405/501, nothing else.
  Guards: requireMutableFolder, no-move-into-self-or-
  descendant, blank rename, Trash-missing trash op,
  purge allowed on a protected folder only for
  typeDefault 14/16. Create returns the server-assigned
  id when parseable and != parentId, else the pending
  (client-generated) id. Fetch-merge rule: a
  FetchInventoryDescendents2 answer of type_default -1
  for an already-known system folder keeps the skeleton
  value (Trash stays 14, Textures stays 0).

## Base divergence (BF-PR15-1..BF-PR15-7)

Verified by direct read of local base-seed `9ab9dd4`
(read-only). linkpoint-base U-22 ("AIS3 inventory wiring",
`3afe61c`) already has an AIS3 surface, and it DISAGREES
with the trunk PR #15 shape. The Linux contract pins the
TRUNK shape; reconciliation is the base sessions' work.

- **BF-PR15-1 — no rename/move/purge verbs in base.**
  Base `AisOperations` has `updateItem`/`updateCategory`
  (PATCH with a partial-updates map of LLSD values,
  Boolean result) plus `createLink`, and its KDoc states
  the MOVE-verb shape was "a lineage invention no
  reference implements" and was removed in U-22. The
  trunk ADDS renameFolder/renameItem (PATCH `{"name"}`),
  moveItem (MOVE verb + optional rename), purgeFolder
  (DELETE `.../children`), and keeps moveCategory (MOVE
  verb). Adopt the trunk verbs, or map rename →
  updateCategory and move → UDP only.
- **BF-PR15-2 — fallback policy differs.** Trunk
  `withFallback` falls back on
  `AisCapabilityUnavailableException` OR `AisHttpException`
  405/501, for EVERY op including moves. Base has two
  routers: `routed` (only unavailability → UDP) for
  non-idempotent ops, `routedIdempotent` (ANY
  `AisHttpException` → UDP) for idempotent field-sets —
  and rule 4: moves are NEVER routed, they always ride
  UDP. The trunk's 405-override session test (move folder
  falls back to a UDP MoveInventoryFolder) exercises the
  trunk rule.
- **BF-PR15-3 — session surface differs.** Base
  ViewerSession has suspend create/rename (Uuid args, no
  Async/fire-and-forget pair); a rename of an unknown
  record falls back to `updateItemById`/
  `updateCategoryById` when the cap exists, else throws.
  The trunk has Async + fire-and-forget pairs, a
  requireMutableFolder guard, a 63-char cap, and a
  pending-id swap. Base deletes reconcile a 410 (already
  gone) by removing the local copy and refetching; the
  trunk has no 410 reconciliation.
- **BF-PR15-4 — no InventoryState helpers in base.**
  Base `Models.kt` has none of trashFolderId /
  isProtectedFolder / isInSubtree / isItemInTrash /
  isFolderInTrash / subtreeFolderIds / folderBreadcrumb /
  navigationPathTo / searchFolders / searchItems /
  eligibleMoveTargets — all trunk-new in PR #15.
- **BF-PR15-5 — no NotecardParser in base.** Base has no
  NotecardParser anywhere in commonMain (neither
  inventory/ nor tools/). The byte-level Linden-text
  parser + `encodeLindenNotecard` are trunk-new.
- **BF-PR15-6 — Http.request differs.** Base
  `Http.request` default routes GET/POST only and throws
  for any other verb; "every platform actual overrides it
  with full verb support" and the Linux actual is libcurl
  (design steps 5–7). The JVM `UrlConnectionHttp` raw
  TCP/TLS fallback for PATCH/MOVE/COPY is NOT the Linux
  shape — libcurl sends those verbs natively.
- **BF-PR15-7 — no purge/fetch/trash verbs in base.**
  Base ViewerSession has no `purgeInventoryFolder` /
  `fetchNotecardText` / `trashInventory*`, and base
  `UdpInventoryDataSource` has no purgeFolder/renameFolder/
  renameItem (only moveItem). The Trash-first delete flow
  and notecard fetch are trunk-new.

## Traps (do not "fix" them)

- The AIS base URL is trimEnd('/') — a trailing slash on
  the capability URL builds the SAME category URL.
- `HttpAisTransport` throws `AisCapabilityUnavailable` on
  405/501 ONLY; any other non-2xx is an `AisHttpException`
  that propagates.
- The trunk routes moves over AIS (MOVE verb); base U-22
  says moves ALWAYS ride UDP (BF-PR15-1/2).
- A folder is protected when typeDefault != -1 (the old
  session guard was >= 0 — same result, since -1 is the
  only non-system value); the ROOT is protected too.
- Purge is allowed on a protected folder ONLY for
  typeDefault 14 (Trash) or 16 (Lost and Found).
- A blank rename is an ERROR; a blank create becomes
  "New Folder"; names are take(63).
- The FetchInventoryDescendents2 merge keeps the skeleton
  typeDefault when a fetch reports -1.
- Search is case-insensitive across ALL loaded folders and
  items, but a blank query matches NOTHING — blank means
  "show this folder".
- Eligible move targets exclude Trash AND its subtree and,
  for a folder move, the folder and ITS subtree (no
  cycles); the root sorts first, then breadcrumbs.
- "Text length" is a UTF-8 BYTE count, and only the OUTER
  one at braceDepth <= 1 counts — an embedded item's
  description never matches.
- Notecard decode strips trailing NULs and turns CRLF into
  LF; a raw UTF-8 asset with no Linden header is returned
  whole (BOM skipped).
- MockGrid (test fixture) now reports real typeDefaults in
  FetchInventoryDescendents2 answers — Textures 0,
  Objects 6, Notecards 7, Calling Cards 2 — and serves a
  notecard over `ViewerAsset ?notecard_id=` ("Welcome to
  Mock Isle!\n\nThis is a UTF-8 notecard served over
  ViewerAsset." for UUID(200,3)).
- The merge diff also moves the group-chat echo append
  BEFORE the circuit send and widens the self-echo dedup
  window to -2000..10000 ms (tolerating NTP slews) — a
  PR #5-adjacent fix inside the PR #15 branch, session-
  internal, no symbol.

## Deliberately NOT declared

No Qt symbol; no `OkHttpViewerHttp` symbol (Android-only
OkHttp Http actual — the Linux Http actual is libcurl per
base Http.kt design steps 5–7); no `CachingHttp.request`
symbol (cache layer is base-internal); no group-chat
echo-order symbol; no SLT zone-database symbol; no
wear/attach verb symbol (the action sheet shows
"Wear / Attach" for objects and "Wear" for clothing/body
parts, but PR #15 adds no wear call — the label is
UI-only); no gesture-play symbol (the sheet's Gesture
entry is UI-only); no per-account inventory file symbol
(inventory is session memory + grid state); no
Filament/renderer symbol; no LEAP/camera verb; no
fetch-descendents symbol (the fetch path predates PR #15
— PR #15 only adds the typeDefault-merge rule); no AIS
createLink / updateItem / updateCategory symbol (base
U-22 verbs, BF-PR15-1).

## Live legs (wait on the base .so + Qt 6 + a live session)

- L-PR15-1: AIS create/rename/move/purge against the local
  OpenSim is N/A — OpenSim offers no `InventoryAPIv3`,
  so the live leg is the UDP-fallback path: create →
  CreateInventoryFolder, rename → UpdateInventoryFolder,
  rename item → MoveInventoryItem (in-place), move folder
  → MoveInventoryFolder, delete → Remove*, purge →
  PurgeInventoryDescendents, all observed on the wire
  with local state updated (the session test's
  `openSimWithoutAisV3FallsBackToRealUdpPackets` shape).
- L-PR15-2: 405 override — an AIS endpoint answering 405
  falls back to the UDP packet for that op (session test
  `aisV3Http405AutomaticallyFallsBackToUdpPackets`).
- L-PR15-3: protected folders + cyclic moves blocked
  (rename/move of root/Textures/Notecards/Landmarks/Trash
  throws; moving a folder into itself/descendant throws).
- L-PR15-4: notecard fetch — `ViewerAsset
  ?notecard_id=` returns a Linden v2 payload, body text
  extracted byte-exact (multi-byte UTF-8 golden).
- L-PR15-5: Trash-first flow in the Qt 6 shell — move to
  Trash, then permanent delete with confirmation, then
  Empty Trash (purge) with confirmation; Trash itself
  survives the purge.
