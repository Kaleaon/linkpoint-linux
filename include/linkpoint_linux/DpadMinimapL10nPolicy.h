/* DpadMinimapL10nPolicy — c791.
 * Origin: Android 2a53c48f "i18n(world):
 * localize D-pad forward/back and minimap
 * waypoint label" (037a55b8..2a53c48f,
 * 1c/12f exact via PAT compare; Apple
 * 7fac71a8..a1bd2816 = 1c/2f Torso es/it
 * cognate allowlist, already mirrored in
 * c790 — nothing new to mirror).
 * Android exact: the movement D-pad's
 * Forward/Back buttons hardcoded English
 * contentDescriptions while left/right
 * already used localized keys; they now
 * reuse world_touch_joystick_action_
 * forward/backward (no new keys), step
 * signs +1/-1 and testTags world_move_
 * forward/world_move_back unchanged. The
 * minimap tap-to-walk waypoint label
 * "Mini-Map" gets the one new key
 * world_minimap_waypoint_label in all 11
 * locales (sorted), hoisted once in
 * WorldMinimapHud composable scope and
 * passed to startWalkToWaypoint(x, y,
 * z=null, label) only while CONNECTED;
 * long-press teleport stays a distinct
 * gesture, never a waypoint walk.
 * Linux gap grep-verified: no
 * world_minimap_waypoint_label anywhere
 * and no D-pad button binding — the
 * forward/backward keys exist only in
 * the c511 press-hold joystick catalogue.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; QPushButton/QToolButton
 * accessibleName + AT-SPI are shell
 * concerns, the KEY + stable-id contract
 * is shared. Desktop has no touch D-pad
 * by default: the same contract binds the
 * keyboard/mouse movement pad buttons and
 * the minimap dock's click-to-walk.
 *
 * D-C791-1 catalogue: exactly 3 keys —
 *   world_touch_joystick_action_forward and
 *   _backward REUSED (not re-minted, already
 *   in the c511 catalogue), plus the one
 *   new world_minimap_waypoint_label;
 *   KEY-only (no English Forward/Back/
 *   Mini-Map literal in the shell), 11
 *   locales for the new key, unique.
 *   Stable ids never localize:
 *   world_move_forward / world_move_back
 *   (objectNames), step signs +1/-1.
 * D-C791-2 label: caller-resolved text,
 *   trimmed; empty/whitespace resolution
 *   (missing locale) shows the KEY itself,
 *   never silently English; an out-of-range
 *   action is invalid, never an empty
 *   button; the waypoint action is not a
 *   D-pad button and a D-pad action is not
 *   a waypoint label (no cross-binding).
 * D-C791-3 surfaces: D-pad button plan =
 *   {label, stable objectName, step sign}
 *   for forward/backward only. Minimap
 *   click-to-walk: the waypoint label is
 *   hoisted/captured ONCE per minimap dock
 *   (not re-resolved per click, so a locale
 *   switch mid-dock cannot split labels);
 *   a tap/click walks only while connected,
 *   z stays null (current altitude kept,
 *   never invented); long-press/right-click
 *   teleport is distinct and never walks;
 *   disconnected clicks never walk.
 * D-C791-4 consumer: Qt objectName + KEY
 *   only, reason ok/invalid/disconnected;
 *   polite AT-SPI, no focus steal, arrow-
 *   key pad; counters per reason; teardown
 *   clears counters and refuses until
 *   re-created.
 * Defects not copied: hardcoded English
 * Forward/Back/Mini-Map; minting duplicate
 * forward/backward keys instead of reusing
 * the joystick keys; localizing testTags/
 * objectNames/step signs; English fallback
 * masking a missing locale; per-click label
 * re-resolution; walking while disconnected;
 * long-press teleport labelled as a
 * waypoint walk; inventing a z altitude.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::dpadmap {

inline constexpr int kCycle = 791;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 3;
inline constexpr int kNewKeyCount = 1;
inline constexpr int kReusedKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSurfaceCount = 2;
inline constexpr const char* kForwardKey =
    "world_touch_joystick_action_forward";
inline constexpr const char* kBackwardKey =
    "world_touch_joystick_action_backward";
inline constexpr const char* kWaypointKey =
    "world_minimap_waypoint_label";
inline constexpr const char* kStatusObjectName =
    "dpad_minimap_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.world.dpad_minimap_l10n_status";
inline constexpr const char* kOkKey =
    "dpad_minimap_l10n_ok";
inline constexpr const char* kInvalidKey =
    "dpad_minimap_l10n_invalid";
inline constexpr const char* kDisconnectedKey =
    "dpad_minimap_l10n_disconnected";

enum class Action : int {
  kForward = 0, kBackward = 1, kWaypoint = 2
};
enum class Gesture : int {
  kTap = 0, kLongPress = 1
};
enum class Reason : int {
  kOk = 0, kInvalid = 1, kDisconnected = 2
};

struct Row {
  Action action;
  const char* key;
  const char* stableId; /* never localizes */
  int stepSign;         /* +1/-1, 0 = not a step */
  bool isNewKey;
};
inline constexpr Row kRows[kKeyCount] = {
  {Action::kForward, kForwardKey,
   "world_move_forward", 1, false},
  {Action::kBackward, kBackwardKey,
   "world_move_back", -1, false},
  {Action::kWaypoint, kWaypointKey,
   "world_minimap_waypoint", 0, true},
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kInvalid: return kInvalidKey;
    case Reason::kDisconnected:
      return kDisconnectedKey;
  }
  return kInvalidKey;
}
inline bool actionValid(Action a) {
  return a == Action::kForward ||
         a == Action::kBackward ||
         a == Action::kWaypoint;
}
inline bool gestureValid(Gesture g) {
  return g == Gesture::kTap ||
         g == Gesture::kLongPress;
}
inline const Row* rowFor(Action a) {
  if (!actionValid(a)) return nullptr;
  for (const Row& r : kRows)
    if (r.action == a) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (const Row& r : kRows)
    if (std::strcmp(key, r.key) == 0) return true;
  return false;
}
inline bool catalogueValid() {
  int fresh = 0, reused = 0;
  for (int i = 0; i < kKeyCount; ++i) {
    if (kRows[i].isNewKey) ++fresh; else ++reused;
    for (int j = i + 1; j < kKeyCount; ++j)
      if (std::strcmp(kRows[i].key, kRows[j].key) == 0 ||
          std::strcmp(kRows[i].stableId,
                      kRows[j].stableId) == 0)
        return false;
  }
  return fresh == kNewKeyCount &&
         reused == kReusedKeyCount &&
         kRows[0].stepSign == 1 &&
         kRows[1].stepSign == -1 &&
         kRows[2].stepSign == 0;
}

inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}

struct Label {
  std::string text;
  const char* key = nullptr;
  bool keyShown = false; /* locale missing */
  bool valid = false;
};

/* D-C791-2. */
inline Label resolveLabel(Action a,
                          const std::string& resolved) {
  Label out;
  const Row* r = rowFor(a);
  if (!r) return out;
  out.valid = true;
  out.key = r->key;
  const std::string t = trim(resolved);
  if (!t.empty()) { out.text = t; return out; }
  out.text = r->key;
  out.keyShown = true;
  return out;
}

/* D-C791-3 D-pad button surface. */
struct ButtonPlan {
  Label label;
  std::string objectName; /* stable, unlocalized */
  int stepSign = 0;
  bool valid = false;
};
inline ButtonPlan buttonPlan(
    Action a, const std::string& resolved) {
  ButtonPlan out;
  const Row* r = rowFor(a);
  if (!r || a == Action::kWaypoint) return out;
  out.label = resolveLabel(a, resolved);
  out.objectName = r->stableId;
  out.stepSign = r->stepSign;
  out.valid = out.label.valid;
  return out;
}

/* D-C791-3 minimap surface: label hoisted once
 * per dock, reused for every click. */
struct HoistedWaypoint {
  Label label;
  int resolveCount = 0;
  bool valid = false;
};
inline HoistedWaypoint hoistWaypoint(
    const std::string& resolved) {
  HoistedWaypoint h;
  h.label = resolveLabel(Action::kWaypoint, resolved);
  h.resolveCount = 1;
  h.valid = h.label.valid;
  return h;
}

struct WalkPlan {
  bool walk = false;
  bool teleport = false; /* long-press, distinct */
  bool zIsNull = true;   /* altitude never invented */
  std::string label;
  Reason reason = Reason::kInvalid;
};
inline WalkPlan waypointPlan(const HoistedWaypoint& h,
                             bool connected,
                             Gesture g) {
  WalkPlan out;
  if (!h.valid || !gestureValid(g)) return out;
  if (g == Gesture::kLongPress) {
    out.teleport = true;
    out.reason = Reason::kOk;
    return out;
  }
  if (!connected) {
    out.reason = Reason::kDisconnected;
    return out;
  }
  out.walk = true;
  out.label = h.label.text;
  out.reason = Reason::kOk;
  return out;
}

class Policy {
 public:
  Label labelFor(Action a,
                 const std::string& resolved) {
    if (tornDown_) { Label l; return l; }
    Label l = resolveLabel(a, resolved);
    finish(l.valid ? Reason::kOk : Reason::kInvalid);
    return l;
  }
  WalkPlan walkFor(const HoistedWaypoint& h,
                   bool connected, Gesture g) {
    if (tornDown_) return WalkPlan{};
    WalkPlan w = waypointPlan(h, connected, g);
    finish(w.reason);
    return w;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      finish(Reason::kInvalid);
      return key ? key : kInvalidKey;
    }
    finish(Reason::kOk);
    return key;
  }
  int64_t ok() const { return ok_; }
  int64_t invalid() const { return invalid_; }
  int64_t disconnected() const { return disconnected_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = invalid_ = disconnected_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else if (r == Reason::kInvalid) ++invalid_;
    else ++disconnected_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, invalid_ = 0, disconnected_ = 0;
};

inline bool dpadMinimapOk791() {
  Policy p;
  auto fwd = buttonPlan(Action::kForward, "Vorwarts");
  auto back = buttonPlan(Action::kBackward, "  ");
  auto h = hoistWaypoint("Minikarte");
  auto walk = p.walkFor(h, true, Gesture::kTap);
  auto held = waypointPlan(h, true, Gesture::kLongPress);
  auto off = waypointPlan(h, false, Gesture::kTap);
  return kCycle == 791 && kDecisions == 4 &&
         kKeyCount == 3 && kNewKeyCount == 1 &&
         kReusedKeyCount == 2 && kLocaleCount == 11 &&
         catalogueValid() &&
         fwd.valid && fwd.stepSign == 1 &&
         fwd.objectName == "world_move_forward" &&
         fwd.label.text == "Vorwarts" &&
         back.valid && back.stepSign == -1 &&
         back.label.keyShown &&
         back.label.text == std::string(kBackwardKey) &&
         !buttonPlan(Action::kWaypoint, "x").valid &&
         h.valid && h.resolveCount == 1 &&
         walk.walk && walk.zIsNull &&
         walk.label == "Minikarte" &&
         held.teleport && !held.walk &&
         !off.walk &&
         off.reason == Reason::kDisconnected &&
         p.ok() == 1;
}

}  // namespace linkpoint::dpadmap
