# C811 — Bug-report remaining notices l10n (Linux parameters)

Origin: Android `ddcfded6` "i18n(shell): localize
remaining BugReportUi notices"
(`8c29a9f7..2e6d1d6b` 2c/14f; `2e6d1d6b` is test
consolidation, Apple `f93ff111..124abe1e` SoundRadar
queued). Remaining BugReportUi notices were hardcoded
English; the fix adds 8 `shell_bug_report_*` keys x11
locales, reusing pre-existing `compiled_ok_state`.
Linux gap grep-verified: none of the 8 new keys existed.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. The diagnostics panel is a
Qt widget; the KEY contract is shared, no Compose
parameter is copied, and a missing locale shows the KEY.

## Decisions

- D-C811-1 catalogue: 9 keys, sorted, KEY-only, 8 new
  x11 + `compiled_ok_state` pre-existing;
  crash-announcement and shader-error-detail take
  `%1$s` exactly once, cleared-filamat-cache takes
  `%1$d` exactly once, the other six take no
  conversion; templates missing, duplicating, or
  adding a conversion are invalid.
- D-C811-2 surfaces: crash announcement carries the
  report title verbatim (blank title invalid);
  diagnostic-test title and message are distinct keys,
  never swapped; cleared-cache count is the
  removed-file count (>=0, negative invalid); detail
  titles stack-trace vs 3d-scene-report are distinct,
  unknown detail kind invalid; mesh-scan clipboard
  label is its own key (label only, markdown body
  never localized).
- D-C811-3 shader state: error present ->
  shader-error-detail with the error verbatim
  (Android passes `rec.error ?: ""`, so a blank error
  stays valid, never relabelled compiled-ok); no
  error -> compiled-ok-state, error text ignored.
- D-C811-4 consumer: missing locale shows the KEY
  itself, never English; stable Qt objectNames never
  localized; polite AT-SPI announcement is the notice
  alone (crash announcement assertive, as on Android);
  counters per surface plus unknown-key; teardown
  clears and refuses.

Defects not copied: hardcoded English, English
masking, title/message swap, stack/scene title swap,
blank-error relabelled compiled-ok, arg drop/dup,
localized objectNames/markdown.

Pending: Qt6/moc diagnostics mount and base .so feed
are U-66 contract-only; arm64 full suite CI pending;
#776 untouched. Verification light only this cycle
(disk 50 GB, below the 55 GB floor): strict
ASan+UBSan policy replica + stub syntax; full ctest
and build_manifest/count catch-up deferred above floor
(c798-c811).
