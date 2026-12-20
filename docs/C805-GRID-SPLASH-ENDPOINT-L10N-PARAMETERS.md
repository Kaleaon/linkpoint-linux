# C805 — Grid-splash endpoint label l10n (Linux parameters)

Origin: Android `69c54c16` "i18n(shell): localize grid-splash
endpoint labels", sole commit of Android `c5e2ceba..69c54c16`
(1c/12f exact via PAT compare). Apple `9555a89a..6b98e27e`
(chat history recall + c804 chat-log labels) queued, not this
chunk. Linux gap grep-verified at `fcf38495`: none of the three
`shell_grid_splash_endpoint_*` keys existed.

Linux translation: Qt6 desktop, mouse+keyboard, multi-window,
Filament on Vulkan over linkpoint-base linuxX64/linuxArm64 C ABI.
Grid info is a Qt details pane; endpoint URLs open via the
desktop handler. The KEY + row contract is shared; no Compose
parameter is copied. URL sanitization (`sanitizeOptionalHttpUrl`)
stays base-side — this policy consumes the sanitized result.

## Decisions

- D-C805-1 catalogue: exactly 3 keys, all new x11 locales,
  sorted, KEY-only, zero args —
  `shell_grid_splash_endpoint_destinations`,
  `shell_grid_splash_endpoint_login_uri`,
  `shell_grid_splash_endpoint_splash_url`. No English literal in
  the shell; help/sign-up/reset-password keys are not duplicated.
- D-C805-2 login row: always present; label resolved verbatim
  when non-blank, missing locale shows the KEY itself; value is
  the grid login URL verbatim (never localized, never
  announced), never a link row, blank stays blank.
- D-C805-3 splash/destinations rows: non-blank sanitized URL is
  a link row with the value verbatim; blank/absent (including
  whitespace-only) is a value row showing the em dash, no link.
- D-C805-4 consumer: stable Qt objectNames `grid_info_login_uri`
  / `grid_info_splash_link` / `grid_info_destinations_link`,
  never localized (link names match Android testTags); polite
  AT-SPI announcement is the label alone, URL never spoken;
  counters per endpoint plus unknown-key; teardown clears
  counters and refuses until re-created.

Defects not copied: hardcoded English Login URI/Splash
URL/Destinations literals, English masking a missing locale,
blank URL rendered as a link, em dash dropped for absent
endpoints, URL localized or announced, duplicate
help/sign-up/reset keys, localized objectNames.

Pending: Qt6/moc grid-info mount and base .so feed are U-66
contract-only; arm64 full suite CI pending; #776 untouched.
Verification light only this cycle (disk below the 55 GB floor):
strict ASan+UBSan policy replica + stub syntax; full ctest and
build_manifest/count catch-up deferred above floor (c798-c805).
