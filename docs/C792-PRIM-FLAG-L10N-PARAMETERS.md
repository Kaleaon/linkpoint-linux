# C792 — Prim flag toggle label l10n (Linux parameters)

Mirror cycle 792. Origin: Android `c95240b4`
"i18n(build): localize prim flag toggle labels"
(2a53c48f..c95240b4 = 6c/26f exact via PAT compare;
newest genuine bounded delta). Earlier commits in that
range (software-GLES swapchain/lit-PBR gates, terrain
material ownership) and Apple `3e6de836` intercardinal
compass l10n are queued, not mirrored here.

## What Android did

`BuildStudioSheet` prim-flags section hardcoded English
`FlagToggle` labels "Physical" / "Phantom" / "Temporary"
/ "Shadows". They now resolve via `stringResource` keys
`world_build_studio_flag_physical` / `_phantom` /
`_temporary` / `_shadows`, added to all 11 locales
(en, ar, de, es, fr, it, ja, ko, pt-rBR, ru, zh-rCN;
sorted). Nothing else changed: `checked` stays
`extendedFields.physics` / `.phantom` / `.temporary` /
`.castShadows`, `enabled` stays `isConnected`, testTags
stay `build_flag_physical` / `_phantom` / `_temporary` /
`_shadows`. The pre-existing `world_build_studio_flag_locked`
key is not part of this commit and is not claimed here.

## Linux translation (Qt6 desktop parameters)

- Build floater flag rows are `QCheckBox`/`QSwitch`
  widgets in a multi-window desktop shell (mouse +
  keyboard, arrow-key row navigation, AT-SPI
  accessibleName from the resolved label, polite
  announcements, no focus steal). Filament/Vulkan and
  the base linuxX64/linuxArm64 C ABI are untouched —
  this is a shell label contract.
- D-C792-1 catalogue: exactly the 4 keys above, KEY-only
  (no English label literal in the shell), 11 locales,
  unique. Stable objectNames `build_flag_*` and field
  names `physics`/`phantom`/`temporary`/`castShadows`
  never localize; section order Physical, Phantom,
  Temporary, Shadows.
- D-C792-2 label: caller-resolved text, trimmed; a
  missing locale (empty resolution) shows the KEY
  itself, never silently English; out-of-range flag is
  invalid, never an empty row.
- D-C792-3 toggle: plan carries label + objectName +
  field + checked passthrough + `enabled == connected`.
  Toggle attempts flip and emit only while connected;
  disconnected attempts return the state unchanged and
  emit nothing. Checked state is never derived from
  label text or locale.
- D-C792-4 consumer: objectName + KEY only, reasons
  ok/invalid/disconnected, per-reason counters,
  teardown clears counters and refuses until re-created.

## Defects not copied

Hardcoded English flag labels; localizing
testTags/objectNames/field names; English fallback
masking a missing locale; toggling while disconnected;
deriving checked state from the label; claiming the
pre-existing Locked key as new.

## Pending (honest)

Qt6/moc build-floater mount + base .so flag feed are
U-66 contract-only on this VM (no Qt6); arm64 full-suite
CI pending; #776 untouched.
