# C463 — Shopping sheets / safe unpacking UI (PR #117B)

Target: Android PR #117 feature
`c99b1162bce17093b26f8553a67c8a32b4bda3db`, shell half
only: `ObjectBuySheet.kt` +478 (new), `ViewerHost.kt`
+73/-13, `BuildStudioSheet.kt` +135/-11, `InfoScreens.kt`
+34/-4, `InventoryShoppingToolsUi.kt` +20,
`WorldActionSheet.kt` +51/-34,
`ShoppingSheetsAndUnpackTest.kt` +108. Read exact via PAT
route (gh.py GET, GH_LIMIT=1000000, uppercase).

Credited, not duplicated: cycle-461 Linux core
(`InventoryStreaming.h`, remote `b83cb9ec`) —
`buyObjectAsync`, `inventoryDeliveries` (64 DROP_OLDEST),
CRC, Received/Objects folders. C342 shopping-tools
contract also credited. No shopping/inventory/object-
contents Qt surface exists in `src/` (LoginDialog,
SessionController, main only), so this is a Qt-free exact
policy header; wiring is honestly pending.

## Landed

`include/linkpoint_linux/ShoppingSheets.h`:

- `ObjectBuySheetLogic` exact: US-grouped `formatLinden`,
  `remainingBalance`, `isUnaffordable` (free/unknown
  balance never blocked locally), next-owner perms
  Copy/Modify/Transfer (`0x8000/0x4000/0x2000`, empty =
  "No transfer"), `deliverySummary` (Original transfers
  in-world; Contents live to named/"Purchased Contents"
  folder; else Received Items).
- Buy dialog presentation: title blank-fallback, price
  coerced >= 0, balance/remaining formatting (em dash
  unknown, `-L$` negative), confirm enabled iff
  affordable and not submitting, "Processing…" label,
  insufficient-balance line, contents count/empty copy,
  task-item icon kinds by asset type, on-open
  requestTaskInventory + refreshBalance, and the
  `BuyObjectResult` feedback mapping (Sent purchases +
  dismisses; Insufficient/Invalid/Disconnected/exception
  stay open with exact text).
- Entry gates: world buy opens (not toggles) only
  for-sale non-avatar; details Buy iff for-sale, Pay iff
  target id, pay owner null-UUID fallback to object owner.
- Safe unpacking: `Unconfirmed(item, reason, boxLocalId)`
  state; confirmation only for deliveries into the dest
  folder with ids not pre-existing; copy delay 60 ms,
  verify deadline 8000 ms / poll 250 ms / 3 stable ticks
  at a partial count; zero confirmed -> Unconfirmed,
  box KEPT in-world, no delete/fetch; any confirmed ->
  delete + fetch + Done "Verified X of Y". Manual
  Delete Box deletes only when connected, always Idle.
  Banner title/detail/container-role/icon per state,
  Delete Box only on Unconfirmed, dismiss hidden while
  Working.
- BuildStudio contents: container-name fallback
  `Prim #<id>`, Copy to Inventory / Copy & Wear (50 ms
  per item, wear wait 3000/200 ms, fetch only if still
  empty, exact status copy), per-item Copy, remove
  confirmation dialog copy, 48 dp minimum targets.
- Inventory: forced-refresh nonce bypasses the loaded
  guard exactly once, refresh hidden in global search
  and disabled while loading/mutating, "Rez in World"
  (2 m in front) entry, unpack support copy.
- testTag/objectName contract (19 tags) for the pending
  Qt wiring; C463 pure C ABI + stub delegation.

## Linux parameters (D-C463-1..6)

- D-C463-1: desktop translation — resizable QDialog /
  docked panel with mouse + keyboard (Enter = Confirm
  Buy, Esc = Cancel), contents list scrolls; no touch
  bottom-sheet semantics imported.
- D-C463-2: 48 dp Android minima become 48 logical px
  minimum button height in Qt; rows 56, contents cap
  260 retained as initial geometry, user-resizable.
- D-C463-3: polite-status announcements map to
  QAccessible live-region / status bar; container roles
  map to palette roles, no hardcoded hex colours.
- D-C463-4: unpack verification runs on the session
  delivery signal (c461 core); the kept-box state must
  survive dialog close until Delete Box or dismiss.
- D-C463-5: folder creation, copy/wear/rez/delete sends
  and balance state remain session wiring; decision
  structs carry the flags.
- D-C463-6: base untouched (U-67); header is a base
  candidate.

## Pending (honest)

Qt build pending (Qt6 absent), Qt buy-dialog / contents
tab / inventory window / banner wiring pending (no
surface in src/), base .so link pending, live
purchase/unpack leg pending. Contract-only proof:
`tools/shopping_sheets_harness.cpp`.
