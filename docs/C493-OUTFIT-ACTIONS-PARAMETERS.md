# C493 — Link-aware outfit actions + typed results (Linux)

Mirror cycle 493: Android PR #149 "Unify link-aware
outfit actions with typed session results", merge
`bc68a81bfa829d4cb06cd6b3ecc72247fec2cce3`, head
`10243d55`, base `5bdff57c`, 10 files +1002/-186.
Read exact via PAT `gh.py` (`GH_LIMIT=1000000`)
`pulls/149` + `pulls/149/files` (all patches).
Credits: c476 WearableLinkFetch (link/effective-type
resolution reused), c456 RLVa, c422 COF sync,
c479/c486 appearance, c473 inventory tabs.

Contract: `include/linkpoint_linux/OutfitActions.h`
(Qt-free, D-C493-1..6), C ABI `lp_c493_outfit_*` +
stub, `tools/outfit_actions_harness.cpp`. **Qt6
wiring PENDING, contract-only labelled** — no
outfit/inventory dock surface exists in `src/` yet;
no Qt build claimed. Base linux `.so` also pending.

## D-C493-1 Typed result

Sealed `OutfitActionResult` (7 kinds) replaces
`WearOutfitResult` (Applied/BlockedByRlva/Failed):
`Success(itemCount=1, detail?)`, `NotConnected`,
`BlockedByRlva(reason?)`, `MandatoryBodyPart(type?)`,
`UnsupportedItem(assetType?, detail?)`,
`NotWorn(detail?)`, `Failed(reason)`.
`isSuccess` only for Success. Boolean delegates are
`result.isSuccess` for wear / takeOff slot / takeOff
item / takeOffOrDetach / wear folder / attach /
detach. Not delegates: `rezInventoryItem` still
returns the rez position and throws disconnected;
rename/delete async originals and
`takeOffWearableItemAsync` still throw.

`formatOutfitActionResult` exact: Success → caller
message (detail ignored); NotConnected → "Not
connected to Second Life. Connect first to make
outfit changes."; blank reason/detail → per-kind
fallback ("Action is restricted by RLVa." / "This
item type cannot be worn, attached, or rezzed." /
"Item is not currently worn." / "Outfit action
failed."); Mandatory → "Cannot remove required
<label|body part> without a replacement.";
non-blank detail passes verbatim.

## D-C493-2 Link-aware classification

`isWearable` = effective type clothing 5 / body part
13; `isAttachableObject` = object 6 / mesh 49;
`isWearableOrAttachable` = either (mesh was already
in the pre-PR helper — the split is what is new).
Effective type via c476: loaded `AT_LINK` (24)
target, else invType inference (22→49, 18→5/13 by
wearable code, 6/17→6, unknown→24). Android vectors
pinned: direct mesh, loaded mesh link, unloaded
mesh link (invType 22), unresolved generic link
(invType -1, neither), shirt link.
`findWornWearable`: first worn entry matching
`linkTargetId(item)` or `item.id`.
`encodeAttachmentPoint(pt, add)` = `(pt & 0x7F) |
(add ? 0x80 : 0)`; 0/Add→0x80, 2/Add→0x82.

## D-C493-3 Session result methods (10)

Connected = state CONNECTED **and** circuit present;
all ten `*Result` methods return `NotConnected` +
error notice "Not connected to Second Life" instead
of throwing.

- **wear**: needs-fetch → RLVa `canAddOutfit` gate,
  then async fetch returning Success(1, "Loading
  linked item …") immediately, or no-cap Failed +
  `AgentWearablesRequest`. Slotless object/mesh
  routes attach with `add = !replace`; other
  slotless → UnsupportedItem. Then RLVa layer gate,
  missing asset → Failed + request, unsynced →
  Failed "Syncing current wearables…", over
  `MAX_WORN_WEARABLES` → Failed; else Success(1,
  "Wearing <name> (<label>)"). Single-layer slots
  always replace.
- **takeOff slot**: mandatory body part →
  MandatoryBodyPart (before RLVa), RLVa →
  BlockedByRlva, empty → NotWorn, else
  Success(layers removed).
- **takeOff item**: worn match, else COF-link
  fallback, same mandatory→RLVa order, else NotWorn.
- **takeOffOrDetach**: body part → Mandatory;
  wearable → takeOff(target), retry takeOff(link id)
  only on NotWorn when ids differ; else detach.
- **wear folder**: RLVa gate replace ?
  `canModifyOutfit` : `canAddOutfit`; load failure →
  Failed + notice; empty → Failed("Outfit folder is
  empty"); unsynced wearables → Failed; applied 0
  with RLVa blocks → BlockedByRlva; else
  Success(totalApplied, `Applied outfit "<name>"`).
- **attach**: `add` defaults to the 0x80 bit already
  in the point; clothing/body part routes wear
  (`replace = !add`); non-object/mesh →
  UnsupportedItem; RLVa add ? `canAddOutfit` :
  `canModifyOutfit && canDetach(point)`; wire point
  encoded, tracker records the wire point;
  Success(1, "Adding/Attaching <name>…").
- **detach**: worn wearable routes takeOff; target =
  COF link assetId, else `linkTargetId(findItem)`,
  else item id; RLVa → BlockedByRlva(detail); else
  Success(1, "Detached attachment").
- **rez**: effective type on the item (unloaded mesh
  link passes as 49), still-link resolved → Failed
  "Open the original item's folder first…";
  unsupported → UnsupportedItem; else Success(1,
  "Rezzed <name> in front of avatar"), packet split
  unchanged (2 m in front).
- **rename/delete folder**: cancellation rethrown,
  other errors Failed + notice; delete = purge then
  remove; Success details "Renamed/Deleted folder".

## D-C493-4 UI unification

Inventory folder row: **Replace (n)** and **Add (n)**
chips (48dp), async `wearOutfitFolderResult`, notice
"Wearing/Added n outfit item(s) from "<folder>"."
or "No wearable or attachable items found in
"<folder>"."; sheet gains Add-to-Outfit row and
Attach-to-Point row opening the shared picker;
object/mesh rows get the inventory icon; detach /
wear / add / take-off rows format typed results.
Shared `AttachmentPointPickerDialog`: Add default,
Add/Replace radio chips (48dp), mode description,
300dp point list (48dp rows), select encodes
(`ptId | 0x80` for Add) and closes, Cancel only.
Outfits screen: typed folder result, BoM card
removable layers take off via callback (fallback
`takeOffWearableResult` formatted), mandatory
badges non-clickable, COF detach via
`linkTargetId` + typed result, rename/delete via
typed results. Save/Rename outfit dialogs use the
shared world-input focus guard, no manual focus
flag. `executeOutfitWearAction`: typed → format,
legacy true/false/other retained.

Linux translation: QDockWidget inventory/outfits +
QTreeView, context menus + keyboard, QDialog picker
with QRadioButton modes + QListWidget points,
status-bar notices, AT-SPI names/roles, focus
cleanup on dialog close, multi-window over one
session model, worker-thread folder load.

## D-C493-5 Strings

6 new keys (`social_info_wear_attach`,
`social_info_add_to_outfit{,_desc}`,
`social_info_choose_attachment_point_mode`,
`social_info_detach_desc`,
`social_outfit_attach_item_title`), 2 reworded
("Wear Outfit (Replace)", "Replaces current
clothing & attachments with this folder"), 1 removed
(`social_info_outfit_items_in_folder`).

## D-C493-6 Defects not copied (12)

(a) wear returns Success before the async link fetch
lands — Linux shows pending; (b) folder Success(0)
(and bool true) when nothing applied and nothing
blocked; (c) attach `add` default differs between
Result (from 0x80 bit) and bool delegate (true);
(d) session error notice + UI formatted notice
duplicate one failure; (e) rez position path
bypasses type/link checks and throws offline;
(f) `takeOffWearableItemAsync` + folder-admin
originals still throw; (g) PR-body BoM AssistChip
claim absent from the diff (button callback only);
(h) mesh already counted pre-PR; (i) picker
Add/Replace labels + descriptions hardcoded,
unlocalized — Linux routes via i18n; (j) legacy
false still reads "Blocked by RLVa"; (k) empty /
unsynced folder failures emit no notice while load
failures do; (l) encode masks point >127 silently.

## Verification

See `docs/VERIFICATION.md` cycle 493 entry.
Qt6 dock/picker wiring + base linux `.so` pending,
contract-only labelled; live outfit leg pending.
