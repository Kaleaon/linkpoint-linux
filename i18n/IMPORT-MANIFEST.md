# .ts import manifest — PR #115 domain catalogs (cycle 458)

Generated-file contract for importing the Android PR #115 domain
catalogs (457A: HEAD form 738 strings + 8 plurals at Android
6030ffad; feature form 754 + 8 recorded, not imported) into Qt
Linguist. This manifest is the bounded 457B deliverable on Linux:
the import rules + per-domain targets are pinned and harness-
checked; running the importer against the Android XML and
`lrelease` is pending (no Qt 6 on the build VM, labelled, not
faked). No translations are invented — Android ships English
source only.

## Per-domain targets

| context | Android source | .ts (generated) | .qm (lrelease) | strings | plurals |
|---|---|---|---|---:|---:|
| shell | strings_shell.xml | i18n/domains/linkpoint_shell_en.ts | linkpoint_shell_en.qm | 223 | 0 |
| world | strings_world.xml | i18n/domains/linkpoint_world_en.ts | linkpoint_world_en.qm | 153 | 4 |
| settings | strings_settings.xml | i18n/domains/linkpoint_settings_en.ts | linkpoint_settings_en.qm | 156 | 0 |
| social | strings_social.xml | i18n/domains/linkpoint_social_en.ts | linkpoint_social_en.qm | 148 | 3 |
| commerce | strings_commerce.xml | i18n/domains/linkpoint_commerce_en.ts | linkpoint_commerce_en.qm | 58 | 1 |
| **total** | | | | **738** | **8** |

Per language, `_en` becomes `_<lang>` in both file names. The
existing U-63 catalog (`i18n/linkpoint_{en,fr,ja}.ts`, 346 keys)
is separate and untouched by this import.

## Entry rules

- `<context><name>` is the domain (`shell`, `world`, `settings`,
  `social`, `commerce`) — the same string call sites pass as the
  first `lpTr()` argument. Never the widget class name.
- `<source>` is the English text in Qt form: Android `%1$s` /
  `%1$d` become `%1` (457A `toQtFormat`), `%%` becomes `%`.
  Call sites pass the identical source literal to `lpTr()`.
- `<comment>` carries the Android identity `tag:name`
  (`string:...` / `plurals:...`), the 457A duplicate key, so the
  key <-> source mapping survives (Qt looks up by
  context+source, never by key).
- Plurals import as numerus messages: source carries `%n`, each
  Android quantity becomes a `<numerusform>`; locales needing
  more forms than en one/other add forms, never capped at two
  (D-C457-1).
- English entries: translation = source, finished. Every other
  language imports with empty translation and
  `type="unfinished"` until a real translation exists; the
  runtime then renders the English source (457A fallback).
- Shell-owned strings migrated in cycle 458 (window titles,
  "Grid:", "Start at:", "Last location", "Home", "First Last",
  avatar-name tooltip, "Logging in…") join the `shell` context
  on the next `lupdate` pass; they are enumerated in
  `LocalizationCallSites.h` `migratedSites()`.
- Generated `.ts` files are never hand-edited; regenerate from
  the Android catalogs + `lupdate` over `src/`.

## Runtime lookup (XDG)

Compiled `.qm` search order: `$XDG_DATA_HOME/linkpoint/i18n`
(QStandardPaths AppDataLocation), then
`<GenericDataLocation>/linkpoint/i18n` (e.g.
`/usr/share/linkpoint/i18n`), then the application directory
(existing U-63 dev/portable fallback). Catalogs never live in
XDG config; config holds only the `ui/locale` preference.
One QTranslator per domain context plus the U-63 translator;
a missing `.qm` at every level falls back to English source,
never blank, never startup failure. Pseudo-locale `en-XA`
stays debug-build only (D-C457-3).
