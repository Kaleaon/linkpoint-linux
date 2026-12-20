# C794 — Canonical badge + clipboard label l10n (Linux parameters)

Mirror cycle 794. Origin: Android `2b85f794`
"i18n(shell): localize canonical badge and clipboard
labels" (678987b5..75767650 = 88c/156f exact via PAT
compare, mostly CI/merges; this is the bounded
genuine user-facing delta). Apple
`f2cbcb26..21f015ba` (1c/4f macOS InventoryView
layer) is platform work, not mirrored here.

## What Android did

`AppearancePicker` showed a hardcoded English
"Canonical" badge iff the active layout is canonical;
grid-console, grid-splash link, notification web
link, and script-debug copy handlers hardcoded their
`ClipData` labels ("Grid Console Logs", "Grid Link",
"Web Link", "Script Debug"). Five new `shell_` keys
in all 11 locales (en, ar, de, es, fr, it, ja, ko,
pt-rBR, ru, zh-rCN; sorted, strings_shell): badge via
`stringResource`, labels via `getString` in the copy
handlers. Payloads unchanged.

## Linux translation (Qt6 desktop parameters)

- Appearance window badge + `QClipboard` copy
  actions in a multi-window desktop shell (mouse +
  keyboard, AT-SPI polite announcement, no focus
  steal). Filament/Vulkan and the base
  linuxX64/linuxArm64 C ABI are untouched — a shell
  label contract. Qt has no ClipData label, so the
  resolved label is the copy action's accessible
  name / mime-owner description, never the payload.
- D-C794-1 catalogue: exactly the 5 keys, KEY-only,
  11 locales, unique, zero arguments; stable
  objectNames `canonical_clipboard_*` never localize;
  one badge surface + four clipboard surfaces.
- D-C794-2 selection: badge shown iff the active
  layout is canonical (family/large-type badges are
  separate and never imply canonical); each clipboard
  surface maps to exactly its own key — unknown
  surfaces are invalid, never a generic label borrowed
  across surfaces.
- D-C794-3 formatting/copy: caller-resolved label,
  trimmed; missing locale shows the KEY itself, never
  silently English; payload is verbatim data, never
  localized and never in the label or announcement;
  empty/whitespace payload is refused rather than
  clobbering the clipboard with nothing.
- D-C794-4 consumer: objectName + KEY only, reasons
  ok/invalid/hidden, per-reason counters, teardown
  clears counters and refuses until re-created.

## Defects not copied

Hardcoded English badge/labels; English fallback
masking a missing locale; badge on a non-canonical
layout; cross-surface generic label; localizing
payload/objectNames; empty-payload clipboard clobber;
payload text in accessibility announcements.

## Pending (honest)

Qt6/moc appearance + clipboard mount and base .so
feed are U-66 contract-only on this VM (no Qt6);
arm64 full-suite CI pending; #776 untouched.
