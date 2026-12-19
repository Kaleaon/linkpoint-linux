/* FarTouchGatePolicy — mirror cycle 769.
 * Origin: Apple 0ed2d705 "@fartouch blocked-
 * touch notice localized" (queued since c758;
 * c769 newest Android d413aeb6..97c25f04 is
 * refactor/test-viewport only and Apple
 * 25121f4d..a9a2de93 is a test stale-API fix),
 * translated to Linux parameters: Qt6 desktop,
 * mouse+keyboard, multi-window viewport /
 * context-menu over the base linuxX64/
 * linuxArm64 C ABI. No protocol behaviour
 * invented: the @fartouch limit and pick
 * distance arrive from base (RlvaEngine
 * touchAllowed / maxTouchDistance); this joins
 * them into the host gate decision both touch
 * call sites share. Extends c748/c762 notice
 * presentation, which never decided the gate.
 *
 * D-C769-1 gate: blocked iff the limit is
 *   known, finite and >= 0, the pick distance
 *   is known, finite and >= 0, the target is
 *   not HUD/self-attached, and distance >
 *   limit + 1e-3 (the shipped touchAllowed
 *   tolerance). An unset/unusable limit, an
 *   unknown/non-finite/negative distance, or
 *   a HUD/self-attached target never blocks;
 *   at-limit and within-tolerance touches
 *   proceed. A genuine zero limit blocks any
 *   real distance beyond tolerance.
 * D-C769-2 notice: a blocked touch carries
 *   exactly the KEY shell.rlva.far_touch_
 *   blocked_notice with ONE {distance}
 *   argument, the limit at one decimal
 *   ("2.5"; -0.0 normalised to "0.0"), for
 *   the 11-locale catalogue (values U-66
 *   pending). KEY only at every locale —
 *   no English fallback form. An allowed
 *   touch carries no key and no argument.
 * D-C769-3 both call sites, one decision:
 *   viewport quick-touch (click) and the
 *   pick-card / context-menu Touch action
 *   get the identical gate + notice for the
 *   same inputs; the notice is a policy
 *   notice, non-retryable, and presentation
 *   never unblocks the touch.
 * D-C769-4 consumer: Qt objectName + KEY
 *   only, polite AT-SPI announce, no focus
 *   steal, Esc/dismiss stays with the owning
 *   window; counters allowed/blocked/exempt/
 *   unknown; teardown clears counters and
 *   suppresses the notice but the gate still
 *   blocks (never unblocks).
 * Defects not copied: nil-locale English
 * literal form; unknown distance or unset
 * limit blocking; HUD/self-attached blocked;
 * raw/unrounded limit substituted; dummy
 * argument on allowed touches; retry on a
 * policy block; the two call sites drifting.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>

namespace linkpoint::fartouch {

inline constexpr int kCycle = 769;
inline constexpr int kDecisions = 4;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSiteCount = 2;
inline constexpr double kToleranceMeters = 1e-3;
inline constexpr const char* kStatusObjectName =
    "far_touch_gate_status";
inline constexpr const char* kStatusKey =
    "shell.world.far_touch_gate_status";
inline constexpr const char* kNoticeKey =
    "shell.rlva.far_touch_blocked_notice";
inline constexpr const char* kDistanceArgName =
    "distance";

inline bool limitUsable(
    std::optional<double> maxTouchMeters) {
  return maxTouchMeters.has_value() &&
         std::isfinite(*maxTouchMeters) &&
         *maxTouchMeters >= 0.0;
}

inline bool distanceKnown(
    std::optional<double> distanceMeters) {
  return distanceMeters.has_value() &&
         std::isfinite(*distanceMeters) &&
         *distanceMeters >= 0.0;
}

/* D-C769-2: one-decimal {distance} argument;
 * -0.0 (and values rounding to it) never
 * render a sign. Caller guarantees usable. */
inline std::string formatDistanceArg(double limit) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.1f",
                limit == 0.0 ? 0.0 : limit);
  std::string s(buf);
  if (s == "-0.0") s = "0.0";
  return s;
}

enum class Site : int {
  kQuickTouch = 0, /* viewport click */
  kMenuTouch = 1   /* pick-card/context menu */
};

struct Decision {
  Site site = Site::kQuickTouch;
  bool allowed = true;
  bool blocked = false;
  bool exempt = false;  /* HUD/self-attached */
  bool unknown = false; /* unset limit/distance */
  bool retryable = false;
  bool hasNotice = false;
  const char* key = nullptr; /* KEY only */
  std::string distanceArg;   /* {distance} */
  int formatArgCount = 0;
};

/* D-C769-1..3: the shared host gate. */
inline Decision gate(
    std::optional<double> maxTouchMeters,
    std::optional<double> distanceMeters,
    bool hudOrSelfAttached,
    Site site = Site::kQuickTouch) {
  Decision d;
  d.site = site;
  if (hudOrSelfAttached) {
    d.exempt = true;
    return d;
  }
  if (!limitUsable(maxTouchMeters) ||
      !distanceKnown(distanceMeters)) {
    d.unknown = true;
    return d;
  }
  if (*distanceMeters >
      *maxTouchMeters + kToleranceMeters) {
    d.allowed = false;
    d.blocked = true;
    d.hasNotice = true;
    d.key = kNoticeKey;
    d.distanceArg = formatDistanceArg(*maxTouchMeters);
    d.formatArgCount = 1;
  }
  return d;
}

inline bool farTouchOk769() {
  return kCycle == 769 && kDecisions == 4 &&
         kLocaleCount == 11 && kSiteCount == 2;
}

class Policy {
 public:
  /* After teardown the gate still blocks but
   * the notice is suppressed and nothing is
   * counted (refuses, never unblocks). */
  Decision decide(
      std::optional<double> maxTouchMeters,
      std::optional<double> distanceMeters,
      bool hudOrSelfAttached,
      Site site = Site::kQuickTouch) {
    Decision d = gate(maxTouchMeters, distanceMeters,
                      hudOrSelfAttached, site);
    if (tornDown_) {
      d.hasNotice = false;
      d.key = nullptr;
      d.distanceArg.clear();
      d.formatArgCount = 0;
      return d;
    }
    if (d.exempt)
      ++exempt_;
    else if (d.unknown)
      ++unknown_;
    else if (d.blocked)
      ++blocked_;
    else
      ++allowed_;
    return d;
  }
  int64_t allowed() const { return allowed_; }
  int64_t blocked() const { return blocked_; }
  int64_t exempt() const { return exempt_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    allowed_ = blocked_ = exempt_ = unknown_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t allowed_ = 0, blocked_ = 0;
  int64_t exempt_ = 0, unknown_ = 0;
};

}  // namespace linkpoint::fartouch
