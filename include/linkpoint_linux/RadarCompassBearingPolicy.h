/* RadarCompassBearingPolicy — mirror cycle 764.
 * Origin: Android 8abded91 "Localize radar
 * compass bearings in accessibility summaries"
 * (6ebf0530..3911418d audit), translated to
 * Linux parameters: Qt6 desktop, mouse+keyboard,
 * resizable radar pane over the base linuxX64/
 * linuxArm64 C ABI. No protocol behaviour
 * invented: offsets arrive from base; this
 * governs only the bearing KEY in the radar
 * accessibility summary. Supersedes the English
 * word lp_radar_compass_bearing for summary use.
 *
 * D-C764-1 KEY, never a word: sector math is
 *   unchanged (deg = atan2(dx,dy) in degrees,
 *   0=N(+Y) 90=E(+X) 180=S 270=W, normalised
 *   [0,360), sector = floor((deg+22.5)/45)%8)
 *   but the result is one of the eight exact
 *   catalogue KEYs social_radar_compass_{north,
 *   north_east,east,south_east,south,south_west,
 *   west,north_west} in sector order — never a
 *   hardcoded English direction interpolated
 *   into an otherwise localised summary.
 * D-C764-2 unknown stays unknown: a non-finite
 *   dx or dy (NaN, +/-infinity) yields NO
 *   bearing (Android null), never North from
 *   atan2(NaN,..). The summary then uses the
 *   bearing-free KEY with no bearing argument.
 * D-C764-3 nested-key summary argument: at all
 *   three summary sites (nearest, nearest+
 *   bearing, nearest+bearing+roles) a known
 *   bearing rides as a nested catalogue KEY
 *   argument (Android UiText.StringResource),
 *   resolved in the summary's own locale; a
 *   same-position nearest takes no bearing
 *   argument even though atan2(0,0) is North.
 * D-C764-4 consumer: Qt objectName + KEY only,
 *   polite AT-SPI announce of the one-line
 *   summary, no focus steal, keyboard-first
 *   radar pane; counters known/unknown/same-
 *   position; teardown clears + refuses.
 * Defects not copied: English bearing word in a
 * localised summary; NaN silently North; dummy
 * bearing arg when unknown/same-position; raw
 * string arg instead of nested KEY; minimap
 * abbreviations unified with radar full names.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::radarcompass {

inline constexpr int kCycle = 764;
inline constexpr int kDecisions = 4;
inline constexpr int kSectorCount = 8;
inline constexpr int kSummarySiteCount = 3;
inline constexpr const char* kStatusObjectName =
    "radar_compass_status";
inline constexpr const char* kStatusKey =
    "shell.social.radar_compass_status";
inline constexpr const char* kCompassKeys[kSectorCount] = {
    "social_radar_compass_north",
    "social_radar_compass_north_east",
    "social_radar_compass_east",
    "social_radar_compass_south_east",
    "social_radar_compass_south",
    "social_radar_compass_south_west",
    "social_radar_compass_west",
    "social_radar_compass_north_west"};
inline constexpr const char* kSummaryNearestKey =
    "social_radar_summary_nearest";
inline constexpr const char* kSummaryBearingKey =
    "social_radar_summary_nearest_bearing";
inline constexpr const char* kSummaryBearingRolesKey =
    "social_radar_summary_nearest_bearing_roles";

enum class Sector : int {
  kNorth = 0, kNorthEast = 1, kEast = 2,
  kSouthEast = 3, kSouth = 4, kSouthWest = 5,
  kWest = 6, kNorthWest = 7
};

/* D-C764-1/2: exact Android sector math; nullopt
 * when either offset is non-finite. */
inline std::optional<Sector> sectorFor(double dx,
                                       double dy) {
  if (!std::isfinite(dx) || !std::isfinite(dy))
    return std::nullopt;
  const double deg = std::atan2(dx, dy) * 180.0 /
                     3.14159265358979323846;
  const double norm =
      std::fmod(std::fmod(deg, 360.0) + 360.0, 360.0);
  const int sector =
      static_cast<int>(std::floor((norm + 22.5) / 45.0)) % 8;
  return static_cast<Sector>(sector);
}

inline const char* keyForSector(Sector sector) {
  const int i = static_cast<int>(sector);
  return (i >= 0 && i < kSectorCount) ? kCompassKeys[i]
                                      : nullptr;
}

inline std::optional<const char*> bearingKey(double dx,
                                             double dy) {
  const auto sector = sectorFor(dx, dy);
  if (!sector) return std::nullopt;
  return keyForSector(*sector);
}

struct SummaryBearing {
  bool hasBearing = false;
  const char* key = nullptr; /* valid iff hasBearing */
  bool nestedKeyArg = false; /* D-C764-3 */
  int bearingArgCount = 0;
  bool samePosition = false;
};

/* D-C764-3: same-position and unknown both take
 * no bearing argument; known rides nested-KEY. */
inline SummaryBearing summaryBearing(
    double dx, double dy, bool samePosition = false) {
  SummaryBearing s;
  s.samePosition = samePosition;
  if (samePosition) return s;
  const auto key = bearingKey(dx, dy);
  if (!key) return s;
  s.hasBearing = true;
  s.key = *key;
  s.nestedKeyArg = true;
  s.bearingArgCount = 1;
  return s;
}

inline bool radarCompassOk764() {
  return kCycle == 764 && kDecisions == 4 &&
         kSectorCount == 8 && kSummarySiteCount == 3;
}

class Policy {
 public:
  SummaryBearing summary(double dx, double dy,
                         bool samePosition = false) {
    if (tornDown_) {
      SummaryBearing s;
      s.samePosition = samePosition;
      return s;
    }
    SummaryBearing s = summaryBearing(dx, dy, samePosition);
    if (samePosition)
      ++same_;
    else if (s.hasBearing)
      ++known_;
    else
      ++unknown_;
    return s;
  }
  int64_t known() const { return known_; }
  int64_t unknown() const { return unknown_; }
  int64_t same() const { return same_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    known_ = unknown_ = same_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t known_ = 0, unknown_ = 0, same_ = 0;
};

}  // namespace linkpoint::radarcompass
