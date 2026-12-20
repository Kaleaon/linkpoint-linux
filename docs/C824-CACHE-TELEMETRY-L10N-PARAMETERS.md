# C824 — Cache telemetry l10n parameters (Linux)

Origin: Android `cac708a5` "i18n(settings): localize cache
telemetry, bucket stats and size presets" (newest
`b4be5978..5176cc1e` = 2c/19f; `5176cc1e` CI/calendar/
picker-starvation facets queued; Apple `3a3c17b9..d0a60766`
is the c823 expandable-state mirror, already landed here).
`CacheSettingsSection` hardcoded English in the background-
cache telemetry line, each bucket's stats line, and the
cache-size preset chips plus GB/MB unit toggle (units are
not universal — fr Go/Mo, ru ГБ/МБ). Android adds ten
`settings_cache_*` keys x11, preset lists hold plain MiB
and derive chip labels through the size templates, and
telemetry/stats fragments are resolved before the
`buildString` assembly, preserving conditional fragments
and separators.

Linux gap was grep-verified: no `settings_cache_bg_*` /
`settings_cache_bucket_*` key in the tree. Policy:
`include/linkpoint_linux/CacheTelemetryL10nPolicy.h`,
decisions D-C824-1..4 in its header.

## Linux parameters (translation, not copy)

- Qt6 desktop, mouse+keyboard, multi-window; Filament on
  Vulkan over the linkpoint-base linuxX64/linuxArm64 C ABI.
- Cache panel text under stable unlocalized objectName
  `settings_cache_panel`; not a live region (telemetry
  counters must not spam AT-SPI announcements). No
  Compose parameter is copied.
- Presets: cache 512/2048/10240/25600/51200/102400 MiB,
  min-free 256/512/1024/2048 MiB; label via
  `settings_cache_size_gb` (MiB/1024) iff MiB>=1024 and
  MiB%1024==0, else `settings_cache_size_mb`. Unit toggle
  via `settings_cache_unit_gb`/`_mb`, never literal.
- Assembly verbatim: bg line = writes + optional
  " (bytes)" + glTF fragment iff >0 + queued iff >0;
  bucket line = used + " / " + (limit or disabled) +
  items iff >0 + hits/misses iff hits+misses>0. Zero
  fragments omitted whole; negative counts invalid.
- Catalogue: 10 new keys, x11 locales (en, ar, de, es, fr,
  it, ja, ko, pt-rBR, ru, zh-rCN); conversions exactly as
  D-C824-1. Missing/blank locale shows the KEY itself,
  never English; malformed template invalid.

## Verification / pending

Light only (disk 56G, barely above the 55G floor): strict
`-Werror` ASan+UBSan policy replica and `g++ -fsyntax-only`
on the stub TU. Full ctest and the build-manifest/count
bump are deferred (README stays c797 328/76100; c798-c824
manifest catch-up queued). Qt6/moc cache-panel mount +
base `.so` feed (U-66) pending; arm64 CI pending; #776
untouched. Queued: AO per-slot 17x11, voice-radar, BoM
skirt drain, plurals call-site atomicity, picker-
starvation/calendar facets (5176cc1e).
