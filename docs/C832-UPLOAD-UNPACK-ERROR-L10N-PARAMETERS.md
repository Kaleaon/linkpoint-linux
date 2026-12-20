# C832 — Upload-decode + unpack-copy error l10n (Linux parameters)

Origin: newest Android `b5e0d8df..20c62856` = 2 commits: `7f9ab7a9`
localize image upload decode errors (3 `commerce_upload_error_*` keys
×11; picked-URI + captured-image ingestion) and `20c62856` localize
task-item copy result reasons (4 `unpack_copy_*` keys ×11; coordinator
reasons become UiText resolved by the sheet). Linux gap grep-verified:
neither key set exists in this tree.

Linux translation: Qt 6 desktop upload dialog parse-error notice +
build-studio status line (mouse + keyboard, resizable multi-window),
stable unlocalized objectNames `upload_error_notice` /
`unpack_copy_status`, AT-SPI polite announcement, Filament/Vulkan over
the base linuxX64/linuxArm64 C ABI. No Compose/UiText parameter copied.

- D-C832-1: empty/unreadable selected file → plain
  `selected_file_empty` label (no conversion); open failure →
  `open_image_file`, decode failure (bad bounds or null bitmap, either
  ingestion path) → `decode_image_file`; each template exactly one
  `%1$s` = file name verbatim, single-pass. Blank file name invalid.
  Production callers must pass localized labels — no English default.
- D-C832-2: NOT_OWNER → PermissionDenied/`no_permission`;
  NO_COPY_PERMISSION → PermissionDenied/`no_copy_permission`; delivery
  fetch failed → Error/`delivery_unverified`; not arrived before
  timeout → Unconfirmed/`not_arrived_timeout`. Each exactly one `%1$s`
  = item name verbatim single-pass; blank item name invalid; outcome
  kind travels with the reason.
- D-C832-3: 7 keys × 11 locales, KEY-only, sorted; plain label carries
  no conversion; malformed template invalid, never half-formatted;
  missing/unknown locale shows the KEY, never English.
- D-C832-4: polite AT-SPI announcement once per rendered result;
  counters renders/refusals; teardown refuses further renders.

Defects not copied: English test-seam defaults reaching production,
blank name rendering empty quotes, malformed template throwing at
format time, localized objectNames.

Pending (honest): Qt 6/moc upload-dialog + build-studio mount + base
`.so` feed (U-66 contract-only), arm64 CI, c798–c832 manifest/
full-suite catch-up above the disk floor.
