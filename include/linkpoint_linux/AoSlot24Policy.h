/* AoSlot24Policy - c834.
 * Origin: newest Apple
 * 28ca9a9e..c2262aeb = s1661
 * stale-test alignment (9 tests
 * vs c829-c832), autopilot
 * catalog sort, lint allowlist -
 * no new product contract in
 * the delta itself. The contract
 * those tests align TO is the
 * genuine Linux gap: c829 trunk
 * AO grew 13 -> 24 slots with
 * ground-sit beating seated,
 * crouch-walk detection,
 * FALL/TYPING key resolution and
 * a 24-slot fallback chain
 * (ClientAo.swift at c2262aeb).
 * Linux D261 ABI still carries
 * 13 slots and seated-first
 * detect. This policy lands the
 * 24-slot contract shell-side
 * alongside D261; D261 counts
 * arrays/ABI are NOT mutated
 * (migration rides the base .so
 * U-66 feed, queued). Translated
 * to Linux parameters: Qt6
 * desktop AO drawer (mouse+
 * keyboard, multi-window),
 * stable unlocalized objectName,
 * AT-SPI, Filament Vulkan over
 * base linuxX64/linuxArm64 C
 * ABI. No SwiftUI/Compose
 * surface copied.
 *
 * D-C834-1 catalogue: 24 slots
 *   in trunk order (STAND WALK
 *   RUN FLY FLY_SLOW HOVER
 *   FLY_UP FLY_DOWN SIT
 *   GROUND_SIT PRE_JUMP JUMP
 *   FALL LAND SOFT_LAND CROUCH
 *   CROUCH_WALK TURN_LEFT
 *   TURN_RIGHT SWIM_IDLE
 *   SWIM_FORWARD SWIM_UP
 *   SWIM_DOWN TYPING) with long
 *   and short labels verbatim.
 *   fromKey trims whitespace,
 *   matches case-insensitively,
 *   blank/unknown -> no slot
 *   (never a default slot).
 * D-C834-2 detect precedence
 *   verbatim: ground-sit -> sit
 *   -> swim (up/down/move/idle)
 *   -> flying (up/down/slow/
 *   move/hover) -> fall ->
 *   pre-jump -> jump (flag or
 *   up>0) -> soft-land -> land
 *   -> crouch-walk (flag, or
 *   crouching/up<0 while moving)
 *   -> crouch -> run/walk ->
 *   turn left/right -> stand.
 *   Typing and mouselook are
 *   carried but never select a
 *   slot by themselves. Flags
 *   with no live Linux source
 *   default false, never faked.
 * D-C834-3 fallback by occupancy
 *   mask: direct candidates win;
 *   else RUN->WALK, CROUCH_WALK
 *   ->CROUCH, FLY_UP/FLY_DOWN/
 *   FLY_SLOW->FLY else HOVER,
 *   HOVER->FLY, SWIM_FORWARD->
 *   SWIM_IDLE, SWIM_UP/SWIM_DOWN
 *   ->SWIM_FORWARD else
 *   SWIM_IDLE, SOFT_LAND->LAND,
 *   PRE_JUMP->JUMP, TURN_*->
 *   STAND; no fallback or empty
 *   fallback returns the
 *   detected slot with no
 *   candidates. The resolved
 *   slot owns cycle config and
 *   selection index.
 * D-C834-4 consumer: stable
 *   objectName ao_slot_list;
 *   counters detects/resolves/
 *   refusals; teardown refuses
 *   further detect/resolve.
 * Defects not copied: stale
 * 13-slot expectations (crouch
 * for forward+crouch, seated
 * over ground-sit, FALL/TYPING
 * unresolvable), catalog-order
 * and lint-allowlist churn (no
 * Linux facet).
 */
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::aoslot24 {

inline constexpr int kCycle = 834;
inline constexpr int kDecisions = 4;
inline constexpr int kSlotCount = 24;
inline constexpr int kLegacySlotCount = 13;
inline constexpr const char* kObjectName =
    "ao_slot_list";

enum class Slot : int {
  Stand = 0, Walk, Run, Fly, FlySlow, Hover,
  FlyUp, FlyDown, Sit, GroundSit, PreJump, Jump,
  Fall, Land, SoftLand, Crouch, CrouchWalk,
  TurnLeft, TurnRight, SwimIdle, SwimForward,
  SwimUp, SwimDown, Typing
};

inline constexpr std::array<const char*, 24> kKeys = {
    "STAND", "WALK", "RUN", "FLY", "FLY_SLOW",
    "HOVER", "FLY_UP", "FLY_DOWN", "SIT",
    "GROUND_SIT", "PRE_JUMP", "JUMP", "FALL",
    "LAND", "SOFT_LAND", "CROUCH", "CROUCH_WALK",
    "TURN_LEFT", "TURN_RIGHT", "SWIM_IDLE",
    "SWIM_FORWARD", "SWIM_UP", "SWIM_DOWN",
    "TYPING"};
inline constexpr std::array<const char*, 24> kLabels = {
    "Standing", "Walking", "Running", "Flying",
    "Flying Slow", "Hovering", "Flying Up",
    "Flying Down", "Sitting", "Ground Sit",
    "Pre-Jumping", "Jumping", "Falling", "Landing",
    "Soft Landing", "Crouching", "Crouch Walking",
    "Turning Left", "Turning Right", "Floating",
    "Swimming Forward", "Swimming Up",
    "Swimming Down", "Typing"};
inline constexpr std::array<const char*, 24>
    kShortLabels = {
        "Stand", "Walk", "Run", "Fly", "Fly Slow",
        "Hover", "Fly Up", "Fly Down", "Sit",
        "Ground Sit", "Pre-Jump", "Jump", "Fall",
        "Land", "Soft Land", "Crouch", "Crouch Walk",
        "Turn L", "Turn R", "Float", "Swim Fwd",
        "Swim Up", "Swim Down", "Typing"};

inline bool valid(Slot s) {
  const int i = static_cast<int>(s);
  return i >= 0 && i < kSlotCount;
}
inline const char* key(Slot s) {
  return valid(s) ? kKeys[static_cast<int>(s)]
                  : nullptr;
}
inline const char* label(Slot s) {
  return valid(s) ? kLabels[static_cast<int>(s)]
                  : nullptr;
}
inline const char* shortLabel(Slot s) {
  return valid(s)
             ? kShortLabels[static_cast<int>(s)]
             : nullptr;
}

inline std::optional<Slot> fromKey(
    const std::string& raw) {
  const std::size_t b =
      raw.find_first_not_of(" \t\r\n\f\v");
  if (b == std::string::npos) return std::nullopt;
  const std::size_t e =
      raw.find_last_not_of(" \t\r\n\f\v");
  const std::string t = raw.substr(b, e - b + 1);
  for (int i = 0; i < kSlotCount; ++i) {
    const std::string k = kKeys[i];
    if (k.size() != t.size()) continue;
    bool same = true;
    for (std::size_t j = 0; j < k.size(); ++j) {
      char a = k[j], c = t[j];
      if (a >= 'a' && a <= 'z') a -= 32;
      if (c >= 'a' && c <= 'z') c -= 32;
      if (a != c) { same = false; break; }
    }
    if (same) return static_cast<Slot>(i);
  }
  return std::nullopt;
}

struct Locomotion {
  int forward = 0;
  int strafe = 0;
  int up = 0;
  int turn = 0;
  bool isFlying = false;
  bool isRunning = false;
  bool isSeated = false;
  bool isGroundSitting = false;
  bool isFalling = false;
  bool isJumping = false;
  bool isCrouching = false;
  bool isCrouchWalking = false;
  bool isPreJumping = false;
  bool isLanding = false;
  bool isSoftLanding = false;
  bool isFlyingSlow = false;
  bool isSwimming = false;
  bool isTyping = false;
  bool isMouselook = false;
};

inline Slot detectSlot(const Locomotion& l) {
  const bool moving = l.forward != 0 || l.strafe != 0;
  if (l.isGroundSitting) return Slot::GroundSit;
  if (l.isSeated) return Slot::Sit;
  if (l.isSwimming) {
    if (l.up > 0) return Slot::SwimUp;
    if (l.up < 0) return Slot::SwimDown;
    if (moving) return Slot::SwimForward;
    return Slot::SwimIdle;
  }
  if (l.isFlying) {
    if (l.up > 0) return Slot::FlyUp;
    if (l.up < 0) return Slot::FlyDown;
    if (l.isFlyingSlow) return Slot::FlySlow;
    if (moving) return Slot::Fly;
    return Slot::Hover;
  }
  if (l.isFalling) return Slot::Fall;
  if (l.isPreJumping) return Slot::PreJump;
  if (l.isJumping || l.up > 0) return Slot::Jump;
  if (l.isSoftLanding) return Slot::SoftLand;
  if (l.isLanding) return Slot::Land;
  if (l.isCrouchWalking ||
      ((l.isCrouching || l.up < 0) && moving))
    return Slot::CrouchWalk;
  if (l.isCrouching || l.up < 0) return Slot::Crouch;
  if (moving) return l.isRunning ? Slot::Run
                                  : Slot::Walk;
  if (l.turn > 0) return Slot::TurnLeft;
  if (l.turn < 0) return Slot::TurnRight;
  return Slot::Stand;
}

struct Resolved {
  Slot slot;
  bool hasCandidates;
};

inline bool occupied(uint32_t mask, Slot s) {
  return valid(s) &&
         (mask & (1u << static_cast<int>(s))) != 0;
}

inline Resolved resolveFallback(uint32_t mask,
                                Slot slot) {
  if (!valid(slot)) return {slot, false};
  if (occupied(mask, slot)) return {slot, true};
  std::optional<Slot> fb;
  switch (slot) {
    case Slot::Run: fb = Slot::Walk; break;
    case Slot::CrouchWalk: fb = Slot::Crouch; break;
    case Slot::FlyUp:
    case Slot::FlyDown:
    case Slot::FlySlow:
      fb = occupied(mask, Slot::Fly) ? Slot::Fly
                                      : Slot::Hover;
      break;
    case Slot::Hover: fb = Slot::Fly; break;
    case Slot::SwimForward:
      fb = Slot::SwimIdle; break;
    case Slot::SwimUp:
    case Slot::SwimDown:
      fb = occupied(mask, Slot::SwimForward)
               ? Slot::SwimForward
               : Slot::SwimIdle;
      break;
    case Slot::SoftLand: fb = Slot::Land; break;
    case Slot::PreJump: fb = Slot::Jump; break;
    case Slot::TurnLeft:
    case Slot::TurnRight: fb = Slot::Stand; break;
    default: break;
  }
  if (!fb || !occupied(mask, *fb))
    return {slot, false};
  return {*fb, true};
}

class Policy {
 public:
  std::optional<Slot> detect(const Locomotion& l) {
    if (tornDown_) { ++refusals_; return std::nullopt; }
    ++detects_;
    return detectSlot(l);
  }
  std::optional<Resolved> resolve(uint32_t mask,
                                  Slot slot) {
    if (tornDown_ || !valid(slot)) {
      ++refusals_;
      return std::nullopt;
    }
    ++resolves_;
    return resolveFallback(mask, slot);
  }
  void teardown() { tornDown_ = true; }
  int detects() const { return detects_; }
  int resolves() const { return resolves_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int detects_ = 0;
  int resolves_ = 0;
  int refusals_ = 0;
};

inline bool aoSlot24Ok834() {
  Locomotion ground;
  ground.isSeated = true;
  ground.isGroundSitting = true;
  Locomotion crouchWalk;
  crouchWalk.forward = 1;
  crouchWalk.up = -1;
  const uint32_t crouchOnly =
      1u << static_cast<int>(Slot::Crouch);
  const Resolved r =
      resolveFallback(crouchOnly, Slot::CrouchWalk);
  return kSlotCount == 24 &&
         fromKey("FALL") == Slot::Fall &&
         fromKey(" typing ") == Slot::Typing &&
         !fromKey("  ") && !fromKey("NOPE") &&
         detectSlot(ground) == Slot::GroundSit &&
         detectSlot(crouchWalk) == Slot::CrouchWalk &&
         r.slot == Slot::Crouch && r.hasCandidates;
}

}  // namespace linkpoint::aoslot24
