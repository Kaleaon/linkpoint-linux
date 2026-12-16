/* LocaleDecimalParsePolicy.h — mirror cycle 657.
 * Android 138f00e1..b985a099 (195-commit mass merge);
 * genuine bounded delta 803a5aac: LocaleFormatters
 * parseDecimalDouble/Float — trim + strip Unicode
 * directional marks, Unicode decimal digits, ',',
 * U+066B and the locale separator normalised to '.',
 * U+2212 minus normalised, multiple separators and
 * blank/malformed/non-finite rejected. Linux had no
 * locale decimal parser at all: only C-locale
 * std::stod/strtod call sites, so "1,5" from a
 * de_DE/fr_FR desktop user failed or misparsed.
 * Linux parameters: UTF-8 std::string in (Qt QString
 * crosses via toUtf8 at the call site), the caller's
 * QLocale decimalPoint/minusSign code points passed
 * in, typed verdict out. Pure header, no Qt/socket. */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

namespace linkpoint::localedecimalparse {

inline constexpr int kCycle = 657;
inline constexpr int kDecisions = 4;
inline constexpr std::size_t kMaxInputBytes = 128;

enum class Verdict : int {
  Ok = 0,
  Blank = 1,
  Malformed = 2,
  MultipleSeparators = 3,
  NonFinite = 4,
  InvalidUtf8 = 5,
  TooLong = 6,
};

struct Result {
  Verdict verdict = Verdict::Blank;
  double value = 0.0;
  std::string normalized;
  bool ok() const { return verdict == Verdict::Ok; }
};

inline bool isDirectionalMark(std::uint32_t cp) {
  return cp == 0x061C || cp == 0x200E || cp == 0x200F ||
         cp == 0xFEFF || (cp >= 0x202A && cp <= 0x202E) ||
         (cp >= 0x2066 && cp <= 0x2069);
}

/* Decimal digit blocks Character.digit covers on the
 * Android side, bounded to the blocks a desktop user
 * plausibly types; -1 when not a decimal digit. */
inline int decimalDigit(std::uint32_t cp) {
  static constexpr std::uint32_t kZeroes[] = {
      0x0030, 0x0660, 0x06F0, 0x07C0, 0x0966, 0x09E6,
      0x0A66, 0x0AE6, 0x0B66, 0x0BE6, 0x0C66, 0x0CE6,
      0x0D66, 0x0DE6, 0x0E50, 0x0ED0, 0x0F20, 0x1040,
      0x1090, 0x17E0, 0x1810, 0x1946, 0x19D0, 0x1A80,
      0x1A90, 0x1B50, 0x1BB0, 0x1C40, 0x1C50, 0xA620,
      0xA8D0, 0xA900, 0xA9D0, 0xA9F0, 0xAA50, 0xABF0,
      0xFF10};
  for (std::uint32_t z : kZeroes)
    if (cp >= z && cp <= z + 9) return int(cp - z);
  return -1;
}

/* Strict UTF-8 decode of one code point; 0 = invalid
 * (overlong, surrogate, > U+10FFFF, truncated). */
inline std::size_t decodeUtf8(const std::string& s,
                              std::size_t i,
                              std::uint32_t& cp) {
  const auto b = [&](std::size_t k) {
    return std::uint32_t(std::uint8_t(s[k]));
  };
  std::uint32_t c = b(i);
  if (c < 0x80) { cp = c; return 1; }
  int n = 0; std::uint32_t min = 0;
  if ((c & 0xE0) == 0xC0) { n = 2; cp = c & 0x1F; min = 0x80; }
  else if ((c & 0xF0) == 0xE0) { n = 3; cp = c & 0x0F; min = 0x800; }
  else if ((c & 0xF8) == 0xF0) { n = 4; cp = c & 0x07; min = 0x10000; }
  else return 0;
  if (i + std::size_t(n) > s.size()) return 0;
  for (int k = 1; k < n; k++) {
    std::uint32_t t = b(i + std::size_t(k));
    if ((t & 0xC0) != 0x80) return 0;
    cp = (cp << 6) | (t & 0x3F);
  }
  if (cp < min || cp > 0x10FFFF ||
      (cp >= 0xD800 && cp <= 0xDFFF)) return 0;
  return std::size_t(n);
}

inline bool isTrimSpace(std::uint32_t cp) {
  return cp == ' ' || cp == '\t' || cp == '\r' ||
         cp == '\n' || cp == 0x00A0 || cp == 0x202F;
}

/* D-C657-1/2: normalise then parse. localeSeparator /
 * localeMinus are the caller's QLocale code points
 * (0 = none). Grouping separators are NOT stripped:
 * ',' is a decimal separator here, exactly as Android,
 * so "1,000" is 1.0, never one thousand. */
inline Result parseDecimal(const std::string& raw,
                           std::uint32_t localeSeparator = 0,
                           std::uint32_t localeMinus = 0) {
  Result r;
  if (raw.size() > kMaxInputBytes) {
    r.verdict = Verdict::TooLong; return r;
  }
  std::string norm;
  int separators = 0;
  bool anyDigit = false;
  std::size_t i = 0;
  /* Leading trim is handled by skipping spaces only
   * before any content; trailing spaces likewise end
   * content — an interior space is malformed. */
  bool started = false, ended = false;
  while (i < raw.size()) {
    std::uint32_t cp = 0;
    std::size_t n = decodeUtf8(raw, i, cp);
    if (n == 0) { r.verdict = Verdict::InvalidUtf8; return r; }
    i += n;
    if (isDirectionalMark(cp)) continue;
    if (isTrimSpace(cp)) {
      if (started) ended = true;
      continue;
    }
    if (ended) { r.verdict = Verdict::Malformed; return r; }
    started = true;
    int d = decimalDigit(cp);
    if (d >= 0) {
      norm += char('0' + d); anyDigit = true; continue;
    }
    if (cp == '.' || cp == ',' || cp == 0x066B ||
        (localeSeparator && cp == localeSeparator)) {
      if (++separators > 1) {
        r.verdict = Verdict::MultipleSeparators; return r;
      }
      norm += '.'; continue;
    }
    if (cp == '-' || cp == 0x2212 ||
        (localeMinus && cp == localeMinus)) {
      norm += '-'; continue;
    }
    if (cp == '+' || cp == 'e' || cp == 'E') {
      norm += char(cp); continue;
    }
    r.verdict = Verdict::Malformed; return r;
  }
  if (!started) { r.verdict = Verdict::Blank; return r; }
  if (!anyDigit) { r.verdict = Verdict::Malformed; return r; }
  r.normalized = norm;
  char* end = nullptr;
  double v = std::strtod(norm.c_str(), &end);
  if (!end || *end != '\0' || end == norm.c_str()) {
    r.verdict = Verdict::Malformed; return r;
  }
  if (!std::isfinite(v)) {
    r.verdict = Verdict::NonFinite; return r;
  }
  r.verdict = Verdict::Ok; r.value = v;
  return r;
}

/* D-C657-3: float form rejects values that overflow
 * float even when finite as double (Android parity). */
inline Result parseDecimalFloat(const std::string& raw,
                                std::uint32_t localeSeparator = 0,
                                std::uint32_t localeMinus = 0) {
  Result r = parseDecimal(raw, localeSeparator, localeMinus);
  if (r.ok() && !std::isfinite(float(r.value))) {
    r.verdict = Verdict::NonFinite; r.value = 0.0;
  }
  return r;
}

/* D-C657-4: catalogue source text; unknown = empty. */
inline const char* invalidKey() { return "numeric.invalid"; }
inline std::string sourceText(const std::string& key) {
  if (key == invalidKey())
    return "Enter a number, for example 1.5";
  return {};
}

inline bool localeDecimalParseOk657() {
  auto a = parseDecimal("1,5");
  auto b = parseDecimal("\xD9\xA1\xD9\xAB\xD9\xA5"); /* ١٫٥ */
  auto c = parseDecimal("\xE2\x88\x92" "2.25");       /* −2.25 */
  auto d = parseDecimal("1.2.3");
  auto e = parseDecimal("  ");
  auto f = parseDecimal("1e999");
  auto g = parseDecimal("\xE2\x80\x8E" "3,5");       /* LRM */
  return a.ok() && a.value == 1.5 && b.ok() &&
         b.value == 1.5 && c.ok() && c.value == -2.25 &&
         d.verdict == Verdict::MultipleSeparators &&
         e.verdict == Verdict::Blank &&
         f.verdict == Verdict::NonFinite && g.ok() &&
         g.value == 3.5 &&
         !sourceText(invalidKey()).empty() &&
         sourceText("nope").empty();
}

}  // namespace linkpoint::localedecimalparse
