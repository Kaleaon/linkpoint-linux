# C810 — Bug-report upload summary l10n (Linux parameters)

Origin: Android `8c29a9f7` "i18n(shell): localize
bug-report upload summaries"
(`6d03a6f5..8c29a9f7` 1c/13f; Apple
`7a5c1e03..f93ff111` dead-symbol wire/remove, no Linux
contract). Every AutoBugReporter batch/single upload
summary plus the error-recovery capture-failed notice
was hardcoded English; the fix adds 16
`shell_bug_report_*` keys x11 locales. Linux gap
grep-verified: none of the keys existed.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. The diagnostics panel is a
Qt widget; the KEY contract is shared, no Compose
parameter is copied, and Android's context-free English
fallback is not copied (missing locale shows the KEY).

## Decisions

- D-C810-1 catalogue: 16 keys, sorted, KEY-only, all
  new x11 — `shell_bug_report_capture_failed` plus 15
  `shell_bug_report_upload_*`; zero-arg keys take no
  conversion; sent/failed-many take `%1$d` count,
  sent-some-queued `%1$d` sent + `%2$d` queued,
  dropped-oversized/secret-rejected/sent-one `%1$s`
  fingerprint, failed-one `%1$s` fingerprint + `%2$s`
  error, each exactly once.
- D-C810-2 batch selection: prechecks are distinct keys
  (configure-endpoint shared with single,
  ingest-key-missing-many, offline-queued, all-sent);
  result order is auth-rejected halt first, then
  failed==0 sent-many, sent==0 failed-many, else
  sent-some-queued; negative counts and count/state
  mismatch are invalid, never relabelled.
- D-C810-3 single selection: configure shares the batch
  key, but ingest/auth use the `_one` keys, never
  `_many`; report-unavailable, sent-one,
  secret-rejected, dropped-oversized, failed-one are
  distinct; capture-failed is its own key;
  fingerprint/error verbatim (blank where required is
  invalid); templates missing, duplicating, or adding a
  conversion are invalid.
- D-C810-4 consumer: missing locale shows the KEY
  itself, never English; stable Qt objectNames never
  localized; polite AT-SPI announcement is the summary
  alone; counters per surface plus unknown-key;
  teardown clears and refuses.

Defects not copied: hardcoded English, English fallback
masking a missing locale, many/one key swap, auth halt
masked by counts, fingerprint/error localized or
trimmed, arg drop/dup, localized objectNames.

Pending: Qt6/moc diagnostics mount and base .so feed
are U-66 contract-only; arm64 full suite CI pending;
#776 untouched. Verification light only this cycle
(disk 50 GB, below the 55 GB floor): strict
ASan+UBSan policy replica + stub syntax; full ctest
and build_manifest/count catch-up deferred above floor
(c798-c810).
