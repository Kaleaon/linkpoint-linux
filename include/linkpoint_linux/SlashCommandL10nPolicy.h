/* SlashCommandL10nPolicy — c801.
 * Origin: Android ea836b9a "i18n(chat):
 * localize slash-command dispatch
 * statuses and errors" exact via PAT
 * compare d6b0eda3..9d549ec1 (2c/24f;
 * second commit 9d549ec1 voice badge
 * silent queued; Apple f7c4753e..df8dbc25
 * is blank-line lint only, no Linux
 * contract). Android exact: 23 new
 * world_chat_* keys x11 locales (7 error,
 * 16 status) replacing hardcoded English
 * in dispatchChatOrSlashCommandResult;
 * English fallback kept when context is
 * null. Teleport-target status key is
 * shared by avatar and region teleports;
 * landmark named/unnamed split on blank
 * name; RLVa teleport-location error
 * (pre-existing key) takes precedence on
 * local/altitude/ground/camera/target
 * failure; clearInput true for local/
 * altitude/ground/camera/region errors,
 * false for target error; altitude and
 * ground z clamped 0..4096, coords and
 * draw distance truncated to int after
 * upstream clamping.
 * Linux gap grep-verified: none of the
 * 23 keys in the tree.
 * Translated to Linux parameters: Qt6
 * desktop, resizable multi-window shell,
 * keyboard-first chat bar, AT-SPI polite
 * announcements for status, assertive
 * only via the shell error surface, XDG
 * config; KEY + stable-id + selection
 * contract is shared, rendering is
 * shell. Filament/Vulkan and the base
 * linuxX64/linuxArm64 C ABI untouched.
 *
 * D-C801-1 catalogue: exactly 23 keys,
 *   11 locales each, unique, KEY-only;
 *   arg counts pinned per row (coords and
 *   camera 3x %d, region_failed %1$s+%2$s,
 *   single-arg rows as tabled, rest 0);
 *   stable objectNames slash_* never
 *   localize; status vs error kind pinned.
 * D-C801-2 selection: each dispatch
 *   outcome maps to exactly its own key;
 *   teleport_target is the one shared
 *   status (avatar + region, as Android);
 *   RLVa-blocked failure resolves the
 *   pre-existing rlva key, never the
 *   not-started key; blank landmark name
 *   selects unnamed, non-blank named;
 *   blank match name falls back to the
 *   query (Android ?: kept a blank name,
 *   not copied); clearInput pinned per
 *   error surface.
 * D-C801-3 formatting: caller-resolved
 *   template trimmed; missing locale
 *   shows the KEY itself, never English
 *   (Android null-context English
 *   fallback not copied); placeholders
 *   %1$..%n$ each exactly once with the
 *   row's s/d kind, no stray percent;
 *   %s arguments non-blank verbatim, %d
 *   arguments integer text; altitude/
 *   ground z clamped 0..4096 then
 *   truncated toward zero, coords and
 *   draw distance truncated toward zero
 *   after upstream clamping.
 * D-C801-4 consumer: Qt objectName + KEY
 *   only, polite AT-SPI announcement,
 *   no focus steal; reasons ok/invalid;
 *   counters per reason; teardown
 *   clears/refuses.
 * Defects not copied: hardcoded English;
 * English masking missing locale; blank
 * match name shown; dropped/duplicated/
 * retyped placeholders; status/error key
 * borrowing; RLVa failure reported as
 * not-started; localized objectNames;
 * clearInput drift.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace linkpoint::slashcmd {

inline constexpr int kCycle = 801;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 23;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSurfaceCount = 23;
inline constexpr const char* kStatusObjectName =
    "slash_command_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.slash_command.l10n_status";
inline constexpr const char* kOkKey =
    "slash_command_l10n_ok";
inline constexpr const char* kInvalidKey =
    "slash_command_l10n_invalid";
/* Pre-existing Android key, reused. */
inline constexpr const char* kRlvaTeleportKey =
    "world_chat_error_teleport_location_rlva";

enum class Kind : int { kStatus = 0, kError = 1 };
enum class Surface : int {
  kTeleportCoords = 0,
  kTeleportAltitude = 1,
  kTeleportGround = 2,
  kTeleportCamera = 3,
  kTeleportTarget = 4,
  kTeleportHome = 5,
  kHomeSet = 6,
  kLandmarkCreated = 7,
  kLandmarkCreatedNamed = 8,
  kAutopilotStopped = 9,
  kFollowing = 10,
  kLookingAt = 11,
  kDrawDistanceSet = 12,
  kClientAoEnabled = 13,
  kClientAoDisabled = 14,
  kChatCleared = 15,
  kTeleportLocalNotStarted = 16,
  kTeleportAltitudeNotStarted = 17,
  kTeleportGroundNotStarted = 18,
  kTeleportCameraNotStarted = 19,
  kTeleportTargetFailed = 20,
  kTeleportRegionNotStarted = 21,
  kTeleportRegionFailed = 22
};
enum class Reason : int { kOk = 0, kInvalid = 1 };

struct Row {
  Surface surface;
  const char* key;
  const char* stableId; /* never localizes */
  Kind kind;
  int argCount;
  const char* argKinds; /* one s/d per arg */
  bool clearInput;      /* errors only */
};
inline constexpr Row kRows[kSurfaceCount] = {
  {Surface::kTeleportCoords,
   "world_chat_status_teleport_coords",
   "slash_teleport_coords", Kind::kStatus, 3,
   "ddd", false},
  {Surface::kTeleportAltitude,
   "world_chat_status_teleport_altitude",
   "slash_teleport_altitude", Kind::kStatus, 1,
   "d", false},
  {Surface::kTeleportGround,
   "world_chat_status_teleport_ground",
   "slash_teleport_ground", Kind::kStatus, 1,
   "d", false},
  {Surface::kTeleportCamera,
   "world_chat_status_teleport_camera",
   "slash_teleport_camera", Kind::kStatus, 3,
   "ddd", false},
  {Surface::kTeleportTarget,
   "world_chat_status_teleport_target",
   "slash_teleport_target", Kind::kStatus, 1,
   "s", false},
  {Surface::kTeleportHome,
   "world_chat_status_teleport_home",
   "slash_teleport_home", Kind::kStatus, 0,
   "", false},
  {Surface::kHomeSet,
   "world_chat_status_home_set",
   "slash_home_set", Kind::kStatus, 0, "", false},
  {Surface::kLandmarkCreated,
   "world_chat_status_landmark_created",
   "slash_landmark_created", Kind::kStatus, 0,
   "", false},
  {Surface::kLandmarkCreatedNamed,
   "world_chat_status_landmark_created_named",
   "slash_landmark_created_named", Kind::kStatus,
   1, "s", false},
  {Surface::kAutopilotStopped,
   "world_chat_status_autopilot_stopped",
   "slash_autopilot_stopped", Kind::kStatus, 0,
   "", false},
  {Surface::kFollowing,
   "world_chat_status_following",
   "slash_following", Kind::kStatus, 1, "s",
   false},
  {Surface::kLookingAt,
   "world_chat_status_looking_at",
   "slash_looking_at", Kind::kStatus, 1, "s",
   false},
  {Surface::kDrawDistanceSet,
   "world_chat_status_draw_distance_set",
   "slash_draw_distance_set", Kind::kStatus, 1,
   "d", false},
  {Surface::kClientAoEnabled,
   "world_chat_status_client_ao_enabled",
   "slash_client_ao_enabled", Kind::kStatus, 0,
   "", false},
  {Surface::kClientAoDisabled,
   "world_chat_status_client_ao_disabled",
   "slash_client_ao_disabled", Kind::kStatus, 0,
   "", false},
  {Surface::kChatCleared,
   "world_chat_status_chat_cleared",
   "slash_chat_cleared", Kind::kStatus, 0, "",
   false},
  {Surface::kTeleportLocalNotStarted,
   "world_chat_error_teleport_local_not_started",
   "slash_teleport_local_not_started",
   Kind::kError, 0, "", true},
  {Surface::kTeleportAltitudeNotStarted,
   "world_chat_error_teleport_altitude_not_started",
   "slash_teleport_altitude_not_started",
   Kind::kError, 0, "", true},
  {Surface::kTeleportGroundNotStarted,
   "world_chat_error_teleport_ground_not_started",
   "slash_teleport_ground_not_started",
   Kind::kError, 0, "", true},
  {Surface::kTeleportCameraNotStarted,
   "world_chat_error_teleport_camera_not_started",
   "slash_teleport_camera_not_started",
   Kind::kError, 0, "", true},
  {Surface::kTeleportTargetFailed,
   "world_chat_error_teleport_target_failed",
   "slash_teleport_target_failed", Kind::kError,
   1, "s", false},
  {Surface::kTeleportRegionNotStarted,
   "world_chat_error_teleport_region_not_started",
   "slash_teleport_region_not_started",
   Kind::kError, 1, "s", true},
  {Surface::kTeleportRegionFailed,
   "world_chat_error_teleport_region_failed",
   "slash_teleport_region_failed", Kind::kError,
   2, "ss", true},
};

inline const char* reasonKey(Reason r) {
  return r == Reason::kOk ? kOkKey : kInvalidKey;
}
inline const Row* rowFor(Surface s) {
  for (const Row& r : kRows)
    if (r.surface == s) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  if (std::strcmp(key, kRlvaTeleportKey) == 0)
    return true;
  for (const Row& r : kRows)
    if (std::strcmp(key, r.key) == 0) return true;
  return false;
}
inline bool catalogueValid() {
  int status = 0, error = 0;
  for (int i = 0; i < kSurfaceCount; ++i) {
    if (kRows[i].kind == Kind::kStatus) ++status;
    else ++error;
    if (static_cast<int>(
            std::strlen(kRows[i].argKinds)) !=
        kRows[i].argCount)
      return false;
    for (int j = i + 1; j < kSurfaceCount; ++j)
      if (std::strcmp(kRows[i].key, kRows[j].key) ==
              0 ||
          std::strcmp(kRows[i].stableId,
                      kRows[j].stableId) == 0)
        return false;
  }
  return kSurfaceCount == kKeyCount &&
         status == 16 && error == 7;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}
inline bool isBlank(const std::string& s) {
  return trim(s).empty();
}

/* D-C801-2 selection helpers. */
inline Surface landmarkSurface(
    const std::string& name) {
  return isBlank(name)
             ? Surface::kLandmarkCreated
             : Surface::kLandmarkCreatedNamed;
}
inline std::string nameOrQuery(
    const std::string& name,
    const std::string& query) {
  return isBlank(name) ? query : name;
}
/* RLVa-blocked teleport failure resolves
 * the pre-existing rlva key, never the
 * not-started key. */
inline const char* failureKey(
    Surface notStarted, bool rlvaBlocked) {
  if (rlvaBlocked) return kRlvaTeleportKey;
  const Row* r = rowFor(notStarted);
  return r ? r->key : kInvalidKey;
}
inline bool clearInputFor(Surface s) {
  const Row* r = rowFor(s);
  return r && r->kind == Kind::kError &&
         r->clearInput;
}
/* D-C801-3 numeric shaping. */
inline int64_t truncInt(double v) {
  return static_cast<int64_t>(std::trunc(v));
}
inline int64_t clampedAltitudeInt(double z) {
  return truncInt(std::clamp(z, 0.0, 4096.0));
}

struct Text {
  std::string text;
  const char* key = nullptr;
  const char* stableId = nullptr;
  Kind kind = Kind::kStatus;
  bool keyShown = false;
  bool clearInput = false;
  bool shown = false;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

inline bool isIntText(const std::string& s) {
  if (s.empty()) return false;
  size_t i = (s[0] == '-') ? 1 : 0;
  if (i == s.size()) return false;
  for (; i < s.size(); ++i)
    if (s[i] < '0' || s[i] > '9') return false;
  return true;
}

/* D-C801-3 formatting: placeholders each
 * exactly once, kind-checked; missing
 * locale shows KEY. */
inline Text formatSurface(
    Surface s, const std::string& resolved,
    const std::vector<std::string>& args = {}) {
  Text out;
  const Row* r = rowFor(s);
  if (!r ||
      static_cast<int>(args.size()) != r->argCount)
    return out;
  for (int i = 0; i < r->argCount; ++i) {
    if (r->argKinds[i] == 'd' &&
        !isIntText(args[i]))
      return out;
    if (r->argKinds[i] == 's' && isBlank(args[i]))
      return out;
  }
  out.key = r->key;
  out.stableId = r->stableId;
  out.kind = r->kind;
  out.clearInput = clearInputFor(s);
  const std::string t = trim(resolved);
  if (t.empty()) {
    out.text = r->key;
    out.keyShown = true;
    out.shown = true;
    out.valid = true;
    out.reason = Reason::kOk;
    return out;
  }
  std::string result;
  std::vector<int> seen(r->argCount, 0);
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') {
      result += t[i];
      continue;
    }
    /* %<n>$<s|d> exactly */
    if (i + 3 >= t.size() || t[i + 1] < '1' ||
        t[i + 1] > '9' || t[i + 2] != '$' ||
        (t[i + 3] != 's' && t[i + 3] != 'd'))
      return Text{};
    const int idx = t[i + 1] - '1';
    if (idx >= r->argCount ||
        r->argKinds[idx] != t[i + 3] || seen[idx])
      return Text{};
    seen[idx] = 1;
    result += args[idx];
    i += 3;
  }
  for (int v : seen)
    if (!v) return Text{};
  out.text = result;
  out.shown = true;
  out.valid = true;
  out.reason = Reason::kOk;
  return out;
}

class Policy {
 public:
  Text textFor(
      Surface s, const std::string& resolved,
      const std::vector<std::string>& args = {}) {
    if (tornDown_) return Text{};
    Text t = formatSurface(s, resolved, args);
    finish(t.reason);
    return t;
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
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = invalid_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else ++invalid_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, invalid_ = 0;
};

inline bool slashOk801() {
  Policy p;
  auto coords = p.textFor(
      Surface::kTeleportCoords,
      "Teleport %1$d, %2$d, %3$d",
      {std::to_string(truncInt(12.9)),
       std::to_string(truncInt(34.1)),
       std::to_string(clampedAltitudeInt(5000.0))});
  auto region = p.textFor(
      Surface::kTeleportRegionFailed,
      "„%1$s“ fehlgeschlagen: %2$s",
      {"Home Region", "timeout"});
  auto missing =
      p.textFor(Surface::kChatCleared, "  ");
  auto bad = p.textFor(
      Surface::kTeleportTarget, "%1$d", {"Ada"});
  return kCycle == 801 && kDecisions == 4 &&
         kKeyCount == 23 && kLocaleCount == 11 &&
         catalogueValid() && coords.valid &&
         coords.text == "Teleport 12, 34, 4096" &&
         region.valid && region.clearInput &&
         missing.keyShown &&
         missing.text ==
             "world_chat_status_chat_cleared" &&
         !bad.valid &&
         landmarkSurface(" ") ==
             Surface::kLandmarkCreated &&
         nameOrQuery("", "ada") == "ada" &&
         std::strcmp(
             failureKey(
                 Surface::kTeleportLocalNotStarted,
                 true),
             kRlvaTeleportKey) == 0 &&
         !clearInputFor(
             Surface::kTeleportTargetFailed) &&
         p.ok() == 3 && p.invalid() == 1;
}

}  // namespace linkpoint::slashcmd
