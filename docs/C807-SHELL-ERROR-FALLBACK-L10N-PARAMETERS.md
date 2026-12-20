# C807 — Shell error fallback l10n (Linux parameters)

Origin: Android `76772fbe` "i18n(shell): localize abuse-report,
environments, calendar-share errors" (in `c7305484..452874dd`
27c/82f; rest merges, density guardrails, compile fixes; Apple
`41b6d56e..c3a609af` SoundRadar queued). Linux gap
grep-verified: none of the three keys existed.

Linux translation: Qt6 desktop, mouse+keyboard, multi-window,
Filament on Vulkan over linkpoint-base linuxX64/linuxArm64 C
ABI. Abuse dialog, environments picker and calendar are Qt
dialogs; ICS share goes through the desktop handler. The KEY
contract is shared; no Compose parameter is copied.

## Decisions

- D-C807-1 catalogue: exactly 3 keys, all new x11, sorted,
  KEY-only, zero args — `event_error_share_failed`,
  `my_environments_error_load_failed`,
  `report_abuse_error_submit_failed`.
- D-C807-2 backend preference: abuse submit and environments
  load failures show the backend exception message verbatim
  when present (even blank, Android null-coalescing), else
  the resolved key; environments cancellation propagates and
  shows no error.
- D-C807-3 calendar share: failure resolves
  `event_error_share_failed` alone (no exception preference);
  inline error and snackbar carry the same text.
- D-C807-4 consumer: missing locale shows the KEY itself;
  stable Qt objectNames never localized; polite AT-SPI
  announcement is the message alone; counters per surface
  plus unknown-key; teardown clears and refuses.

Defects not copied: hardcoded English fallbacks, English
masking a missing locale, exception message dropped or
localized, cancellation shown as error, divergent
inline/snackbar text, localized objectNames.

Pending: Qt6/moc dialog mounts and base .so feed are U-66
contract-only; arm64 full suite CI pending; #776 untouched.
Verification light only this cycle (disk 51 GB, below the
55 GB floor): strict ASan+UBSan policy replica + stub syntax;
full ctest and build_manifest/count catch-up deferred above
floor (c798-c807).
