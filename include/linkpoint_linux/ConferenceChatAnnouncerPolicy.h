/* ConferenceChatAnnouncerPolicy.h -- mirror cycle
 * 708 (Linux). Target: Android b7d4350c..10b9dccd
 * (2 commits, 10 files): 9f106df2 "Announce
 * incoming conference chat in the open conference"
 * -- ChatAnnouncementCoalescer.ingestConferenceChat
 * with per-conference high-water marks (scrollback
 * baselined silently), outgoing/muted/blank
 * filtering, suppress without replay, single +
 * coalesced formats carrying the conference title
 * when known; ChatScreen binds a second coalescer
 * to the open conference identity
 * (remember(activeConfId)), ingests the open
 * conference lines with mutedIds, exposes a polite
 * conference_chat_live_region beside
 * im_chat_live_region; switching/closing drops the
 * pending burst and re-baselines. 10b9dccd (Linden
 * payment dismissal gate during biometric auth)
 * is queued as the next chunk, not folded in.
 * Apple 57a2b7db..efd27bdf is Pencil-host
 * SwiftFormat conformance only. Linux c706 left
 * conference threads explicitly unwired (refused
 * in the IM announcer, Android parity at the
 * time); this closes that gap.
 *
 * Linux translation (Qt6 desktop, keyboard-first,
 * resizable multi-window, AT-SPI): the IM dock /
 * detached conference window owns one announcer
 * bound to the open conference id, beside (never
 * merged into) the c706 IM announcer; switching
 * conference or closing replaces the coalescer
 * (pending burst dropped, scrollback re-baselined
 * silently), re-opening the same conference
 * preserves the pending burst and may refresh the
 * title. The live region is a hidden 1px polite
 * status widget (objectName
 * conference_chat_live_region) present only while
 * an announcement is non-blank; it never takes
 * keyboard focus. Qt6/moc + base .so conference
 * feed pending U-66 -- contract only, not claimed.
 *
 * D-C708-1 identity binding + switch/close replace,
 * D-C708-2 conference coalescer ingest (baseline,
 *          per-conference high-water, filters,
 *          suppress without replay),
 * D-C708-3 announcement formats + flush/timer +
 *          live-region plan,
 * D-C708-4 consumer counters/teardown.
 */
#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "linkpoint_linux/LiveRegionsPanelFocus.h"

namespace linkpoint::openconference {

inline constexpr int kCycle = 708;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kThrottleMs =
    linkpoint::liveregions::kThrottleMs;  // 1500
inline constexpr const char* kLiveRegionObjectName =
    "conference_chat_live_region";
inline constexpr const char* kStatusObjectName =
    "conference_chat_announcer_status";
inline constexpr const char* kStatusKey =
    "shell.chat.conference_chat_announcer_status";
inline constexpr int kLiveRegionPx = 1;

using Politeness = linkpoint::liveregions::Politeness;

inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}
inline bool isBlank(const std::string& s) {
  return trim(s).empty();
}

/* ConferenceChatEntry, distinct from ChatEntry /
 * GroupChatEntry (the reason c706 could not wire
 * it): sessionId keys the per-conference
 * high-water mark, fromId is the muted-set key
 * (empty = no id, never muted-matched). */
struct Entry {
  int64_t id = 0;
  std::string sessionId;
  std::string fromName;
  std::string fromId;
  std::string text;
  bool outgoing = false;
  int64_t timestampMs = 0;
};

/* D-C708-3 formats, Android strings verbatim:
 * title label only when known non-blank (looked up
 * by the latest entry's session), sender falls
 * back to "Unknown" when blank. */
inline std::string formatCoalesced(
    const std::vector<Entry>& entries,
    const std::map<std::string, std::string>& titles) {
  if (entries.empty()) return "";
  const Entry& latest = entries.back();
  std::string sender =
      isBlank(latest.fromName) ? "Unknown" : latest.fromName;
  std::string label;
  auto it = titles.find(latest.sessionId);
  if (it != titles.end() && !isBlank(it->second))
    label = it->second;
  if (entries.size() == 1) {
    return label.empty()
        ? "Incoming conference message from " + sender +
              ": " + latest.text
        : "Incoming in " + label + " from " + sender +
              ": " + latest.text;
  }
  std::string head = std::to_string(entries.size()) +
                     " new conference messages. Latest ";
  return label.empty()
      ? head + "from " + sender + ": " + latest.text
      : head + "in " + label + " from " + sender +
            ": " + latest.text;
}

/* D-C708-2: conference coalescer. First ingest
 * establishes per-conference high-water marks so
 * scrollback is never announced; later snapshots
 * advance the marks even for filtered lines
 * (outgoing / muted sender / blank text), so a
 * filtered line is never reconsidered. suppress
 * advances marks, drops any pending burst, and
 * returns false -- suppressed lines never replay.
 * Titles are captured per pending entry at ingest
 * time (Android PendingItem.Conference). */
class Coalescer {
 public:
  explicit Coalescer(int64_t throttleMs = kThrottleMs)
      : throttleMs_(throttleMs) {}

  bool ingestConferenceChat(
      const std::vector<Entry>& entries,
      const std::map<std::string, std::string>& titles = {},
      const std::set<std::string>& mutedIds = {},
      bool suppress = false) {
    if (!initialized_) {
      initialized_ = true;
      for (const auto& e : entries) {
        auto it = lastSeen_.find(e.sessionId);
        int64_t prev =
            it == lastSeen_.end() ? INT64_MIN : it->second;
        if (e.id > prev) lastSeen_[e.sessionId] = e.id;
      }
      return false;
    }
    bool added = false;
    for (const auto& e : entries) {
      auto it = lastSeen_.find(e.sessionId);
      int64_t prev =
          it == lastSeen_.end() ? INT64_MIN : it->second;
      if (e.id <= prev) continue;
      lastSeen_[e.sessionId] = e.id;
      if (suppress) continue;
      if (e.outgoing) continue;
      if (!e.fromId.empty() && mutedIds.count(e.fromId))
        continue;
      if (isBlank(e.text)) continue;
      std::string title;
      auto tit = titles.find(e.sessionId);
      if (tit != titles.end()) title = tit->second;
      pending_.push_back({e, title});
      added = true;
    }
    if (suppress) {
      pending_.clear();
      return false;
    }
    return added;
  }

  bool hasPending() const { return !pending_.empty(); }
  size_t pendingCount() const { return pending_.size(); }
  int64_t remainingDelayMs(int64_t nowMs) const {
    if (lastEmitMs_ == INT64_MIN) return 0;
    int64_t left = throttleMs_ - (nowMs - lastEmitMs_);
    return left > 0 ? left : 0;
  }
  /* Throttle-gated unless force (timer expiry). */
  std::optional<std::string> flush(int64_t nowMs,
                                   bool force = false) {
    if (pending_.empty()) return std::nullopt;
    if (!force && remainingDelayMs(nowMs) > 0)
      return std::nullopt;
    std::vector<Entry> entries;
    std::map<std::string, std::string> titles;
    for (const auto& p : pending_) {
      entries.push_back(p.entry);
      if (!isBlank(p.title))
        titles[p.entry.sessionId] = p.title;
    }
    pending_.clear();
    lastEmitMs_ = nowMs;
    return formatCoalesced(entries, titles);
  }

 private:
  struct Pending {
    Entry entry;
    std::string title;
  };
  int64_t throttleMs_;
  bool initialized_ = false;
  std::map<std::string, int64_t> lastSeen_;
  int64_t lastEmitMs_ = INT64_MIN;
  std::vector<Pending> pending_;
};

/* D-C708-1/3: one announcer per open conference.
 * open() with the same conference preserves
 * coalescer state (pending burst survives a
 * re-render/re-open) and refreshes the title; a
 * different conference, or close(), replaces it --
 * pending burst dropped (counted), announcement
 * cleared, next snapshot is silent scrollback
 * baseline. ingest() mirrors Android: ingest the
 * open conference lines with the muted set and
 * the title map (title only when non-blank),
 * flush immediately when the throttle allows,
 * otherwise bump pendingVersion and arm the timer
 * for remainingDelayMs; onTimer() force-flushes.
 * Lines addressed to another conference never
 * reach the coalescer (counted foreign). */
class Announcer {
 public:
  bool open(const std::string& conferenceId,
            const std::string& title = "") {
    std::string id = trim(conferenceId);
    if (id.empty()) return false;
    if (open_ && id == conferenceId_) {
      title_ = title;  // refresh, state preserved
      return true;
    }
    replace();
    open_ = true;
    conferenceId_ = id;
    title_ = title;
    ++switches_;
    return true;
  }
  void close() {
    if (!open_) return;
    replace();
    open_ = false;
    conferenceId_.clear();
    title_.clear();
  }
  bool isOpen() const { return open_; }
  const std::string& conferenceId() const {
    return conferenceId_;
  }
  const std::string& title() const { return title_; }
  const std::string& announcement() const {
    return announcement_;
  }
  int pendingVersion() const { return pendingVersion_; }
  bool hasPending() const { return coalescer_.hasPending(); }
  int64_t remainingDelayMs(int64_t nowMs) const {
    return coalescer_.remainingDelayMs(nowMs);
  }
  int switches() const { return switches_; }
  int announced() const { return announced_; }
  int droppedPending() const { return droppedPending_; }
  int foreignIgnored() const { return foreignIgnored_; }

  bool ingest(const std::vector<Entry>& lines,
              const std::set<std::string>& mutedIds,
              int64_t nowMs, bool suppress = false) {
    if (!open_) return false;
    std::vector<Entry> routed;
    for (const auto& e : lines) {
      if (trim(e.sessionId) != conferenceId_) {
        ++foreignIgnored_;
        continue;
      }
      routed.push_back(e);
    }
    std::map<std::string, std::string> titles;
    if (!isBlank(title_)) titles[conferenceId_] = title_;
    if (!coalescer_.ingestConferenceChat(routed, titles,
                                         mutedIds, suppress))
      return false;
    auto immediate = coalescer_.flush(nowMs);
    if (immediate) {
      publish(*immediate);
      return true;
    }
    ++pendingVersion_;  // arm timer (Android parity)
    return false;
  }
  bool onTimer(int64_t nowMs) {
    if (!open_ || !coalescer_.hasPending()) return false;
    auto forced = coalescer_.flush(nowMs, true);
    if (!forced) return false;
    publish(*forced);
    return true;
  }

  /* D-C708-3 live-region plan: widget exists only
   * while the announcement is non-blank, polite,
   * hidden 1px, never focusable / no focus theft;
   * sits beside im_chat_live_region, not merged. */
  struct LiveRegionPlan {
    bool present = false;
    Politeness politeness = Politeness::None;
    int sizePx = 0;
    bool focusable = false;
    std::string objectName;
    std::string text;
  };
  LiveRegionPlan liveRegion() const {
    LiveRegionPlan p;
    if (isBlank(announcement_)) return p;
    p.present = true;
    p.politeness = Politeness::Polite;
    p.sizePx = kLiveRegionPx;
    p.focusable = false;
    p.objectName = kLiveRegionObjectName;
    p.text = announcement_;
    return p;
  }

  std::string status() const {
    return std::string(kStatusKey) + ":" +
           std::to_string(announced_) + "/" +
           std::to_string(switches_);
  }
  void teardown() {
    close();
    switches_ = announced_ = droppedPending_ =
        foreignIgnored_ = pendingVersion_ = 0;
    announcement_.clear();
  }

 private:
  void replace() {
    if (coalescer_.hasPending()) ++droppedPending_;
    coalescer_ = Coalescer();
    announcement_.clear();
    pendingVersion_ = 0;
  }
  void publish(const std::string& text) {
    announcement_ = text;
    ++announced_;
  }
  bool open_ = false;
  std::string conferenceId_, title_, announcement_;
  Coalescer coalescer_;
  int pendingVersion_ = 0;
  int switches_ = 0, announced_ = 0;
  int droppedPending_ = 0, foreignIgnored_ = 0;
};

/* D-C708-4: consumer -- dock + detached window
 * share one announcer per session; teardown closes
 * first so no timer outlives the window. */
class Consumer {
 public:
  Announcer& announcer() { return announcer_; }
  std::string status() const { return announcer_.status(); }
  void teardown() { announcer_.teardown(); }

 private:
  Announcer announcer_;
};

inline bool conferenceChatOk708() {
  // Android AccessibleControlsTest vectors, condensed.
  Coalescer c(1500);
  std::map<std::string, std::string> titles{
      {"conf", "Weekend Plans"}};
  std::set<std::string> muted{"spammer"};
  std::vector<Entry> lines{
      {100, "conf", "History", "alice", "Earlier", false, 1000}};
  if (c.ingestConferenceChat(lines, titles)) return false;
  if (c.flush(1000)) return false;
  lines.push_back({101, "conf", "Me", "me", "My reply", true, 1100});
  lines.push_back(
      {102, "conf", "Spammer", "spammer", "Spam", false, 1150});
  if (c.ingestConferenceChat(lines, titles, muted)) return false;
  lines.push_back({103, "conf", "Alice", "alice",
                   "Welcome to the conference!", false, 2000});
  if (!c.ingestConferenceChat(lines, titles, muted)) return false;
  auto first = c.flush(2000);
  if (!first ||
      *first != "Incoming in Weekend Plans from Alice: "
                "Welcome to the conference!")
    return false;
  lines.push_back({104, "conf", "Bob", "bob", "Line 1", false, 2300});
  lines.push_back({105, "conf", "Bob", "bob", "Line 2", false, 2500});
  if (!c.ingestConferenceChat(lines, titles, muted)) return false;
  if (c.flush(2600)) return false;  // inside throttle
  auto burst = c.flush(3500);
  if (!burst ||
      *burst != "2 new conference messages. Latest in "
                "Weekend Plans from Bob: Line 2")
    return false;
  lines.push_back(
      {106, "conf", "Alice", "alice", "No replay", false, 4000});
  if (c.ingestConferenceChat(lines, titles, muted, true))
    return false;
  if (c.flush(6000)) return false;
  if (c.ingestConferenceChat(lines, titles, muted)) return false;
  // Identity binding: same preserves, switch re-baselines.
  Announcer a;
  std::set<std::string> none;
  if (!a.open("conf", "Weekend Plans")) return false;
  a.ingest({{1, "conf", "Alice", "alice", "old", false, 0}},
           none, 0);
  if (!a.announcement().empty()) return false;
  if (!a.ingest({{2, "conf", "Alice", "alice", "hi", false, 0}},
                none, 1000))
    return false;
  if (a.liveRegion().objectName != kLiveRegionObjectName)
    return false;
  if (!a.open("conf") || a.switches() != 1) return false;
  if (!a.open("other") || !a.announcement().empty()) return false;
  a.ingest({{1, "other", "Bob", "bob", "scroll", false, 0}},
           none, 2000);
  return a.announcement().empty() && !a.open("  ");
}

}  // namespace linkpoint::openconference
