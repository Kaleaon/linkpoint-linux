# C676 — Settings localized search (Linux parameters)

Mirror cycle 676. Origin: Linkpoint-Android
`797e8664..59167024` (7 commits/23 files, exact via PAT
compare), genuine delta `b7f3d3a5` "Localize Settings panel
keywords, subtitles, and diacritic-folding search"
(PR #1183). The `9f68f696` `chat_im_*` change in the same
range is resource translations only — no shell contract;
Linux catalogue strings are the i18n follow-up, not faked
here. Find Original (#1086) stays queued.

Linux gap was real: the c568 LanguagePicker folds diacritics
for language names only; no settings-panel descriptor set,
localized keyword key, or panel filter existed.

## D-C676-1 — Panel descriptors

All 18 panels in Android order (brand header, appearance,
language, display name, keyword alerts, notifications,
connection, maturity, graphics, controls, HUD overlay
layout, chat translation, Lovense, advanced, local region,
security, backup/restore/reset, diagnostics), each with
category, default-expanded/collapsible flags, a localized
keywords catalogue key (`settings_search_keywords_*`,
Android `keywordsRes`), and the trimmed language-neutral
technical fallback keywords verbatim (RLVa/FPS/HUD match in
every locale). A keywords key resolving blank in a shipped
locale is a catalogue defect the consumer counts and
reports — never a silent English substitution.

## D-C676-2 — Normalization

Mirrors Android `normalizeSettingsSearchText` without ICU:
UTF-8 decode (invalid byte → U+FFFD, advance one),
locale-aware lowercase (Turkish/Azeri `I` → dotless `ı`,
`İ` → `i`; elsewhere `İ` → `i` via the combining-dot strip,
exactly as lowercase+NFD+strip yields), precomposed
Latin/Greek/Cyrillic letters fold to their NFD base,
combining marks U+0300..U+036F stripped, Hangul syllables
decompose to jamo as NFD does. Letters NFD does not
decompose (ø æ œ ß đ ł ð þ) and marks outside the stripped
block (Japanese dakuten U+3099, Arabic/Hebrew vowel points)
are preserved — folding them would invent matches Android
does not make. Accented and unaccented queries therefore
match identically (`sécurité` = `securite`), while `が`
stays distinct from `か`.

## D-C676-3 — Filter

Searchable text is title + subtitle + localized keywords +
technical fallback, normalized as one string; every
whitespace query token must substring-match (AND, Android
`tokens.all`). Empty/whitespace query returns every panel
in descriptor order; results are never re-ranked. A panel
whose catalogue text is missing searches on fallback only
and is counted, never dropped.

## D-C676-4 — Consumer (desktop parameters)

Qt 6 search field (`settings_search_input`, placeholder /
clear / empty-state / reset catalogue keys), Ctrl+F focuses
it, Esc clears a non-empty query only (Esc on empty belongs
to the dialog), clear/reset restore the full list, locale
change re-filters under the new folding rules with the
query kept, empty result shows the localized empty state
with the raw query. Teardown refuses further edits.

## Pending (honest)

Qt6/moc compile of the search field, U-63 catalogue
resolution of the 18 keywords keys across shipped locales,
and the base linuxX64/linuxArm64 `.so` are U-66 pending,
labelled. Arm64 full-suite CI pending. #776 untouched.
