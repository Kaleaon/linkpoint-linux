# C843 — Object-buy next-owner permission label l10n (Linux parameters)

Origin: Android `e3e2b16a8c745b19838eac8397128c63bf927c83`
"feat(i18n): localized object-buy next-owner permission labels"
(newest in cd66523e..e3e2b16a; the other commit, e2997c0d
declutter slices 4+9+12, stays queued). `ObjectBuySheetLogic.
formatNextOwnerPerms` hardcoded English Copy/Modify/Transfer/
No transfer under each contained item in the purchase preview.
The helper now takes label parameters (English defaults kept as
the test seam) and the in-dialog caller passes the existing
`upload_perm_copy/modify/transfer` keys plus the new
`commerce_object_buy_perm_no_transfer` key, all 11 locales,
sorted, English byte-identical to the previous labels.

Linux gap was grep-verified: `ShoppingSheets.h`
`formatNextOwnerPerms` still hardcoded the four English labels
and none of the 4 keys appeared in include/docs/tools.

Policy: `include/linkpoint_linux/NextOwnerPermL10nPolicy.h`,
`linkpoint::nextownerperm`, decisions D-C843-1..4, plus the
label-parameter overload in `ShoppingSheets.h` (English
defaults = seam). ABI + stub: `lp_c843_nextownerperm_*` in
`include/linkpoint_base.h` / `tools/linkpoint_base_stub.cpp`.

## D-C843-1 — Catalogue

4 keys x11 KEY-only sorted: `commerce_object_buy_perm_no_transfer`
(new) + `upload_perm_copy`, `upload_perm_modify`,
`upload_perm_transfer` (pre-existing keys reused, never
duplicated under a commerce alias). No conversion in any label;
a label carrying `%` is malformed and refused whole, never
half-formatted. No English production default.

## D-C843-2 — Mask semantics

PERM_COPY 0x8000 / PERM_MODIFY 0x4000 / PERM_TRANSFER 0x2000
(the ShoppingSheets constants). Parts render in Copy, Modify,
Transfer order joined by " · " regardless of bit order;
unrelated bits (including sign) are ignored; no relevant bit
renders the no-transfer label alone, never an empty string.

## D-C843-3 — Label injection + seam

The caller supplies the four resolved labels aligned to the
catalogue; only labels the mask actually needs are consulted,
and a needed blank label shows its KEY (never an empty part,
never an English fallback). `englishSeam` reproduces the
historical English for tests/logs only, byte-identical to the
pre-c843 hardcoded output.

## D-C843-4 — Consumer

Contained-item row renders "typeLabel · perms" in the Qt6
object-buy QDialog (mouse+keyboard, resizable); missing/blank
template or unknown locale shows the KEY itself for that part.
Stable unlocalized objectName `object_buy_next_owner_perms`,
static row text (not a live region), counters
renders/refusals/key-shown; teardown refuses.

## Pending

Qt6/moc object-buy dialog mount + base .so feed (U-66) remain
contract-only; arm64 CI pending; #776 untouched; parked D774+
design chain untouched. Full ctest / build_manifest deferred
(c798-c843 manifest catch-up queued) — light verification only.
Queued: Apple 6c31f349 script-caution/group-notice i18n +
b7d64511 parcel-HUD bar-gating, Android e2997c0d declutter
slices 4+9+12, EEP/typed-reasons, Experiences, object-detail,
NoCapability, GGX, MCP modal.
