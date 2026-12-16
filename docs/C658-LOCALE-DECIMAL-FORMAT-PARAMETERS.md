# C658 — Locale decimal format parameters (Linux)

Mirror cycle 658, 2026-12-16. Apple landing
45d149ac..780fb054 was in flight in parallel; its delta
was not invented. Queued fallback adjacent c657.

## Gap

c657 landed locale decimal *parsing*
(`LocaleDecimalParsePolicy.h`): "1,5", Arabic-Indic
digits and U+2212 minus are accepted. Linux still had
no locale decimal *formatter*, so a numeric field
redisplayed through C-locale `snprintf` showed "1.5",
ASCII digits and U+002D — and re-editing that text
under c657 rules is ambiguous, because ',' is a
decimal separator there and grouping is never
stripped. Parse without format is half a locale field.

## Decisions

- D-C658-1 Fixed notation only. `formatDecimal(value,
  fractionDigits, separator, minus, digitZero)` takes
  the caller's QLocale `decimalPoint()`, `minusSign()`
  and `zeroDigit()` code points (0 = '.' / '-' / '0')
  and returns UTF-8 `std::string` (Qt crosses via
  `QString::fromUtf8`). Fraction digits 0..6,
  |value| <= 1e15, finite only; typed verdicts
  `NonFinite` / `TooLarge` / `InvalidFractionDigits` /
  `InvalidSeparator` / `InvalidMinus` /
  `InvalidDigitZero`.
- D-C658-2 No grouping, no exponent, ever — either
  would break the c657 round-trip (grouping ',' reads
  back as a decimal point). Rounding is `snprintf
  %.*f` (round-half-even on the exact binary value);
  a result that rounds to zero loses its minus, so
  "-0,00" is never displayed.
- D-C658-3 Round-trip contract: formatted text
  re-parses through the c657 parser with the same
  separator/minus code points to within half a unit
  of the last fraction digit (`roundTrips`). A
  separator/minus the parser would misread (digit,
  '+', 'e'/'E', trim space, directional mark, '.',
  ',' or U+066B as minus, minus == separator) is
  refused at format time, not discovered on re-edit.
  `digitZero` must be a real zero of a c657 digit
  block, so Arabic-Indic/Devanagari/fullwidth output
  reads back digit-for-digit.
- D-C658-4 Catalogue: shares c657's `numeric.invalid`
  key and source text — one message for a field that
  can neither show nor take a number; unknown keys
  return empty.

## Linux parameters

Desktop numeric fields (BuildStudio/Cache/Map-style
inputs, preferences) format with the session QLocale
code points and parse with c657; the pair is the whole
field contract. Keyboard-first editing is unchanged:
the formatted text is ordinary selectable text, no
grouping characters to delete around.

## Pending (honest, not faked)

Qt6/moc compile and the real base linuxX64/linuxArm64
.so (U-66) remain pending — this is a pure header
policy plus C ABI contract (`lp_c658_*`) and stub; no
Qt numeric field call site is faked. arm64 full-suite
CI pending. #776 untouched.
