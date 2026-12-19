# C793 — Bug-report status notice l10n (Linux parameters)

Mirror cycle 793. Origin: Android `175d781e`
"i18n(shell): localize bug-report status notices"
(c95240b4..678987b5 = 2c/15f exact via PAT compare).
The other commit, `678987b5` (EEP ExtEnvironment
https-or-loopback gate + trim live-region text), and
Apple `d6bfac22..f673f8d0` (InventoryView
split/re-indent, SwiftLint) are queued/trivial, not
mirrored here.

## What Android did

`BugReportUi` hardcoded English `statusNotice`
strings. They now resolve via 13 new
`shell_bug_report_*` keys in all 11 locales (en, ar,
de, es, fr, it, ja, ko, pt-rBR, ru, zh-rCN; sorted):
endpoint cleared/saved, could-not-create,
opened-GitHub scene-copied/prefilled,
saved-full-diagnostics (`%1$d` scene objs `%2$s`),
saved-locally (`%1$s`), snapshot suffix
(`" + snapshot"`, one argument reused by both saved
forms), opened-GitHub fingerprint copied/markdown
(`%1$s`), mesh scanned (`%1$d/%2$d/%3$d`), mesh-scan
copied, mesh-scan GitHub opened. Selection logic is
unchanged: endpoint save gated blank-or-valid with
blank = cleared; create success shows the upload
message verbatim, failure shows could-not-create;
truncated payload picks the copied-to-clipboard
form; snapshot presence supplies the suffix argument.

## Linux translation (Qt6 desktop parameters)

- Diagnostics window status line in a multi-window
  desktop shell (mouse + keyboard, AT-SPI polite live
  region, no focus steal). Filament/Vulkan and the
  base linuxX64/linuxArm64 C ABI are untouched — a
  shell label contract. Catalogue templates name
  `Kaleaon/linkpoint-linux`, not the Android repo.
- D-C793-1 catalogue: exactly the 13 keys, KEY-only,
  11 locales, unique, per-key argument counts pinned;
  stable objectNames `bug_report_status_*` never
  localize.
- D-C793-2 selection: endpoint(blank, valid) →
  cleared/saved/none (invalid non-blank saves nothing
  and shows no success); create → verbatim upload
  message / could-not-create; github(truncated),
  saved(full3d), fingerprint(truncated) as above;
  snapshot suffix argument iff a snapshot is present,
  identical for both saved forms.
- D-C793-3 formatting: caller-resolved template,
  trimmed; missing locale shows the KEY itself, never
  silently English; `%1$s`/`%1$d`..`%3$d` substituted
  in order; negative counts, empty fingerprint, and
  wrong argument counts are invalid — never a
  half-formatted notice. Counts/fingerprint are data,
  never localized.
- D-C793-4 consumer: objectName + KEY only, reasons
  ok/invalid/verbatim, per-reason counters, teardown
  clears counters and refuses until re-created.

## Defects not copied

Hardcoded English notices; English fallback masking
a missing locale; success notice on an invalid
endpoint; localizing counts/fingerprint/objectNames;
divergent snapshot wording per saved form; claiming
the EEP gate commit as mirrored here.

## Pending (honest)

Qt6/moc diagnostics mount + base .so feed are U-66
contract-only on this VM (no Qt6); arm64 full-suite
CI pending; #776 untouched.
