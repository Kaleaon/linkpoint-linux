# C789 — unnamed-landmark fallback l10n (Linux parameters)

Origin: Android `119df818` "i18n(region-restart): localize
unnamed-landmark fallback" (sole commit in `5cea9ecc..119df818`,
1c/14f exact via PAT compare). Apple `51c76142..91fa7210` is the
c785 MCP + c788 EEP l10n landings (already mirrored on Linux)
plus a ParcelInfo label ternary — nothing new to mirror.

Android exact: `buildRestartLandmarkOptions` now takes
`fallbackName`; label = `item.name.trim().ifEmpty { fallbackName }`.
Both hosts (`NotificationCenterUi`, `SystemDialogSheetHost`)
resolve it from `region_restart_landmark_fallback_name`
(11 locales). Dedupe by resolved asset then item, NULL asset
skipped, favorites first — unchanged.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over base linuxX64/linuxArm64 C ABI):

- D-C789-1: exactly one KEY, `region_restart_landmark_fallback_name`,
  KEY-only — no English "Landmark" literal in the shell. Both
  host surfaces (notification card, system dialog) resolve the
  same key; neither invents its own label.
- D-C789-2: name trimmed; non-empty trimmed name is the label
  verbatim; empty/whitespace-only name uses the caller-resolved
  fallback; an empty fallback (missing locale) shows the KEY
  itself, never silently English.
- D-C789-3: options favorites-first (stable), NULL asset skipped,
  dedupe asset-then-item first-wins (favorite label survives);
  each option carries `usedFallback` so AT-SPI can distinguish a
  real name from the generic fallback.
- D-C789-4: Qt `objectName` + KEY only, polite AT-SPI, no focus
  steal, arrow-key list; counters per reason
  (ok/fallback/unknown-host); teardown clears and refuses.

Defects not copied: hardcoded English fallback, empty label row,
per-host divergent fallback, English masking a missing locale,
duplicate asset/item rows.

Pending (honest): Qt6/moc region-restart mount + base .so
landmark feed U-66 contract-only; arm64 full suite CI pending;
#776 untouched. Queued: NoCapability cache-eviction, cubemap GGX
526f6474, MCP clipboard l10n, Apple MCP modal 95451d90,
AccessibleTextField 35e24c51, Notecard CRLF db9c8a25,
stale-swimming 11fbea72, PiP l10n 6313d525, shape-persisted
325a6ca6.
