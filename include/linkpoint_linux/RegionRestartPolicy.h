/* RegionRestartPolicy.h -- mirror cycle 729
 * (Linux). Android #1762 (c728 origin audit,
 * mirror-c728-android.md): simulator AlertMessage
 * (UDP + EventQueue, AlertInfo extraParams)
 * classified Restarting / Cancelled / None, one
 * active state with live 1s countdown, follow-ups
 * update the same notification in place, a
 * different region supersedes, cancellation /
 * handshake-away / disconnect clear, unknown
 * duration stays unknown, landmark picker
 * (favorites first, deduped) with Teleport to
 * Landmark / Teleport Home / Stay / Dismiss.
 * Linux before this cycle had only the static
 * SystemDialog detector + sheet (grep-verified):
 * no countdown state, no evacuation policy.
 *
 * Linux translation (Qt6 desktop, resizable
 * multi-window, mouse+keyboard-first, AT-SPI,
 * XDG): a non-modal QDialog + freedesktop
 * notification (org.freedesktop.Notifications,
 * replaces_id updates in place) share one state;
 * countdown ticks 1s with tabular numerals and
 * NO assertive live region per tick (polite
 * AT-SPI announcements only at thresholds);
 * landmark list is arrow-key navigable, Enter
 * teleports to the selected landmark, Esc
 * dismisses the dialog only (never cancels the
 * countdown), teleport actions are connected-
 * gated. Strings are localization KEYS only --
 * i18n/linkpoint_{en,fr,ja}.ts are generated
 * from the base inventory and must gain these
 * keys there before the Qt mount ships; no
 * English literals are baked into the shell.
 * Qt6/moc mount, base .so AlertMessage feed and
 * landmark inventory feed are pending U-66 --
 * contract only, not claimed; no protocol
 * behaviour invented (base owns the wire).
 *
 * D-C729-1 alert classification + duration parse
 *          (explicit keys first, generic last,
 *          negative/non-finite/over-cap rejected
 *          to unknown, saturating arithmetic),
 * D-C729-2 countdown state machine (same-region
 *          update in place, supersede, matched
 *          cancel only, handshake/disconnect
 *          clear, strict notificationId binding),
 * D-C729-3 evacuation plan (landmark dedupe with
 *          favorite label priority, connected-
 *          gated teleports, dialog vs card
 *          action semantics, keyboard/XDG plan),
 * D-C729-4 consumer/counters/status/teardown.
 * Defects not copied (c728 audit 1-6): param/
 * text region name wins over current region and
 * a named cancellation for another region never
 * clears this countdown; negatives are unknown,
 * never "restarting now", fractional seconds
 * ceil instead of truncating, durations cap at
 * kMaxRestartSeconds with overflow-checked math;
 * generic time/remaining/countdown keys are a
 * last resort after explicit restart keys;
 * broad "shutting down" / "going down for" /
 * bare "restarting in" patterns are excluded and
 * the UI binds to notificationId strictly (no
 * stale-card fallback); strings are keys, not
 * English; landmark dedupe keeps the favorite
 * label explicitly instead of first-seen.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::regionrestart {

inline constexpr int kCycle = 729;
inline constexpr int kDecisions = 4;
/* Sane restart window: beyond 24h a parsed value
 * is treated as unknown, never clamped into a
 * fake countdown and never overflowed. */
inline constexpr int64_t kMaxRestartSeconds = 86400;
inline constexpr int64_t kTickMs = 1000;
inline constexpr const char* kStatusObjectName =
    "region_restart_status";
inline constexpr const char* kStatusKey =
    "shell.session.region_restart_status";
inline constexpr const char* kDialogObjectName =
    "region_restart_dialog";
inline constexpr const char* kCountdownObjectName =
    "region_restart_countdown";
inline constexpr const char* kLandmarkListObjectName =
    "region_restart_landmark_list";
/* Localization keys (catalogue entries owed in
 * base inventory; see header note). */
inline constexpr const char* kTitleKey =
    "region_restart_title";
inline constexpr const char* kCountdownKey =
    "region_restart_countdown";
inline constexpr const char* kUnknownDurationKey =
    "region_restart_unknown_duration";
inline constexpr const char* kTeleportLandmarkKey =
    "region_restart_teleport_landmark";
inline constexpr const char* kTeleportHomeKey =
    "region_restart_teleport_home";
inline constexpr const char* kStayKey =
    "region_restart_stay";
inline constexpr const char* kDismissKey =
    "region_restart_dismiss";
inline constexpr const char* kCancelledNoticeKey =
    "region_restart_cancelled_notice";

inline std::string lowerOf(std::string s) {
  for (char& c : s)
    c = static_cast<char>(
        std::tolower(static_cast<unsigned char>(c)));
  return s;
}
inline bool contains(const std::string& hay,
                     const char* needle) {
  return hay.find(needle) != std::string::npos;
}

/* ---- D-C729-1: classification + duration ---- */
enum class Kind { None, Restarting, Cancelled };

struct AlertInput {
  std::string title;
  std::string body;
  /* AlertInfo extraParams, already extracted. */
  std::map<std::string, std::string> params;
  /* Object-sender alerts are excluded at the
   * session seam (Android contract). */
  bool senderIsObject = false;
  std::string currentRegion;
  bool modal = false;
};

struct Parsed {
  Kind kind = Kind::None;
  /* Param/text name wins; current region is only
   * the fallback for a genuinely unnamed alert. */
  std::string region;
  bool regionNamed = false;
  std::optional<int64_t> seconds;
};

/* Narrow patterns only: a restart noun tied to
 * region/simulator. Broad shutdown phrasing is
 * deliberately absent (defect 4). */
inline bool isRestartText(const std::string& t) {
  static const char* kPatterns[] = {
      "region restart", "region is restarting",
      "region will restart", "region restarting",
      "simulator is restarting",
      "simulator will restart",
      "simulator restart", "restart of the region",
      "restart of this region"};
  for (const char* p : kPatterns)
    if (contains(t, p)) return true;
  /* "Region 'Foo' will restart": a quoted/bare
   * name may sit between region and the verb, so
   * region/simulator context + restart verb also
   * classifies -- bare "restarting in" without
   * that context never does. */
  if (contains(t, "region") || contains(t, "simulator"))
    return contains(t, "will restart") ||
           contains(t, "is restarting") ||
           contains(t, "restart in") ||
           contains(t, "restarting");
  return false;
}
inline bool isCancelText(const std::string& t) {
  static const char* kPatterns[] = {
      "restart cancelled", "restart canceled",
      "restart has been cancelled",
      "restart has been canceled",
      "restart aborted", "will not restart",
      "restart no longer", "cancelling the restart",
      "canceling the restart"};
  for (const char* p : kPatterns)
    if (contains(t, p)) return true;
  return false;
}

/* Strict numeric parse: whole string, finite,
 * non-negative; fractional seconds ceil (never
 * truncate); over-cap is unknown. */
inline std::optional<int64_t> parseSecondsValue(
    const std::string& raw, int64_t multiplier) {
  if (raw.empty() || multiplier <= 0)
    return std::nullopt;
  try {
    size_t used = 0;
    const double v = std::stod(raw, &used);
    if (used != raw.size() || !std::isfinite(v) ||
        v < 0)
      return std::nullopt;
    const double secs = std::ceil(v) * multiplier;
    if (secs > static_cast<double>(kMaxRestartSeconds))
      return std::nullopt;
    return static_cast<int64_t>(secs);
  } catch (...) {
    return std::nullopt;
  }
}

/* Text fallback durations: H:MM:SS, M:SS, and
 * h/m/s composites ("1h 5m", "5 minutes",
 * "300 seconds"). Overflow-checked against the
 * cap; anything unparseable stays unknown. */
inline std::optional<int64_t> parseTextDuration(
    const std::string& t) {
  /* Colon clock form. */
  for (size_t i = 0; i < t.size(); ++i) {
    if (!std::isdigit(static_cast<unsigned char>(t[i])))
      continue;
    size_t j = i;
    int64_t parts[3] = {0, 0, 0};
    int n = 0;
    bool ok = true;
    while (n < 3) {
      int64_t v = 0;
      bool any = false;
      while (j < t.size() &&
             std::isdigit(
                 static_cast<unsigned char>(t[j]))) {
        v = v * 10 + (t[j] - '0');
        if (v > kMaxRestartSeconds) { ok = false; break; }
        ++j;
        any = true;
      }
      if (!ok || !any) { ok = false; break; }
      parts[n++] = v;
      if (j < t.size() && t[j] == ':' && n < 3) {
        ++j;
        continue;
      }
      break;
    }
    if (ok && n >= 2) {
      const int64_t total =
          n == 3 ? parts[0] * 3600 + parts[1] * 60 +
                       parts[2]
                 : parts[0] * 60 + parts[1];
      if (total <= kMaxRestartSeconds) return total;
      return std::nullopt;
    }
    i = j > i ? j - 1 : i;
  }
  /* Unit composites. */
  int64_t total = 0;
  bool any = false;
  for (size_t i = 0; i < t.size();) {
    if (!std::isdigit(static_cast<unsigned char>(t[i]))) {
      ++i;
      continue;
    }
    int64_t v = 0;
    while (i < t.size() &&
           std::isdigit(static_cast<unsigned char>(t[i]))) {
      v = v * 10 + (t[i] - '0');
      if (v > kMaxRestartSeconds) return std::nullopt;
      ++i;
    }
    size_t k = i;
    while (k < t.size() && t[k] == ' ') ++k;
    int64_t mult = 0;
    if (t.compare(k, 4, "hour") == 0 || t[k] == 'h')
      mult = 3600;
    else if (t.compare(k, 6, "minute") == 0 ||
             t[k] == 'm')
      mult = 60;
    else if (t.compare(k, 6, "second") == 0 ||
             t[k] == 's')
      mult = 1;
    if (mult == 0) continue;
    if (v > kMaxRestartSeconds / mult)
      return std::nullopt;
    total += v * mult;
    if (total > kMaxRestartSeconds) return std::nullopt;
    any = true;
    i = k;
  }
  if (any) return total;
  return std::nullopt;
}

inline std::string paramRegion(const AlertInput& in) {
  static const char* kKeys[] = {"region_name",
                                "regionName",
                                "simulator_name",
                                "region"};
  for (const char* k : kKeys) {
    auto it = in.params.find(k);
    if (it != in.params.end() && !it->second.empty())
      return it->second;
  }
  return "";
}
/* "Region 'Foo' will restart" / "region Foo will
 * restart" -- quoted name preferred, bare token
 * only before a restart verb. */
inline std::string textRegion(const std::string& body) {
  const std::string t = lowerOf(body);
  const size_t r = t.find("region");
  if (r == std::string::npos) return "";
  size_t i = r + 6;
  while (i < body.size() &&
         (body[i] == ' ' || body[i] == ':'))
    ++i;
  if (i < body.size() &&
      (body[i] == '\'' || body[i] == '"')) {
    const size_t end = body.find(body[i], i + 1);
    if (end != std::string::npos && end > i + 1)
      return body.substr(i + 1, end - i - 1);
    return "";
  }
  const size_t sp = body.find(' ', i);
  if (sp == std::string::npos || sp == i) return "";
  const std::string word = lowerOf(body.substr(i, sp - i));
  static const char* kVerbs[] = {"will", "is",
                                 "restart", "restarting"};
  for (const char* v : kVerbs)
    if (word == v) return "";
  return body.substr(i, sp - i);
}

inline Parsed classify(const AlertInput& in) {
  Parsed p;
  if (in.senderIsObject) return p;
  const std::string text =
      lowerOf(in.title + "\n" + in.body);
  /* Cancellation checked before restart. */
  if (isCancelText(text))
    p.kind = Kind::Cancelled;
  else if (isRestartText(text))
    p.kind = Kind::Restarting;
  else
    return p;
  p.region = paramRegion(in);
  if (p.region.empty()) p.region = textRegion(in.body);
  p.regionNamed = !p.region.empty();
  if (!p.regionNamed) p.region = in.currentRegion;
  if (p.kind != Kind::Restarting) return p;
  /* Explicit restart keys first; generic keys
   * only as a last resort (defect 3). */
  static const char* kSecondKeys[] = {
      "restart_seconds", "seconds_until_restart",
      "restart_in_seconds", "restart_delay_seconds"};
  static const char* kMinuteKeys[] = {
      "restart_minutes", "minutes_until_restart",
      "restart_in_minutes"};
  static const char* kGenericKeys[] = {"time",
                                       "remaining",
                                       "countdown"};
  for (const char* k : kSecondKeys) {
    auto it = in.params.find(k);
    if (it != in.params.end()) {
      p.seconds = parseSecondsValue(it->second, 1);
      return p;
    }
  }
  for (const char* k : kMinuteKeys) {
    auto it = in.params.find(k);
    if (it != in.params.end()) {
      p.seconds = parseSecondsValue(it->second, 60);
      return p;
    }
  }
  p.seconds = parseTextDuration(text);
  if (p.seconds) return p;
  for (const char* k : kGenericKeys) {
    auto it = in.params.find(k);
    if (it != in.params.end()) {
      p.seconds = parseSecondsValue(it->second, 1);
      return p;
    }
  }
  return p;
}

/* ---- D-C729-2: countdown state machine ---- */
struct State {
  std::string region;
  std::optional<int64_t> restartAtMs;
  std::string rawMessage;
  int64_t notificationId = 0;
  bool modal = false;
};
enum class Outcome {
  Ignored,
  Started,
  UpdatedInPlace,
  Superseded,
  CancelledCleared,
  CancelIgnoredMismatch,
  ClearedLeftRegion,
  ClearedDisconnect
};

inline std::optional<int64_t> remainingSeconds(
    const State& s, int64_t nowMs) {
  if (!s.restartAtMs) return std::nullopt;
  const int64_t diff = *s.restartAtMs - nowMs;
  if (diff <= 0) return 0;
  return (diff + 999) / 1000;  // ceil
}
inline std::string formatCountdown(int64_t secs) {
  if (secs < 0) secs = 0;
  const int64_t h = secs / 3600;
  const int64_t m = (secs % 3600) / 60;
  const int64_t s = secs % 60;
  auto two = [](int64_t v) {
    return (v < 10 ? "0" : "") + std::to_string(v);
  };
  if (h > 0)
    return std::to_string(h) + ":" + two(m) + ":" +
           two(s);
  return two(m) + ":" + two(s);
}
/* Polite AT-SPI announcement thresholds only;
 * never an assertive live region per tick. */
inline bool announceAt(int64_t remainingSecs) {
  return remainingSecs == 300 || remainingSecs == 60 ||
         remainingSecs == 30 || remainingSecs == 10;
}

class Tracker {
 public:
  Outcome apply(const Parsed& p,
                const std::string& rawMessage,
                bool modal, int64_t nowMs,
                int64_t newNotificationId) {
    if (p.kind == Kind::None) return Outcome::Ignored;
    if (p.kind == Kind::Cancelled) {
      if (!active_) return Outcome::Ignored;
      /* Named cancellation for another region
       * never clears this countdown (defect 1);
       * unnamed clears. */
      if (p.regionNamed &&
          lowerOf(p.region) != lowerOf(active_->region))
        return Outcome::CancelIgnoredMismatch;
      active_.reset();
      return Outcome::CancelledCleared;
    }
    State next;
    next.region = p.region;
    next.rawMessage = rawMessage;
    next.modal = modal;
    if (p.seconds)
      next.restartAtMs = nowMs + *p.seconds * 1000;
    if (active_ &&
        lowerOf(active_->region) == lowerOf(p.region)) {
      next.notificationId = active_->notificationId;
      next.modal = active_->modal || modal;
      active_ = next;
      return Outcome::UpdatedInPlace;
    }
    const bool had = active_.has_value();
    next.notificationId = newNotificationId;
    active_ = next;
    return had ? Outcome::Superseded : Outcome::Started;
  }
  /* Handshake to a different region clears; same
   * region keeps the countdown. */
  Outcome onHandshake(const std::string& region) {
    if (!active_) return Outcome::Ignored;
    if (lowerOf(region) == lowerOf(active_->region))
      return Outcome::Ignored;
    active_.reset();
    return Outcome::ClearedLeftRegion;
  }
  Outcome onDisconnect() {
    if (!active_) return Outcome::Ignored;
    active_.reset();
    return Outcome::ClearedDisconnect;
  }
  const std::optional<State>& active() const {
    return active_;
  }
  /* Strict notificationId binding: a stale or
   * mismatched card gets nothing (defect 4). */
  const State* stateFor(int64_t notificationId) const {
    if (!active_ ||
        active_->notificationId != notificationId)
      return nullptr;
    return &*active_;
  }

 private:
  std::optional<State> active_;
};

/* ---- D-C729-3: evacuation plan ---- */
struct Landmark {
  std::string itemId;
  std::string assetId;  // empty = NULL asset
  std::string label;
  bool favorite = false;
};
/* Favorites first; dedupe by resolved asset then
 * item; NULL asset skipped. Favorite label
 * priority is explicit: sorting favorites first
 * means the surviving duplicate is the favorite
 * (defect 6). */
inline std::vector<Landmark> evacuationLandmarks(
    std::vector<Landmark> in) {
  std::stable_sort(in.begin(), in.end(),
                   [](const Landmark& a,
                      const Landmark& b) {
                     return a.favorite > b.favorite;
                   });
  std::vector<Landmark> out;
  for (const Landmark& lm : in) {
    if (lm.assetId.empty()) continue;
    bool dup = false;
    for (const Landmark& kept : out)
      if (kept.assetId == lm.assetId ||
          kept.itemId == lm.itemId)
        dup = true;
    if (!dup) out.push_back(lm);
  }
  return out;
}

enum class Surface { Dialog, NotificationCard };
enum class Action {
  TeleportLandmark,
  TeleportHome,
  Stay,
  Dismiss
};
struct EvacuationPlan {
  bool teleportLandmarkEnabled = false;
  bool teleportHomeEnabled = false;
  bool stayEnabled = true;
  bool dismissEnabled = true;
  /* Dialog teleport/stay mark read but the card
   * remains for evacuation; card actions dismiss
   * the card (Android semantics). */
  bool markRead = false;
  bool keepCard = false;
  bool dismissCard = false;
  /* Desktop keyboard plan. */
  const char* enterAction = "teleport_selected_landmark";
  const char* escapeAction = "dismiss_dialog_only";
  bool arrowKeysNavigateList = true;
  /* XDG notification plan: update in place. */
  bool useFreedesktopNotification = true;
  int64_t replacesId = 0;
  bool lazyLoadLandmarks = false;
};
inline EvacuationPlan evacuationPlan(
    Surface surface, Action action, bool connected,
    bool hasSelection, bool landmarksLoaded,
    int64_t notificationId) {
  EvacuationPlan p;
  p.teleportLandmarkEnabled = connected && hasSelection;
  p.teleportHomeEnabled = connected;
  p.lazyLoadLandmarks = !landmarksLoaded;
  p.replacesId = notificationId;
  if (surface == Surface::Dialog) {
    if (action == Action::TeleportLandmark ||
        action == Action::TeleportHome ||
        action == Action::Stay) {
      p.markRead = true;
      p.keepCard = true;
    }
  } else {
    p.dismissCard = true;
  }
  return p;
}

/* ---- D-C729-4: consumer ---- */
class Consumer {
 public:
  Outcome applyAlert(const AlertInput& in,
                     int64_t nowMs,
                     int64_t newNotificationId) {
    if (tornDown_) return Outcome::Ignored;
    if (in.senderIsObject) {
      ++objectExcluded_;
      return Outcome::Ignored;
    }
    const Parsed p = classify(in);
    const Outcome o = tracker_.apply(
        p, in.body, in.modal, nowMs, newNotificationId);
    switch (o) {
      case Outcome::Started: ++started_; break;
      case Outcome::UpdatedInPlace: ++updated_; break;
      case Outcome::Superseded: ++superseded_; break;
      case Outcome::CancelledCleared:
        ++cancelled_;
        break;
      case Outcome::CancelIgnoredMismatch:
        ++cancelMismatch_;
        break;
      default: ++ignored_; break;
    }
    return o;
  }
  Outcome onHandshake(const std::string& region) {
    const Outcome o = tracker_.onHandshake(region);
    if (o == Outcome::ClearedLeftRegion) ++leftRegion_;
    return o;
  }
  Outcome onDisconnect() {
    const Outcome o = tracker_.onDisconnect();
    if (o == Outcome::ClearedDisconnect)
      ++disconnected_;
    return o;
  }
  const Tracker& tracker() const { return tracker_; }
  int started() const { return started_; }
  int updated() const { return updated_; }
  int superseded() const { return superseded_; }
  int cancelled() const { return cancelled_; }
  int cancelMismatch() const { return cancelMismatch_; }
  int objectExcluded() const { return objectExcluded_; }
  int ignored() const { return ignored_; }
  int leftRegion() const { return leftRegion_; }
  int disconnected() const { return disconnected_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(started_) + "/" +
           std::to_string(updated_) + "/" +
           std::to_string(cancelled_);
  }
  void teardown() {
    tracker_.onDisconnect();
    started_ = updated_ = superseded_ = 0;
    cancelled_ = cancelMismatch_ = 0;
    objectExcluded_ = ignored_ = 0;
    leftRegion_ = disconnected_ = 0;
    tornDown_ = true;
  }

 private:
  Tracker tracker_;
  int started_ = 0, updated_ = 0, superseded_ = 0;
  int cancelled_ = 0, cancelMismatch_ = 0;
  int objectExcluded_ = 0, ignored_ = 0;
  int leftRegion_ = 0, disconnected_ = 0;
  bool tornDown_ = false;
};

inline bool planOk729(bool namedRegionWins,
                      bool matchedCancelOnly,
                      bool boundedDuration,
                      bool explicitKeysFirst,
                      bool narrowPatterns,
                      bool strictIdBinding,
                      bool favoriteDedupe,
                      bool connectedGated,
                      bool localizedKeys,
                      bool counters) {
  return namedRegionWins && matchedCancelOnly &&
         boundedDuration && explicitKeysFirst &&
         narrowPatterns && strictIdBinding &&
         favoriteDedupe && connectedGated &&
         localizedKeys && counters;
}

inline bool regionRestartOk729() {
  AlertInput in;
  in.body = "Region 'Foo' will restart in 5:00";
  in.currentRegion = "Bar";
  Parsed p = classify(in);
  if (p.kind != Kind::Restarting || p.region != "Foo" ||
      !p.seconds || *p.seconds != 300)
    return false;
  // Negative / over-cap durations are unknown.
  in.params = {{"restart_seconds", "-30"}};
  if (classify(in).seconds) return false;
  in.params = {{"restart_seconds", "999999999"}};
  if (classify(in).seconds) return false;
  // Broad shutdown phrasing does not classify.
  AlertInput broad;
  broad.body = "The server is shutting down soon";
  broad.currentRegion = "Foo";
  if (classify(broad).kind != Kind::None) return false;
  // Mismatched named cancel never clears.
  Tracker tr;
  in.params.clear();
  tr.apply(classify(in), in.body, false, 0, 7);
  AlertInput cancel;
  cancel.body = "Region 'Bar' restart cancelled";
  cancel.currentRegion = "Foo";
  if (tr.apply(classify(cancel), cancel.body, false,
               1000, 8) !=
      Outcome::CancelIgnoredMismatch)
    return false;
  if (!tr.active() || !tr.stateFor(7) ||
      tr.stateFor(8))
    return false;
  cancel.body = "Region 'Foo' restart cancelled";
  return tr.apply(classify(cancel), cancel.body, false,
                  2000, 9) == Outcome::CancelledCleared &&
         !tr.active();
}

}  // namespace linkpoint::regionrestart
