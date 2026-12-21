# C855 — Gestures quick-play labels i18n (Linux parameters)

Mirror cycle 855. Origin: Apple `fa67f05e` s1688
"Gestures quick-play labels i18n" (Android
`aea0d64b` origin): 31 `world_gestures_*` keys x11
verbatim, `WorldGesturesQuickPlayLabels`
per-field English degradation, section-count +
play-cd render helpers; quick-play sheet mount
queued on iOS too (its GesturesView is the
manager). Linux gap grep-verified: 29/31 keys
missing — only `world_gestures_active_section` /
`world_gestures_inventory_section` existed, in
the c457 LocalizationCatalog.

Policy: `include/linkpoint_linux/GesturesQuickPlayL10nPolicy.h`,
decisions D-C855-1..4. ABI+stub
`lp_c855_gesturesquickplay_*`.

## Linux translation

Qt6 desktop quick-play panel (mouse+keyboard):
`QLineEdit` search (objectName
`world_gestures_search`, placeholder
`world_gestures_search_placeholder`), Active /
Inventory section `QLabel`s carrying live counts,
play/activate/deactivate/select buttons whose
accessibleName is the localized `*_cd` template,
gestures-enabled `QCheckBox`
(`world_gestures_enabled`), muted banner `QLabel`
(`world_gestures_disabled_banner`), Open-manager
`QPushButton` (`world_gestures_open_manager`).
Base linuxX64/linuxArm64 C ABI. No SwiftUI
surface copied; widget mount is the Qt shell's
(U-66). Gesture playback and the gestures-enabled
state stay with the base session — none invented
here.

## Decisions

- D-C855-1 catalog: 31 keys x11, sorted KEY-only
  in `kKeys` (`world_gestures_activate_cd` ..
  `world_gestures_trigger_prefix`). English seams
  byte-identical to Android defaults in Linux
  placeholder spelling `%1$s` / `%1$d` (Apple
  spells `%1$@` / `%1$lld`); 10 string-template
  fields, 2 count fields, 19 plain fields.
- D-C855-2 per-field degradation: caller-resolved
  template trimmed; blank, raw KEY,
  control-bearing, missing/duplicated required
  placeholder, or stray `%` falls back to that
  field's English seam ONLY. Unknown locale
  degrades all 31 fields to English.
- D-C855-3 sheet plan: disabled banner shown iff
  gestures disabled; play/activate refused while
  paused (active gestures stay saved); enabled
  label + Open Gestures manager link always
  present; empty-active hint iff active count
  is 0; section headers carry live counts.
- D-C855-4 consumer: render helpers substitute
  placeholders in one pass (inserted text never
  re-scanned); blank gesture name renders the
  `world_gestures_fallback_name` template;
  counters resolves/degraded/unknown-locale/
  renders; teardown refuses.

## Verification

Light only (disk 60G, no downloads): strict
`-Werror` ASan+UBSan policy replica, `g++
-fsyntax-only` stub TU. No full ctest/heavy
build; build_manifest + counts deferred
(c798-c855 catch-up queued). Qt6/moc panel mount
+ base .so feed U-66 pending, arm64 CI pending.
