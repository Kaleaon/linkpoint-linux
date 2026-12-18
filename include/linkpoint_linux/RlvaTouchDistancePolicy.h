/* RlvaTouchDistancePolicy — mirror cycle 748.
 * Origin: Android 4e9eea69 "Keep unknown RLVa
 * touch distance distinct from zero" (c747
 * audit; SharedMediaRecovery.touchBlockedNotice
 * + SharedMediaSheet call site + distance-free
 * string in 11 locales), translated to Linux
 * parameters: Qt6 desktop, mouse+keyboard,
 * multi-window panes over the base
 * linuxX64/linuxArm64 C ABI. No protocol
 * behaviour invented: the RLVa reach limit
 * arrives from base; this governs only how a
 * touch-blocked notice presents it.
 *
 * D-C748-1 unknown is not zero: a limit is
 *   shown only when known, finite and >= 0.
 *   Unknown (no value), NaN, +/-infinity and
 *   negative limits are unusable and must
 *   never render as a fabricated "0 m" (the
 *   Android defect: maxDistanceMeters ?: 0f).
 * D-C748-2 genuine zero stays zero: a known
 *   0.0 limit uses the distance notice with
 *   the zero argument intact — distinct from
 *   unknown in key, argument and counters.
 *   -0.0 is a known zero, normalised to +0.0
 *   for display so "-0.0 m" never renders.
 * D-C748-3 distance-free fallback: unusable
 *   limits use the distance-free notice KEY
 *   with NO format argument at all (never a
 *   placeholder number); both notices are
 *   policy notices, non-retryable, and the
 *   touch action stays blocked either way —
 *   presentation never unblocks the touch.
 * D-C748-4 consumer: Qt objectName +
 *   localization KEY only (no English literal
 *   in the shell), polite AT-SPI announce, no
 *   focus steal, Esc/dismiss stays with the
 *   owning pane; counters known/zero/unknown;
 *   teardown clears + refuses further notices.
 * Defects not copied: coercing unknown to 0f;
 * rendering non-finite/negative limits; a
 * distance-free string carrying a dummy arg;
 * English-only notice text; retry affordance
 * on a policy block.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>

namespace linkpoint::rlvatouch {

inline constexpr int kCycle = 748;
inline constexpr int kDecisions = 4;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kStatusObjectName =
    "rlva_touch_distance_status";
inline constexpr const char* kStatusKey =
    "shell.world.rlva_touch_distance_status";
inline constexpr const char* kDistanceKey =
    "world.shared_media_error_touch_rlva";
inline constexpr const char* kUnknownDistanceKey =
    "world.shared_media_error_touch_rlva_unknown_distance";

/* D-C748-1: only a known finite non-negative
 * limit may be shown as a distance. */
inline bool distanceUsable(
    std::optional<double> maxDistanceMeters) {
  return maxDistanceMeters.has_value() &&
         std::isfinite(*maxDistanceMeters) &&
         *maxDistanceMeters >= 0.0;
}

enum class NoticeKind : int {
  kPolicyNotice = 0,
};

struct Notice {
  NoticeKind kind = NoticeKind::kPolicyNotice;
  bool retryable = false;
  bool blocked = true; /* D-C748-3: always */
  bool hasDistance = false;
  double distanceMeters = 0.0; /* valid iff hasDistance */
  std::string key;             /* localization KEY only */
  int formatArgCount = 0;
};

/* D-C748-1..3: build the touch-blocked notice. */
inline Notice touchBlockedNotice(
    std::optional<double> maxDistanceMeters) {
  Notice n;
  if (distanceUsable(maxDistanceMeters)) {
    n.hasDistance = true;
    /* D-C748-2: normalise -0.0 to +0.0. */
    n.distanceMeters =
        *maxDistanceMeters == 0.0 ? 0.0
                                  : *maxDistanceMeters;
    n.key = kDistanceKey;
    n.formatArgCount = 1;
  } else {
    n.hasDistance = false;
    n.distanceMeters = 0.0;
    n.key = kUnknownDistanceKey;
    n.formatArgCount = 0;
  }
  return n;
}

inline bool rlvaTouchOk748() {
  return kCycle == 748 && kDecisions == 4 &&
         kLocaleCount == 11;
}

class Policy {
 public:
  /* Returns the notice; after teardown returns
   * a blocked distance-free notice and counts
   * nothing (refuses, never unblocks). */
  Notice notice(
      std::optional<double> maxDistanceMeters) {
    if (tornDown_) {
      Notice n;
      n.key = kUnknownDistanceKey;
      return n;
    }
    Notice n = touchBlockedNotice(maxDistanceMeters);
    if (!n.hasDistance)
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
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    known_ = zero_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t known_ = 0, zero_ = 0, unknown_ = 0;
};

}  // namespace linkpoint::rlvatouch
