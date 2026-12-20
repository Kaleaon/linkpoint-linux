# C827 — cache CLDR plural l10n parameters (Linux)

Origin: queued Android `60d6af71` cache plurals
(`f6aba4f1..60d6af71`, queued at c826). Three c824
cache-telemetry count strings become CLDR plurals x11:
`settings_cache_bg_writes`, `settings_cache_bucket_items`,
`settings_cache_bucket_hits_misses` (0 new keys). Linux gap:
c824 keys were plain-string only. Policy:
`include/linkpoint_linux/CachePluralL10nPolicy.h`, decisions
D-C827-1..4 in its header. c824 assembly/order/separators
unchanged; this governs plural form selection only.

## Linux parameters (translation, not copy)

- Qt6 desktop, mouse+keyboard, resizable multi-window
  settings cache panel; Filament on Vulkan over the
  linkpoint-base linuxX64/linuxArm64 C ABI. Plurals are Qt
  numerus forms selected by locale CLDR category, not
  Android `getQuantityString`. Stable unlocalized
  objectNames; AT-SPI text, not a live region.
- D-C827-1: 3 keys sorted KEY-only x11 (en ar de es fr it
  ja ko pt-rBR ru zh-rCN); conversions bg_writes/bucket_items
  `%1$d`, bucket_hits_misses `%1$d+%2$d`; no `(s)`.
- D-C827-2: governing counts distinct — writes (always
  rendered, zero included), entries, and HITS for
  hits/misses (never misses or the total). Full CLDR sets:
  ar six, ru one/few/many/other, es/fr/it/pt-BR
  one/many/other, ja/ko/zh-CN other, en/de one/other.
  Category outside the locale set is invalid, never coerced.
- D-C827-3: zero suppression verbatim from c824 — items
  omitted iff entries==0, hits/misses omitted iff
  hits+misses==0; hits==0 with misses>0 still renders with
  the hits==0 category. Suppressed fragments resolve no
  template. Negative counts invalid.
- D-C827-4: missing locale shows the KEY, never English;
  malformed template invalid; single-pass substitution;
  counters/teardown refuse-after-teardown.

## Verification / pending

Light only (disk 56G, barely above the 55G floor): strict
`-Werror` ASan+UBSan policy replica and `g++ -fsyntax-only`
on the stub TU. Full ctest and the build-manifest/count
bump are deferred (README stays c797 328/76100; c798-c827
manifest catch-up queued). Qt6/moc cache-panel mount + base
`.so` feed (U-66) pending; arm64 CI pending; #776
untouched. Queued: AO controller/UI 17x11/rename,
voice-radar, Experiences, object-detail, NoCapability,
GGX, MCP l10n/modal, chat-translation, EEP gate.
