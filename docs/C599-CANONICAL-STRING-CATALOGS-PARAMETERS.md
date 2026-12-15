# C599 — Canonical string-catalog ordering (Linux parameters)

Mirror cycle 599. Origin: Android PR #773, merge
`b91e7bcd734bf9decd30b707d6cabdb391a4d499`, head
`6a37a960ca094c86519d0cbb0ebcc3cb2d4003a7`, base
`e9ac03e43ee11be645e09a4a23b698b3a2a96c38` (115 files,
+38776/−37012): canonical alphabetical sorting of all 66 string
catalogs (11 locales × 6) via `tools/ci/sort_string_catalogs.py`
`--check`/`--fix`, dynamic catalog discovery, guardrail +
pre-commit wiring, and signature-preserving splits of
`ViewerHost.kt`, `MoreScreens.kt`, `LoginScreen.kt`, `Prefs.kt`.

## What mirrors, what does not

- **Mirrors (genuine residue):** deterministic canonical
  ordering, dynamic discovery, check/fix guardrail, cross-locale
  completeness surfacing.
- **Does not mirror:** the four hub-file splits (refactor, no
  behaviour; Linux headers are already per-feature), the sorted
  Android XML itself, and the `PrefsKeyRegistry` hud_* keys
  (merely moved within the file; already on Linux since c583).
  The PR body's ShoppingUnpacker/NoticesScreen/AndroidManifest/
  MapScreen claims have no corresponding files in the diff.

## Linux translation (Qt parameters)

Catalogs are `i18n/linkpoint_<locale>.ts` (en/fr/ja today, 346
messages each), loaded via `QTranslator` with English-source
fallback (C457, credited). Ordering is by `(context, key, kind)`
in unsigned-byte (UTF-8 codepoint) order — origin's `(name, tag)`
tuple, plurals before string for the same key. This is a
build/CI guardrail, not runtime behaviour: no user-facing string
changes; keyboard-first desktop and AT-SPI surface unchanged
(status key `settings.language.catalog_status`, AT-SPI name
`catalog_sort_status`). Qt Linguist `lupdate`/`lrelease` wiring
and the base linux `.so` remain pending U-66 — contract-only,
labelled honestly, no live Qt proof claimed.

## Decisions D-C599-1..8

1. Canonical order `(context, key, kind)`, bytewise, stable,
   idempotent; adjacent inversions reported.
2. Dynamic discovery of `linkpoint_<locale>.ts` (locale-tag
   validated); new catalogs need no code change; backups/temp/
   non-locale qualifiers rejected.
3. Cross-locale completeness: missing keys surfaced,
   `translatable=false` exempt, extra keys reported.
4. Preservation: fix reorders whole entry blocks only —
   declaration, root attributes, `translatable`/`formatted`,
   escaping, inline tags, UTF-8, and standalone comments
   (attached to the following entry).
5. Duplicate `(context, key, kind)` is an error blocking fix;
   string+plurals sharing a key is legal, plurals first.
6. Check/fix agreement (formatting drift fails check too) and
   all-or-nothing atomic fix; no catalogs found exits 1.
7. `--check` in pre-commit + CI guardrails; `--fix` manual
   only; a missing tool fails the guardrail.
8. Qt 6 parameters above; U-66 pending.

## Origin defects not copied

Standalone comments silently deleted by `--fix`; `--check`
passing sorted-but-noncanonical files that `--fix` rewrites;
duplicate keys passing; `TOKEN_RE` self-closing `<string/>`
swallowing following entries, `name=` matched inside text,
single-quoted attributes missed, `>` in attribute values
breaking matches; `values-night`/`values-v21` treated as locale
catalogs; file-by-file non-atomic `--fix` leaving partial
results on error; pre-commit silently skipping when the tool is
absent.

## Verification

`canonical_string_catalogs_harness` (115 checks) + build
manifest + version metadata, strict `-Werror` ASan+UBSan
harness TUs against the labelled stub. See `docs/VERIFICATION.md`
cycle 599 record for the full-suite count.
