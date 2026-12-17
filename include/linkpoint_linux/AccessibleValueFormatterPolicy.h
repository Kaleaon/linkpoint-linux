/* AccessibleValueFormatterPolicy.h -- mirror
 * cycle 718 (Linux). Newest Apple contract in
 * bfa5a846..9296a0a8 (62 commits/73 files of
 * Stitch merges: visionOS, SimStats, viewer
 * URI, shared media, group notices, HUD
 * overlay, local region -- queued behind this
 * slice): head 9296a0a8 "Harden accessible
 * value formatters against non-finite traps"
 * (session 1460). Apple formatPercent /
 * formatDegrees / formatMegabytes /
 * formatInteger / formatWholeMeters converted
 * through Int(rounded()), trapping on NaN,
 * infinity or out-of-range persisted/server
 * slider values read back for VoiceOver; they
 * now share saturatingRoundedInt (NaN=0,
 * extremes saturate, in-range rounding
 * unchanged) and formatDecimal clamps places
 * to at most 9. Linux had no accessible value
 * formatter policy at all (grep-verified) --
 * in C++ the same cast is undefined behaviour,
 * worse than a trap.
 *
 * Linux translation (Qt6 desktop, mouse +
 * keyboard, resizable multi-window, AT-SPI):
 * one header-only formatter set feeds
 * QAccessible value text for sliders and
 * spinboxes in every window; the control's
 * own range clamp stays first line, this is
 * the last line when a persisted XDG value or
 * a server-supplied number reaches the
 * formatter unclamped. Suffixes/units are
 * catalogue-neutral symbols (%/deg/MB/m/mm/s);
 * grouping is never applied (raw integer).
 * Qt6/moc mount + base .so value feed pending
 * U-66 -- contract only, not claimed; no
 * protocol invented.
 *
 * Defects not copied: D1 Apple formatDecimal
 * still renders "nan"/"inf" for non-finite
 * input (Linux: non-finite decimal reads as
 * signed zero at the requested places -- an
 * AT must never announce nan/inf as a value);
 * D2 saturation is silent upstream (Linux:
 * every format returns its classification so
 * the consumer counts NaN/saturated reads and
 * diagnostics can surface a corrupt persisted
 * value instead of hiding it).
 *
 * D-C718-1 saturatingRoundedInt core (NaN=0,
 *          saturate at int64 ends, round half
 *          away from zero, classification),
 * D-C718-2 integer formatters (percent from
 *          normalized, degrees, megabytes,
 *          raw integer, whole metres),
 * D-C718-3 decimal formatters (places clamped
 *          0..9, en-US point, -0 normalized,
 *          non-finite as zero; mm/seconds/
 *          degrees-decimal/signed-metres),
 * D-C718-4 consumer (counters, status,
 *          teardown; torn-down formats empty).
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>

namespace linkpoint::accfmt {

inline constexpr int kCycle = 718;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "accessible_value_formatter_status";
inline constexpr const char* kStatusKey =
    "shell.a11y.accessible_value_formatter_status";
inline constexpr int kMaxDecimalPlaces = 9;

enum class Class { Normal, NaN, SaturatedHigh, SaturatedLow };

inline const char* className(Class c) {
  switch (c) {
    case Class::Normal: return "normal";
    case Class::NaN: return "nan";
    case Class::SaturatedHigh: return "saturated_high";
    case Class::SaturatedLow: return "saturated_low";
  }
  return "normal";
}

struct Rounded {
  int64_t value = 0;
  Class cls = Class::Normal;
};

/* D-C718-1. Thresholds are the double images of
 * the int64 ends exactly as Apple compares
 * against Double(Int.max/min): a finite value
 * at/above 2^63 saturates high, at/below -2^63
 * saturates low; anything strictly inside
 * rounds half away from zero (std::round,
 * matching Swift rounded() default) and the
 * cast is then in range by construction. */
inline Rounded saturatingRoundedInt(double v) {
  if (std::isnan(v)) return {0, Class::NaN};
  constexpr double kHi =
      static_cast<double>(std::numeric_limits<int64_t>::max());
  constexpr double kLo =
      static_cast<double>(std::numeric_limits<int64_t>::min());
  if (v >= kHi)
    return {std::numeric_limits<int64_t>::max(),
            Class::SaturatedHigh};
  if (v <= kLo)
    return {std::numeric_limits<int64_t>::min(),
            Class::SaturatedLow};
  return {static_cast<int64_t>(std::round(v)), Class::Normal};
}

struct Formatted {
  std::string text;
  Class cls = Class::Normal;
  bool placesClamped = false;
};

/* D-C718-2 integer formatters. Percent takes a
 * normalized 0...1 value (trunk PERCENT), the
 * rest take domain values; suffixes verbatim
 * from the Apple contract. */
inline Formatted formatPercent(double normalized) {
  Rounded r = saturatingRoundedInt(normalized * 100.0);
  return {std::to_string(r.value) + "%", r.cls, false};
}
inline Formatted formatDegrees(double degrees) {
  Rounded r = saturatingRoundedInt(degrees);
  return {std::to_string(r.value) + "\xC2\xB0", r.cls, false};
}
inline Formatted formatMegabytes(double megabytes) {
  Rounded r = saturatingRoundedInt(megabytes);
  return {std::to_string(r.value) + " MB", r.cls, false};
}
inline Formatted formatInteger(double value) {
  Rounded r = saturatingRoundedInt(value);
  return {std::to_string(r.value), r.cls, false};
}
inline Formatted formatWholeMeters(double meters) {
  Rounded r = saturatingRoundedInt(meters);
  return {std::to_string(r.value) + " m", r.cls, false};
}

/* D-C718-3 decimal core. Places clamp 0..9
 * (Apple D: a bogus places cannot request an
 * unbounded width; callers use 2-3). Non-finite
 * reads as zero (defect D1 not copied); -0
 * normalizes so AT never hears "minus zero"
 * for an unsigned field. snprintf %f in the
 * "C" numeric convention -- the shell sets no
 * LC_NUMERIC, and the catalogue owns any
 * localized rendering above this contract. */
inline int clampPlaces(int places) {
  if (places < 0) return 0;
  if (places > kMaxDecimalPlaces) return kMaxDecimalPlaces;
  return places;
}
inline Formatted formatDecimal(double value, int places = 3) {
  int p = clampPlaces(places);
  bool clamped = p != places;
  Class cls = Class::Normal;
  double v = value;
  if (std::isnan(v)) { v = 0.0; cls = Class::NaN; }
  if (std::isinf(v)) {
    cls = v > 0 ? Class::SaturatedHigh : Class::SaturatedLow;
    v = 0.0;
  }
  if (v == 0.0) v = 0.0;  /* drop -0 sign */
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.*f", p, v);
  std::string text(buf);
  if (text.rfind("-0", 0) == 0 &&
      text.find_first_not_of("-0.") == std::string::npos)
    text.erase(0, 1);
  return {text, cls, clamped};
}
inline Formatted formatMillimeters(double mm) {
  Formatted f = formatDecimal(mm, 1);
  f.text += " mm";
  return f;
}
inline Formatted formatSeconds(double s) {
  Formatted f = formatDecimal(s, 1);
  f.text += " s";
  return f;
}
inline Formatted formatDegreesDecimal(double degrees) {
  Formatted f = formatDecimal(degrees, 1);
  f.text += "\xC2\xB0";
  return f;
}
/* Signed metres keep the sign for nonzero and
 * for exact zero ("+0.00 m", Apple contract);
 * non-finite reads "+0.00 m" via the core. */
inline Formatted formatSignedMeters(double meters) {
  Formatted f = formatDecimal(meters, 2);
  if (!f.text.empty() && f.text[0] != '-')
    f.text = "+" + f.text;
  f.text += " m";
  return f;
}

/* D-C718-4 consumer: one per shell; counts
 * every read so a corrupt persisted value is
 * visible in diagnostics (defect D2). */
class Consumer {
 public:
  Formatted present(Formatted f) {
    if (tornDown_) return {"", Class::Normal, false};
    ++formatted_;
    if (f.cls == Class::NaN) ++nan_;
    if (f.cls == Class::SaturatedHigh ||
        f.cls == Class::SaturatedLow) ++saturated_;
    if (f.placesClamped) ++placesClamped_;
    lastText_ = f.text;
    return f;
  }
  int formatted() const { return formatted_; }
  int nan() const { return nan_; }
  int saturated() const { return saturated_; }
  int placesClamped() const { return placesClamped_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return std::string(kStatusKey) + " formatted=" +
           std::to_string(formatted_) + " nan=" +
           std::to_string(nan_) + " saturated=" +
           std::to_string(saturated_) + " last=" + lastText_;
  }
  void teardown() {
    formatted_ = nan_ = saturated_ = placesClamped_ = 0;
    lastText_.clear();
    tornDown_ = true;
  }
 private:
  int formatted_ = 0, nan_ = 0, saturated_ = 0;
  int placesClamped_ = 0;
  bool tornDown_ = false;
  std::string lastText_;
};

inline bool accessibleValueFormatterOk718() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  return formatPercent(0.75).text == "75%" &&
         formatPercent(nan).text == "0%" &&
         formatDegrees(inf).cls == Class::SaturatedHigh &&
         formatMegabytes(-inf).cls == Class::SaturatedLow &&
         formatInteger(1e30).cls == Class::SaturatedHigh &&
         formatWholeMeters(128.6).text == "129 m" &&
         formatDecimal(0.5, 100).text == "0.500000000" &&
         formatDecimal(nan, 2).text == "0.00" &&
         formatSignedMeters(0.0).text == "+0.00 m";
}

}  // namespace linkpoint::accfmt
