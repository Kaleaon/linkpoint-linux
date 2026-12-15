# C461 — Inventory streaming / CRC / buy core (PR #117A)

Target: Android PR #117 feature
`c99b1162bce17093b26f8553a67c8a32b4bda3db` on `abbdd3dd`
(12 files, +2015/-122 overall). This cycle mirrors ONLY
117A core: `ViewerSession.kt` +286/-18, `Models.kt`
+113, `Messages.kt` +231/-42, `Wire.kt` +2,
`InventoryStreamingAndShoppingTest.kt` +484. 117B
shopping sheets / safe-unpack UI is excluded.

Credited existing Linux: shopping-tools contract
(c342), inventory harnesses (pr15/pr22/favourites/skip),
session controller. No live-packet decoder, CRC, or buy
core existed — `linkpoint_base.h` explicitly noted
UpdateCreateInventoryItem (Low 267) had no decoder.

## Landed (Qt-free exact contract)

`include/linkpoint_linux/InventoryStreaming.h`:

- Item metadata extension with Android defaults
  (creator/owner/lastOwner/group, groupOwned, masks
  base/owner/nextOwner `0x7FFFFFFF`, group/everyone 0,
  saleType/Price, creationDate, crc32) and
  `effectiveCrc32` (stored wins, else computed).
- `LLInventoryItem::getCRC32` exact: UUID CRC = sum of
  four little-endian U32 words of the big-endian UUID
  bytes; field sum incl. `saleType * 0x07073096`.
  Android rez vector CRC pinned `0x7aad497a`.
- Decoders: UpdateCreateInventoryItem Low 267
  (SimApproved, CallbackID after FolderID) and
  BulkUpdateInventory Low 281 (folder S8 type, item
  CallbackID *before* FolderID), S8 asset/inv types,
  null asset -> absent, stored CRC preserved.
- `mergeLiveInventoryUpdate`: empty = no event; null
  folder/item/parent skipped; folder prior
  name/type/parent/version preserved on blank/-1/0;
  item moved out of previous folder, CRC computed when
  0, folder list sorted by lowercase name; delivery
  event = touched folders (incl. folder parents) +
  raw folders/items. Delivery flow capacity 64,
  DROP_OLDEST.
- `receivedItemsOrObjectsFolderId`: typeDefault 50 ->
  6 -> root -> null.
- Buy core (`buyObjectAsync`/`buyObject` pure form):
  disconnected -> invalid (`saleType` 1..3, price >= 0,
  exact reason) -> insufficient balance (exact notice
  text, no packet) -> sent. Contents async creates a
  named folder under Received/Objects (fallback base);
  sync Contents defers async returning Sent(base, no
  notice); other sales destine Objects else base.
  Notice only when price > 0, description
  `Object purchase (Original|Copy|Contents)`;
  ObjectBuy + MoneyBalanceRequest both sent.
  ObjectBuy body: agent/session/group/category,
  count 1, localId, saleType, price.
- RezObject packs authentic metadata (creator/owner
  null -> agent), ItemFlags = flags, masks, sale,
  name/description truncated 254, authentic CRC.
- Fetch metadata helpers: `parseSaleType`
  (not/none/orig/original/copy/cntn/contents/numeric),
  `parseCreationDate` (number, numeric string, ISO
  instant), ObjectProperties sale fields overwrite
  unconditionally (0/0 reset clears for-sale, no latch).
- C461 pure C ABI + stub delegation.

## Linux parameters (D-C461-1..6)

- D-C461-1: desktop Qt shell will surface deliveries
  in resizable inventory windows (mouse+keyboard);
  no touch sheet semantics imported from 117B.
- D-C461-2: XDG data dirs unchanged; no new files.
- D-C461-3: deterministic folder-by-type scan uses
  ordered map (Android map order unspecified) — first
  match by UUID order; flagged divergence risk only
  if duplicate typeDefault folders exist.
- D-C461-4: truncated packets rejected (nullopt)
  instead of Kotlin guard exception; same no-merge
  outcome.
- D-C461-5: folder creation / AIS, payment-notice
  store, balance state, and circuit sends remain
  session wiring; decision struct carries the flags.
- D-C461-6: base untouched (U-67); header is a base
  candidate.

## Pending (honest)

Qt build pending (Qt6 absent), base .so link pending,
live session/Qt inventory wiring pending, 117B UI
pending its own cycle. Contract-only proof:
`tools/inventory_streaming_harness.cpp`.

C610 adversarial repair: SaleFields::isForSale was
`saleType != 0`, so invalid 4+/negative ObjectProperties
sale types counted for-sale (iOS saleType>0 class,
already repaired in WorldTools c607); now only
1 Original / 2 Copy / 3 Contents sell. parseSaleType
number/string likewise normalise invalid or partial
numeric values ("4", "-1", "2junk") to 0 instead of
passing them through. decideBuy already gated 1..3.
