/* OpenThreadImAnnouncerPolicy.h -- mirror cycle 706
 * (Linux). Target: Android b3fb4308..db400e9c (3
 * commits, 4 files): 8e98a81c RLVa share confirm
 * re-check (Linux c705 already), 19db4ed9 Spotless,
 * db400e9c "Announce incoming IMs in the open thread
 * to TalkBack" -- identity-bound ChatAnnouncement-
 * Coalescer remember(id), imSessionId bucket,
 * immediate flush else pending-version timer,
 * 1dp polite live region im_chat_live_region,
 * conference threads not wired. Apple 2ffeeeb0..
 * a0d7bff4: world drop verb host (c705 already),
 * SwiftFormat, Pencil hover reticle host (c702
 * policy; Qt tablet mount stays U-66). Linux had
 * the c497 coalescer and c695 announcer lifecycle
 * but no identity-bound open-thread host.
 *
 * Linux translation (Qt6 desktop, keyboard-first,
 * resizable multi-window, AT-SPI): the IM dock /
 * detached IM window owns one announcer bound to
 * the open partner id; switching partner or closing
 * replaces the coalescer (pending burst dropped,
 * scrollback re-baselined silently), re-opening the
 * same partner preserves the pending burst. The
 * live region is a hidden 1px polite status widget
 * (objectName im_chat_live_region) present only
 * while an announcement is non-blank; it never
 * takes keyboard focus. Qt6/moc + base .so IM feed
 * pending U-66 -- contract only, not claimed.
 *
 * D-C706-1 identity binding + switch/close replace,
 * D-C706-2 session bucket + muted set routing,
 * D-C706-3 ingest/flush/timer + live-region plan,
 * D-C706-4 consumer counters/teardown.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "linkpoint_linux/LiveRegionsPanelFocus.h"

namespace linkpoint::openthreadim {

inline constexpr int kCycle = 706;
inline constexpr int kDecisions = 4;
inline constexpr const char* kLiveRegionObjectName =
    "im_chat_live_region";
inline constexpr const char* kStatusObjectName =
    "open_thread_im_announcer_status";
inline constexpr const char* kStatusKey =
    "shell.chat.open_thread_im_announcer_status";
inline constexpr int kLiveRegionPx = 1;

using Entry = linkpoint::liveregions::Entry;
using Politeness = linkpoint::liveregions::Politeness;

inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}

/* D-C706-2: session bucket key for the (me, partner)
 * pair -- opaque, order-fixed as supplied (Android
 * Messages.imSessionId(me, partner)); blank on
 * either side means no bucket and no lines. Lines
 * are read only from this bucket; other sessions'
 * lines never reach the announcer. Conference
 * threads are a distinct type and are not wired
 * (Android parity): a conference open is refused
 * here, never silently treated as a 1:1 IM. */
inline std::string sessionKey(const std::string& me,
                              const std::string& partner) {
  if (trim(me).empty() || trim(partner).empty())
    return "";
  return "im:" + trim(me) + ":" + trim(partner);
}

enum class ThreadKind { DirectIm, Conference };

/* D-C706-1/3: one announcer per open thread. open()
 * with the same partner preserves coalescer state
 * (pending burst survives a re-render/re-open);
 * a different partner, or close(), replaces it --
 * pending burst dropped (counted), announcement
 * cleared, next snapshot is silent scrollback
 * baseline. ingest() mirrors Android: ingest the
 * open bucket with the muted set applied, flush
 * immediately when the throttle allows, otherwise
 * bump pendingVersion and arm the timer for
 * remainingDelayMs; onTimer() force-flushes. */
class Announcer {
 public:
  bool open(const std::string& me,
            const std::string& partner,
            ThreadKind kind = ThreadKind::DirectIm) {
    if (kind == ThreadKind::Conference) {
      ++conferenceRefused_;
      return false;
    }
    std::string key = sessionKey(me, partner);
    if (key.empty()) return false;
    if (open_ && key == key_) return true;  // preserve
    replace();
    open_ = true;
    key_ = key;
    partner_ = trim(partner);
    ++switches_;
    return true;
  }
  void close() {
    if (!open_) return;
    replace();
    open_ = false;
    key_.clear();
    partner_.clear();
  }
  bool isOpen() const { return open_; }
  const std::string& partner() const { return partner_; }
  const std::string& key() const { return key_; }
  const std::string& announcement() const {
    return announcement_;
  }
  int pendingVersion() const { return pendingVersion_; }
  bool hasPending() const {
    return coalescer_.hasPending();
  }
  int64_t remainingDelayMs(int64_t nowMs) const {
    return coalescer_.remainingDelayMs(nowMs);
  }
  int switches() const { return switches_; }
  int announced() const { return announced_; }
  int droppedPending() const { return droppedPending_; }
  int conferenceRefused() const {
    return conferenceRefused_;
  }

  /* Lines for the open bucket only; caller passes
   * the bucket selected by key(). Muted senders are
   * filtered here (Android mutedIds), on top of the
   * coalescer's outgoing/blank filtering. Returns
   * true when a new announcement was published. */
  bool ingest(const std::vector<Entry>& lines,
              const std::set<std::string>& mutedIds,
              int64_t nowMs) {
    if (!open_) return false;
    std::vector<Entry> routed = lines;
    for (auto& e : routed)
      if (mutedIds.count(e.sender)) e.muted = true;
    if (!coalescer_.ingest(routed)) return false;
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

  /* D-C706-3 live-region plan: widget exists only
   * while the announcement is non-blank, polite,
   * hidden 1px, never focusable / no focus theft. */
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
    if (trim(announcement_).empty()) return p;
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
        conferenceRefused_ = pendingVersion_ = 0;
    announcement_.clear();
  }

 private:
  void replace() {
    if (coalescer_.hasPending()) ++droppedPending_;
    coalescer_ = linkpoint::liveregions::Coalescer();
    announcement_.clear();
    pendingVersion_ = 0;
  }
  void publish(const std::string& text) {
    announcement_ = text;
    ++announced_;
  }
  bool open_ = false;
  std::string key_, partner_, announcement_;
  linkpoint::liveregions::Coalescer coalescer_;
  int pendingVersion_ = 0;
  int switches_ = 0, announced_ = 0;
  int droppedPending_ = 0, conferenceRefused_ = 0;
};

/* D-C706-4: consumer -- dock + detached window
 * share one announcer per session; teardown closes
 * first so no timer outlives the window. */
class Consumer {
 public:
  Announcer& announcer() { return announcer_; }
  std::string status() const {
    return announcer_.status();
  }
  void teardown() { announcer_.teardown(); }

 private:
  Announcer announcer_;
};

inline bool openThreadImOk706() {
  Announcer a;
  if (!a.open("me", "alice")) return false;
  std::set<std::string> none;
  a.ingest({{1, "", "Alice", "old", false, false, false, ""}},
           none, 0);  // baseline, silent
  if (!a.announcement().empty()) return false;
  if (!a.ingest({{2, "", "Alice", "hi", false, false,
                  false, ""}},
                none, 1000))
    return false;
  if (a.liveRegion().objectName != kLiveRegionObjectName)
    return false;
  // Same partner preserves; switch drops + re-baselines.
  if (!a.open("me", "alice") || a.switches() != 1)
    return false;
  if (!a.open("me", "bob") || !a.announcement().empty())
    return false;
  a.ingest({{1, "", "Bob", "scroll", false, false, false,
             ""}},
           none, 2000);
  return a.announcement().empty() &&
         sessionKey("", "bob").empty() &&
         !a.open("me", "conf", ThreadKind::Conference);
}

}  // namespace linkpoint::openthreadim
