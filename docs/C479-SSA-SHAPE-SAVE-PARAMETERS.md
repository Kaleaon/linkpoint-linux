# C479 — SSA shape save + live bake status (PR #304)

Mirror cycle 479 (Linux). Target: Android PR #304
`Save edited shapes to SSA grids with live bake status`, merge
`259a70ea1466eed53c544404cff69161e2b1552f`, head
`dc38899c20593a86b4a53e5bf895e987f9978be3`, base
`f79265aa50d43e96a544b273f21cc10ed704e0c0`, 11 files
+1831/-81, read exact via PAT `gh.py` (GET pulls/304 + files).

## Android semantics mirrored

- Caps: `UpdateAgentInventory` added to `Caps.WANTED` right
  after `NewFileAgentInventory`.
- `AppearanceSyncState`: Idle / Uploading / Baking / Succeeded /
  Failed(message, requiresSaveAsNew=false, retryable=true);
  `isActive` = Uploading|Baking. Exact default messages in
  header. Reset Idle on connect/logout; clear only when inactive.
  Disconnected save/sync/rebake emit Failed("Not connected to a
  grid.") instead of throwing; cancellation rethrown.
  Coordinator emits Baking → Succeeded("Appearance baked on
  grid") / Failed (IO, HTTP, mismatch variants exact).
- `LLWearable` serializer: version preserved (default 22),
  name arg > existing > "My Shape" (CR/LF→space, trim, 63),
  permissions/sale_info preserved else defaults (masks
  7fffffff/7fffffff/00000000/00000000/00082000, sale not/10),
  `type 0`, parameters = existing merged with
  `EDITABLE_SLIDERS` (sliders win), sorted, `%.4f` US locale,
  textures preserved sorted.
- `saveAndSyncShape`: local preview first; non-SSA →
  AgentSetAppearance legacy path; SSA → worn Shape resolution
  (worn item, else COF), no-modify (`PERM_MODIFY` 0x4000) gate
  with requiresSaveAsNew/non-retryable Failed, ViewerAsset fetch
  (`bodypart_id`, 15 s), name "(Edited)"/63 rules, in-place
  UpdateAgentInventory two-step (30 s LLSD `{item_id}` →
  uploader → 45 s octet-stream, state complete, new_asset
  adopted) or NewFileAgentInventory create (bodypart/wearable
  13/18, folder 13, "Edited in Linkpoint Body Shape Studio",
  cost 0, masks 0x7fffffff, wear + COF link, requestBake=false),
  then await SSA bake before Succeeded; bake failure is
  retryable Failed with Retry wording. Missing-cap messages
  exact. Wearable in-place/copy saves sync without re-uploading
  a Shape.
- UI: live sync banner + Retry / Save as New Shape, duplicate
  guard while active, `canSaveInPlace` formula, SaveShapeAs
  dialog, disconnected guards; BoM card live rebake + tappable
  worn chips → detail (slot/BoM/modifiable/required/Edit in
  Studio/Take Off/Close); 18 strings, ≥48dp.

Credits: c350 appearance picker, c420 wearable resolution,
c421 reconciliation, c422 COF sync, c423 AgentWearables
foundation, c476 shape code 0/link fetch, c473 masks.
PR #292/#259 queued.

## Linux parameters (translation, never Compose)

- Qt-free contract `include/linkpoint_linux/SsaShapeSave.h`
  (D-C479-1..6) + C479 C ABI in `include/linkpoint_base.h` +
  stub. Real parse/serialize/route/two-step logic, not stubs
  of the logic itself.
- Appearance `QDockWidget` + `QTreeView` worn list; Body Shape
  Studio `QDialog` with keyboard slider focus; status banner
  `QLabel` + indeterminate `QProgressBar`; Save-as-New
  `QDialog`/`QLineEdit`; worn detail `QDialog`/`QMenu`
  (mouse+keyboard, no bottom sheet); AT-SPI name/state and
  live-region announcements for sync transitions; one app-wide
  sync state across multi-window desktop; Ctrl+S /
  Ctrl+Shift+S. Contract-only: no appearance Qt surface in
  `src/`, no Qt6 on this VM, base `.so` export pending (U-67).

## Defects not copied (D-C479-6)

1. No-modify guard skipped when the Shape item is not loaded
   but a worn itemId exists → in-place overwrite attempted.
   Linux requires known canModify for in-place.
2. Existing-asset fetch failure silently defaults full masks
   and agent creator (permission widening / metadata loss).
3. Local preview applied with no rollback on failure.
4. UpdateAgentInventory absent state + absent new_asset
   accepted as success; Linux requires complete or new asset.
5. Non-retryable HTTP labelled retryable=true.
6. Baking can stick on early return/cancellation; shared
   appearanceBakeJob lets shape save cancel unrelated bakes;
   concurrent saves unguarded.
7. Parser strips permissions/sale_info header tab on
   round-trip (Linux restores canonical tab); name take(63)
   is UTF-16 units; unknown blocks dropped.
8. UI rebake error path calls rebake a second time.
9. No UpdateAgentInventory cap silently creates+wears a new
   item on a plain save instead of informing the user.

## Verification

`tools/ssa_shape_save_harness.cpp` + full suite; counts in
`docs/VERIFICATION.md`. Qt build / base `.so` / live SSA leg
pending, labelled — not claimed.
