# C808 — Buy-land validation reason l10n (Linux parameters)

Origin: Android `a9d51b36` "i18n(commerce): localize buy-land
validation reasons" (`452874dd..a9d51b36` 1c/13f; Apple
`c3a609af..ba46bc63` conditional-import + encapsulation only,
no Linux contract). Linux gap grep-verified: none of the
`commerce_buy_land_validation_*` keys nor
`commerce_buy_land_rejected` existed.

Linux translation: Qt6 desktop, mouse+keyboard, multi-window,
Filament on Vulkan over linkpoint-base linuxX64/linuxArm64 C
ABI. Buy-land and estate tools are Qt dialogs; the KEY
contract is shared, no Compose parameter is copied.

## Decisions

- D-C808-1 catalogue: 12 keys, sorted, KEY-only —
  `commerce_buy_land_rejected` (pre-existing upstream
  wrapper, `%1$s` exactly once) plus 11 new
  `commerce_buy_land_validation_*` keys x11;
  `insufficient_balance` and `missing_group_power` take
  `%1$s` exactly once, the other nine take zero args.
- D-C808-2 reason mapping: Valid resolves to empty text
  with no key and is never wrapped or announced; each of
  the eleven failure reasons maps to exactly its own key;
  an unknown reason code is invalid, never defaulted.
- D-C808-3 arguments: the insufficient-balance arg is the
  locale-formatted L$ shortfall supplied verbatim
  (formatting upstream; blank formatted amount invalid);
  the group name is inserted verbatim, never localized;
  templates missing/duplicating `%1$s` or carrying another
  conversion are invalid; the rejected wrapper embeds the
  resolved validation text exactly once — the same text
  shown inline for BUY_PASS and wrapped for buy/estate.
- D-C808-4 consumer: missing locale shows the KEY itself;
  stable Qt objectNames never localized; polite AT-SPI
  announcement is the message alone; counters per surface
  plus unknown-key; teardown clears and refuses.

Defects not copied: hardcoded English reasons, English
masking a missing locale, reason/key swap, Valid wrapped as
a rejection, shortfall/group arg dropped, duplicated or
localized, localized objectNames.

Pending: Qt6/moc buy-land + estate-tools mounts and base
.so feed are U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Verification light only this cycle
(disk 50 GB, below the 55 GB floor): strict ASan+UBSan
policy replica + stub syntax; full ctest and
build_manifest/count catch-up deferred above floor
(c798-c808).
