/* RadarDetailBearingPolicy — mirror cycle 765.
 * Origin: Android 261c7255 "Localize 16-point
 * radar bearings and avatar role labels"
 * (3911418d..8cc982d4 audit), translated to
 * Linux parameters: Qt6 desktop, mouse+keyboard,
 * resizable radar pane over the base linuxX64/
 * linuxArm64 C ABI. No protocol behaviour
 * invented: offsets/flags arrive from base; this
 * governs only the bearing + role KEYs in radar
 * object/avatar detail lines. Extends c764
 * (8-point summary) — detail lines are 16-point.
 *
 * D-C765-1 16-point KEY, never abbreviation:
 *   sector math unchanged from Android
 *   RadarElevationLogic.computeCompassBearing
 *   (deg = atan2(dx,dy), 0=N(+Y) 90=E(+X),
 *   normalised [0,360), sector =
 *   floor((deg+11.25)/22.5)%16) but result is
 *   one of sixteen exact catalogue KEYs
 *   social_radar_compass_{north,north_north_east,
 *   north_east,east_north_east,east,
 *   east_south_east,south_east,south_south_east,
 *   south,south_south_west,south_west,
 *   west_south_west,west,west_north_west,
 *   north_west,north_north_west} in sector
 *   order — never "NNE"-style English. The eight
 *   intermediate keys are new (Android added
 *   them in all 11 locales); the eight cardinal/
 *   intercardinal keys reuse c764's.
 * D-C765-2 zero is North, unknown is unknown:
 *   exact zero offset yields the north KEY
 *   (Android rule for detail lines; distinct
 *   from c764 summary same-position, which
 *   takes no bearing arg). Non-finite dx/dy
 *   yields NO bearing, never fabricated North.
 * D-C765-3 two detail sites + role KEY: object
 *   and avatar detail lines both resolve the
 *   bearing KEY at the site. Avatar role label
 *   reuses the existing radar-legend KEYs
 *   social_people_radar_legend_{blocked,friend,
 *   resident}, blocked wins over friend, never
 *   hardcoded Blocked/Friend/Resident. Avatar
 *   base detail is "bearing · role" only when
 *   location is shown AND bearing is known;
 *   hideLocation or unknown bearing -> role
 *   alone, no dangling separator/bearing arg.
 * D-C765-4 consumer: Qt objectName + KEY only,
 *   polite AT-SPI announce of detail line, no
 *   focus steal, keyboard-first radar pane;
 *   counters known/unknown/role-only; teardown
 *   clears + refuses.
 * Defects not copied: English abbreviation in
 * localised detail; hardcoded role word; NaN
 * North; zero-offset unknown; bearing shown
 * despite hideLocation; separator with no
 * bearing; new duplicate role strings instead
 * of legend reuse; 8-point summary keys forced
 * onto 16-point detail (or vice versa).
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::radardetail {

inline constexpr int kCycle = 765;
inline constexpr int kDecisions = 4;
inline constexpr int kSectorCount = 16;
inline constexpr int kDetailSiteCount = 2;
inline constexpr const char* kStatusObjectName =
    "radar_detail_status";
inline constexpr const char* kStatusKey =
    "shell.social.radar_detail_status";
inline constexpr const char* kCompassKeys[kSectorCount] = {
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

enum class Sector : int {
  kNorth = 0, kNorthNorthEast = 1, kNorthEast = 2,
  kEastNorthEast = 3, kEast = 4, kEastSouthEast = 5,
  kSouthEast = 6, kSouthSouthEast = 7, kSouth = 8,
  kSouthSouthWest = 9, kSouthWest = 10,
  kWestSouthWest = 11, kWest = 12,
  kWestNorthWest = 13, kNorthWest = 14,
  kNorthNorthWest = 15
};

/* D-C765-1/2: exact Android sector math; zero ->
 * north; nullopt when either offset non-finite. */
inline std::optional<Sector> sectorFor(double dx,
                                       double dy) {
  if (!std::isfinite(dx) || !std::isfinite(dy))
    return std::nullopt;
  if (dx == 0.0 && dy == 0.0) return Sector::kNorth;
  const double deg = std::atan2(dx, dy) * 180.0 /
                     3.14159265358979323846;
  const double norm =
      std::fmod(std::fmod(deg, 360.0) + 360.0, 360.0);
  const int sector =
      static_cast<int>(std::floor((norm + 11.25) / 22.5)) % 16;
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

/* D-C765-3: blocked wins over friend. */
inline const char* roleKey(bool blocked, bool isFriend) {
  if (blocked) return kRoleBlockedKey;
  if (isFriend) return kRoleFriendKey;
  return kRoleResidentKey;
}

struct AvatarDetail {
  bool showBearing = false;
  const char* bearing = nullptr; /* iff showBearing */
  const char* role = nullptr;    /* always set */
  bool separator = false;        /* iff showBearing */
  int bearingArgCount = 0;
};

/* D-C765-3: bearing+separator only when location
 * shown and bearing known; else role alone. */
inline AvatarDetail avatarDetail(double dx, double dy,
                                 bool blocked, bool isFriend,
                                 bool hideLocation) {
  AvatarDetail d;
  d.role = roleKey(blocked, isFriend);
  if (hideLocation) return d;
  const auto key = bearingKey(dx, dy);
  if (!key) return d;
  d.showBearing = true;
  d.bearing = *key;
  d.separator = true;
  d.bearingArgCount = 1;
  return d;
}

inline bool radarDetailOk765() {
  return kCycle == 765 && kDecisions == 4 &&
         kSectorCount == 16 && kDetailSiteCount == 2;
}

class Policy {
 public:
  AvatarDetail detail(double dx, double dy, bool blocked,
                      bool isFriend, bool hideLocation) {
    if (tornDown_) {
      AvatarDetail d;
      d.role = roleKey(blocked, isFriend);
      return d;
    }
    AvatarDetail d =
        avatarDetail(dx, dy, blocked, isFriend, hideLocation);
    if (d.showBearing)
      ++known_;
    else if (!hideLocation &&
             (!std::isfinite(dx) || !std::isfinite(dy)))
      ++unknown_;
    else
      ++roleOnly_;
    return d;
  }
  int64_t known() const { return known_; }
  int64_t unknown() const { return unknown_; }
  int64_t roleOnly() const { return roleOnly_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    known_ = unknown_ = roleOnly_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t known_ = 0, unknown_ = 0, roleOnly_ = 0;
};

}  // namespace linkpoint::radardetail
