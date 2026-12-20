# C839 — upload default name/description + thumbnail asset label l10n (Linux parameters)

Origin: Android `24cffd6e..37b0f4cb` = 1 commit / 24 files;
`37b0f4cb` "localized upload default name/description and
thumbnail asset labels" (upload studio prefilled the
description with hardcoded English and fell back to a
hardcoded English name on a blank name field; thumbnail
sheet named the texture `<target> Thumbnail` / `Thumbnail
for <target>` in English; 2 new `commerce_upload_default_
asset_*` + 2 new `thumbnail_upload_asset_*` keys ×11
locales sorted, English values byte-identical to the
previous literals). Apple `b279356a..b3ee779f` s1667 is
the c838 typed-validation facet, already landed. Linux
had none of the 4 keys (grep-verified; only the legacy
`LP_UPLOAD_DEFAULT_DESCRIPTION` English macro).

Linux translation (Qt6 desktop, mouse+keyboard,
multi-window, Filament Vulkan over base linuxX64/
linuxArm64 C ABI): upload studio + thumbnail sheet mount
under stable unlocalized objectNames
`upload_asset_name_field` / `thumbnail_asset_name_label`;
no Compose stringResource surface is copied.

- D-C839-1: catalogue of 4 keys × 11 locales, KEY-only,
  sorted. Default name/description carry no conversion;
  both thumbnail templates carry `%1$s` exactly once.
  Malformed template invalid, never half-formatted; no
  English production default.
- D-C839-2: description seeds from the localized default;
  blank user name falls back to the localized default
  name, non-blank kept verbatim (template not consulted).
  Upload-bound name capped at 63, description at 127
  characters (Android `take(63)`/`take(127)`), on UTF-8
  code-point boundaries.
- D-C839-3: thumbnail name argument is the target name
  capped at 48 characters (Android `take(48)`);
  description argument is the full target name, verbatim
  single-pass. Blank target name refused whole.
- D-C839-4: missing/blank template or unknown locale shows
  the KEY itself. Counters renders/refusals/key-shown;
  teardown refuses renders.

Policy: `include/linkpoint_linux/UploadDefaultLabelL10nPolicy.h`;
ABI+stub `lp_c839_uploaddefaultlabel_*`. Qt6/moc mount + base
`.so` feed U-66 pending; arm64 CI pending; #776 untouched;
parked D774+ untouched.
Verified LIGHT only: strict ASan/UBSan replica + stub syntax;
full ctest deferred, build_manifest deferred (c798–c839
catch-up queued).
