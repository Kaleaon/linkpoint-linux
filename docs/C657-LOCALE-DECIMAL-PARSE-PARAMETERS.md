# C657 — Locale decimal parse (Linux parameters)

Mirror cycle 657. Android `138f00e1..b985a099` was a
195-commit mass Stitch merge; the genuine bounded
delta mirrored here is `803a5aac` (locale-aware
decimal parsing in `LocaleFormatters`, wired to
BuildStudio / Cache / Map numeric inputs).

## Gap

Linux had no locale decimal parser: only C-locale
`std::stod`/`strtod` call sites, `QLocale` used for
language selection only. A de_DE/fr_FR desktop user
typing `1,5`, or Arabic-Indic digits with U+066B,
failed or misparsed in any numeric field.

## Decisions

- D-C657-1 UTF-8 in, typed verdict out
  (`Ok/Blank/Malformed/MultipleSeparators/NonFinite/
  InvalidUtf8/TooLong`, 128-byte cap). Directional
  marks (U+061C, U+200E/F, U+FEFF, U+202A–E,
  U+2066–9) stripped, edge whitespace (incl. NBSP)
  trimmed, interior space malformed. Strict UTF-8:
  overlong/surrogate/truncated rejected, never
  lossy-decoded.
- D-C657-2 Unicode decimal digit blocks normalised
  to ASCII; `.`, `,`, U+066B and the caller's
  QLocale decimalPoint all mean decimal separator,
  more than one is `MultipleSeparators`; `-`, U+2212
  and the QLocale minusSign mean minus. Grouping
  separators are not stripped — `1,000` is 1.0,
  exactly as Android. Exponent forms accepted;
  `inf`/`nan`/hex/trailing junk rejected; overflow
  is `NonFinite`, never clamped.
- D-C657-3 Float form rejects float-overflow even
  when finite as double (Android parity).
- D-C657-4 Catalogue source text for
  `numeric.invalid`; unknown keys render empty.

Qt call sites cross via `QString::toUtf8()` and pass
`QLocale().decimalPoint().unicode()` /
`negativeSign().unicode()`; no numeric Qt field
exists in the shell yet, so no call site is faked.

## Pending (labelled)

Qt6/moc compile and the real base `.so` remain U-66
pending; arm64 full suite CI pending; #776
untouched. The remaining ~194 Android commits in
the mass merge are not mirrored by this cycle.
