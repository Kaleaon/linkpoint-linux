/* FriendsNarrowPanelPolicy.h — mirror cycle 638 (Linux).
 *
 * Origin: Android 8003e9d5..22137145, two commits (2 files,
 * +145/-132 net, read exact via the PAT compare):
 *  - c2e53bad "fix(friends): stack own-name header, scroll
 *    tabs on narrow panels (#853)": Vince on 2.0.490 — the
 *    Friends header row starved the weighted own-name Text
 *    to ~1 character beside the CONFERENCE / My Profile
 *    actions, wrapping the name one letter per line and
 *    pushing the list halfway down. Fix: name gets the full
 *    panel width on its own line (single line, ellipsis,
 *    testTag friends_self_name_header), actions flow
 *    underneath via ThemedFlowActionRow (h/v spacing 8),
 *    header padding 12x8, column spacing 8 — matching
 *    RadarScreen. ThemedSegmentedSubViewBar now scrolls on
 *    PANEL width (BoxWithConstraints maxWidth < 360dp) in
 *    addition to scrollable / PIVOT / adaptive-window, so
 *    filter tabs beside the nav rail keep whole labels
 *    instead of ellipsizing ("ALL FRI..."). Scroll mode
 *    items: min 64x48, unweighted, selected/focused item
 *    brought into view; non-scroll items equal-weight.
 *  - 22137145 "test(friends): drop source-scraping
 *    regression test (#853)": the source-scan guardrail
 *    caps substring checks; the layout fix stands without
 *    source-scraping assertions. Linux follows suit: the
 *    checks for this cycle are behavioural policy checks,
 *    not source-text scans of the origin.
 * Apple c0c125db..731aaa60 (s1338) is Appetize compile
 * fixes only (DockedAreaSearchPanelHost body split,
 * SocialChatStore.sendChatLine ungated, macOS returns
 * .notConnected until wiring lands) — explicitly nothing
 * to mirror; no Linux chat behaviour is faked from it.
 *
 * Linux translation (C++ + Qt 6, Filament on Vulkan, over
 * the base linuxX64/linuxArm64 .so C ABI — never a copy of
 * the Android parameters): a docked Qt panel beside a nav
 * rail is exactly the narrow-panel case on desktop too —
 * window width says nothing about panel width. Before
 * this cycle resolveSeg (LookPrimitives) scrolled only on
 * scrollable/PIVOT and no friends-header plan existed, so
 * a narrow docked Friends panel would equal-weight its
 * filter tabs into ellipsized labels and could starve the
 * own-name label beside its actions the same way.
 *
 * Contract:
 *  D-C638-1  Friends header is STACKED unconditionally
 *            (not a narrow-only variant): own-name label
 *            takes the full panel width on its own line,
 *            single line, elide-right; actions flow
 *            underneath in a flow layout (h/v spacing 8
 *            logical px, header padding 12x8, row spacing
 *            8). The name is never a weighted sibling of
 *            the actions — that weighting is the #853
 *            defect. Blank own name falls back to the
 *            localized friends title KEY (origin defect
 *            not copied: Android hardcodes "Friends").
 *            objectName friends_self_name_header.
 *  D-C638-2  Segmented scroll is decided by PANEL width,
 *            never window width: scroll iff explicitly
 *            scrollable, PIVOT style, adaptive-compact,
 *            or panelWidth < 360 logical px (359 scrolls,
 *            360 does not scroll on width alone). An
 *            unknown/non-positive panel width fails safe
 *            TO scroll (whole labels reachable by
 *            scrolling beat ellipsized ones); the Qt
 *            shell measures the panel widget, not the
 *            top-level window.
 *  D-C638-3  Scroll mode keeps labels WHOLE: items are
 *            unweighted with min 64x48, no elision, and
 *            the selected (and keyboard-focused) item is
 *            scrolled into view — mouse wheel, keyboard
 *            and AT-SPI focus all reach every tab.
 *            Non-scroll mode equal-weights items (min
 *            height 48, no min width) exactly as before.
 *  D-C638-4  A plan that reintroduces the defect class
 *            is refused by name: side-by-side weighted
 *            name, multi-line name wrap, actions inline
 *            starving the name, window-width scroll
 *            decision, ellipsized labels in scroll mode,
 *            or weighted items in scroll mode. Qt 6 / moc
 *            compile and the base linux .so (U-66) remain
 *            pending — this is the Qt-free policy the
 *            docked Friends panel and segmented bar
 *            consume; no Qt build is claimed.
 */
#pragma once

#include <string>
#include <string_view>

namespace linkpoint::friendsnarrow {

inline constexpr int kNarrowPanelWidth = 360;  // scroll if <
inline constexpr int kHeaderPadH = 12, kHeaderPadV = 8;
inline constexpr int kHeaderRowSpacing = 8;
inline constexpr int kActionFlowHSpacing = 8;
inline constexpr int kActionFlowVSpacing = 8;
inline constexpr int kScrollItemMinW = 64;
inline constexpr int kItemMinH = 48;
inline constexpr const char* kSelfNameObjectName =
    "friends_self_name_header";
inline constexpr const char* kFriendsTitleKey =
    "people.friends.title";

enum class SegStyle { Fill, Pivot, Text };

/* D-C638-2: panel width, never window width. */
inline bool segmentedShouldScroll(bool scrollable,
                                  SegStyle style,
                                  bool adaptiveCompact,
                                  int panelWidth) {
  if (scrollable || style == SegStyle::Pivot ||
      adaptiveCompact)
    return true;
  if (panelWidth <= 0) return true;  // unknown: fail safe
  return panelWidth < kNarrowPanelWidth;
}

struct SegmentedPlan {
  bool scroll = false;
  bool itemsWeighted = true;
  int itemMinW = 0;
  int itemMinH = kItemMinH;
  bool labelsWhole = false;       // no elision in scroll
  bool bringSelectedIntoView = false;
  bool bringFocusedIntoView = false;
};

inline SegmentedPlan planSegmented(bool scrollable,
                                   SegStyle style,
                                   bool adaptiveCompact,
                                   int panelWidth) {
  SegmentedPlan p;
  p.scroll = segmentedShouldScroll(scrollable, style,
                                   adaptiveCompact,
                                   panelWidth);
  p.itemsWeighted = !p.scroll;
  p.itemMinW = p.scroll ? kScrollItemMinW : 0;
  p.itemMinH = kItemMinH;
  p.labelsWhole = p.scroll;
  p.bringSelectedIntoView = p.scroll;
  p.bringFocusedIntoView = p.scroll;
  return p;
}

struct FriendsHeaderPlan {
  bool stacked = true;            // name line, actions below
  bool nameFullPanelWidth = true;
  bool nameWeightedSibling = false;
  int nameMaxLines = 1;
  bool nameElideRight = true;
  bool actionsFlowUnderneath = true;
  int padH = kHeaderPadH, padV = kHeaderPadV;
  int rowSpacing = kHeaderRowSpacing;
  int flowHSpacing = kActionFlowHSpacing;
  int flowVSpacing = kActionFlowVSpacing;
  const char* objectName = kSelfNameObjectName;
};

inline constexpr FriendsHeaderPlan kFriendsHeaderPlan{};

/* Blank/whitespace own name -> localized title key, never
 * a hardcoded English string (D-C638-1). */
inline std::string friendsHeaderNameKey(
    std::string_view selfName) {
  for (char c : selfName)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return std::string(selfName);
  return kFriendsTitleKey;
}

enum class NarrowVerdict {
  Ok,
  NameWeightedSibling,
  NameMultiLineWrap,
  ActionsInlineStarvingName,
  WindowWidthDecision,
  LabelsEllipsizedInScroll,
  ItemsWeightedInScroll,
};

struct NarrowPanelPlan {
  FriendsHeaderPlan header{};
  SegmentedPlan segmented{};
  bool scrollDecidedByWindowWidth = false;
};

/* Ordered verdict (D-C638-4): header defects first, then
 * the scroll-decision and scroll-mode defects. */
inline NarrowVerdict validateNarrowPanelPlan(
    const NarrowPanelPlan& p) {
  if (p.header.nameWeightedSibling || !p.header.stacked ||
      !p.header.nameFullPanelWidth)
    return NarrowVerdict::NameWeightedSibling;
  if (p.header.nameMaxLines != 1 || !p.header.nameElideRight)
    return NarrowVerdict::NameMultiLineWrap;
  if (!p.header.actionsFlowUnderneath)
    return NarrowVerdict::ActionsInlineStarvingName;
  if (p.scrollDecidedByWindowWidth)
    return NarrowVerdict::WindowWidthDecision;
  if (p.segmented.scroll && !p.segmented.labelsWhole)
    return NarrowVerdict::LabelsEllipsizedInScroll;
  if (p.segmented.scroll && p.segmented.itemsWeighted)
    return NarrowVerdict::ItemsWeightedInScroll;
  return NarrowVerdict::Ok;
}

inline NarrowPanelPlan canonicalNarrowPanelPlan(
    int panelWidth) {
  NarrowPanelPlan p;
  p.segmented =
      planSegmented(false, SegStyle::Fill, false, panelWidth);
  return p;
}

inline bool friendsNarrowOk638() {
  if (!segmentedShouldScroll(false, SegStyle::Fill, false,
                             359))
    return false;
  if (segmentedShouldScroll(false, SegStyle::Fill, false,
                            360))
    return false;
  if (!segmentedShouldScroll(false, SegStyle::Pivot, false,
                             1200))
    return false;
  if (!segmentedShouldScroll(false, SegStyle::Fill, false,
                             0))
    return false;
  SegmentedPlan narrow =
      planSegmented(false, SegStyle::Fill, false, 300);
  if (!narrow.scroll || narrow.itemsWeighted ||
      narrow.itemMinW != 64 || !narrow.labelsWhole ||
      !narrow.bringSelectedIntoView)
    return false;
  SegmentedPlan wide =
      planSegmented(false, SegStyle::Fill, false, 800);
  if (wide.scroll || !wide.itemsWeighted ||
      wide.itemMinW != 0 || wide.itemMinH != 48)
    return false;
  if (friendsHeaderNameKey("  ") != kFriendsTitleKey)
    return false;
  if (friendsHeaderNameKey("Ada Resident") !=
      "Ada Resident")
    return false;
  NarrowPanelPlan p = canonicalNarrowPanelPlan(300);
  if (validateNarrowPanelPlan(p) != NarrowVerdict::Ok)
    return false;
  p.header.nameWeightedSibling = true;
  return validateNarrowPanelPlan(p) ==
         NarrowVerdict::NameWeightedSibling;
}

}  // namespace linkpoint::friendsnarrow
