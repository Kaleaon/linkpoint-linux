/* RlvaReachBlockedNoticePolicy — mirror cycle 762.
 * Origin: Android a95f8c19 "Keep unknown RLVa
 * reach limits distinct from zero in action
 * sheet" (a73ea1ce..e804e93e audit), translated
 * to Linux parameters: Qt6 desktop, mouse+
 * keyboard, multi-window action pane / object
 * details dialog over the base linuxX64/
 * linuxArm64 C ABI. No protocol behaviour
 * invented: the RLVa reach limit arrives from
 * base; this governs only how a blocked touch
 * or sit presents it. Extends c748 (shared-
 * media touch) and c591 (sit keys) to all four
 * action-sheet / object-details sites.
 *
 * D-C762-1 unknown is not zero, both actions:
 *   a limit is shown only when known, finite
 *   and >= 0. Unknown, NaN, +/-infinity and
 *   negative limits use the distance-free KEY
 *   with NO format argument, never a fabricated
 *   "max 0 m" (Android defect: ?: 0f).
 * D-C762-2 genuine zero stays zero: a known
 *   0.0 (and -0.0, normalised to +0.0) uses the
 *   max-distance KEY with the zero argument
 *   intact, distinct from unknown in key,
 *   argument and counters, for touch and sit.
 * D-C762-3 exact keys + sit-chip rule: touch
 *   max = world_action_sheet_touch_blocked_
 *   rlva_max, touch unknown = world_shared_
 *   media_error_touch_rlva_unknown_distance,
 *   sit max = world_action_sheet_sit_blocked_
 *   rlva_max, sit unknown = world_action_sit_
 *   blocked_rlva. A sit blocked for a reason
 *   other than too-far always uses the distance-
 *   free sit KEY even when a limit is known
 *   (Android hardcoded English chip not copied).
 *   Same notice on action sheet and object
 *   details; presentation never unblocks.
 * D-C762-4 consumer: Qt objectName + KEY only,
 *   polite AT-SPI announce, no focus steal,
 *   Esc/dismiss stays with the owning pane;
 *   counters known/zero/unknown/not-too-far;
 *   teardown clears + refuses (still blocked).
 * Defects not copied: coercing unknown to 0;
 * rendering non-finite/negative limits; dummy
 * format arg on distance-free strings; English
 * literal sit chip; retry on a policy block.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::rlvareach {

inline constexpr int kCycle = 762;
inline constexpr int kDecisions = 4;
inline constexpr int kSurfaceCount = 2;
inline constexpr int kSiteCount = 4;
inline constexpr const char* kStatusObjectName =
    "rlva_reach_blocked_status";
inline constexpr const char* kStatusKey =
    "shell.world.rlva_reach_blocked_status";
inline constexpr const char* kTouchMaxKey =
    "world_action_sheet_touch_blocked_rlva_max";
inline constexpr const char* kTouchUnknownKey =
    "world_shared_media_error_touch_rlva_unknown_distance";
inline constexpr const char* kSitMaxKey =
    "world_action_sheet_sit_blocked_rlva_max";
inline constexpr const char* kSitUnknownKey =
    "world_action_sit_blocked_rlva";

inline bool distanceUsable(
    std::optional<double> maxDistanceMeters) {
  return maxDistanceMeters.has_value() &&
         std::isfinite(*maxDistanceMeters) &&
         *maxDistanceMeters >= 0.0;
}

enum class Action : int { kTouch = 0, kSit = 1 };
enum class Surface : int {
  kActionSheet = 0,
  kObjectDetails = 1
};

struct Notice {
  Action action = Action::kTouch;
  Surface surface = Surface::kActionSheet;
  bool blocked = true;   /* D-C762-3: always */
  bool retryable = false;
  bool tooFar = true;    /* sit only */
  bool hasDistance = false;
  double distanceMeters = 0.0; /* valid iff hasDistance */
  const char* key = kTouchUnknownKey;
  int formatArgCount = 0;
};

inline Notice noticeFor(
    Action action,
    std::optional<double> maxDistanceMeters,
    bool tooFar = true,
    Surface surface = Surface::kActionSheet) {
  Notice n;
  n.action = action;
  n.surface = surface;
  n.tooFar = tooFar;
  const bool show = distanceUsable(maxDistanceMeters) &&
                    (action == Action::kTouch || tooFar);
  if (show) {
    n.hasDistance = true;
    n.distanceMeters =
        *maxDistanceMeters == 0.0 ? 0.0
                                  : *maxDistanceMeters;
    n.key = action == Action::kTouch ? kTouchMaxKey
                                     : kSitMaxKey;
    n.formatArgCount = 1;
  } else {
    n.key = action == Action::kTouch
                ? kTouchUnknownKey
                : kSitUnknownKey;
  }
  return n;
}

inline Notice touchBlockedNotice(
    std::optional<double> maxDistanceMeters,
    Surface surface = Surface::kActionSheet) {
  return noticeFor(Action::kTouch, maxDistanceMeters,
                   true, surface);
}

inline Notice sitBlockedNotice(
    std::optional<double> maxDistanceMeters,
    bool tooFar = true,
    Surface surface = Surface::kActionSheet) {
  return noticeFor(Action::kSit, maxDistanceMeters,
                   tooFar, surface);
}

inline bool rlvaReachOk762() {
  return kCycle == 762 && kDecisions == 4 &&
         kSurfaceCount == 2 && kSiteCount == 4;
}

class Policy {
 public:
  Notice notice(Action action,
                std::optional<double> limit,
                bool tooFar = true,
                Surface surface = Surface::kActionSheet) {
    if (tornDown_) {
      Notice n;
      n.action = action;
      n.surface = surface;
      n.tooFar = tooFar;
      n.key = action == Action::kTouch
                  ? kTouchUnknownKey
                  : kSitUnknownKey;
      return n;
    }
    Notice n = noticeFor(action, limit, tooFar, surface);
    if (action == Action::kSit && !tooFar)
      ++notTooFar_;
    else if (!n.hasDistance)
      ++unknown_;
    else if (n.distanceMeters == 0.0)
      ++zero_;
    else
      ++known_;
    return n;
  }
  int64_t known() const { return known_; }
  int64_t zero() const { return zero_; }
  int64_t unknown() const { return unknown_; }
  int64_t notTooFar() const { return notTooFar_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    known_ = zero_ = unknown_ = notTooFar_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t known_ = 0, zero_ = 0, unknown_ = 0;
  int64_t notTooFar_ = 0;
};

}  // namespace linkpoint::rlvareach
