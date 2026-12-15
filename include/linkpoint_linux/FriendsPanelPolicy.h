/* FriendsPanelPolicy.h — mirror cycle 639 (Linux).
 *
 * Queued parity after c638: FriendsNarrowPanelPolicy
 * landed the stacked-header / panel-width-scroll plan,
 * but nothing consumed it — the Linux shell had no
 * Friends panel widget or dock at all, while Android
 * (#853), iOS (ViewThatFits picker, c638) and macOS
 * (MacFriendsHeader638) all render one. This cycle is
 * the wiring remainder: the Qt-free single-owner state
 * the new Qt FriendsPanel (src/FriendsPanel.cpp)
 * renders, so every behaviour below is harness-proven
 * without Qt. Qt 6 / moc compile and the base linux
 * .so (U-66) remain pending — no Qt build is claimed.
 *
 * Linux translation (C++ + Qt 6 desktop parameters:
 * resizable dock, keyboard-first, XDG config): panel
 * width comes from the dock widget's own resize, never
 * the top-level window (D-C638-2); filter tabs are
 * real checkable buttons reachable by Tab/arrow keys
 * and AT-SPI, whole-labelled in scroll mode.
 *
 * Contract:
 *  D-C639-1  Single owner: self name, friend entries,
 *            filter and probe-pending live here only.
 *            Setters suppress equal values (return
 *            false, notify nothing) — the observable
 *            single-owner rule the other shells landed
 *            (mac @Observable batches, c630 Linux typed
 *            notice). Entries arrive pre-sorted from
 *            the c613 contacts merger; the panel never
 *            re-sorts, it only filters.
 *  D-C639-2  Filter is All / Online / Offline over the
 *            entries' online flag; visible rows keep
 *            merger order, counts are derived, and a
 *            filter change that changes nothing visible
 *            still records the selection (the tab the
 *            user picked is state, not a derived view).
 *  D-C639-3  Segmented scroll mode follows the c638
 *            plan for the CURRENT panel width; resize
 *            churn inside one mode is suppressed, only
 *            a scroll<->fill flip is a change. Unknown
 *            width (<=0, before first layout) fails
 *            safe to scroll per D-C638-2.
 *  D-C639-4  Session scope: resetSessionState() clears
 *            entries + self name, filter back to All,
 *            probe-pending true — a logout/account
 *            switch never shows the prior session's
 *            friends (c621 rule). Idempotent: resetting
 *            an already-reset panel changes nothing.
 *            Header actions (conference / own profile)
 *            are enabled only with a live session:
 *            probe answered AND a non-blank self name;
 *            the panel emits requests only, it performs
 *            no protocol verb.
 */
#pragma once

#include <string>
#include <vector>

#include "linkpoint_linux/FriendsNarrowPanelPolicy.h"

namespace linkpoint::friendspanel {

enum class FriendsFilter { All, Online, Offline };

struct FriendEntry {
  std::string id;
  std::string name;
  bool online = false;
  bool operator==(const FriendEntry& o) const {
    return id == o.id && name == o.name &&
           online == o.online;
  }
};

class FriendsPanelState {
 public:
  /* D-C639-1: equal-value suppression on every setter. */
  bool setSelfName(std::string name) {
    if (name == m_selfName) return false;
    m_selfName = std::move(name);
    return true;
  }
  bool setEntries(std::vector<FriendEntry> entries) {
    if (entries == m_entries) return false;
    m_entries = std::move(entries);
    return true;
  }
  bool setProbePending(bool pending) {
    if (pending == m_probePending) return false;
    m_probePending = pending;
    return true;
  }
  /* D-C639-2: selection is state even if the visible
   * set happens not to change. */
  bool setFilter(FriendsFilter filter) {
    if (filter == m_filter) return false;
    m_filter = filter;
    return true;
  }
  /* D-C639-3: true only on a scroll<->fill flip. */
  bool setPanelWidth(int panelWidth) {
    friendsnarrow::SegmentedPlan plan =
        friendsnarrow::planSegmented(
            false, friendsnarrow::SegStyle::Fill, false,
            panelWidth);
    if (plan.scroll == m_plan.scroll &&
        m_widthKnown == (panelWidth > 0))
      return false;
    bool flipped = plan.scroll != m_plan.scroll;
    m_plan = plan;
    m_widthKnown = panelWidth > 0;
    return flipped;
  }
  /* D-C639-4: idempotent session reset. */
  bool resetSessionState() {
    bool changed = !m_entries.empty() ||
                   !m_selfName.empty() ||
                   m_filter != FriendsFilter::All ||
                   !m_probePending;
    m_entries.clear();
    m_selfName.clear();
    m_filter = FriendsFilter::All;
    m_probePending = true;
    return changed;
  }

  const std::string& selfName() const { return m_selfName; }
  FriendsFilter filter() const { return m_filter; }
  bool probePending() const { return m_probePending; }
  const friendsnarrow::SegmentedPlan& segmentedPlan()
      const {
    return m_plan;
  }
  /* Header text source: own name, else the localized
   * title key (D-C638-1, never hardcoded English). */
  std::string headerNameKey() const {
    return friendsnarrow::friendsHeaderNameKey(m_selfName);
  }
  bool actionsEnabled() const {
    return !m_probePending &&
           headerNameKey() !=
               friendsnarrow::kFriendsTitleKey;
  }
  std::vector<FriendEntry> visibleEntries() const {
    std::vector<FriendEntry> out;
    for (const auto& e : m_entries) {
      if (m_filter == FriendsFilter::Online && !e.online)
        continue;
      if (m_filter == FriendsFilter::Offline && e.online)
        continue;
      out.push_back(e);
    }
    return out;
  }
  int totalCount() const {
    return static_cast<int>(m_entries.size());
  }
  int onlineCount() const {
    int n = 0;
    for (const auto& e : m_entries)
      if (e.online) ++n;
    return n;
  }
  int visibleCount() const {
    return static_cast<int>(visibleEntries().size());
  }

 private:
  std::string m_selfName;
  std::vector<FriendEntry> m_entries;
  FriendsFilter m_filter = FriendsFilter::All;
  bool m_probePending = true;
  bool m_widthKnown = false;
  /* Unknown width at construction: fail safe to scroll. */
  friendsnarrow::SegmentedPlan m_plan =
      friendsnarrow::planSegmented(
          false, friendsnarrow::SegStyle::Fill, false, 0);
};

inline bool friendsPanelOk639() {
  FriendsPanelState s;
  if (!s.probePending() || s.actionsEnabled()) return false;
  if (!s.segmentedPlan().scroll) return false;  // unknown
  if (s.headerNameKey() != friendsnarrow::kFriendsTitleKey)
    return false;
  if (!s.setSelfName("Ada Resident")) return false;
  if (s.setSelfName("Ada Resident")) return false;
  if (!s.setEntries({{"a", "Bo", true},
                     {"b", "Cy", false},
                     {"c", "Di", true}}))
    return false;
  if (s.visibleCount() != 3 || s.onlineCount() != 2)
    return false;
  if (!s.setFilter(FriendsFilter::Online)) return false;
  if (s.visibleCount() != 2) return false;
  if (s.visibleEntries()[0].id != "a" ||
      s.visibleEntries()[1].id != "c")
    return false;  // merger order preserved
  if (!s.setProbePending(false) || !s.actionsEnabled())
    return false;
  if (s.setPanelWidth(300)) return false;  // already scroll
  if (!s.setPanelWidth(800)) return false;  // flip to fill
  if (s.setPanelWidth(900)) return false;  // churn suppressed
  if (!s.setPanelWidth(359)) return false;  // flip to scroll
  if (!s.resetSessionState()) return false;
  if (s.resetSessionState()) return false;  // idempotent
  return s.totalCount() == 0 &&
         s.filter() == FriendsFilter::All &&
         s.probePending() && !s.actionsEnabled();
}

}  // namespace linkpoint::friendspanel
