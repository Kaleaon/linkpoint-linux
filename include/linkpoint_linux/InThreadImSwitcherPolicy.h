/* InThreadImSwitcherPolicy.h -- mirror cycle 707
 * (Linux). Target: Android db400e9c..b7d4350c (2
 * commits, 3 files): 3c3e6094 LiveRegions test
 * ceiling (internal), b7d4350c "Show IM switcher
 * strip inside open threads" (mirror c703 Apple
 * G-698-1): strip previously list-only with
 * selected hard-coded false and activeIndex null;
 * now also inside an open IM/conference when more
 * than one entry exists, chips-look may hide the
 * list strip but never in-thread navigation, real
 * conferences-then-threads activeIndex keeps the
 * open entry inline past the 6-chip cap, chips
 * expose selected=open with Role.Tab. Apple
 * 0fe9bcfd..0eed4124: commerce Escape host +
 * SwiftFormat (Linux c701 Escape policy exists;
 * Qt host mount stays U-66). Linux had the c698
 * bounded partition and c706 open-thread announcer
 * but no in-thread visibility/active/selected
 * policy.
 *
 * Linux translation (Qt6 desktop, keyboard-first,
 * resizable multi-window, AT-SPI): the IM dock /
 * detached window renders the same switcher strip
 * above the open thread; chips are checkable
 * QToolButtons with tab semantics (selected state
 * exposed to AT-SPI, never colour alone), Tab
 * order inline chips then overflow trigger,
 * Left/Right move within the strip, routing /
 * overflow menu / close-thread / pending-TP accent
 * are the existing list behaviour unchanged.
 * Qt6/moc + base .so IM feed pending U-66 --
 * contract only, not claimed.
 *
 * D-C707-1 visibility gate (list vs in-thread),
 * D-C707-2 active index (conferences then threads),
 * D-C707-3 strip plan (selected tab chips, pending
 *           TP label, c698 partition, routing),
 * D-C707-4 consumer counters/teardown.
 * Defects not copied: none in the Android helpers;
 * blank ids never match (nil identity refused --
 * Android UUIDs cannot be blank, Linux strings
 * can, so blank is treated as absent, never as an
 * entry identity); a missing open conference does
 * NOT fall back to the open peer (Android
 * precedence kept verbatim).
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "linkpoint_linux/BoundedSwitcherOverflowPolicy.h"

namespace linkpoint::inthreadswitcher {

inline constexpr int kCycle = 707;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxInline =
    linkpoint::boundedswitcher::kMaxInline;  // 6
inline constexpr const char* kStripObjectName =
    "im_thread_switcher_strip";
inline constexpr const char* kStatusObjectName =
    "in_thread_im_switcher_status";
inline constexpr const char* kStatusKey =
    "shell.chat.in_thread_im_switcher_status";
inline constexpr const char* kPendingTpSuffix =
    " \xC2\xB7 TP";  // " · TP"

inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}

/* D-C707-1: Android imSwitcherStripVisible verbatim:
 * total>0 && (inThread ? total>1 : chipsLook). A
 * lone open thread hides the strip; the chips look
 * may hide the list strip, never in-thread
 * navigation. Negative totals are not entries. */
inline bool stripVisible(int totalEntries, bool inThread,
                         bool chipsLook) {
  return totalEntries > 0 &&
         (inThread ? totalEntries > 1 : chipsLook);
}

inline bool inThread(const std::string& openConferenceId,
                     const std::string& openPeerId) {
  return !trim(openConferenceId).empty() ||
         !trim(openPeerId).empty();
}

/* D-C707-2: Android imSwitcherActiveIndex verbatim
 * over string ids: conference first (missing
 * conference -> nullopt, no peer fallback), else
 * peer offset by conference count, else nullopt.
 * First duplicate wins (indexOf); blank open id is
 * absent and blank entries never match. */
inline std::optional<int> activeIndex(
    const std::vector<std::string>& conferenceIds,
    const std::vector<std::string>& threadPeerIds,
    const std::string& openConferenceId,
    const std::string& openPeerId) {
  auto find = [](const std::vector<std::string>& ids,
                 const std::string& want)
      -> std::optional<int> {
    std::string w = trim(want);
    if (w.empty()) return std::nullopt;
    for (size_t i = 0; i < ids.size(); ++i)
      if (trim(ids[i]) == w)
        return static_cast<int>(i);
    return std::nullopt;
  };
  if (!trim(openConferenceId).empty())
    return find(conferenceIds, openConferenceId);
  if (!trim(openPeerId).empty()) {
    auto i = find(threadPeerIds, openPeerId);
    if (!i) return std::nullopt;
    return *i + static_cast<int>(conferenceIds.size());
  }
  return std::nullopt;
}

enum class EntryKind { Conference = 0, Thread = 1 };
enum class ChipRole { Tab = 0 };

struct Entry {
  std::string id;
  std::string label;
  EntryKind kind = EntryKind::Thread;
  bool pendingTp = false;  // threads only (Android)
};

struct Chip {
  int index = -1;
  std::string id;
  std::string label;  // display label (TP suffix)
  EntryKind kind = EntryKind::Thread;
  bool selected = false;
  ChipRole role = ChipRole::Tab;
  bool accentPendingTp = false;
  bool inlineChip = true;
};

struct StripPlan {
  bool visible = false;
  bool inThread = false;
  std::optional<int> active;
  std::vector<Chip> inlineChips;
  std::vector<Chip> overflowChips;
  bool overflowTrigger = false;
  std::string objectName = kStripObjectName;
};

/* D-C707-3: build the strip plan. Entries are
 * conferences first, then threads (caller order
 * preserved within each kind is NOT assumed --
 * entries arrive already in combined order, the
 * Android sortedConferences+threads order).
 * Selected = the open entry only; pending-TP
 * suffix/accent only on thread chips; partition
 * via c698 keeps the active entry inline past
 * the cap. Hidden strip -> empty plan, active
 * still reported for diagnostics. */
inline StripPlan planStrip(
    const std::vector<Entry>& entries,
    const std::string& openConferenceId,
    const std::string& openPeerId, bool chipsLook) {
  StripPlan p;
  p.inThread = inThread(openConferenceId, openPeerId);
  std::vector<std::string> confIds, peerIds;
  for (const auto& e : entries)
    (e.kind == EntryKind::Conference ? confIds : peerIds)
        .push_back(e.id);
  // Active index is defined on the combined order;
  // entries are combined-order, so map the
  // conf/peer helper result only when kinds are
  // grouped (the contract). Ungrouped input still
  // selects by identity below.
  p.active = activeIndex(confIds, peerIds,
                         openConferenceId, openPeerId);
  p.visible = stripVisible(
      static_cast<int>(entries.size()), p.inThread,
      chipsLook);
  if (!p.visible) return p;
  auto part = linkpoint::boundedswitcher::
      partitionSwitcher(
          static_cast<int>(entries.size()), p.active,
          kMaxInline);
  auto makeChip = [&](int idx, bool inl) {
    const Entry& e = entries[static_cast<size_t>(idx)];
    Chip c;
    c.index = idx;
    c.id = e.id;
    c.kind = e.kind;
    bool tp = e.kind == EntryKind::Thread && e.pendingTp;
    c.label = tp ? e.label + kPendingTpSuffix : e.label;
    c.accentPendingTp = tp;
    c.selected =
        (!trim(openConferenceId).empty() &&
         e.kind == EntryKind::Conference &&
         trim(e.id) == trim(openConferenceId)) ||
        (trim(openConferenceId).empty() &&
         !trim(openPeerId).empty() &&
         e.kind == EntryKind::Thread &&
         trim(e.id) == trim(openPeerId));
    c.role = ChipRole::Tab;
    c.inlineChip = inl;
    return c;
  };
  for (int i : part.inlineIdx)
    p.inlineChips.push_back(makeChip(i, true));
  for (int i : part.overflowIdx)
    p.overflowChips.push_back(makeChip(i, false));
  p.overflowTrigger = !p.overflowChips.empty();
  return p;
}

struct Route {
  std::string openConferenceId;
  std::string openPeerId;
};

/* D-C707-3 routing: existing list behaviour --
 * choosing a conference clears the peer and vice
 * versa; blank id routes nowhere (nullopt), never
 * a guessed target. Re-choosing the open entry is
 * idempotent. */
inline std::optional<Route> routeFor(const Entry& e) {
  if (trim(e.id).empty()) return std::nullopt;
  if (e.kind == EntryKind::Conference)
    return Route{trim(e.id), ""};
  return Route{"", trim(e.id)};
}

/* D-C707-4: consumer -- one strip per IM dock /
 * detached window; counters only, teardown clears
 * the open identity so no stale selected chip
 * survives window close. */
class Consumer {
 public:
  StripPlan update(const std::vector<Entry>& entries,
                   const std::string& openConferenceId,
                   const std::string& openPeerId,
                   bool chipsLook) {
    openConferenceId_ = trim(openConferenceId);
    openPeerId_ = trim(openPeerId);
    StripPlan p = planStrip(entries, openConferenceId_,
                            openPeerId_, chipsLook);
    ++updates_;
    if (p.visible) ++shown_;
    if (p.visible && p.inThread) ++shownInThread_;
    if (p.overflowTrigger) ++overflowShown_;
    last_ = p;
    return p;
  }
  std::optional<Route> choose(const Entry& e) {
    auto r = routeFor(e);
    if (!r) { ++refusedRoutes_; return r; }
    openConferenceId_ = r->openConferenceId;
    openPeerId_ = r->openPeerId;
    ++routes_;
    return r;
  }
  const StripPlan& last() const { return last_; }
  std::string openConferenceId() const {
    return openConferenceId_;
  }
  std::string openPeerId() const { return openPeerId_; }
  int updates() const { return updates_; }
  int shown() const { return shown_; }
  int shownInThread() const { return shownInThread_; }
  int overflowShown() const { return overflowShown_; }
  int routes() const { return routes_; }
  int refusedRoutes() const { return refusedRoutes_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " updates=" + std::to_string(updates_) +
           " shown=" + std::to_string(shown_) +
           " in_thread=" +
           std::to_string(shownInThread_) +
           " routes=" + std::to_string(routes_);
  }
  void teardown() {
    openConferenceId_.clear();
    openPeerId_.clear();
    last_ = StripPlan{};
    updates_ = shown_ = shownInThread_ =
        overflowShown_ = routes_ = refusedRoutes_ = 0;
  }

 private:
  std::string openConferenceId_, openPeerId_;
  StripPlan last_;
  int updates_ = 0, shown_ = 0, shownInThread_ = 0;
  int overflowShown_ = 0, routes_ = 0;
  int refusedRoutes_ = 0;
};

inline bool inThreadSwitcherOk707() {
  // Android vectors verbatim.
  if (stripVisible(1, true, true)) return false;
  if (!stripVisible(2, true, false)) return false;
  if (!stripVisible(1, false, true)) return false;
  if (stripVisible(3, false, false)) return false;
  if (stripVisible(0, false, true)) return false;
  std::vector<std::string> conf{"a", "b"};
  std::vector<std::string> peers{"c", "d"};
  auto i1 = activeIndex(conf, peers, "", "d");
  auto i2 = activeIndex(conf, peers, "b", "");
  if (!i1 || *i1 != 3 || !i2 || *i2 != 1) return false;
  if (activeIndex(conf, peers, "", "")) return false;
  if (activeIndex(conf, peers, "zzz", "c"))
    return false;  // no peer fallback
  std::vector<Entry> entries;
  for (int i = 0; i < 8; ++i)
    entries.push_back({"p" + std::to_string(i),
                       "Peer" + std::to_string(i),
                       EntryKind::Thread, i == 7});
  StripPlan p = planStrip(entries, "", "p7", false);
  if (!p.visible || !p.inThread || !p.overflowTrigger)
    return false;
  bool activeInline = false, selectedSeen = false;
  for (const auto& c : p.inlineChips) {
    if (c.index == 7) activeInline = true;
    if (c.selected) selectedSeen = c.index == 7;
  }
  return activeInline && selectedSeen &&
         !routeFor(Entry{"", "x", EntryKind::Thread,
                         false});
}

}  // namespace linkpoint::inthreadswitcher
