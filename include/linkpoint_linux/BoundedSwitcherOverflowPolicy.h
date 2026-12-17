/* BoundedSwitcherOverflowPolicy.h -- mirror cycle 698 (Linux).
 * Target: Android PR #1563 (merge 7c463ad8) "Fix post-PR-#1272
 * ThemedFlowActionRow overflow/scroll regressions and migrate
 * new horizontalScroll strips": dynamic switcher strips (IM,
 * group, post-disconnect IM/group, chat-log channels) cap at
 * 6 inline chips with the excess routed to an overflow menu
 * (active/selected always pinned inline), estate-access /
 * cockpit-tab / camera-trackpad strips migrate from
 * horizontalScroll to ThemedFlowActionRow wrap, and AreaSearch
 * becomes one LazyColumn scrolling search + filter chips +
 * results together. Linux had only the c498 flow-wrap policy
 * -- no bounded-switcher partition, so a long strip could
 * overflow/clip or push content off a resizable window.
 *
 * Linux translation (Qt6 desktop, mouse+keyboard, resizable
 * multi-window): inline chips are checkable QToolButtons in a
 * flow QLayout (c498), overflow is a QMenu behind a "More
 * ... (n)" QToolButton (objectName = Android testTag), Tab
 * order = inline order then overflow trigger, Left/Right
 * move within the strip, Esc closes the menu and returns
 * focus to the trigger; labels elide via
 * QFontMetrics::elidedText only with the full text kept in
 * toolTip + accessibleName (AT-SPI). Qt6/moc mount + base
 * .so feed pending U-66 -- contract only, not claimed.
 *
 * D-C698-1 switcher partition (cap 6, active pinned),
 * D-C698-2 chat-log channel partition (All + selected pinned),
 * D-C698-3 overflow trigger / surface catalogue / labels,
 * D-C698-4 flow-migration guardrail + single-scroll panel +
 *          elide plan + consumer counters.
 * Defects not copied: maxInline<=0 disables the cap entirely
 * on Android (kept verbatim -- it is the partition contract,
 * callers pass the pinned 6); the pinned active replaces the
 * LAST inline slot positionally, so inline order is not
 * sorted (kept verbatim, Android test vector pins it);
 * hardcoded English "More conversations (n)" was localized
 * by this PR -- Linux uses catalogue keys from the start.
 */
#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::boundedswitcher {

inline constexpr int kCycle = 698;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxInline = 6;  // IM_THREAD_SWITCHER_MAX_INLINE
inline constexpr int kChatLogMaxInline = 6;  // CHAT_LOG_CHANNELS_MAX_INLINE
inline constexpr const char* kDockObjectName = "chat_switcher_dock";
inline constexpr const char* kStatusKey =
    "shell.chat.switcher_overflow_status";
inline constexpr const char* kBlankLabelFallback = "\xE2\x80\x94";  // em dash

struct Partition {
  std::vector<int> inlineIdx;
  std::vector<int> overflowIdx;
  bool operator==(const Partition& o) const {
    return inlineIdx == o.inlineIdx && overflowIdx == o.overflowIdx;
  }
};

/* D-C698-1: Android partitionImSwitcherIndices verbatim.
 * total<=0 -> empty; maxInline<=0 or total<=maxInline -> all
 * inline; else first maxInline inline, an active index in
 * [maxInline,total) replaces the last inline slot; overflow
 * is the remainder in original order. Used by IM switcher
 * (pre-existing), group switcher and both post-disconnect
 * strips (new in PR #1563). */
inline Partition partitionSwitcher(int totalCount,
                                   std::optional<int> activeIndex,
                                   int maxInline = kMaxInline) {
  if (totalCount <= 0) return {};
  std::vector<int> all;
  for (int i = 0; i < totalCount; ++i) all.push_back(i);
  if (maxInline <= 0 || totalCount <= maxInline)
    return {all, {}};
  std::vector<int> inl(all.begin(), all.begin() + maxInline);
  if (activeIndex && *activeIndex >= maxInline &&
      *activeIndex < totalCount)
    inl[maxInline - 1] = *activeIndex;
  Partition p;
  p.inlineIdx = inl;
  for (int i : all)
    if (std::find(inl.begin(), inl.end(), i) == inl.end())
      p.overflowIdx.push_back(i);
  return p;
}

/* D-C698-2: Android partitionChatLogChannelIndices verbatim.
 * Channels are (key,label) pairs; the "all" channel and the
 * selected channel are both pinned inline when present: each
 * pinned index missing from the first-maxInline window
 * replaces the last inline slot that is not itself pinned.
 * Android CHANNEL_ALL key is passed in (base-owned string,
 * never invented here). */
inline Partition partitionChannels(
    const std::vector<std::pair<std::string, std::string>>& channels,
    const std::string& allChannelKey,
    const std::string& selectedChannel,
    int maxInline = kChatLogMaxInline) {
  const int total = static_cast<int>(channels.size());
  if (total <= 0) return {};
  std::vector<int> all;
  for (int i = 0; i < total; ++i) all.push_back(i);
  if (maxInline <= 0 || total <= maxInline) return {all, {}};
  auto findKey = [&](const std::string& key) -> std::optional<int> {
    for (int i = 0; i < total; ++i)
      if (channels[i].first == key) return i;
    return std::nullopt;
  };
  std::vector<int> pinned;
  if (auto a = findKey(allChannelKey)) pinned.push_back(*a);
  if (auto s = findKey(selectedChannel))
    if (pinned.empty() || pinned[0] != *s) pinned.push_back(*s);
  std::vector<int> inl(all.begin(), all.begin() + maxInline);
  for (int pin : pinned) {
    if (std::find(inl.begin(), inl.end(), pin) != inl.end())
      continue;
    for (int pos = static_cast<int>(inl.size()) - 1; pos >= 0;
         --pos) {
      if (std::find(pinned.begin(), pinned.end(), inl[pos]) ==
          pinned.end()) {
        inl[pos] = pin;
        break;
      }
    }
  }
  Partition p;
  p.inlineIdx = inl;
  for (int i : all)
    if (std::find(inl.begin(), inl.end(), i) == inl.end())
      p.overflowIdx.push_back(i);
  return p;
}

/* D-C698-3: surfaces + overflow trigger plan. objectName =
 * Android testTag; moreKey = Android string resource name
 * (localized "More ... (%1$d)", count always in the label).
 * Trigger exists only when overflow is non-empty; selecting
 * an overflow entry makes it active, so the next partition
 * pins it inline and marks it selected (post-disconnect
 * test vector). Blank names fall back to the em dash in
 * both chip and overflow entry; icon/badge state (active
 * group session) is preserved into the overflow entry. */
enum class Surface : int {
  ImSwitcher = 0, GroupSwitcher, PostDisconnectIm,
  PostDisconnectGroup, ChatLogChannels
};
inline constexpr int kSurfaceCount = 5;
struct SurfaceInfo {
  const char* stripObjectName;
  const char* triggerObjectName;
  const char* menuObjectName;
  const char* moreKey;
};
inline SurfaceInfo surfaceInfo(Surface s) {
  switch (s) {
    case Surface::ImSwitcher:
      return {"im_thread_switcher_strip",
              "im_thread_switcher_overflow_button",
              "im_thread_switcher_overflow_menu",
              "chat_im_switcher_more_cd"};
    case Surface::GroupSwitcher:
      return {"group_thread_switcher_strip",
              "group_thread_switcher_overflow_button",
              "group_thread_switcher_overflow_menu",
              "chat_group_switcher_more_cd"};
    case Surface::PostDisconnectIm:
      return {"post_disconnect_chat_im_threads",
              "post_disconnect_chat_im_threads_overflow_button",
              "post_disconnect_chat_im_threads_overflow_menu",
              "login_disconnect_chat_im_threads_more_cd"};
    case Surface::PostDisconnectGroup:
      return {"post_disconnect_chat_group_threads",
              "post_disconnect_chat_group_threads_overflow_button",
              "post_disconnect_chat_group_threads_overflow_menu",
              "login_disconnect_chat_group_threads_more_cd"};
    case Surface::ChatLogChannels:
      return {"chat_logs_channels_strip",
              "chat_logs_channels_overflow_button",
              "chat_logs_channels_overflow_menu",
              "chat_logs_channels_more_cd"};
  }
  return {"", "", "", ""};
}

struct TriggerPlan {
  bool showTrigger = false;
  int overflowCount = 0;
  std::string accessibleLabel;  // localized template + count
};
inline TriggerPlan planTrigger(const Partition& p,
                               const std::string& localizedMore) {
  TriggerPlan t;
  t.overflowCount = static_cast<int>(p.overflowIdx.size());
  t.showTrigger = t.overflowCount > 0;
  if (t.showTrigger)
    t.accessibleLabel =
        localizedMore + " (" + std::to_string(t.overflowCount) + ")";
  return t;
}

inline std::string displayLabel(const std::string& name) {
  bool blank = true;
  for (char c : name)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      blank = false;
  return blank ? std::string(kBlankLabelFallback) : name;
}

struct Entry {
  std::string id;
  std::string name;
  bool activeSession = false;  // icon/badge state
};
struct EntryPlan {
  std::vector<int> inlineIdx;
  std::vector<int> overflowIdx;
  std::vector<std::string> inlineLabels;
  std::vector<std::string> overflowLabels;
  std::vector<bool> inlineSelected;
  std::vector<bool> overflowActiveSession;
  TriggerPlan trigger;
};
/* Project entries through D-C698-1 for one surface: labels
 * preserved (blank -> em dash), selected == active entry,
 * overflow entries keep their active-session flag. */
inline EntryPlan planEntries(const std::vector<Entry>& entries,
                             std::optional<int> activeIndex,
                             const std::string& localizedMore,
                             int maxInline = kMaxInline) {
  Partition p = partitionSwitcher(
      static_cast<int>(entries.size()), activeIndex, maxInline);
  EntryPlan e;
  e.inlineIdx = p.inlineIdx;
  e.overflowIdx = p.overflowIdx;
  for (int i : p.inlineIdx) {
    e.inlineLabels.push_back(displayLabel(entries[i].name));
    e.inlineSelected.push_back(activeIndex && *activeIndex == i);
  }
  for (int i : p.overflowIdx) {
    e.overflowLabels.push_back(displayLabel(entries[i].name));
    e.overflowActiveSession.push_back(entries[i].activeSession);
  }
  e.trigger = planTrigger(p, localizedMore);
  return e;
}

/* D-C698-4: flow-migration guardrail. Chip/button strips
 * wrap (ThemedFlowActionRow / Qt flow QLayout) and never
 * horizontal-scroll; only the 11 documented non-chip sites
 * on Android may keep horizontalScroll (allowlist guard in
 * ReflowAndOverflowUiTest). Migrated in PR #1563: estate
 * access list kinds (h-spacing 8), cockpit tab strip
 * (6/6, padding 8x6), camera trackpad actions (defaults).
 * AreaSearch: ONE vertical scroll region contains search
 * field + filter chips + results (scroll together, no
 * nested horizontal scroll, ensureVisible for a target row
 * at 320 wide / 200% font scale). */
enum class StripKind : int {
  ChipStrip = 0, ButtonStrip, SwitcherStrip, NonChipCarousel
};
enum class StripMode : int {
  WrapFlow = 0, BoundedOverflow, AllowlistedHScroll
};
inline StripMode classifyStrip(StripKind k) {
  switch (k) {
    case StripKind::SwitcherStrip: return StripMode::BoundedOverflow;
    case StripKind::NonChipCarousel:
      return StripMode::AllowlistedHScroll;
    default: return StripMode::WrapFlow;
  }
}
inline constexpr int kAllowlistedHScrollSites = 11;
struct MigratedStrip {
  const char* name;
  int hSpacing;
  int vSpacing;
  int padH;
  int padV;
};
inline const std::vector<MigratedStrip>& migratedStrips() {
  static const std::vector<MigratedStrip> v = {
      {"estate_access_list_kinds", 8, 6, 0, 0},
      {"touch_cockpit_tab_strip", 6, 6, 8, 6},
      {"camera_trackpad_actions", 8, 6, 0, 0},
  };
  return v;
}
struct SingleScrollPlan {
  bool oneVerticalScroll = true;
  bool horizontalScroll = false;
  bool nestedScroll = false;
  bool filtersScrollWithResults = true;
  bool ensureVisibleTarget = true;
};
inline SingleScrollPlan areaSearchScrollPlan() { return {}; }

/* Elide plan (Qt parameters): a chip label may elide only
 * when it exceeds its bounded width, and the full label is
 * always preserved in toolTip + accessibleName -- elision
 * never loses the name, and the strip itself never clips:
 * excess entries go to overflow, excess width wraps. */
struct ElidePlan {
  bool elide = false;
  std::string accessibleName;
  std::string toolTip;
};
inline ElidePlan planElide(const std::string& label, int labelWidth,
                           int boundWidth) {
  ElidePlan e;
  e.elide = boundWidth > 0 && labelWidth > boundWidth;
  e.accessibleName = label;
  e.toolTip = e.elide ? label : std::string();
  return e;
}

/* Consumer: partitions per surface, counters, teardown. */
class Consumer {
 public:
  EntryPlan feed(Surface s, const std::vector<Entry>& entries,
                 std::optional<int> activeIndex,
                 const std::string& localizedMore) {
    EntryPlan e = planEntries(entries, activeIndex, localizedMore);
    feeds_++;
    if (e.trigger.showTrigger) overflowShown_++;
    if (activeIndex &&
        std::find(e.inlineIdx.begin(), e.inlineIdx.end(),
                  *activeIndex) != e.inlineIdx.end())
      activeInline_++;
    lastSurface_ = s;
    return e;
  }
  int feeds() const { return feeds_; }
  int overflowShown() const { return overflowShown_; }
  int activeInline() const { return activeInline_; }
  std::string status() const {
    return std::string(kStatusKey) + ": feeds=" +
           std::to_string(feeds_) + " overflow=" +
           std::to_string(overflowShown_);
  }
  void teardown() { feeds_ = overflowShown_ = activeInline_ = 0; }

 private:
  int feeds_ = 0, overflowShown_ = 0, activeInline_ = 0;
  Surface lastSurface_ = Surface::ImSwitcher;
};

inline bool boundedSwitcherOk698() {
  // Android vectors: 8 groups, none active -> 6 inline + 2 over.
  Partition p = partitionSwitcher(8, std::nullopt);
  if (p.inlineIdx.size() != 6 || p.overflowIdx !=
          std::vector<int>({6, 7}))
    return false;
  // Active beyond cap pinned inline, replacing last slot.
  Partition q = partitionSwitcher(9, 7);
  if (q.inlineIdx != std::vector<int>({0, 1, 2, 3, 4, 7}) ||
      q.overflowIdx != std::vector<int>({5, 6, 8}))
    return false;
  // Chat-log: All + selected both pinned beyond cap.
  std::vector<std::pair<std::string, std::string>> ch = {
      {"local", "Local"}, {"im:1", "Alice"}, {"im:2", "Bob"},
      {"im:3", "Carol"}, {"im:4", "Dave"}, {"im:5", "Eve"},
      {"im:6", "Frank"}, {"im:7", "Grace"}, {"all", "All"}};
  Partition c = partitionChannels(ch, "all", "im:7");
  return c.inlineIdx.size() == 6 &&
         std::find(c.inlineIdx.begin(), c.inlineIdx.end(), 8) !=
             c.inlineIdx.end() &&
         std::find(c.inlineIdx.begin(), c.inlineIdx.end(), 7) !=
             c.inlineIdx.end() &&
         c.overflowIdx == std::vector<int>({4, 5, 6});
}

}  // namespace linkpoint::boundedswitcher
