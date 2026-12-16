/* LocaleDecimalFormatPolicy.h — mirror cycle 658.
 * Queued fallback adjacent c657 (Apple landing in
 * parallel, delta not invented): c657 landed locale
 * decimal PARSING, but Linux had no locale decimal
 * FORMATTER — a de_DE/fr_FR/ar numeric field
 * redisplayed through C-locale snprintf shows "1.5",
 * ASCII digits and U+002D, and re-editing that text
 * under c657 rules is ambiguous (',' is a decimal
 * separator there, grouping is never stripped).
 * Linux parameters: fixed notation only, the caller's
 * QLocale decimalPoint/minusSign/zeroDigit code points
 * passed in, UTF-8 std::string out (Qt crosses via
 * QString::fromUtf8), typed verdict. No grouping and
 * no exponent, ever: either would break the c657
 * round-trip. Pure header, no Qt/socket. */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

#include "linkpoint_linux/LocaleDecimalParsePolicy.h"

namespace linkpoint::localedecimalformat {

inline constexpr int kCycle = 658;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxFractionDigits = 6;
inline constexpr double kMaxMagnitude = 1e15;

enum class Verdict : int {
  Ok = 0,
  NonFinite = 1,
  TooLarge = 2,
  InvalidFractionDigits = 3,
  InvalidSeparator = 4,
  InvalidMinus = 5,
  InvalidDigitZero = 6,
};

struct Result {
  Verdict verdict = Verdict::NonFinite;
  std::string text;
  bool ok() const { return verdict == Verdict::Ok; }
};

inline bool validCodePoint(std::uint32_t cp) {
  return cp != 0 && cp <= 0x10FFFF &&
         !(cp >= 0xD800 && cp <= 0xDFFF);
}

inline std::string encodeUtf8(std::uint32_t cp) {
  std::string s;
  if (cp < 0x80) {
    s += char(cp);
  } else if (cp < 0x800) {
    s += char(0xC0 | (cp >> 6));
    s += char(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    s += char(0xE0 | (cp >> 12));
    s += char(0x80 | ((cp >> 6) & 0x3F));
    s += char(0x80 | (cp & 0x3F));
  } else {
    s += char(0xF0 | (cp >> 18));
    s += char(0x80 | ((cp >> 12) & 0x3F));
    s += char(0x80 | ((cp >> 6) & 0x3F));
    s += char(0x80 | (cp & 0x3F));
  }
  return s;
}

/* A separator/minus the c657 parser would misread is
 * refused here, at format time, not discovered on
 * re-edit: digits, sign/exponent letters, trim space
 * and directional marks can never be either. */
inline bool usableMark(std::uint32_t cp) {
  namespace p = linkpoint::localedecimalparse;
  return validCodePoint(cp) && p::decimalDigit(cp) < 0 &&
         cp != '+' && cp != 'e' && cp != 'E' &&
         !p::isTrimSpace(cp) && !p::isDirectionalMark(cp);
}

/* D-C658-1/2: fixed notation, fractionDigits 0..6,
 * |value| <= 1e15, finite only. separator/minus/
 * digitZero are the caller's QLocale code points
 * (0 = '.' / '-' / '0'). Rounding is snprintf %.*f
 * (round-half-even on the exact binary value); a
 * result that rounds to zero loses its minus, so
 * "-0,00" is never displayed. No grouping separator
 * is emitted at any magnitude. */
inline Result formatDecimal(double value, int fractionDigits,
                            std::uint32_t separator = 0,
                            std::uint32_t minus = 0,
                            std::uint32_t digitZero = 0) {
  namespace p = linkpoint::localedecimalparse;
  Result r;
  if (fractionDigits < 0 ||
      fractionDigits > kMaxFractionDigits) {
    r.verdict = Verdict::InvalidFractionDigits; return r;
  }
  if (!std::isfinite(value)) {
    r.verdict = Verdict::NonFinite; return r;
  }
  if (std::fabs(value) > kMaxMagnitude) {
    r.verdict = Verdict::TooLarge; return r;
  }
  if (separator == 0) separator = '.';
  if (minus == 0) minus = '-';
  if (digitZero == 0) digitZero = '0';
  if (!usableMark(separator) || separator == '-') {
    r.verdict = Verdict::InvalidSeparator; return r;
  }
  if (!usableMark(minus) || minus == '.' || minus == ',' ||
      minus == 0x066B || minus == separator) {
    r.verdict = Verdict::InvalidMinus; return r;
  }
  if (!validCodePoint(digitZero) ||
      p::decimalDigit(digitZero) != 0) {
    r.verdict = Verdict::InvalidDigitZero; return r;
  }
  char buf[64];
  int n = std::snprintf(buf, sizeof buf, "%.*f",
                        fractionDigits, value);
  if (n <= 0 || std::size_t(n) >= sizeof buf) {
    r.verdict = Verdict::TooLarge; return r;
  }
  std::string raw(buf, std::size_t(n));
  bool anyNonZero = false;
  for (char c : raw)
    if (c >= '1' && c <= '9') anyNonZero = true;
  std::string out;
  for (char c : raw) {
    if (c == '-') {
      if (anyNonZero) out += encodeUtf8(minus);
    } else if (c == '.') {
      out += encodeUtf8(separator);
    } else if (c >= '0' && c <= '9') {
      out += encodeUtf8(digitZero + std::uint32_t(c - '0'));
    } else {
      r.verdict = Verdict::NonFinite; return r;
    }
  }
  r.verdict = Verdict::Ok; r.text = out;
  return r;
}

/* D-C658-3: the round-trip contract — formatted text
 * re-parses through the c657 parser (same separator/
 * minus code points) to within half a unit of the
 * last fraction digit. */
inline bool roundTrips(double value, int fractionDigits,
                       std::uint32_t separator = 0,
                       std::uint32_t minus = 0,
                       std::uint32_t digitZero = 0) {
  namespace p = linkpoint::localedecimalparse;
  Result f = formatDecimal(value, fractionDigits, separator,
                           minus, digitZero);
  if (!f.ok()) return false;
  auto back = p::parseDecimal(f.text, separator, minus);
  if (!back.ok()) return false;
  double tol = 0.5;
  for (int i = 0; i < fractionDigits; i++) tol /= 10.0;
  return std::fabs(back.value - value) <= tol + 1e-9;
}

/* D-C658-4: catalogue source text; unknown = empty.
 * Shares c657's numeric.invalid key: one message for
 * a field that cannot show or take a number. */
inline const char* invalidKey() { return "numeric.invalid"; }
inline std::string sourceText(const std::string& key) {
  if (key == invalidKey())
    return "Enter a number, for example 1.5";
  return {};
}

inline bool localeDecimalFormatOk658() {
  auto a = formatDecimal(1.5, 2, ',');
  auto b = formatDecimal(-2.25, 2, ',', 0x2212);
  auto c = formatDecimal(1.5, 1, 0x066B, 0, 0x0660);
  auto d = formatDecimal(-0.001, 2, ',');
  auto e = formatDecimal(1234567.5, 1, ',');
  return a.ok() && a.text == "1,50" && b.ok() &&
         b.text == "\xE2\x88\x92" "2,25" && c.ok() &&
         c.text == "\xD9\xA1\xD9\xAB\xD9\xA5" && d.ok() &&
         d.text == "0,00" && e.ok() &&
         e.text == "1234567,5" &&
         roundTrips(1.5, 2, ',') &&
         roundTrips(-2.25, 2, ',', 0x2212) &&
         roundTrips(1.5, 1, 0x066B, 0, 0x0660) &&
         !sourceText(invalidKey()).empty() &&
         sourceText("nope").empty();
}

}  // namespace linkpoint::localedecimalformat
