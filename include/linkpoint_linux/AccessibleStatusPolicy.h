/* AccessibleStatusPolicy.h -- mirror cycle 695 (Linux).
 * Target: newest pc ad2964e1..7150e879 (11 commits,
 * 12 files), genuine slice 0bb83e98 "add shared
 * accessible status wrappers and IM/group chat
 * announcers" (PcAccessibleControls.accessibleStatusLabel
 * / accessibleErrorBanner / accessibleStatusArea,
 * PcStatusLabel, PcStatusTextArea, PcChatAnnouncer
 * stop/hasActiveTimer). Apple bdc437cd..ddf59f1c is
 * teleport-recovery host wiring; Linux c692 policy
 * exists, its host mount stays U-66 queued. Linux had
 * the c497 chat coalescer but no status-wrapper policy:
 * nothing pinned constructor/blank/duplicate suppression,
 * preserved accessible names, or assertive-error focus.
 *
 * Linux translation (Qt6 desktop, keyboard-first,
 * resizable multi-window, XDG config): status label =
 * QLabel with QAccessible status role, error banner =
 * alert role, status area = read-only QPlainTextEdit
 * word-wrapped; announcements ride AT-SPI live regions
 * without stealing keyboard focus except assertive
 * blocking errors. Qt6/moc + base .so feed pending
 * U-66 -- contract only, not claimed.
 *
 * D-C695-1 wrapper kinds + construction silence,
 * D-C695-2 setText suppression + polite announce,
 * D-C695-3 announceError assertive + chat announcer
 *          timer/stop lifecycle,
 * D-C695-4 consumer registry/counters/teardown.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::accstatus {

inline constexpr int kCycle = 695;
inline constexpr int kDecisions = 4;
inline constexpr const char* kDockObjectName =
    "accessible_status_dock";
inline constexpr const char* kLabelKey =
    "a11y.status.title";
inline constexpr const char* kStatusKey =
    "shell.a11y.status_status";
inline constexpr const char* kFocusShortcut = "Alt+A";
inline constexpr const char* kDefaultStatusText = " ";
inline constexpr const char* kDefaultBannerText = "";
inline constexpr const char* kDefaultAreaText = "";

inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}

enum class Kind { Label, Banner, Area };
enum class Politeness { None, Polite, Assertive };

/* D-C695-1/2: one wrapper state machine for all three
 * pc kinds. Construction never announces: initial text
 * (trimmed, if non-blank) seeds lastAnnounced so setting
 * the identical string stays silent. Wrappers are
 * non-focusable; the area is read-only, line-wrapped,
 * word-wrapped. A supplied accessible name is preserved
 * across announcements (preserveName); without one the
 * effective name follows the last announcement. */
class StatusWrapper {
 public:
  StatusWrapper(Kind kind, std::string initial,
                std::optional<std::string> name)
      : kind_(kind), text_(initial),
        name_(name.value_or("")),
        preserveName_(name.has_value()) {
    std::string t = trim(initial);
    if (!t.empty()) lastAnnounced_ = t;
  }
  Kind kind() const { return kind_; }
  const std::string& text() const { return text_; }
  bool focusable() const { return focusable_; }
  bool editable() const { return false; }
  bool lineWrap() const { return kind_ == Kind::Area; }
  bool wrapStyleWord() const { return kind_ == Kind::Area; }
  bool preserveName() const { return preserveName_; }
  std::string accessibleName() const {
    if (preserveName_) return name_;
    return lastAnnounced_.value_or(name_);
  }
  const std::vector<std::pair<std::string, Politeness>>&
  announcements() const { return announcements_; }
  int suppressedBlank() const { return suppressedBlank_; }
  int suppressedDuplicate() const {
    return suppressedDuplicate_;
  }
  int focusRequests() const { return focusRequests_; }

  /* D-C695-2: setText updates visible text always.
   * Blank ("", " ", whitespace) resets lastAnnounced
   * (so the same text re-announces after a blank) and
   * never announces. Consecutive identical trimmed
   * text is suppressed. New non-blank text announces
   * politely, without taking focus. */
  Politeness setText(const std::optional<std::string>& t) {
    text_ = t.value_or("");
    std::string n = trim(text_);
    if (n.empty()) {
      lastAnnounced_.reset();
      ++suppressedBlank_;
      return Politeness::None;
    }
    if (lastAnnounced_ && n == *lastAnnounced_) {
      ++suppressedDuplicate_;
      return Politeness::None;
    }
    lastAnnounced_ = n;
    announcements_.push_back({n, Politeness::Polite});
    return Politeness::Polite;
  }

  /* D-C695-3a: announceError. Polite by default with
   * the same duplicate suppression; assertive=true is
   * only for blocking failures -- it re-announces even
   * identical text and requests keyboard focus. Blank
   * error text resets and never announces. */
  Politeness announceError(const std::string& t,
                           bool assertive = false) {
    text_ = t;
    std::string n = trim(t);
    if (n.empty()) {
      lastAnnounced_.reset();
      ++suppressedBlank_;
      return Politeness::None;
    }
    if (!assertive && lastAnnounced_ &&
        n == *lastAnnounced_) {
      ++suppressedDuplicate_;
      return Politeness::None;
    }
    lastAnnounced_ = n;
    Politeness p = assertive ? Politeness::Assertive
                             : Politeness::Polite;
    announcements_.push_back({n, p});
    if (assertive) {
      focusable_ = true;
      ++focusRequests_;
    }
    return p;
  }
  void teardown() {
    announcements_.clear();
    lastAnnounced_.reset();
    focusable_ = false;
  }

 private:
  Kind kind_;
  std::string text_;
  std::string name_;
  bool preserveName_;
  bool focusable_ = false;
  std::optional<std::string> lastAnnounced_;
  std::vector<std::pair<std::string, Politeness>>
      announcements_;
  int suppressedBlank_ = 0;
  int suppressedDuplicate_ = 0;
  int focusRequests_ = 0;
};

inline StatusWrapper statusLabel(
    std::string initial = kDefaultStatusText,
    std::optional<std::string> name = std::nullopt) {
  return StatusWrapper(Kind::Label, initial, name);
}
inline StatusWrapper errorBanner(
    std::string initial = kDefaultBannerText,
    std::optional<std::string> name = std::nullopt) {
  return StatusWrapper(Kind::Banner, initial, name);
}
inline StatusWrapper statusArea(
    std::string initial = kDefaultAreaText,
    std::optional<std::string> name = std::nullopt) {
  return StatusWrapper(Kind::Area, initial, name);
}

/* D-C695-3b: IM/group chat announcer lifecycle (pc
 * PcChatAnnouncer + stop/hasActiveTimer; coalescing
 * core already c497). First snapshot is scrollback
 * baseline, never announced. Live incoming entries
 * announce "Incoming message from <sender>: <text>"
 * (pc verbatim); bursts inside the throttle window
 * arm the coalescing timer instead of announcing
 * each; stop() on window close cancels the timer,
 * drops pending, and silences later snapshots. The
 * pane accessible name is preserved throughout. */
struct ChatEntry {
  int64_t id = 0;
  std::string sender;
  std::string text;
  bool outgoing = false;
  bool muted = false;
};
inline std::string formatIncoming(const ChatEntry& e) {
  return "Incoming message from " +
         (e.sender.empty() ? std::string("Unknown")
                           : e.sender) +
         ": " + e.text;
}
class ChatAnnouncer {
 public:
  ChatAnnouncer(std::string paneName, int64_t throttleMs)
      : paneName_(paneName), throttleMs_(throttleMs) {}
  const std::string& paneName() const { return paneName_; }
  bool hasActiveTimer() const { return timerArmed_; }
  bool stopped() const { return stopped_; }
  const std::vector<std::string>& heard() const {
    return heard_;
  }
  size_t pending() const { return pending_.size(); }
  void stop() {
    timerArmed_ = false;
    pending_.clear();
    stopped_ = true;
  }
  void onSnapshot(const std::vector<ChatEntry>& v,
                  int64_t nowMs) {
    if (stopped_) return;
    if (!baseline_) {
      baseline_ = true;
      for (const auto& e : v)
        if (e.id > seen_) seen_ = e.id;
      return;
    }
    std::vector<ChatEntry> fresh;
    for (const auto& e : v) {
      if (e.id <= seen_) continue;
      seen_ = e.id;
      if (e.outgoing || e.muted || trim(e.text).empty())
        continue;
      fresh.push_back(e);
    }
    if (fresh.empty()) return;
    bool throttleElapsed =
        !lastEmitMs_ || nowMs - *lastEmitMs_ >= throttleMs_;
    size_t start = 0;
    if (throttleElapsed) {
      heard_.push_back(formatIncoming(fresh[0]));
      lastEmitMs_ = nowMs;
      start = 1;
    }
    for (size_t i = start; i < fresh.size(); ++i)
      pending_.push_back(formatIncoming(fresh[i]));
    if (!pending_.empty()) timerArmed_ = true;
  }
  bool flushTimer(int64_t nowMs) {
    if (!timerArmed_ || stopped_) return false;
    if (lastEmitMs_ && nowMs - *lastEmitMs_ < throttleMs_)
      return false;
    timerArmed_ = false;
    if (pending_.empty()) return false;
    if (pending_.size() == 1) {
      heard_.push_back(pending_[0]);
    } else {
      heard_.push_back(std::to_string(pending_.size()) +
                       " new messages. Latest: " +
                       pending_.back());
    }
    pending_.clear();
    lastEmitMs_ = nowMs;
    return true;
  }

 private:
  std::string paneName_;
  int64_t throttleMs_;
  bool baseline_ = false;
  bool timerArmed_ = false;
  bool stopped_ = false;
  int64_t seen_ = INT64_MIN;
  std::optional<int64_t> lastEmitMs_;
  std::vector<std::string> heard_;
  std::vector<std::string> pending_;
};

/* D-C695-4: consumer holding one of each wrapper plus
 * a chat announcer; aggregate counters, status line,
 * teardown stops the announcer timer first. */
class Consumer {
 public:
  Consumer()
      : label_(statusLabel()),
        banner_(errorBanner(std::string(""),
                            std::string("Payment error"))),
        area_(statusArea()),
        announcer_("Instant message transcript", 5000) {}
  StatusWrapper& label() { return label_; }
  StatusWrapper& banner() { return banner_; }
  StatusWrapper& area() { return area_; }
  ChatAnnouncer& announcer() { return announcer_; }
  int totalAnnouncements() const {
    return (int)label_.announcements().size() +
           (int)banner_.announcements().size() +
           (int)area_.announcements().size() +
           (int)announcer_.heard().size();
  }
  std::string status() const {
    return std::string(kStatusKey) + ":" +
           std::to_string(totalAnnouncements());
  }
  void teardown() {
    announcer_.stop();
    label_.teardown();
    banner_.teardown();
    area_.teardown();
  }

 private:
  StatusWrapper label_;
  StatusWrapper banner_;
  StatusWrapper area_;
  ChatAnnouncer announcer_;
};

inline bool accessibleStatusOk695() {
  auto l = statusLabel("Initial placeholder");
  if (!l.announcements().empty() || l.focusable())
    return false;
  l.setText(std::string("Initial placeholder"));
  l.setText(std::string(" "));
  l.setText(std::string("Connected."));
  l.setText(std::string("Connected."));
  if (l.announcements().size() != 1) return false;
  auto b = errorBanner("", std::string("Payment error"));
  b.announceError("Disconnected.", true);
  if (!b.focusable() ||
      b.accessibleName() != "Payment error")
    return false;
  ChatAnnouncer a("Instant message transcript", 5000);
  a.onSnapshot({{1, "Alice", "Old IM", false, false}}, 0);
  a.onSnapshot({{1, "Alice", "Old IM", false, false},
                {2, "Alice", "Hello!", false, false}},
               1000);
  a.onSnapshot({{2, "Alice", "Hello!", false, false},
                {3, "Alice", "Second msg", false, false}},
               1100);
  if (!a.hasActiveTimer()) return false;
  a.stop();
  return !a.hasActiveTimer() && a.heard().size() == 1 &&
         a.heard()[0] ==
             "Incoming message from Alice: Hello!";
}

}  // namespace linkpoint::accstatus
