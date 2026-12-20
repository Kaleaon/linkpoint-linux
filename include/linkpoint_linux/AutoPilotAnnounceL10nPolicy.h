/* AutoPilotAnnounceL10nPolicy - c831.
 * Origin: queued Android c8457b5f
 * (in 89689b88 range; localize
 * Auto-Pilot TalkBack announce-
 * ments + waypoint strip active
 * text, 7 keys x11; iOS baffc1eb
 * landed it c830). Newest c831
 * deltas carry no Linux facet:
 * Android a1be594d..d3a5be0e is a
 * Kotlin placeholder-escape fix,
 * Apple baffc1eb..855beeec is the
 * transcript facet landed c830.
 * Linux gap: SystemDialog
 * chipLabel hardcodes English
 * Following/Walking, no announce
 * keys or transition tracker.
 * Translated to Linux parameters:
 * Qt6 desktop minimap/waypoint
 * strip (mouse+keyboard, multi-
 * window), AT-SPI polite live
 * announcement under a stable
 * unlocalized objectName,
 * Filament Vulkan over base
 * linuxX64/linuxArm64 C ABI. No
 * TalkBack/Compose parameter
 * copied.
 *
 * D-C831-1 snapshot: Idle ->
 *   key autopilot:idle, inactive,
 *   no active text, stopped text
 *   is the stopped label.
 *   Following(id,name) -> key
 *   autopilot:following:<id>,
 *   active "following %1$s" name,
 *   stopped is stopped label.
 *   WalkingTo(label,x,y) -> key
 *   autopilot:walking:<label>:
 *   <rx>:<ry> (coords rounded
 *   ties-to-even, as Kotlin
 *   roundToInt), active walking-
 *   to label, stopped is arrived
 *   label. Distance never enters
 *   the key, so 10 Hz distance
 *   updates cannot re-announce.
 * D-C831-2 waypoint: a present
 *   waypoint wins over the
 *   Auto-Pilot state; destination
 *   label is the non-blank label
 *   verbatim, else "(<rx>, <ry>)";
 *   key waypoint:<dest>:<rx>:
 *   <ry>, active walking-to-
 *   waypoint %1$s dest, stopped
 *   is waypoint-ended label.
 *   No waypoint falls back to the
 *   Auto-Pilot snapshot. Strip
 *   status with no step is the
 *   localized active label, never
 *   literal "Autopilot Active".
 * D-C831-3 tracker: announce
 *   only on transition-key change;
 *   same key is silent. Becoming
 *   active announces the active
 *   text and remembers the
 *   stopped kind+argument;
 *   becoming inactive after
 *   active announces that stopped
 *   text rendered with the labels
 *   current at stop time; first-
 *   seen idle announces nothing.
 *   Polite live region only --
 *   never assertive, never per-
 *   tick.
 * D-C831-4 keys/consumer: 7
 *   world_minimap_autopilot_*
 *   keys x11 KEY-only sorted
 *   (active, announce_arrived,
 *   announce_following, announce_
 *   stopped, announce_walking_to,
 *   announce_walking_to_waypoint,
 *   announce_waypoint_ended);
 *   arrived/following/walking
 *   templates carry exactly one
 *   %1$s, single-pass (a name
 *   containing "%1$s" stays
 *   verbatim), plain labels carry
 *   no conversion. Blank name/
 *   label or malformed template
 *   is invalid, never half-
 *   formatted. Missing locale
 *   shows the KEY, never English.
 *   Counters snapshots/announce-
 *   ments/refusals; teardown
 *   refuses further renders.
 * Defects not copied: English
 * default labels in production,
 * tracker seeding its stopped
 * message with literal English
 * and replaying a stopped string
 * rendered in a stale locale,
 * blank target name rendering
 * "Following ", malformed
 * template throwing at format
 * time, localized objectNames.
 */
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::autopilotannounce {

inline constexpr int kCycle = 831;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 7;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kStatusObjectName =
    "autopilot_status_banner";
inline constexpr const char* kStatusKey =
    "world_minimap_autopilot_announce_status";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 7> kKeys = {
    "world_minimap_autopilot_active",
    "world_minimap_autopilot_announce_arrived",
    "world_minimap_autopilot_announce_following",
    "world_minimap_autopilot_announce_stopped",
    "world_minimap_autopilot_announce_walking_to",
    "world_minimap_autopilot_announce_walking_to_waypoint",
    "world_minimap_autopilot_announce_waypoint_ended"};

inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline long long rounded(double v) {
  return static_cast<long long>(std::nearbyint(v));
}
// Exactly one %1$s and no other '%' conversion.
inline bool validTemplate1(const std::string& t) {
  int seen = 0;
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (i + 3 >= t.size() || t[i + 1] != '1' ||
        t[i + 2] != '$' || t[i + 3] != 's')
      return false;
    if (++seen > 1) return false;
    i += 3;
  }
  return seen == 1;
}
inline bool validPlain(const std::string& t) {
  return !blank(t) && t.find('%') == std::string::npos;
}
inline std::string substitute1(const std::string& t,
                               const std::string& arg) {
  std::string out;
  for (std::size_t i = 0; i < t.size();) {
    if (t[i] == '%' && i + 3 < t.size() &&
        t[i + 1] == '1' && t[i + 2] == '$' &&
        t[i + 3] == 's') {
      out += arg;
      i += 4;
    } else {
      out += t[i++];
    }
  }
  return out;
}

struct Labels {
  std::string active;
  std::string arrived;
  std::string following;
  std::string stopped;
  std::string walkingTo;
  std::string walkingToWaypoint;
  std::string waypointEnded;
};

enum class State { Idle, Following, WalkingTo };
enum class StoppedKind { Stopped, Arrived, WaypointEnded };

struct Snapshot {
  std::string key;
  bool active = false;
  std::optional<std::string> activeText;
  StoppedKind stoppedKind = StoppedKind::Stopped;
  std::string stoppedArg;
  bool valid = false;
};

class Policy {
 public:
  Snapshot snapshotAutoPilot(const std::string& locale,
                             State state,
                             const std::string& targetId,
                             const std::string& targetName,
                             const std::string& label,
                             double x, double y,
                             const Labels& labels) {
    if (tornDown_) { ++refusals_; return {}; }
    Snapshot s;
    const bool known = knownLocale(locale);
    switch (state) {
      case State::Idle:
        s.key = "autopilot:idle";
        s.active = false;
        s.stoppedKind = StoppedKind::Stopped;
        if (!known) { s.valid = true; ++snapshots_; return s; }
        if (!validPlain(labels.stopped)) {
          ++refusals_; return {};
        }
        s.valid = true;
        break;
      case State::Following:
        if (blank(targetId) || blank(targetName)) {
          ++refusals_; return {};
        }
        s.key = "autopilot:following:" + targetId;
        s.active = true;
        s.stoppedKind = StoppedKind::Stopped;
        if (!known) {
          s.activeText = kKeys[2];
          s.valid = true; ++snapshots_; return s;
        }
        if (!validTemplate1(labels.following) ||
            !validPlain(labels.stopped)) {
          ++refusals_; return {};
        }
        s.activeText =
            substitute1(labels.following, targetName);
        s.valid = true;
        break;
      case State::WalkingTo:
        if (blank(label)) { ++refusals_; return {}; }
        s.key = "autopilot:walking:" + label + ":" +
                std::to_string(rounded(x)) + ":" +
                std::to_string(rounded(y));
        s.active = true;
        s.stoppedKind = StoppedKind::Arrived;
        s.stoppedArg = label;
        if (!known) {
          s.activeText = kKeys[4];
          s.valid = true; ++snapshots_; return s;
        }
        if (!validTemplate1(labels.walkingTo) ||
            !validTemplate1(labels.arrived)) {
          ++refusals_; return {};
        }
        s.activeText =
            substitute1(labels.walkingTo, label);
        s.valid = true;
        break;
    }
    ++snapshots_;
    return s;
  }

  Snapshot snapshotWaypoint(
      const std::string& locale, bool hasWaypoint,
      const std::string& waypointLabel, double wx,
      double wy, State fallbackState,
      const std::string& targetId,
      const std::string& targetName,
      const std::string& label, double x, double y,
      const Labels& labels) {
    if (!hasWaypoint)
      return snapshotAutoPilot(locale, fallbackState,
                               targetId, targetName,
                               label, x, y, labels);
    if (tornDown_) { ++refusals_; return {}; }
    std::string dest = blank(waypointLabel)
        ? "(" + std::to_string(rounded(wx)) + ", " +
              std::to_string(rounded(wy)) + ")"
        : waypointLabel;
    Snapshot s;
    s.key = "waypoint:" + dest + ":" +
            std::to_string(rounded(wx)) + ":" +
            std::to_string(rounded(wy));
    s.active = true;
    s.stoppedKind = StoppedKind::WaypointEnded;
    if (!knownLocale(locale)) {
      s.activeText = kKeys[5];
      s.valid = true; ++snapshots_; return s;
    }
    if (!validTemplate1(labels.walkingToWaypoint) ||
        !validPlain(labels.waypointEnded)) {
      ++refusals_; return {};
    }
    s.activeText =
        substitute1(labels.walkingToWaypoint, dest);
    s.valid = true;
    ++snapshots_;
    return s;
  }

  // Strip status when no step is available.
  std::string stripActiveText(const std::string& locale,
                              const Labels& labels,
                              bool* valid) {
    if (valid) *valid = false;
    if (tornDown_) { ++refusals_; return ""; }
    if (!knownLocale(locale)) {
      if (valid) *valid = true;
      return kKeys[0];
    }
    if (!validPlain(labels.active)) {
      ++refusals_; return "";
    }
    if (valid) *valid = true;
    return labels.active;
  }

  // Render a remembered stopped kind with current labels.
  std::string stoppedText(const std::string& locale,
                          StoppedKind kind,
                          const std::string& arg,
                          const Labels& labels,
                          bool* valid) {
    if (valid) *valid = false;
    if (tornDown_) { ++refusals_; return ""; }
    if (!knownLocale(locale)) {
      if (valid) *valid = true;
      return kind == StoppedKind::Arrived ? kKeys[1]
             : kind == StoppedKind::WaypointEnded
                 ? kKeys[6]
                 : kKeys[3];
    }
    std::string out;
    switch (kind) {
      case StoppedKind::Stopped:
        if (!validPlain(labels.stopped)) {
          ++refusals_; return "";
        }
        out = labels.stopped;
        break;
      case StoppedKind::Arrived:
        if (blank(arg) ||
            !validTemplate1(labels.arrived)) {
          ++refusals_; return "";
        }
        out = substitute1(labels.arrived, arg);
        break;
      case StoppedKind::WaypointEnded:
        if (!validPlain(labels.waypointEnded)) {
          ++refusals_; return "";
        }
        out = labels.waypointEnded;
        break;
    }
    if (valid) *valid = true;
    return out;
  }

  void noteAnnouncement() { ++announcements_; }
  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int snapshots() const { return snapshots_; }
  int announcements() const { return announcements_; }
  int refusals() const { return refusals_; }

 private:
  bool tornDown_ = false;
  int snapshots_ = 0;
  int announcements_ = 0;
  int refusals_ = 0;
};

// Transition-keyed polite announcer (D-C831-3).
class Tracker {
 public:
  std::optional<std::string> onTransition(
      Policy& policy, const std::string& locale,
      const Snapshot& snapshot, const Labels& labels) {
    if (!snapshot.valid || policy.tornDown())
      return std::nullopt;
    if (lastKey_.has_value() && *lastKey_ == snapshot.key)
      return std::nullopt;
    const bool prevWasActive = wasActive_;
    lastKey_ = snapshot.key;
    wasActive_ = snapshot.active;
    if (snapshot.active) {
      stoppedKind_ = snapshot.stoppedKind;
      stoppedArg_ = snapshot.stoppedArg;
      if (snapshot.activeText.has_value())
        policy.noteAnnouncement();
      return snapshot.activeText;
    }
    if (!prevWasActive) return std::nullopt;
    bool valid = false;
    std::string text = policy.stoppedText(
        locale, stoppedKind_, stoppedArg_, labels,
        &valid);
    if (!valid) return std::nullopt;
    policy.noteAnnouncement();
    return text;
  }

 private:
  std::optional<std::string> lastKey_;
  bool wasActive_ = false;
  StoppedKind stoppedKind_ = StoppedKind::Stopped;
  std::string stoppedArg_;
};

inline bool autoPilotAnnounceOk831() {
  return kCycle == 831 && kDecisions == 4 &&
         kKeyCount == 7 && kLocaleCount == 11;
}

}  // namespace linkpoint::autopilotannounce
