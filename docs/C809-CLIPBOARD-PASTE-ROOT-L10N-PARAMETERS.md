# C809 — Clipboard paste root-folder fallback l10n (Linux parameters)

Origin: Android `fc103711` "i18n(inventory): localize
clipboard paste root-folder fallback"
(`a9d51b36..6d03a6f5` 5c/80f; Apple
`ba46bc63..eb5b93b8` Experiences UI queued, not this
chunk). Both clipboard paste notices fell back to
hardcoded English "My Inventory" for a blank target
folder name; the fix reuses the existing
`inventory_picker_root_my_inventory` key (already x11
locales) in both the copy-paste and paste-as-link
notices. Linux gap grep-verified: none of the six keys
existed.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. The inventory clipboard bar
is a Qt widget; the KEY contract is shared, no Compose
parameter is copied.

## Decisions

- D-C809-1 catalogue: 6 keys, sorted, KEY-only, zero
  new keys — five pre-existing
  `inventory_clipboard_pasted*` notice keys plus the
  reused `inventory_picker_root_my_inventory` (zero
  args); singular notices take `%1$s` item + `%2$s`
  folder, plural notices `%1$d` count + `%2$s` folder,
  partial `%1$d` succeeded + `%2$d` failed + `%3$s`
  folder, each exactly once.
- D-C809-2 folder label: a non-blank folder name is
  inserted verbatim (padded preserved, never
  localized); a blank folder name resolves through the
  root key in both notices — never hardcoded English;
  a missing root locale shows the root KEY itself as
  the folder arg.
- D-C809-3 notice selection: zero successes produce no
  notice (failures surface separately), negative counts
  invalid; copy one/many = singular/plural; link
  one/many without failures = singular/plural, any
  failure selects partial even for one success; item
  name verbatim; templates missing, duplicating, or
  adding a conversion are invalid.
- D-C809-4 consumer: missing notice locale shows the
  KEY itself; stable Qt objectNames never localized;
  polite AT-SPI announcement is the notice alone
  (empty when no notice); counters per surface plus
  unknown-key; teardown clears and refuses.

Defects not copied: hardcoded English root fallback,
English masking a missing locale, root key used for a
named folder, named folder localized/trimmed,
singular/plural/partial swap, notice on zero
successes, arg drop/dup/localized, localized
objectNames.

Pending: Qt6/moc inventory clipboard mount and base
.so feed are U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Verification light only this
cycle (disk 50 GB, below the 55 GB floor): strict
ASan+UBSan policy replica + stub syntax; full ctest
and build_manifest/count catch-up deferred above floor
(c798-c809).
