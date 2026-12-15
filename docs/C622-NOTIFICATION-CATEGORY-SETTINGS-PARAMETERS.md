# C622 — Notification category settings (Linux parameters)

Origin: Apple `9f61b26b..75c04208` (62 commits; PRs #194/#213/#209,
head test-only). Bounded semantics: `SessionLifecycleStore` splits
`notify_private_im`/`notify_group_chat` from legacy combined
`notifyImGroup` (legacy fallback per key), `notify_world_alerts`
default on, local chat delegated to `notify_local_chat`, legacy
OR-synced on toggle. Credits c512 channels/guards, c545 category
rows, c615–621 equality-guarded notify. Qt6/moc + base linux `.so`
U-66 pending — contract-only, labelled.

Linux translation (C++17/Qt6, mouse+keyboard, resizable
multi-window, XDG `QSettings` ini, freedesktop Notifications /
StatusNotifier tray / AT-SPI, Filament Vulkan over base
linuxX64/linuxArm64 C ABI): `NotificationCategorySettings.h`
(Qt-free) owns resolution; the Qt settings panel is a projection
bound to the four c545 toggle tags, writing through
`setCategory` plans only.

- D-C622-1 keys/defaults: four category keys + legacy
  `notify_im_group`; private/group/world on, local off.
- D-C622-2 resolution/provenance: explicit > legacy (private/group
  only) > default; provenance Explicit/Legacy/Default; corrupt
  non-bool stored values are absent, never coerced.
- D-C622-3 toggle: equality-guarded (no persist/legacy/notify on
  unchanged set); real change persists its own key once; legacy
  rewritten only when `private||group` moves; legacy write never
  touches split keys (downgrade/upgrade safe).
- D-C622-4 consumption: `prefEnabledFor` maps c512 event kinds
  (object IM→private, group notice→group); c512 guard remains the
  single posting decision; active count derived, never stored.

Defects not copied: Apple has no equality guard (rewrites +
legacy side-effect on unchanged sets), reads defaults inline in
initializers loading the settings store twice, magic world
default, no provenance, legacy sync fires when OR unchanged.
