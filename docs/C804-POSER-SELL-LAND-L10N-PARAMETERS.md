# C804 — Poser export + sell-land parcel label l10n (Linux parameters)

Origin: Android `c5e2ceba` "i18n(world): localize poser export and
sell-land parcel labels", newest of Android `274eda7a..c5e2ceba`
(11c/49f exact via PAT compare; Land/Estate Experiences tabs,
chat-log i18n, BuildStudio decompose in that range queued).
Linux gap grep-verified: `world_poser_export_open_failed` /
`world_poser_export_io_error` absent; the parcel fallback key
already exists from c800.

Linux translation: Qt6 desktop, mouse+keyboard, multi-window,
Filament on Vulkan over linkpoint-base linuxX64/linuxArm64 C ABI.
Poser export writes through a Qt file dialog; sell-land is a Qt
modal. The KEY + fallback contract is shared; no Android
document-URI or Compose parameter is copied.

## Decisions

- D-C804-1 catalogue: exactly 4 keys, sorted, KEY-only —
  `settings_estate_tools_parcel_fallback` (reused, c800),
  `world_poser_export_failed` (pre-existing, exactly one `%1$s`),
  `world_poser_export_io_error` (new, x11 locales),
  `world_poser_export_open_failed` (new, x11). Other keys zero
  args. No English literal in the shell.
- D-C804-2 open failure: a destination that cannot be opened for
  writing resolves the open_failed key alone — never the io_error
  key, never the failed template. Resolved text verbatim when
  non-blank; missing locale shows the KEY itself.
- D-C804-3 I/O fallback: a non-blank error message is the `%1$s`
  argument verbatim (never localized); blank/absent substitutes
  the resolved io_error text (KEY itself when locale missing).
  The failed template must carry `%1$s` exactly once or the
  surface is invalid.
- D-C804-4 sell-land title + consumer: non-blank parcel name
  verbatim (Android `ifBlank`: whitespace-only is blank, a padded
  real name is kept as-is); blank resolves the shared
  estate-tools parcel fallback key (no sell-land duplicate).
  Stable Qt objectNames, never localized; polite AT-SPI;
  counters per surface plus unknown-key; teardown clears
  counters and refuses until re-created.

Defects not copied: hardcoded English open/I-O/Parcel literals,
English masking a missing locale, open-failure borrowing the I/O
key, blank error message shown, dropped/duplicated `%1$s`,
duplicate sell-land fallback key, localized objectNames.

Pending: Qt6/moc poser + sell-land mount and base .so feed are
U-66 contract-only; arm64 full suite CI pending; #776 untouched.
Verification light only this cycle (disk below the 55 GB floor):
strict ASan+UBSan policy replica + stub syntax; full ctest and
build_manifest/count catch-up deferred above floor (c798-c804).
