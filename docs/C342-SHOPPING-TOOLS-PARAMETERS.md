# C342 — Inventory Shopping Tools: Quick Unpacker + Texture Preview + Notecard Editor + Wear Folder (Linux Parameters)

Mirror cycle 342 (Dec 9, 2026). Source: Android commit a60b1d1c
("feat(viewer): add new UI layout packs and movement preferences",
v2.0.0.106 "Linkpoint 2.0.4", LIVE), parent cea65f1a. This is the
fifth bounded piece of the rest of a60b1d1c (theme data c337,
movement prefs c338, D261 AO c339, ChatLogStore c340,
SavedAccountProfiles c341). Movement enums (c338) and
SavedAccountProfiles (c341) are NOT redone here.

Pinned blobs (fetched fresh via the GitHub API, SHA-verified):
- `InventoryShoppingToolsUi.kt` — blob
  `e9572564b1394f1b530199c857d08d0042772a71` (25,891 B / 608 lines)
- `InventoryActionLogic.kt` — blob
  `0f92479c3d5cf3204428bf1b49edf6e235543d9a` (5,802 B / 155 lines)
- `InventoryActionLogicTest.kt` — blob
  `6d013be903ce627d3a5b57261e9e5c0e67b603c3` (8,219 B / 178 lines)
- `ViewerHost.kt` — blob `a545103611e0f825089b4340a1482bfd01ddaf7e`
  (85,979 B / 1890 lines); `UnpackProgressState` :121-127,
  `unpackProgress` :261, `unpackBoxItem` :1785-1889
- `ViewerSession.kt` (trunk core) — `saveNotecardText` /
  `createNotecardAsync` / `copyTaskInventoryToFolder` /
  `wearFolderOutfitItems` pinned from the a60b1d1c commit patch
  (17,750 bytes; the contents API refuses that file, so no blob
  SHA this cycle — the patch text is the record)
- `InfoScreens.kt` — blob `c4caaec84ac6b2ab6da198a855af014b37b75dac`
  (102,338 B); sheet gating

The C ABI contract is `include/linkpoint_base.h` §C342; the check
is `tools/shopping_tools_harness.cpp` (136 checks). Blob copies
are kept in the Linux goal's
`hidden_files/scratch-c342-linux/`.

## 1. What landed on Android

### 1.1 Quick Unpacker (`ViewerHost.unpackBoxItem`)

Unpacks a boxed inventory object (`assetType == 6`) by rezzing it
briefly in front of the avatar, fetching its task inventory,
copying all contents into a newly created folder of the same name,
then deleting the temporary rezzed box. Progress is a four-state
flow (`UnpackProgressState`): Idle / Working(itemName, stepLabel) /
Done(itemName, summary) / Error(itemName, reason).

Step-by-step, verbatim:

1. Gate: session not CONNECTED → Error, reason
   `"Not connected to a region."` (no rez attempted).
2. `boxName = item.name.ifBlank { "Unpacked Item" }`.
3. Working, step `"Rezzing box in front of avatar…"`.
   Snapshot the scene's localIds; `session.rezInventoryItem(item)`.
   Poll 16 × 300 ms for a new root non-avatar object
   (`parentId == 0`): prefer a name match (ignoreCase) or
   `ownerId == selfId`, else the first candidate. No match →
   Error `"Box did not rez here. Check that this parcel allows
   building/rezzing, or move to a sandbox."`
4. Working, step `"Reading contents inside box…"`.
   `session.inspectObject(localId)`,
   `session.requestTaskInventory(localId)`. Poll 14 × 350 ms for
   `taskInventories[objId]` non-empty.
5. Empty contents → `session.deleteObject(localId)`, then Error
   `"No copyable items were found inside \"<box>\" (it may use a
   touch-to-unpack script — try wearing or touching it
   in-world)."`
6. Working, step `"Creating folder & copying N items…"`.
   `session.createInventoryFolderAsync(parentId, boxName)`,
   falling back to `parentId` itself on failure. For each entry:
   `session.copyTaskInventoryToFolder(localId, destFolderId,
   entry.itemId)` (`MoveTaskInventory`), 60 ms between copies.
7. Working, step `"Cleaning up temporary box…"`. Wait 350 ms,
   `session.deleteObject(localId)`,
   `session.fetchInventoryFolder(destFolderId)`.
8. Done, summary `"Copied N item(s) into \"<box>\"."` (singular
   only for exactly 1).
9. Any exception → Error with the message, or `"Unpacking
   failed."`. Cancellation rethrows and posts nothing.

The banner (`InventoryUnpackStatusBanner`) shows the title
`"Unpacking <name>"` / `"Unpacked <name>"` /
`"Could not unpack <name>"` with the step label / summary /
reason as detail, and offers Dismiss only when NOT Working.
Test tags: `inventory_unpack_banner`,
`inventory_unpack_banner_dismiss`.

Sheet gating (`InfoScreens.kt`): the row `"Unpack Box (Rez &
Copy Contents)"` — supporting text `"Rezzes box, copies
contents into a folder, then cleans up"` — is offered ONLY for
`assetType == 6` objects (test tag
`inventory_sheet_unpack_box`).

### 1.2 Texture preview (`InventoryTexturePreviewDialog`)

Inline modal for inventory texture items (`assetType == 0`).
Primary tap on a texture item now opens this preview (was: the
action sheet — see §4).

- Fetch: `host.textures.awaitTexture(assetId)` — download +
  J2K decode. `assetId == null` → error `"This texture item has
  no asset UUID."`; null decode → `"Could not download or decode
  texture from region."`; null bitmap → `"Texture image buffer
  was empty."`; exception → its message or `"Failed to load
  texture preview."`. Loading label: `"Decoding J2K texture…"`.
  Retry button appears only on error + not loading + assetId
  present.
- Flip: `textureDataToImageBitmap` converts the bottom-up RGBA8
  mip level 0 into an upright ARGB_8888 bitmap — row 0 is the
  bottom (SL v = 0), so rows flip; pixel
  `(a<<24)|(r<<16)|(g<<8)|b`. Guard: `w <= 0 || h <= 0 ||
  rgba.size < w*h*4` → null.
- Zoom: 1x / 2x / 4x presets; pinch/pan zoom clamped to
  `[1, 4]`; pan clamped to ±360 px; pan resets to zero when
  zoom ≤ 1.01; a preset counts as active when
  `|zoom - preset| < 0.25`.
- Alpha: checkerboard toggle (14dp cells) over the surface
  colours; info line `"<w> × <h>px · RGBA (alpha)"` /
  `"RGB opaque"`; UUID row with a Copy button ("Copied" once
  copied). Test tags: `inventory_texture_preview_dialog`,
  `texture_preview_zoom_1x/2x/4x`,
  `texture_preview_checkerboard_toggle`,
  `texture_preview_copy_uuid`, `texture_preview_retry`.

### 1.3 Notecard editor (`NotecardEditorDialog`)

Create or Edit an inventory notecard.

- Modes: `Create(folderId)` — title defaults to `"New
  Notecard"`; `Edit(item, initialText)` — title is the item
  name (not editable).
- `byteCount` = UTF-8 bytes of the body; `isDirty = isCreate ||
  body != initialBody`; `canSave = !saving && (!isCreate ||
  title.isNotBlank())`.
- Create saves via `ViewerSession.createNotecardAsync(folderId,
  name = title.trim(), bodyText = body)`; Edit via
  `saveNotecardText(item, body)`; `onSaved(body)` on success;
  error message or `"Failed to save notecard."`. Saving label:
  `"Saving notecard…"` / `"Saving…"`. Dismiss is blocked while
  saving. Test tags: `notecard_editor_dialog`,
  `notecard_editor_title_input`, `notecard_editor_body_input`,
  `notecard_editor_save_button`.

`createNotecardAsync` (trunk core):
`CreateInventoryItem` (`assetType = 7`, `invType = 7`,
`wearableType = 0`); `cleanName = name.trim().ifBlank {
"New Note" }.take(63)`; `cleanDesc = description.trim()
.take(127)`; 4 polls (450 ms, then 600 ms) for the
server-assigned item (name match ignoreCase, else first new
notecard in the folder); if it never materializes, a synthetic
fallback item is inserted locally (`id = assetId = txId`, the
random transaction id). `bodyText` is uploaded via
`saveNotecardText` only when the item materialized AND
`bodyText` is non-empty.

`saveNotecardText` (trunk core): standard two-step
`UpdateNotecardAgentInventory` capability upload. Step 1: POST
`{"item_id": <id>}` as `application/llsd+xml` (30 s timeout);
non-OK → `"Notecard update request failed (HTTP <status>)."`;
missing `uploader` → the response's error message / state, or
`"Notecard upload denied by region."`. Step 2: POST the
`NotecardParser.encodeLindenNotecard(plainText)` payload as
`application/octet-stream` (45 s); non-OK → `"Notecard upload
failed (HTTP <status>)."`. The response `state` must be
`"complete"` (or absent); otherwise `"Notecard save failed
(<state>)."`. Returns the `new_asset` id; when present the
item's assetId is updated in place and the payload is cached
under `notecard_<newAssetId>`.

### 1.4 Wear folder (`ViewerSession.wearFolderOutfitItems`)

Batch wear/attach every wearable (`assetType` 5, 13) and
attachment (`assetType` 6) item inside a folder — e.g. a
Received Items shopping folder — via
`rezSingleAttachmentFromInv` with `attachmentPt = 0`. Returns
the dispatched count. RLVa `canModifyOutfit()` false posts a
ViewerNotice.Error and returns 0. No items → 0 (the caller
distinguishes "loaded but empty" from "not loaded" only in its
notice wording).

Notices (InfoScreens.kt):
- worn > 0: `"Wearing/adding N outfit item(s) from \"<folder>\"."`
- worn == 0, loaded: `"No wearable items found in this folder."`
- worn == 0, not loaded: `"No loaded wearable items inside
  \"<folder>\". Open the folder first to load its contents."`

Entry points: the `"Wear / Add (N)"` folder chip and the sheet
row `onWearFolderOutfit`.

## 2. Qt 6 consumption (Linux parameters)

Linux parameters for this piece (resizable desktop window,
keyboard-first, XDG config `~/.config/linkpoint/`):

- **Inventory tab — texture preview:** a modal `QDialog` over
  the inventory panel. The preview surface is a `QLabel`/`QImage`
  (ARGB32, flipped upright by
  `lp_texture_preview_rgba8_to_argb8888_upright`); zoom via
  Ctrl+mouse wheel and the 1x / 2x / 4x buttons (48px targets,
  keyboard-focusable, Tab/Enter/Esc); pan by drag when zoomed;
  the alpha checkerboard is a 14px-cell painted background
  toggled by the "Alpha" checkbox; the UUID row is a read-only
  line edit with a Copy button writing to the system clipboard
  (`QClipboard`). Loading shows the indeterminate spinner with
  "Decoding J2K texture…"; error shows the message in the error
  colour with a Retry button (only when an asset id exists).
  Dismiss: Esc / Close button. No pinch gestures on desktop —
  wheel + buttons are the input (keyboard-first).
- **Inventory tab — notecard editor:** a modal `QDialog` with a
  title line edit (Create only), a multi-line plain-text body
  editor (7–14 visible lines, monospace), a live "N bytes
  UTF-8" counter, a "Ready to create" / "Unsaved changes" dirty
  indicator, and Create/Save + Cancel buttons (Save disabled
  per `lp_notecard_editor_can_save`; dialog not dismissible
  while saving). The editor state lives per dialog; the body is
  plain UTF-8 — no rich text, no embedded items.
- **Inventory tab — unpack banner:** a status strip at the top
  of the inventory panel while the flow runs, coloured by state
  (Working: secondary; Done: primary; Error: error) with the
  title/detail from `lp_unpack_title` + the state detail, and a
  Dismiss button only when `lp_unpack_is_dismissable`. The
  banner is polite-status (screen-reader announcement, same
  stance as the C340 chat-log status). The flow itself is
  asynchronous: the shell calls `lp_unpack_start` and polls
  `lp_unpack_state_get` on the UI timer; it never blocks the
  event loop for the 16×300 ms / 14×350 ms waits.
- **Inventory tab — sheet rows:** the action sheet offers
  "Unpack Box (Rez & Copy Contents)" only for `assetType == 6`
  (`lp_inventory_unpack_offered`); "Wear / Attach" stays for
  5/13/6; "Edit Notecard" is a row for notecard items. The
  folder header offers "Wear / Add (N)" with the notice from
  `lp_inventory_wear_folder_notice`.
- **Files:** no new XDG file for this piece. The unpack's
  destination folder is a server-side inventory folder, not a
  local file. Notecard bodies are server assets, not local
  files. (Contrast: ChatLogStore writes
  `~/.config/linkpoint/chat_logs/<account>/transcript.log`;
  SavedAccountProfiles writes
  `~/.config/linkpoint/saved_accounts`; AO writes
  `~/.config/linkpoint/<account>/ao.conf`.)

## 3. Vectors (from the harness)

- **V1 tap:** landmark → teleport confirm; notecard → reader;
  texture → preview; object/sound → action sheet; NULL out
  rejected.
- **V2 gating:** unpack offered for 6 only (0/5/7/13 → no).
- **V3 box name:** `"Boxed Jacket"` verbatim; `""` / `"   "`
  / NULL → `"Unpacked Item"`; over-long name → error, never
  silently truncated.
- **V4 titles:** Working/Done/Error/Idle wordings; bad kind
  rejected.
- **V5 summary:** 1 → singular, 0/5 → plural; negative
  rejected.
- **V6 empty reason:** verbatim string including the em dash.
- **V7 dismissable:** Working 0; Done/Error/Idle 1; bad kind 0
  (fail closed).
- **V8 texture guard:** 2×2 needs 16 bytes; 15 → error; 0/−1
  dimensions → error; 100000×100000 → error (no multiply
  overflow).
- **V9 flip:** 2×2 known pixels incl. alpha 0 / 128 / 255;
  1×1 identity row; NULL/short buffers rejected.
- **V10 zoom/pan:** clamp 0.5→1, 9→4, ±400→±360; reset at
  1.0/1.01, not at 1.02; preset active 1.2/1.0 yes, 1.25/1.0 no
  (0.25 boundary is exclusive), 2.3/2.0 no.
- **V11 info text:** `"2 × 2px · RGBA (alpha)"`,
  `"640 × 480px · RGB opaque"`; zero width rejected.
- **V12 editor:** canSave matrix (create+blank→no,
  create+saving→no, edit+saving→no, else yes); isDirty
  (create→yes, unchanged→no, changed→yes, NULL/NULL→no);
  byteCount counts UTF-8 bytes (`café` = 5).
- **V13 clean name/desc:** trim; blank name → `"New Note"`;
  70-char name → 63; 140-char desc → 127; blank desc → `""`.
- **V14 wear:** 5/13/6 → yes; 0/7 → no; all three notice
  wordings incl. singular/plural.
- **V15 verbs:** all 13 counted verbs return `LP_NOT_LINKED`
  vs the stub; NULL required pointers return
  `LP_INVALID_ARGUMENT`.
- **V16 constants:** rez 16×300 ms, contents 14×350 ms, copy
  60 ms, cleanup 350 ms, checker cell 14dp, name 63, desc 127.

## 4. Traps not copied

- The Android test change is mirrored, not ignored: texture
  used to tap to the action sheet (the old pr15 S6 check);
  a60b1d1c routes it to the preview, and the Android test
  itself changed the expectation. The Linux pr15 S6 check is
  updated in this cycle — a stale check would have failed the
  full suite and hidden the behaviour change.
- The unpack's rez poll is a *preference* order, not a
  guarantee: name match (ignoreCase) or owner == self, else
  the first new root object. A rezzed box whose name differs
  (renamed in inventory) still unpacks via the owner/first
  fallback — but a neighbour's simultaneous rez could be
  picked up as the first candidate. The contract keeps the
  trunk's order; the shell must not assume the picked object
  is the box by name alone.
- `createNotecardAsync`'s fallback item (`id = assetId =
  txId`) is a *local* placeholder when the sim never
  materializes the notecard — its id is NOT server-assigned,
  and a body upload is skipped for it. The Linux verb returns
  the item id; the shell must not treat a fallback id as a
  server id.
- `saveNotecardText` returns the `new_asset` id, which may be
  absent (null) — the item keeps its old asset id then. The
  verb returns `""` for the new asset id in that case, not an
  error.
- The texture preview's zoom preset "active" test is
  `< 0.25`, exclusive — 1.25× is NOT 1x-active. The harness
  pins the boundary.
- The empty-contents error is the *only* unpack error that
  deletes the box first; the no-rez error deletes nothing
  (nothing rezzed). A mid-copy exception leaves the rezzed
  box in-world — the trunk does not clean up on that path.
- The wear-folder count counts *dispatched* attachments, not
  confirmed wears; RLVa-restricted and empty folders both
  return 0 — the caller cannot tell them apart from the count
  alone (only the notice wording differs, and only by the
  loaded flag the shell supplies).
- Kotlin `take(63)` / `take(127)` count UTF-16 units; the C
  stub counts bytes (D-C342-3) — ASCII-identical, a real-.so
  check for astral-plane names.

## 5. Decisions (named in the header)

- **D-C342-1** tap extension (texture → TEXTURE_PREVIEW).
- **D-C342-2** engine shape: counted verbs + pure helpers, no
  per-frame tick; poll constants pinned for the export.
- **D-C342-3** ASCII-only blank/trim + byte take (D-C340-1
  class).
- **D-C342-4** fixed buffers are the ABI bound (D261
  convention).
- **D-C342-5** no ViewerNotice symbol; the shell owns notices.
- **D-C342-6** no texture-store symbol reuse; the preview
  fetch is its own counted verb.

## 6. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM); the dialog/banner/sheet
  layouts above are specified, not built.
- Base `.so` link (no C ABI export yet): NONE of the unpack /
  notecard / wear verbs exist in linkpoint-base — read-only
  check this cycle found only `fetchInventoryFolder` and
  `createInventoryFolder` in base-seed `ViewerSession.kt`. The
  export must add `rezInventoryItem`, `inspectObject`,
  `requestTaskInventory`, `copyTaskInventoryToFolder`
  (`MoveTaskInventory`), `deleteObject`, `createNotecardAsync`,
  `saveNotecardText`, `fetchNotecardText`,
  `wearFolderOutfitItems`, plus the texture fetch behind
  `awaitTexture`. Until then every `lp_*` verb returns
  `LP_NOT_LINKED` and nothing is rezzed, copied, deleted,
  uploaded, or worn.
- Live legs (wait on the `.so` + Qt 6): unpack a real boxed
  object against the local OpenSim (rez → contents → copy →
  cleanup, plus the no-rez and empty-box errors); texture
  preview of a real J2K texture (flip + zoom + checkerboard +
  UUID copy); notecard create/edit round-trip (incl. the
  fallback-item path); wear-folder from a Received Items
  folder.
- QuickPrefsDrawer, login changes, WorldScreen rework, core
  ViewerSession changes, and PresenceAndLogsUi remain queued
  follow-ups for cycles 343+.
