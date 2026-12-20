# C817 — Plurals/ellipsis l10n (Linux parameters)

Origin: queued Android `744f3da9`
"fix(lint,i18n): ellipsis typography,
cache/bug-report plurals, spotless".
Newest Apple `594f5276..19c8f7c8` is the
PiP announcement, already landed Linux
c816 — duplicate, not copied. Lint 71:
66 TypographyEllipsis (`...` → `…` in 6
cache-operation running strings ×11
locales); 5 PluralsCandidate plain
strings converted to plurals in base +
locales with quantity call sites. Linux
gap: the keys existed as plain strings
(c810/c812/c813), but no numerus/ellipsis
policy governed them.

Linux translation: Qt6 desktop, mouse +
keyboard, multi-window, Filament on
Vulkan over linkpoint-base linuxX64/
linuxArm64 C ABI. Plurals are Qt numerus
forms selected by the locale CLDR
category (c586/c734 sets), not Android
`getQuantityString`; running status is
polite AT-SPI text. The KEY contract is
shared; no Android parameter is copied.
A missing locale shows the KEY.

## Decisions

- D-C817-1 catalogue: 11 keys, sorted,
  KEY-only, ×11 = 5 plural keys
  (`settings_cache_operation_purged`,
  `shell_bug_report_manual_scene_title`,
  `shell_bug_report_mesh_scanner_summary`,
  `shell_bug_report_save_result_saved_reports`,
  `shell_bug_report_scene_snapshot_title`)
  + 6 ellipsis running keys
  (`settings_cache_operation_clear_all_running`,
  `clear_running`, `move_running_external`,
  `move_running_internal`, `purge_running`,
  `remove_running`). No key is both.
- D-C817-2 plurals: each governing count
  is designated and distinct — purged:
  filesRemoved (>0 only; zero stays
  maintenance per c813), manual/scene
  titles: sceneObjectCount, mesh summary:
  totalAssetsScanned (never flagged/
  reversed/UV/scale), saved reports:
  snapshot size. Every CLDR form for the
  locale (ar six, ru one/few/many/other,
  es/fr/it/pt-BR one/many/other,
  ja/ko/zh-CN other, en/de one/other)
  preserves conversions exactly once
  (purged `%1$d`+`%2$s`, titles `%1$d`,
  mesh `%1$d`..`%5$d`, saved
  `%1$d`+`%2$s`); no `(s)` parenthetical
  survives.
- D-C817-3 ellipsis: running templates
  end in exactly one U+2026, never `...`;
  `clear_running`/`remove_running` keep
  `%1$s` exactly once, the other four
  take no conversion. Ellipsis is catalog
  prose only — URLs, paths and code spans
  are never rewritten (c734), and a
  resolved value carrying `...` is
  invalid, not normalized.
- D-C817-4 consumer: missing/blank locale
  shows the KEY itself, never English;
  unknown key/category/locale counted,
  never guessed; stable Qt objectNames
  never localized; polite AT-SPI, no
  focus steal; counters
  plural/ellipsis/unknown; teardown
  clears counters and refuses.

Defects not copied: hardcoded English,
English masking, `(s)` plurals, English
one/other forced on every locale, wrong
governing count, dropped/extra
conversion, `...` typography, ellipsis
rewriting URLs/paths/code, localized
objectNames. The es shader-error reword
in the same Android commit is a separate
distinct-wording item, not folded in.

Pending: Qt6/moc cache-settings +
diagnostics mount and base .so feed are
U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Verification
light only this cycle (disk 56G, barely
above the 55 GB floor): strict
ASan+UBSan policy replica + stub syntax;
full ctest and build_manifest/count
catch-up deferred (c798-c817).
Queued: capture/mic/local-texture,
login-failure, voice-radar, Experiences,
object-detail, NoCapability, GGX, MCP.
