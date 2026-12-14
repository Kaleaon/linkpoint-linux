# C568 — Language pill / picker parameters (Linux)

Mirror cycle 568. Target: Android PR #569 merge
`fd60d7fb7e1e24407d171d01cfbfb93d80d00e6e`, head
`64337e38bdd779a6acbdbce74d1d362e6a47fddf`, base
`e00c5c5b5cd744d1fb92a841f964a781e8c071d5` (32 files
+1549/-80, read exact via PAT `gh.py pulls/569+files`).
Contract: `include/linkpoint_linux/LanguagePicker.h`
(D-C568-1..8), harness `tools/language_picker_harness.cpp`.
Qt6 wiring + base linux .so (U-66) pending — contract-only,
labelled, never faked.

## What Android shipped

Top-bar globe pill on Login (icon + 2-letter code,
`login_language_button`) and a Settings Language panel
(`settings_language_panel`, below Appearance, pre-login and
signed-in) both open one shared searchable
`LanguagePickerSheet`: search field, System-default row with
resolved native subtitle, 9 autonym rows, checkmark on the
active row, empty state. Catalog en/es/fr/de/pt/ja/ko/
zh-Hans/ar with keywords, BCP-47 normalization (regional ->
supported), RTL for ar, persistence `app_language_tag`
("" = system, legacy `app_locale_tags` dual-written),
LocaleManager on API 33+ / context wrap + recreate on
26-32, all locales bundled (no language split). Login MFA
submit blocker became typed `{stringRes, formatArg}`.

## Linux translation (parameters, not copy)

- Picker is a modal Qt6 `QDialog`, not a bottom sheet:
  autofocused search, radio list with AT-SPI checked state,
  keyboard-first (type to filter, arrows, Enter select,
  Esc dismiss unchanged, Ctrl+F search), desktop row height
  36 + focus ring instead of 48dp touch targets.
- Persistence in XDG `QSettings` (`app_language_tag`,
  legacy fallback + dual-write); apply via bundled
  `linkpoint_<tag>.qm` QTranslator + `QLocale::setDefault`
  + layout direction, live-retranslating every open window.
  No restart/recreate (Android 26-32 loses transient state).
- Search folds diacritics (espanol/francais/portugues match
  the autonym directly), query resets on open, selected
  check compares normalized tags, unknown stored tags are
  flagged/logged while falling back to System default.
- Pill accessible name names the resolved language; the
  typed login blocker carries a string key + optional grid
  label arg with the pinned precedence; missing translations
  fall back to English, never the raw key.

## Defects not copied

Silent unknown-tag swallow; stale `rememberSaveable` search
query resurrecting across opens; un-normalized selected
check (stored `zh-CN` shows no checkmark); `remember{}`
frozen system name and pill not observing system-locale
change; recreate-on-change state loss; keyword-only
diacritic handling; zh-Hant collapsing to zh-Hans recorded
as a catalog decision, not silently extended.

## Catch-up

Qt6 dialog/pill/panel wiring + AT-SPI proof, .qm catalogues
for all 9, base linux .so live leg (U-66). Camera-bookmark
and Linux #549 (c557) still owed separately.
