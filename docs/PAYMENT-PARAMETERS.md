# L$ Payment — Linux parameters (mirror cycle 77, Dec 2, 2026)

Confirmed L$ payment modal, PayPriceReply support, and tappable
balance notices, landed on Linkpoint-Android remote main
`a5a82c21` (Merge PR #3, 2026-12-02T20:56:51Z; "feat(payments):
add confirmed L$ payment modal, PayPriceReply support, and
tappable balance notices"). Reference: official viewer
`llfloaterpay.cpp` / `llpayinfo.h` (`PAY_HIDE = -1`,
`PAY_DEFAULT = -2`, `[1, 5, 10, 20]`).

Trunk surface pinned field-for-field (FULL SHAs from the
recursive commit trees of `a5a82c21` vs its first parent
`c5522739` — the merge commit's API file list is truncated;
PR #3 is a **16-file** change, not the 10-file subset in
the original brief):

| File | Blob |
| ---- | ---- |
| `ui/LindenPaymentModal.kt` | `0c47ef92bc796b4278e3504adf290aa6788b2b1f` |
| `ui/LindenPaymentModalTest.kt` | `6ce57e76f70c2da6ab2bfdbf8d229b929af83bdf` |
| `core/ViewerSession.kt` (at target) | `5d3d157117f626810e842831d7205ec838239c86` |
| `core/model/Models.kt` (payment model, NEW in PR #3) | `9f8312b0b616de3491e619422c6509353a4ce3f7` |
| `core/LindenPaymentTest.kt` | `bd1892289e0987044f0b3595778e2135eee08774` |
| `core/net/Messages.kt` | `f5b22335028e2fb6b23c98f0650585ef06921b4f` |
| `core/net/Wire.kt` | `9f3f8096e92b88c7cbd01cbc6624fb45035411dc` |
| `core/scene/SceneStore.kt` | `2fa196f65501232ef94de8327e15f33390ca4e9d` |
| `core/testFixtures/.../mock/MockGrid.kt` | `3bbe9c294277badeb4dd123bda1e840fa353d87d` |
| `viewer/ViewerHost.kt` | `a01a35fc4790f6e621acf9442d81a37f510ff590` |
| `ui/AreaSearchPanel.kt` | `318d93336aa8afadb01c95501592b835d4705b16` |
| `ui/InfoScreens.kt` | `f8d33ecfd4aa7ca8cdf4fa06191a540e55cce940` |
| `ui/PeopleScreens.kt` | `70417e00359927ad89c99c9f3e3f3a2617b5660b` |
| `ui/Root.kt` | `ca74065b5c05fa8adaab9e442ff08c4c590b6b48` |
| `ui/WorldActionSheet.kt` | `b80af454c4b808419aab19e3bd62424fd39c3e59` |
| `res/values/strings.xml` | `2a9437d90467d050795d31bf20c2bc95e71cc296` |

WARNING: read these files at `a5a82c21` only. Android remote
head `c665434c` contains PR #10's merge, which left DUPLICATE
`names`/`requestedNames` declarations in `ViewerSession.kt`
:596-599 — the trunk core does NOT compile at head.

## 1. The model (trunk core — ALL NEW in PR #3)

The payment model types (`ObjectPayPrice`,
`PaymentValidator`, `PaymentValidationResult`,
`PaymentNotice`, `PaymentDirection`/`PaymentStatus`,
`PaymentSubmissionResult`) are ALL NEW in PR #3 — the
brief's "pre-existing in trunk core" was WRONG. Verified
against the first parent `c5522739`: parent `Models.kt` is
689 lines with ZERO payment lines (`grep -ci payprice|
payment` = 0). `app.linkpoint.core.model` (`Models.kt` at
target):

- `ObjectPayPrice(objectId, defaultPayPrice, rawButtons)`:
  `allowCustomAmount = defaultPayPrice != PAY_HIDE`;
  `suggestedCustomAmount = defaultPayPrice.takeIf { it > 0 }`;
  `visiblePresetButtons` = first 4 raw buttons in wire order,
  `PAY_HIDE` (-1) or non-positive omitted, `PAY_DEFAULT` (-2)
  resolving to `DEFAULT_BUTTONS` at the same index;
  `isPayable = allowCustomAmount || visiblePresetButtons.isNotEmpty()`;
  `PAY_HIDE = -1`, `PAY_DEFAULT = -2`, `MAX_PAY_BUTTONS = 4`,
  `DEFAULT_BUTTONS = [1, 5, 10, 20]`.
- `PaymentValidationResult`: `Valid(amount)`, `EmptyAmount`,
  `InvalidAmount`, `BalanceUnavailable`,
  `InsufficientBalance(available, requested)`,
  `SelfTransferNotAllowed`, `CustomAmountHidden`,
  `ObjectNotPayable`.
- `PaymentValidator`: `TRANS_GIFT = 5001`, `TRANS_PAY_OBJECT =
  5008`, `MAX_DESCRIPTION_BYTES = 254` (UTF-8 budget excluding
  the trailing NUL); `parsePositiveAmount` (strictly positive
  integer, rejects zero/negatives/decimals/overflow);
  `validate` in this exact order — resident self-transfer,
  object payability (`!isPayable` → `ObjectNotPayable`,
  custom while hidden → `CustomAmountHidden`), no amount
  (`EmptyAmount` vs `InvalidAmount`), amount < 1,
  balance unknown → `BalanceUnavailable`, over-balance →
  `InsufficientBalance(balance, amount)`, else `Valid`;
  `sanitizeDescription` (trim + UTF-8 truncate on code-point
  boundaries within 254 bytes).
- `PaymentDirection` (`OUTGOING`/`INCOMING`/`SYSTEM`),
  `PaymentStatus` (`SENT`/`CONFIRMED`/`RECEIVED`/`FAILED`),
  `PaymentNotice(id, direction, status, targetId, targetName,
  isResident, ownerName?, amount, description, simulatorMessage,
  balanceAfter?, timestampMs)`,
  `PaymentSubmissionResult` (`Sent(notice)` / `Rejected(reason)` /
  `Disconnected`).

Session verbs (`ViewerSession.kt` at target):

- `requestObjectPayPrice(objectId, knownOwnerId?, timeoutMs =
  4000)`: sends `RequestPayPrice` (Low 161) + `requestObject
  PropertiesFamily` (Medium 5 → Medium 10) + owner
  `UUIDNameRequest`, awaits `PayPriceReply` (Low 162); on
  arrival stores `ObjectPayPrice` in `payPrices` and completes
  the waiter. Returns null on timeout / disconnect.
- `submitConfirmedPayment(targetId, targetName, amount,
  isResident, ownerName?, description, usingCustomInput)`:
  refuses when disconnected; validates via
  `PaymentValidator.validate` (object pay price looked up from
  the stored `PayPriceReply`); on `Valid` builds a `SENT`
  notice (prepended, log capped at `MAX_PAYMENT_NOTICES =
  100`), sends `MoneyTransferRequest` (Low 311, `TRANS_GIFT`
  5001 resident / `TRANS_PAY_OBJECT` 5008 object) with the
  description sanitized (resident-only; `""` for objects),
  then immediately sends `MoneyBalanceRequest` (Low 313) and
  writes `Paid L$ <amount> to <name>` to system chat.
- `refreshBalance()`: sends `MoneyBalanceRequest` (Low 313).
- `payObject(targetId, amount, ...)` — the old unguarded
  path is now RE-GATED through `submitConfirmedPayment`:
  the function still exists, but it delegates to the
  gated submit and throws `IllegalArgumentException` on
  `Rejected`. The unconfirmed *call site* in
  `WorldActionSheet` is gone (the trunk's test asserts
  `session.payObject(` no longer appears there). The C ABI
  declares NO single-tap pay symbol either (see §7).
- Incoming `PayPriceReply` → `ObjectPayPrice(m.objectId,
  m.defaultPayPrice, m.buttons)` into `payPrices` + waiter
  completion; incoming `MoneyBalance` updates `balance` and
  fills `balanceAfter` on just-sent outgoing payments
  (→ `CONFIRMED`); incoming transaction info builds
  `PaymentNotice` entries (outgoing matched by source id,
  incoming by destination).

Wire numbers: `RequestPayPrice` Low 161 (body = one
`ObjectData` block, ONLY the 16-byte ObjectID, reliable),
`PayPriceReply` Low 162 (UUID + s32 DefaultPayPrice + u8
button count + s32 buttons), `MoneyTransferRequest` Low 311
(zerocoded, reliable), `MoneyBalanceRequest` Low 313,
`MoneyBalanceReply` Low 314.

## 2. Linux parameters

- **Window**: the payment dialog is a resizable Qt 6
  `QDialog` (child window of the main window, modal to it);
  the balance & payments dialog is a second resizable child
  window. Neither is a fixed-size phone sheet — desktop
  resizing, maximise, and multi-monitor placement apply.
- **Keyboard-first**: `Tab` / `Shift+Tab` move through
  preset buttons → custom amount → note → Review/Confirm;
  `Enter` activates the focused default button (Review on
  ENTRY, Confirm Pay on CONFIRM); `Esc` cancels the modal
  (ENTRY) or steps back to ENTRY (CONFIRM) — never sends.
  Preset buttons are real buttons, not chips requiring a
  pointer; the custom amount field accepts digits only
  (max 9 digits, sanitized on input).
- **XDG config**: payment preferences (none yet — the modal
  carries no persisted payment setting) live under
  `~/.config/linkpoint/` when one is added; the session
  payment-notice log is IN-MEMORY ONLY (max 100, newest
  first) and is cleared on logout, exactly as the trunk's
  `_paymentNotices` is cleared in `ViewerSession` reset.
  Nothing payment-related is written to disk by this chunk.
- **Secrets**: the L$ balance is session state, never stored;
  no password, session key, or credential crosses the
  payment surface; the payment note is sanitized to 254
  UTF-8 bytes and sent only inside the confirmed
  `MoneyTransferRequest`. No balance or notice is logged to
  the app log (the diagnostics redactor strips session keys;
  amounts are not credentials but are not logged either).
- **Per-install device id**: the shell owns its device id
  (login surface); no device-id symbol is declared here.

## 3. Preset mapping table

`lp_payment_visible_presets` / `lp_payment_custom_allowed` /
`lp_payment_suggested_custom` mirror
`LindenPaymentModalDefaults` exactly:

| Target | PayPriceReply | Visible presets | Custom input | Suggested custom |
| ------ | ------------- | --------------- | ------------ | ---------------- |
| Resident | — (none needed) | `[1, 5, 10, 20]` | always visible, starts `""` | none |
| Object, reply pending | none yet | none (loading state) | hidden (loading) | none |
| Vendor `llSetPayPrice(PAY_HIDE, [75, PAY_HIDE, 150, PAY_DEFAULT])` | `default=-1`, raw `[75, -1, 150, -2]` | `[75, 150, 20]` | hidden | none |
| Tip jar `llSetPayPrice(25, [25, 50, 100, 250])` | `default=25`, raw `[25, 50, 100, 250]` | `[25, 50, 100, 250]` | visible, prefilled `"25"` | `25` |
| Core vector `[50, 100, PAY_HIDE, PAY_DEFAULT]`, `default=-1` | `default=-1` | `[50, 100, 20]` | hidden | none |
| Unconfigured prim, all `PAY_DEFAULT` | `default=-2`, raw `[-2, -2, -2, -2]` | `[1, 5, 10, 20]` | visible | none |
| Locked object, all `PAY_HIDE` | `default=-1`, raw `[-1, -1, -1, -1]` | none | hidden | none — NOT PAYABLE |

Rules that are easy to get wrong: `PAY_DEFAULT` resolves to
`DEFAULT_BUTTONS` at the SAME index (slot 3 → 20, not a
fallback list); `PAY_HIDE` on `DefaultPayPrice` hides custom
input but the object stays payable while any preset is
visible; a `NULL` pay price yields ZERO presets (loading
state — never invented buttons) and skips the payability
checks in `lp_payment_validate`; only the first 4 raw
buttons are read.

## 4. The confirm gate (the rule this chunk exists to enforce)

ENTRY → CONFIRM is an explicit two-step flow so
`MoneyTransferRequest` is NEVER sent on a single tap:

1. ENTRY: the user picks a preset or types a custom amount
   (digits only, max 9). The Review button is enabled only
   when `lp_payment_can_advance(ENTRY, validation)` — ENTRY
   step AND a `Valid` draft.
2. CONFIRM: the dialog shows recipient name, object owner
   name (objects), exact L$ amount, and balance-after. The
   Confirm button is enabled only when
   `lp_payment_can_transmit(CONFIRM, validation)` — CONFIRM
   step AND a `Valid` draft. A `Valid` draft in ENTRY may
   NOT transmit.
3. `lp_payment_submit(..., confirmed)` enforces the gate in
   the ABI itself: `confirmed == 0` returns
   `LP_ILLEGAL_STATE` and sends NOTHING — even against the
   stub, before any link. The refusal is not only a dialog
   behaviour; no caller can reintroduce a single-tap
   transfer through this ABI. `confirmed == 1` is only ever
   passed after the user pressed Confirm on the CONFIRM
   step.

Balance validation happens on confirm (and on review):
unknown balance → `BalanceUnavailable` ("Waiting for your
L$ balance… Tap Refresh to retry"); over-balance →
`InsufficientBalance` naming both amounts. The balance is
refreshed when the modal opens (`MoneyBalanceRequest` Low
313) and by the Refresh button.

## 5. Entry points (Linux translation of the trunk call sites)

| Trunk call site | Linux entry point |
| --------------- | ----------------- |
| `ViewerHost.openPaymentModal` | `PaymentDialog::open(target)` — the single modal entry; target is Resident (UUID + name) or InWorldObject (UUID + name, localId, ownerId) |
| `PeopleScreens` Friends + Radar (2 sites) | People / Friends list context action "Pay L$…", Radar row context action "Pay L$…" |
| `InfoScreens` ProfileDialog | Profile dialog "Pay L$…" button |
| `WorldActionSheet` (object context) | 3D-view object context menu "Pay…" — opens the modal; the old single-tap pay path is gone |
| `AreaSearchPanel` | Area Search result row "Pay L$…" |
| `Root` top-bar balance pill (`topbar_balance_pill`) | Top-bar `L$ <balance>` pill (all layout packs) — tappable, opens the Balance & Payments dialog (`lp_payment_notice_open`) |
| `Root` mounts `LindenPaymentModal` + `BalanceAndPaymentsDialog` | Main window mounts both dialogs; only one payment modal at a time |

The Balance & Payments dialog shows the live balance (with
Refresh), the session notice list (newest first, signed
amounts `-L$`/`+L$`, status Sent/Confirmed/Received/Failed,
owner + balance-after + time + note), and an empty state
("No payment notices this session"). Notices are tappable
rows in the Qt sense (selectable, keyboard-navigable); they
do not re-send anything.

## 6. Qt 6 consumption (specified, not built — no Qt 6 on this VM)

- `PaymentDialog` (`QDialog`): recipient/object + owner +
  live balance card with Refresh; loading state while
  `PayPriceReply` is pending (objects only); load-failed
  state with Retry; not-payable state with Close only;
  ENTRY step (preset buttons, custom amount field, resident
  note field, inline validation line, Cancel / Review);
  CONFIRM step (summary card: recipient, owner, exact
  amount, balance-after, note; Back / Confirm Pay L$ N).
  Test tags mirror the trunk (`payment_preset_<amt>`,
  `payment_custom_amount_input`, `payment_review_button`,
  `payment_confirm_send_button`, …) as Qt object names.
- `BalanceAndPaymentsDialog` (`QDialog`): balance card +
  Refresh, notice list (max 320 px tall, scrollable),
  Close. Opened from the top-bar pill and from the
  payment modal's balance card.
- Both dialogs use the layout-pack theme (no hard-coded
  colours), 44 px minimum touch/keyboard target heights
  where the theme provides them, and live-region
  announcements for validation errors (Qt accessible
  descriptions).

## 7. Deliberately NOT declared

- No single-tap `payObject` symbol — the trunk re-gated
  `payObject` through `submitConfirmedPayment` in PR #3
  and removed the `WorldActionSheet` call site; the C ABI
  must not reintroduce an unconfirmed path. The only send
  verb is the gated `lp_payment_submit`.
- No raw `MoneyTransferRequest` builder symbol — the packet
  is built inside `lp_payment_submit` only, after the gate.
- No live-transfer test symbol — sending real L$ is
  Joe-gated; verify with vectors + harness only (see §8).
- No `PayPriceReply` decode symbol on the shell side — the
  decode lives in base (`Incoming.PayPriceReply`); the shell
  receives `LpObjectPayPrice` from `lp_payment_request_price`.
- No per-install device-id, password, or balance-persistence
  symbol (see §2).

## 8. Verification (harness)

`tools/payment_harness.cpp` (92 checks, P1–P12) against the
labelled stub; compiles clean (`g++ -std=c++17 -Wall
-Wextra`, zero warnings) and runs with 0 failures:

- P1 resident defaults + no-reply loading state (9);
- P2 vendor vector (4); P3 tip-jar vector (4);
- P4 core vectors incl. all-`PAY_DEFAULT` and locked (9);
- P5 digit sanitize incl. `"-12.5 L$" → "125"` and 9-digit
  cap (6); P6 positive-amount parse incl. overflow (9);
- P7 draft amount, custom-wins-over-preset (7);
- P8 validate in trunk order incl. self-transfer-first and
  over-balance `InsufficientBalance(500, 501)` (13);
- P9 confirm gates incl. ENTRY+Valid may NOT transmit (7);
- P10 validation messages incl. both amounts named (9);
- P11 description sanitize: trim, 254-byte ASCII cut,
  multi-byte code-point-boundary cuts (6);
- P12 session verbs fail honestly; unconfirmed submit →
  `LP_ILLEGAL_STATE`, confirmed submit → `LP_NOT_LINKED` (9).

One documented divergence: the trunk's
`sanitizeDescription` trims Unicode whitespace; the C
helper trims ASCII whitespace — the 254-byte budget and
the code-point-boundary rule are identical.

## 9. Base follow-up (base-side, NOT decided here)

Local base-seed `9ab9dd4` (read-only; U-67 in flight there)
has the wire numbers (`Wire.kt`: `RequestPayPrice` 161,
`PayPriceReply` 162, `MoneyTransferRequest` 311,
`MoneyBalanceRequest` 313, `MoneyBalanceReply` 314) and the
`Messages.kt` builders for `moneyTransferRequest` and
`moneyBalanceRequest` — but NO `Incoming.PayPriceReply`
decode, NO `requestPayPrice` builder, and NO
`ObjectPayPrice` / `PaymentValidator` / `PaymentNotice` /
`PaymentValidationResult` / `PaymentSubmissionResult` /
`PaymentDirection` / `PaymentStatus` model types in
commonMain. Those live in the Android trunk core
(`core/model/Models.kt`), not in linkpoint-base. Until the
base lands the payment model + `PayPriceReply` decode +
`RequestPayPrice` builder in commonMain (or exports them
some other way), `lp_payment_*` session verbs cannot be
served by the `.so` — the header stays a documented target
contract. The base C ABI export is the standing Linux
blocker; base-seed untouched this cycle.

PR #18 (cycle 86) adds group-name follow-ups on top of this
one: base has no `UUIDGroupNameRequest`/`UUIDGroupNameReply`
(Low 237/238), no `_groupOwnedObjects` bookkeeping, and no
group-owned branch in owner-name resolution — see
`docs/PR18-PAYMENT-GROUP-PARAMETERS.md` §5 (BF-PR18-1..BF-PR18-3).
The Medium number in §1 above was also corrected this cycle
(Medium 5 → Medium 10, not Medium 9).

## 10. Live legs (all wait on the `.so` + Qt 6)

- L1 (vendor): scripted vendor via `llSetPayPrice` on the
  local OpenSim — presets resolve per §3, custom hidden,
  confirm sends `MoneyTransferRequest` 5008; balance drops
  by the amount, notice appears `SENT` → `CONFIRMED`.
- L2 (tip jar): presets + custom prefilled 25; custom
  amount 30 sends 5008 with amount 30.
- L3 (resident): gift 5001 with note; self-transfer refused
  locally, no packet.
- L4 (gates): single-tap / ENTRY-submit attempts send
  nothing; over-balance and locked-object refusals send
  nothing; balance refresh updates the pill.
- L5 (notices): balance pill opens the dialog; notices
  list newest-first, capped at 100; logout clears it.
  All five wait on the `.so` link (+ Qt 6 for the widget
  legs). L1–L3 send REAL L$ on the grid — Joe-gated; on
  the local OpenSim they move test L$ only, and only with
  his go-ahead for a live session.
