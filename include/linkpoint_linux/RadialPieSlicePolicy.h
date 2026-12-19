/* RadialPieSlicePolicy — mirror cycle 771.
 * Origin: Android c8428a69 "radial touch/sit
 * slices announce their RLVa max distance"
 * (564b1029..c8428a69; the rest is concurrency
 * test races, SwapChain/FXAA and viewport pins;
 * Apple 5289e648 is a stale-API test repair),
 * translated to Linux parameters: Qt6 desktop,
 * mouse+keyboard radial/context menu over the
 * base linuxX64/linuxArm64 C ABI. No protocol
 * behaviour invented: RLVa reach limits arrive
 * from base (c762 notice keys reused); this
 * governs only slice enablement + announcement.
 * Linux had the c762 notices but no radial
 * slice resolution at all.
 *
 * D-C771-1 eight slices, fixed order + enable
 *   rules (Android exact): Touch, Pay, Profile,
 *   Mute/Unmute, Inspect, Track, Take, Sit.
 *   Touch: non-avatar and not RLVa-blocked.
 *   Pay/Mute: target id and not self-avatar.
 *   Profile: avatar->target id, else owner id.
 *   Inspect/Track: always. Take: non-avatar +
 *   world-inventory actions. Sit: non-avatar,
 *   target id, not RLVa-blocked.
 * D-C771-2 touch and sit announce DISTINCT
 *   RLVa states, never one generic blocked
 *   string and never each other's: a blocked
 *   touch carries the touch max-distance KEY
 *   (+1 format arg) when the limit is known,
 *   finite and >= 0, else the touch unknown-
 *   distance KEY with no arg; sit likewise with
 *   its own keys (c762). Unknown is not zero;
 *   genuine 0.0 keeps its arg. The Qt shell
 *   formats the arg via the catalogue, never
 *   an English literal here.
 * D-C771-3 precedence: avatar (touch/sit) and
 *   missing target id (sit) read Unavailable
 *   ahead of any RLVa state; every other
 *   disabled slice reads Unavailable; enabled
 *   slices carry no state. Presentation never
 *   unblocks: a blocked slice stays disabled.
 * D-C771-4 consumer: Qt objectName + KEY only,
 *   polite AT-SPI announce, no focus steal;
 *   keyboard ring steps to the next ENABLED
 *   slice wrapping the 8-ring (mouse hover
 *   uses the same enabled set); counters
 *   resolved/touch-blocked/sit-blocked/
 *   unavailable; teardown clears counters and
 *   resolves every slice disabled/Unavailable.
 * Defects not copied: one generic RLVa string
 * for both slices; coercing unknown limit to
 * 0; dummy format arg on distance-free keys;
 * English label/state literals; enabling a
 * blocked slice for announcement.
 * Queued next: GROUP_BAN_ACCESS official
 * 1LL<<51 (Android 2ad4c1c5; bit 47 is
 * GP_MEMBER_VISIBLE_IN_DIR, never ban access).
 */
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::radialpie {

inline constexpr int kCycle = 771;
inline constexpr int kDecisions = 4;
inline constexpr int kSliceCount = 8;
inline constexpr const char* kStatusObjectName =
    "radial_pie_slice_status";
inline constexpr const char* kStatusKey =
    "shell.world.radial_pie_slice_status";
inline constexpr const char* kUnavailableKey =
    "world_radial_pie_state_unavailable";
inline constexpr const char* kTouchMaxKey =
    "world_action_sheet_touch_blocked_rlva_max";
inline constexpr const char* kTouchUnknownKey =
    "world_shared_media_error_touch_rlva_unknown_distance";
inline constexpr const char* kSitMaxKey =
    "world_action_sheet_sit_blocked_rlva_max";
inline constexpr const char* kSitUnknownKey =
    "world_action_sit_blocked_rlva";

enum class Action : int {
  kTouch = 0, kPay = 1, kProfile = 2, kMute = 3,
  kInspect = 4, kTrack = 5, kTake = 6, kSit = 7
};

inline const char* labelKey(Action a, bool isMuted) {
  switch (a) {
    case Action::kTouch:
      return "world_radial_pie_slice_touch";
    case Action::kPay:
      return "world_radial_pie_slice_pay";
    case Action::kProfile:
      return "world_radial_pie_slice_profile";
    case Action::kMute:
      return isMuted ? "world_radial_pie_slice_unmute"
                     : "world_radial_pie_slice_mute";
    case Action::kInspect:
      return "world_radial_pie_slice_inspect";
    case Action::kTrack:
      return "world_radial_pie_slice_track";
    case Action::kTake:
      return "world_radial_pie_slice_take";
    case Action::kSit:
      return "world_radial_pie_slice_sit";
  }
  return kUnavailableKey;
}

struct Input {
  bool isAvatar = false;
  bool hasTargetId = false;
  bool isSelfAvatar = false;
  bool hasOwnerProfileId = false;
  bool canPerformWorldInventoryActions = false;
  bool isMuted = false;
  bool touchBlockedByRlva = false;
  bool sitBlockedByRlva = false;
  std::optional<double> touchMaxDistanceMeters;
  std::optional<double> sitMaxDistanceMeters;
};

struct Slice {
  Action action = Action::kTouch;
  const char* label = "";
  bool enabled = false;
  bool hasState = false; /* disabled slices only */
  const char* stateKey = nullptr;
  bool hasDistance = false;
  double distanceMeters = 0.0; /* iff hasDistance */
  int formatArgCount = 0;
  bool rlvaBlocked = false;
};

inline bool distanceUsable(
    std::optional<double> limit) {
  return limit.has_value() &&
         std::isfinite(*limit) && *limit >= 0.0;
}

inline Slice makeSlice(Action a, bool isMuted,
                       bool enabled) {
  Slice s;
  s.action = a;
  s.label = labelKey(a, isMuted);
  s.enabled = enabled;
  if (!enabled) {
    s.hasState = true;
    s.stateKey = kUnavailableKey;
  }
  return s;
}

/* D-C771-2: stamp the action's own RLVa state. */
inline void stampRlva(Slice& s,
                      std::optional<double> limit,
                      const char* maxKey,
                      const char* unknownKey) {
  s.enabled = false;
  s.hasState = true;
  s.rlvaBlocked = true;
  if (distanceUsable(limit)) {
    s.stateKey = maxKey;
    s.hasDistance = true;
    s.distanceMeters =
        *limit == 0.0 ? 0.0 : *limit;
    s.formatArgCount = 1;
  } else {
    s.stateKey = unknownKey;
    s.hasDistance = false;
    s.formatArgCount = 0;
  }
}

inline std::array<Slice, kSliceCount> resolve(
    const Input& in) {
  std::array<Slice, kSliceCount> out;
  const bool payLike =
      in.hasTargetId &&
      (!in.isAvatar || !in.isSelfAvatar);
  out[0] = makeSlice(Action::kTouch, in.isMuted,
                     !in.isAvatar &&
                         !in.touchBlockedByRlva);
  if (!in.isAvatar && in.touchBlockedByRlva)
    stampRlva(out[0], in.touchMaxDistanceMeters,
              kTouchMaxKey, kTouchUnknownKey);
  out[1] = makeSlice(Action::kPay, in.isMuted,
                     payLike);
  out[2] = makeSlice(
      Action::kProfile, in.isMuted,
      in.isAvatar ? in.hasTargetId
                  : in.hasOwnerProfileId);
  out[3] = makeSlice(Action::kMute, in.isMuted,
                     payLike);
  out[4] = makeSlice(Action::kInspect, in.isMuted,
                     true);
  out[5] = makeSlice(Action::kTrack, in.isMuted,
                     true);
  out[6] = makeSlice(
      Action::kTake, in.isMuted,
      !in.isAvatar &&
          in.canPerformWorldInventoryActions);
  out[7] = makeSlice(Action::kSit, in.isMuted,
                     !in.isAvatar && in.hasTargetId &&
                         !in.sitBlockedByRlva);
  if (!in.isAvatar && in.hasTargetId &&
      in.sitBlockedByRlva)
    stampRlva(out[7], in.sitMaxDistanceMeters,
              kSitMaxKey, kSitUnknownKey);
  return out;
}

/* D-C771-4: keyboard ring over enabled slices.
 * Returns -1 when none enabled (inspect/track
 * make that unreachable via resolve()). */
inline int nextEnabledIndex(
    const std::array<Slice, kSliceCount>& slices,
    int current, int delta) {
  if (delta == 0) return current;
  const int step = delta > 0 ? 1 : -1;
  int idx = ((current % kSliceCount) + kSliceCount) %
            kSliceCount;
  for (int i = 0; i < kSliceCount; ++i) {
    idx = (idx + step + kSliceCount) % kSliceCount;
    if (slices[idx].enabled) return idx;
  }
  return -1;
}

inline bool radialPieOk771() {
  return kCycle == 771 && kDecisions == 4 &&
         kSliceCount == 8;
}

class Policy {
 public:
  std::array<Slice, kSliceCount> resolveSlices(
      const Input& in) {
    if (tornDown_) {
      Input dead;
      dead.isAvatar = true; /* all object slices off */
      auto out = resolve(dead);
      for (auto& s : out) {
        s.enabled = false;
        s.hasState = true;
        s.stateKey = kUnavailableKey;
        s.hasDistance = false;
        s.formatArgCount = 0;
        s.rlvaBlocked = false;
      }
      return out;
    }
    auto out = resolve(in);
    ++resolved_;
    if (out[0].rlvaBlocked) ++touchBlocked_;
    if (out[7].rlvaBlocked) ++sitBlocked_;
    for (const auto& s : out)
      if (!s.enabled && !s.rlvaBlocked)
        ++unavailable_;
    return out;
  }
  int64_t resolved() const { return resolved_; }
  int64_t touchBlocked() const {
    return touchBlocked_;
  }
  int64_t sitBlocked() const { return sitBlocked_; }
  int64_t unavailable() const {
    return unavailable_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    resolved_ = touchBlocked_ = sitBlocked_ =
        unavailable_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t resolved_ = 0, touchBlocked_ = 0,
          sitBlocked_ = 0, unavailable_ = 0;
};

}  // namespace linkpoint::radialpie
