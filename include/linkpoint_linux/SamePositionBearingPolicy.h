/* SamePositionBearingPolicy — mirror cycle 772.
 * Origin: Android 66bcaac7 "fix(ui): same-
 * position bearing is unknown, never North"
 * (c33cbdb8..8c27e147; the rest is ground-sit
 * queue af0bbf05, Filament post-processing off
 * on software GLES 403ffa68, and viewport test
 * pins — queued, not this chunk), translated
 * to Linux parameters: Qt6 desktop, mouse+
 * keyboard, resizable radar pane + avatar
 * detail over the base linuxX64/linuxArm64
 * C ABI. No protocol behaviour invented:
 * offsets arrive from base; this governs only
 * whether a compass bearing KEY is presented.
 * Supersedes the c764/c765 zero rule: c764
 * sectorFor(0,0) read North and c765 detail
 * zero explicitly yielded the north KEY — the
 * exact defect Android fixed at both sites
 * (RadarAccessibility.compassBearing and
 * RadarElevationLogic.computeCompassBearing).
 * Queued next: GROUP_BAN_ACCESS official
 * 1LL<<51 (2ad4c1c5; bit47 is
 * GP_MEMBER_VISIBLE_IN_DIR, never ban access),
 * ground-sit teleport queue, software-GLES
 * post gate.
 *
 * D-C772-1 zero is unknown at BOTH sites: an
 *   exact zero offset (dx==0 && dy==0, either
 *   sign of zero) yields NO bearing in the
 *   8-point accessibility summary AND the
 *   16-point avatar detail — a same-position
 *   target has no direction, never North from
 *   atan2(0,0). Exact equality only: a tiny
 *   nonzero offset is a real bearing.
 * D-C772-2 everything else unchanged: sector
 *   math exact (deg = atan2(dx,dy), 0=N(+Y)
 *   90=E(+X) 180=S 270=W, normalised [0,360);
 *   8-point floor((deg+22.5)/45)%8, 16-point
 *   floor((deg+11.25)/22.5)%16), catalogue
 *   KEYs exact (c764/c765 tables), genuine
 *   north (0,+y) still North, non-finite dx
 *   or dy still unknown. Same-position and
 *   non-finite are distinct reasons, both
 *   bearing-free.
 * D-C772-3 presentation follows knowledge:
 *   summary bearing rides as one nested KEY
 *   argument only when known (else the
 *   bearing-free summary KEY, no dummy arg);
 *   detail shows bearing + separator only
 *   when location is shown and bearing known,
 *   role KEY always (blocked > friend >
 *   resident, c765). Hidden location is its
 *   own reason, never conflated with zero.
 * D-C772-4 consumer: Qt objectName + KEY only,
 *   polite AT-SPI announce, no focus steal,
 *   keyboard-first radar pane; counters
 *   known/same-position/unknown; teardown
 *   clears counters and refuses every bearing
 *   (role still resolves for detail).
 * Defects not copied: zero coerced to North at
 * either site, epsilon dead-zone swallowing
 * tiny real offsets, dummy bearing arg when
 * unknown, English direction literals, reason
 * conflation (zero vs non-finite vs hidden).
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::sameposbearing {

inline constexpr int kCycle = 772;
inline constexpr int kDecisions = 4;
inline constexpr int kSummarySectorCount = 8;
inline constexpr int kDetailSectorCount = 16;
inline constexpr const char* kStatusObjectName =
    "same_position_bearing_status";
inline constexpr const char* kStatusKey =
    "shell.social.same_position_bearing_status";
inline constexpr const char* kSummaryKeys[8] = {
    "social_radar_compass_north",
    "social_radar_compass_north_east",
    "social_radar_compass_east",
    "social_radar_compass_south_east",
    "social_radar_compass_south",
    "social_radar_compass_south_west",
    "social_radar_compass_west",
    "social_radar_compass_north_west"};
inline constexpr const char* kDetailKeys[16] = {
    "social_radar_compass_north",
    "social_radar_compass_north_north_east",
    "social_radar_compass_north_east",
    "social_radar_compass_east_north_east",
    "social_radar_compass_east",
    "social_radar_compass_east_south_east",
    "social_radar_compass_south_east",
    "social_radar_compass_south_south_east",
    "social_radar_compass_south",
    "social_radar_compass_south_south_west",
    "social_radar_compass_south_west",
    "social_radar_compass_west_south_west",
    "social_radar_compass_west",
    "social_radar_compass_west_north_west",
    "social_radar_compass_north_west",
    "social_radar_compass_north_north_west"};
inline constexpr const char* kRoleBlockedKey =
    "social_people_radar_legend_blocked";
inline constexpr const char* kRoleFriendKey =
    "social_people_radar_legend_friend";
inline constexpr const char* kRoleResidentKey =
    "social_people_radar_legend_resident";

enum class Reason : int {
  kKnown = 0, kSamePosition = 1,
  kNonFinite = 2, kHiddenLocation = 3
};

inline Reason reasonFor(double dx, double dy) {
  if (!std::isfinite(dx) || !std::isfinite(dy))
    return Reason::kNonFinite;
  if (dx == 0.0 && dy == 0.0)
    return Reason::kSamePosition;
  return Reason::kKnown;
}

inline double normalisedDeg(double dx, double dy) {
  const double deg = std::atan2(dx, dy) * 180.0 /
                     3.14159265358979323846;
  return std::fmod(std::fmod(deg, 360.0) + 360.0, 360.0);
}

/* D-C772-1/2: 8-point summary sector; nullopt for
 * zero and non-finite alike. */
inline std::optional<int> summarySector(double dx,
                                        double dy) {
  if (reasonFor(dx, dy) != Reason::kKnown)
    return std::nullopt;
  return static_cast<int>(
             std::floor((normalisedDeg(dx, dy) + 22.5) /
                        45.0)) %
         8;
}

/* D-C772-1/2: 16-point detail sector; same rule. */
inline std::optional<int> detailSector(double dx,
                                       double dy) {
  if (reasonFor(dx, dy) != Reason::kKnown)
    return std::nullopt;
  return static_cast<int>(
             std::floor((normalisedDeg(dx, dy) + 11.25) /
                        22.5)) %
         16;
}

inline std::optional<const char*> summaryKey(double dx,
                                             double dy) {
  const auto s = summarySector(dx, dy);
  if (!s) return std::nullopt;
  return kSummaryKeys[*s];
}

inline std::optional<const char*> detailKey(double dx,
                                            double dy) {
  const auto s = detailSector(dx, dy);
  if (!s) return std::nullopt;
  return kDetailKeys[*s];
}

inline const char* roleKey(bool blocked, bool isFriend) {
  if (blocked) return kRoleBlockedKey;
  if (isFriend) return kRoleFriendKey;
  return kRoleResidentKey;
}

struct Summary {
  bool hasBearing = false;
  const char* key = nullptr; /* valid iff hasBearing */
  bool nestedKeyArg = false;
  int bearingArgCount = 0;
  Reason reason = Reason::kNonFinite;
};

/* D-C772-3: nested KEY arg only when known. */
inline Summary summary(double dx, double dy) {
  Summary s;
  s.reason = reasonFor(dx, dy);
  const auto key = summaryKey(dx, dy);
  if (!key) return s;
  s.hasBearing = true;
  s.key = *key;
  s.nestedKeyArg = true;
  s.bearingArgCount = 1;
  return s;
}

struct Detail {
  bool showBearing = false;
  const char* bearing = nullptr; /* iff showBearing */
  const char* role = nullptr;    /* always set */
  bool separator = false;        /* iff showBearing */
  int bearingArgCount = 0;
  Reason reason = Reason::kNonFinite;
};

/* D-C772-3: bearing+separator only when location
 * shown and bearing known; role alone otherwise. */
inline Detail detail(double dx, double dy, bool blocked,
                     bool isFriend, bool hideLocation) {
  Detail d;
  d.role = roleKey(blocked, isFriend);
  if (hideLocation) {
    d.reason = Reason::kHiddenLocation;
    return d;
  }
  d.reason = reasonFor(dx, dy);
  const auto key = detailKey(dx, dy);
  if (!key) return d;
  d.showBearing = true;
  d.bearing = *key;
  d.separator = true;
  d.bearingArgCount = 1;
  return d;
}

inline bool samePositionBearingOk772() {
  return kCycle == 772 && kDecisions == 4 &&
         kSummarySectorCount == 8 &&
         kDetailSectorCount == 16 &&
         !summarySector(0.0, 0.0).has_value() &&
         !detailSector(0.0, 0.0).has_value() &&
         summarySector(0.0, 1.0) == std::optional<int>(0);
}

class Policy {
 public:
  Summary resolveSummary(double dx, double dy) {
    if (tornDown_) {
      Summary s;
      s.reason = reasonFor(dx, dy);
      return s;
    }
    Summary s = summary(dx, dy);
    count(s.reason);
    return s;
  }
  Detail resolveDetail(double dx, double dy, bool blocked,
                       bool isFriend, bool hideLocation) {
    if (tornDown_) {
      Detail d;
      d.role = roleKey(blocked, isFriend);
      d.reason = hideLocation ? Reason::kHiddenLocation
                              : reasonFor(dx, dy);
      return d;
    }
    Detail d = detail(dx, dy, blocked, isFriend,
                      hideLocation);
    if (d.reason != Reason::kHiddenLocation)
      count(d.reason);
    return d;
  }
  int64_t known() const { return known_; }
  int64_t samePosition() const { return same_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    known_ = same_ = unknown_ = 0;
    tornDown_ = true;
  }
 private:
  void count(Reason r) {
    if (r == Reason::kKnown) ++known_;
    else if (r == Reason::kSamePosition) ++same_;
    else ++unknown_;
  }
  bool tornDown_ = false;
  int64_t known_ = 0, same_ = 0, unknown_ = 0;
};

}  // namespace linkpoint::sameposbearing
