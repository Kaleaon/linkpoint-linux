# C458 — Localization call-site migration (PR #115, sub-chunk B)

Mirror cycle 458 (Dec 11, 2026). Target: Android PR #115
localization sub-chunk B (457B) — the ~55 UI call-site files
deferred by 457A. Credits 457A exactly as landed:
`LocalizationCatalog.h` pushed `8d3af766`, record `772bb748`,
harness 261 checks; five domains, HEAD 738 strings + 8 plurals,
>=95% coverage guardrail, 79 exempt tokens / 16 exempt units,
positional format, source-English fallback, U-63 346-key
en/fr/ja catalog credited separate.

## Linux translation (Qt parameters, not an Android copy)

- **Coverage-scan analogue** (`LocalizationCallSites.h`,
  Qt-free): localized = `lpTr(` / `tr(` /
  `QCoreApplication::translate(` / `QT_TR_NOOP(` /
  `QT_TRANSLATE_NOOP(`; hardcoded = a user-visible Qt sink
  (`setText`, `setWindowTitle`, `setPlaceholderText`,
  `setToolTip`, `setAccessibleName/Description`, `addRow`,
  `addItem`, `addAction`, `addMenu`, `setTitle`, `setTabText`,
  `QPushButton`/`QLabel`/`QAction`/`QMenu` constructors) fed a
  non-exempt literal, judged by the exact 457A literal
  algorithm. A sink fed a variable (error message, grid proper
  name) is neutral. Same 95% floor. Android's >=55-UI-files
  floor is a growth target only — Linux has main/LoginDialog/
  SessionController today and does not claim 55 files
  (D-C458-1); the ratio floor applies to existing surfaces.
- **tr() contract**: domain strings use
  `lpTr("<domain>", source)` — context is the domain, never the
  widget class name bare `QObject::tr()` would use. Numerus via
  `lpTr(context, source, disambiguation, n)` with `%n`; format
  args Qt `%1/%2` + `.arg()`, never printf, never concatenation
  around a variable (D-C458-2).
- **Migrated this cycle**: the 10 shell-owned literals in
  `src/main.cpp` + `src/LoginDialog.cpp` (window titles incl.
  `%1` display-name form, "Grid:", "Start at:", "Last
  location", "Home", "First Last", avatar-name tooltip,
  "Logging in…") now go through `lpTr(Strings::kShell, ...)`;
  `Strings.h` gains the five domain context constants + the
  numerus `lpTr` overload. Grid proper names stay literal.
  Real-source scan after migration: 0 hardcoded, coverage
  passes (harness-pinned).
- **.ts import manifest** (`i18n/IMPORT-MANIFEST.md`): per
  domain Android `strings_<domain>.xml` ->
  `i18n/domains/linkpoint_<domain>_<lang>.ts` -> `.qm` via
  lrelease; counts 223/0, 153/4, 156/0, 148/3, 58/1 = 738 + 8;
  `<comment>` = `tag:name`; plurals = numerus; non-English
  imports empty `type="unfinished"`, no invented translations
  (D-C458-3). Generated files never hand-edited.
- **XDG**: `.qm` search `$XDG_DATA_HOME/linkpoint/i18n` ->
  GenericDataLocation `linkpoint/i18n` -> application
  directory (U-63 fallback). Catalogs never in XDG config;
  config holds only the `ui/locale` preference (D-C458-4).
- **Keyboard desktop**: mnemonics (`&File`, single `&`, `&&`
  literal) ride inside the translated string and must be
  unique per menu/dialog scope (`mnemonicCollisions`);
  `QKeySequence` shortcuts (`Ctrl+Q`) are never translated and
  never embedded in a tr() string (D-C458-5). Tab/Enter/Esc
  behaviour is locale-independent.

## Landed

`include/linkpoint_linux/LocalizationCallSites.h` (Qt-free scan
+ manifest + mnemonic/XDG policy), `Strings.h` domain contexts
+ numerus overload, main/LoginDialog call-site migration,
`i18n/IMPORT-MANIFEST.md`, C458 C ABI (`lp_c458_*`) + stub,
`tools/localization_call_sites_harness.cpp`, CMake target + app
source, build_manifest / version_metadata / README pins.
Base untouched (U-67).

## Pending (honest)

Qt 6 build (absent on VM) + QTranslator install for the five
domain contexts; running the importer over the Android XML +
`lupdate`/`lrelease` to materialise the 738+8 `.ts`/`.qm`;
translations (none exist Android-side); pseudo-locale
generation; base .so link (contract only). The 55-file Android
call-site surface has no Linux counterpart yet — new Linux UI
surfaces must land already-localized under the scan guardrail.
