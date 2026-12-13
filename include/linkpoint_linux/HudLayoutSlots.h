/* Mirror cycle 528 (Linux): Android PR #347 "Measure
 * Compose HUD layout slots and add compact phone
 * controls" (merge 0b6df8fa2dfe11b4496d0fd33623366b7d
 * 414af9, head 6b0493e156700b2812ff48ea60342025e193
 * 958f, base 3bb6ed93c20416397c8834dbabe09b0ec6b393
 * 01, 6 files +928/-170 exact via PAT gh.py pulls/347
 * +files). Qt-free exact contract; Linux desktop
 * (C++ Qt6, keyboard-first, XDG config, Filament
 * Vulkan over linkpoint-base linuxX64/linuxArm64 .so
 * C ABI, Qt/.so live link pending U-66) -- translation
 * to desktop parameters, never a copy. Credits c484
 * WorldHudSlots (four slots, banner queue, placement,
 * coverage), c472 HUD coordinator (measured clearance,
 * overlay exclusivity), c477 >=48 targets, U-79
 * minimap. No prior Linux measured-slot geometry
 * solver / compact minimap / compact chat contract.
 *
 * Android semantics mirrored:
 *  - WorldScreen measures the top-end row width, the
 *    top-centre banner height and both bottom cluster
 *    heights via onSizeChanged; hardcoded sibling
 *    margins (top-start end=64dp) are gone. Top-start
 *    trailing padding = max(measured top-end, 56)+8.
 *  - On compact phones (width<600) an active banner
 *    pushes the minimap below measured banner height
 *    (min 48)+8 gutter; minimap is 168 wide / 140
 *    radar canvas under 420, else 196/160, hint text
 *    single-line ellipsis, RLVa + visibility gates
 *    unchanged, 48dp targets preserved.
 *  - Pure solver HudRect + solveTopSlots /
 *    solveBottomSlots: top-start/top-end/banner/
 *    minimap and movement pad / action cluster /
 *    seated Stand band / chat bar bounding boxes,
 *    zero overlap across 360x780, 390x844, 412x915,
 *    placements LEFT/RIGHT/AUTO_HIDE, joystick and
 *    D-pad, MCP off/running(112)/halted(124), banner
 *    none/autopilot(56)/approval(180), seated and
 *    worn-HUD states.
 *  - Narrow (<430) bottom-end chips stack two compact
 *    rows ([Sit,HUD] above [Cam,Fly], Jump/Crouch
 *    row, worn-HUD scale/pan/reset collapsed behind
 *    "Adjust HUD" until active); seated Stand sits in
 *    a centred band above BOTH clusters +8 gutter,
 *    from measured cluster heights.
 *  - Compact chat (<420): range toggle + channel
 *    label combine into one 48dp stacked pill
 *    (range over "Ch 0"), tags world_chat_range_
 *    toggle / world_chat_channel_label / input and
 *    send-on-Enter preserved; input width formula
 *    gives 182dp at 360 (>=180), 212 at 390, 234 at
 *    412. Wide layout unchanged (separate 62 range +
 *    46 channel badge inside the input row).
 *
 * D-C528-1: thresholds are STRICT less-than, in
 *   logical pixels (Qt device-independent px; never
 *   re-multiply by devicePixelRatio): compact phone
 *   <600, narrow action stack <430, compact minimap
 *   <420, compact chat <420. Exactly 420/430/600 is
 *   the wide form. Gutters 8/8, min top bar 58, min
 *   top-end 56, min banner 48, minimap 168/140 vs
 *   196/160 (heights 236/256 in the solver).
 * D-C528-2: measured-clearance formulas are pure and
 *   total: non-finite or negative measurements fall
 *   back to the pinned minimums (origin would
 *   propagate NaN into padding). Two origin defects
 *   NOT copied: (a) minimap-under-banner and the
 *   Stand band were compact-only, so a medium-width
 *   window could overlap banner/minimap and a wide
 *   window could overlap Stand/clusters -- here both
 *   apply whenever the banner / clusters are present,
 *   at any width; compactness only selects sizes.
 *   (b) first-frame zero measurements: callers seed
 *   with the pinned minimums, so no frame is laid
 *   out with a zero clearance.
 * D-C528-3: solveTopSlots geometry exact: edge 8,
 *   top-end content = [MCP kill width if visible] +
 *   [mute 48 + bell 48 in Zen] + zen toggle 48, gaps
 *   8; top-start null in Zen, else left 8, right =
 *   width - (max(topEndFootprint,56)+8) leaving an
 *   8 gap; banner width min(width-24,460) centred
 *   (left >=12) at top clearance max(measured,58)+8
 *   (Zen measured 0 -> 66); minimap right = width-10,
 *   hidden in Zen or when not visible, top per
 *   D-C528-2. HudRect width/height clamp at 0,
 *   overlaps is strict (touching edges do not
 *   overlap), gaps are signed.
 * D-C528-4: solveBottomSlots exact: edge 12, bottom
 *   clearance 70 with chat else 16, chat bar width
 *   min(width-16,680) centred, top height-58, bottom
 *   height-6; pad = auto-hide-unrevealed 48x48, else
 *   D-pad 152x208, else joystick 112 (<600) / 136
 *   wide by 48+8+diameter tall; action cluster rows
 *   and widths per the origin counting (compact
 *   max row 156/158/162/166, wide 160/228/312, rows
 *   48 tall + 6 gaps, Adjust-HUD collapse and its
 *   +2 expanded rows); placement mirrors pad/cluster
 *   corners, AUTO_HIDE = LEFT corners + auto-hide;
 *   Stand 128x48 centred, bottom padding = clearance
 *   + max(pad, cluster) + 8 whenever clusters show.
 * D-C528-5: compact minimap is a size selection, not
 *   a feature change: visible && RLVa-allowed gate
 *   first, then 168/140 under 420 else 196/160; hint
 *   one line, ellipsis; every control keeps a >=48
 *   target and its keyboard focus stop in both forms.
 * D-C528-6: compact chat pill: range cycles Say ->
 *   Shout -> Whisper; stacked pill shows range label
 *   over channel label, one 48x48 minimum target,
 *   accessible name "Chat range: <Range>, <Ch N>."
 *   plus the platform activation hint; wide form
 *   keeps the separate channel badge. Input-width
 *   formula exact (bar min(width-16,680); compact
 *   chrome 8+3*2+48+pill+48+4, wide chrome
 *   8+3*2+48+62+46+6+48+8; floor 0). Origin defect
 *   NOT copied: the pill is minWidth 48, so a long
 *   range label ("Whisper") can widen it past the
 *   formula's assumption and silently shrink the
 *   input under 180 -- here the measured pill width
 *   feeds the formula, so the guarantee is honest.
 * D-C528-7: Linux translation: Qt6 QLayout sizeHints
 *   / resizeEvent supply the measured widths and
 *   heights in logical px; compact forms engage on
 *   narrow resizable windows (tiling WM, split
 *   screen) exactly as on phones; focus order and
 *   the focused control survive a compact<->wide
 *   toggle (no focus loss on resize); AT-SPI names
 *   carry range+channel; no new XDG keys (placement
 *   stays c484's thumbstick_placement); Filament
 *   Vulkan viewport is the area under the slots.
 *   Contract-only: Qt6/.so/live wiring pending U-66.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::hudslots {

inline constexpr int kPr = 347;
inline constexpr const char* kMergeSha =
    "0b6df8fa2dfe11b4496d0fd33623366b7d414af9";
inline constexpr const char* kHeadSha =
    "6b0493e156700b2812ff48ea60342025e193958f";
inline constexpr const char* kBaseSha =
    "3bb6ed93c20416397c8834dbabe09b0ec6b39301";
inline constexpr int kFiles = 6;
inline constexpr int kAdditions = 928;
inline constexpr int kDeletions = 170;

inline constexpr double kVerticalGutter = 8;
inline constexpr double kHorizontalGutter = 8;
inline constexpr double kMinTopBarHeight = 58;
inline constexpr double kMinTopEndWidth = 56;
inline constexpr double kMinTopBannerHeight = 48;
inline constexpr double kCompactPhoneMaxWidth = 600;
inline constexpr double kNarrowActionStackMaxWidth = 430;
inline constexpr double kCompactMinimapMaxWidth = 420;
inline constexpr double kCompactChatBarMaxWidth = 420;
inline constexpr double kMinimapCompactWidth = 168;
inline constexpr double kMinimapStandardWidth = 196;
inline constexpr double kMinimapCompactCanvas = 140;
inline constexpr double kMinimapStandardCanvas = 160;
inline constexpr double kMinimapCompactHeight = 236;
inline constexpr double kMinimapStandardHeight = 256;
inline constexpr double kMinTarget = 48;

inline double sane(double v, double fallback) {
  return std::isfinite(v) && v >= 0 ? v : fallback;
}
inline bool isCompactPhone(double w) {
  return std::isfinite(w) && w < kCompactPhoneMaxWidth;
}
inline bool isNarrowActionStack(double w) {
  return std::isfinite(w) && w < kNarrowActionStackMaxWidth;
}
inline bool isCompactMinimap(double w) {
  return std::isfinite(w) && w < kCompactMinimapMaxWidth;
}
inline bool isCompactChatBar(double w) {
  return std::isfinite(w) && w < kCompactChatBarMaxWidth;
}

inline double computeTopClearance(double measuredTopHudHeight,
                                  double gutter = kVerticalGutter,
                                  double minTopBarHeight = kMinTopBarHeight) {
  return std::max(sane(measuredTopHudHeight, 0),
                  sane(minTopBarHeight, kMinTopBarHeight)) +
         sane(gutter, kVerticalGutter);
}
inline double computeTopStartEndPadding(
    double measuredTopEndWidth,
    double gutter = kHorizontalGutter,
    double minTopEndWidth = kMinTopEndWidth) {
  return std::max(sane(measuredTopEndWidth, 0),
                  sane(minTopEndWidth, kMinTopEndWidth)) +
         sane(gutter, kHorizontalGutter);
}
/* D-C528-2: applies at any width when a banner is active. */
inline double computeMinimapTopClearance(
    double hudTopClearance, double measuredBannerHeight,
    bool bannerActive, double gutter = kVerticalGutter,
    double minBannerHeight = kMinTopBannerHeight) {
  double base = sane(hudTopClearance, 0);
  if (!bannerActive) return base;
  return base +
         std::max(sane(measuredBannerHeight, 0),
                  sane(minBannerHeight, kMinTopBannerHeight)) +
         sane(gutter, kVerticalGutter);
}
/* D-C528-2: applies at any width when clusters are visible. */
inline double computeBottomCenterBandBottomPadding(
    double hudBottomClearance, double measuredMovementPadHeight,
    double measuredActionClusterHeight, bool bottomClustersVisible,
    double minClusterHeight = 0, double gutter = kVerticalGutter) {
  double base = sane(hudBottomClearance, 0);
  if (!bottomClustersVisible) return base;
  double cluster = std::max({sane(measuredMovementPadHeight, 0),
                             sane(measuredActionClusterHeight, 0),
                             sane(minClusterHeight, 0)});
  return base + cluster + sane(gutter, kVerticalGutter);
}

struct ChatBarChrome {
  double outerHorizontalPadding = 16;
  double rowHorizontalPadding = 8;
  double itemSpacing = 2;
  double historyButtonWidth = 48;
  double sendButtonWidth = 48;
  double compactRangeChannelWidth = 48; /* measured pill, D-C528-6 */
  double wideRangeWidth = 62;
  double wideChannelWidth = 46;
  double wideInputInnerPadding = 8;
  double compactInputInnerPadding = 4;
};
inline double computeChatBarInputWidth(double viewportWidth,
                                       const ChatBarChrome& c = {}) {
  if (!std::isfinite(viewportWidth) || viewportWidth <= 0) return 0;
  double barWidth = std::clamp(
      viewportWidth - sane(c.outerHorizontalPadding, 16), 0.0, 680.0);
  double fixed;
  if (isCompactChatBar(viewportWidth)) {
    fixed = sane(c.rowHorizontalPadding, 8) +
            sane(c.itemSpacing, 2) * 3 +
            sane(c.historyButtonWidth, 48) +
            std::max(sane(c.compactRangeChannelWidth, 48), kMinTarget) +
            sane(c.sendButtonWidth, 48) +
            sane(c.compactInputInnerPadding, 4);
  } else {
    fixed = sane(c.rowHorizontalPadding, 8) +
            sane(c.itemSpacing, 2) * 3 +
            sane(c.historyButtonWidth, 48) +
            sane(c.wideRangeWidth, 62) +
            sane(c.wideChannelWidth, 46) + 6 +
            sane(c.sendButtonWidth, 48) +
            sane(c.wideInputInnerPadding, 8);
  }
  return std::max(barWidth - fixed, 0.0);
}

struct HudRect {
  double left = 0, top = 0, right = 0, bottom = 0;
  double width() const { return std::max(right - left, 0.0); }
  double height() const { return std::max(bottom - top, 0.0); }
  bool overlaps(const HudRect& o) const {
    return left < o.right && right > o.left && top < o.bottom &&
           bottom > o.top;
  }
  double verticalGapTo(const HudRect& below) const {
    return below.top - bottom;
  }
  double horizontalGapTo(const HudRect& rightward) const {
    return rightward.left - right;
  }
};

struct TopGeometry {
  std::optional<HudRect> topStart;
  HudRect topEnd;
  std::optional<HudRect> banner;
  std::optional<HudRect> minimap;
  double hudTopClearance = 0;
  double topStartEndPadding = 0;
};
struct TopInput {
  double viewportWidth = 0;
  bool zenMode = false;
  bool mcpKillSwitchVisible = false;
  double mcpKillSwitchWidth = 112;
  double topStartContentHeight = 48;
  bool bannerActive = false;
  double bannerHeight = 56;
  bool minimapVisible = false;
};
inline TopGeometry solveTopSlots(const TopInput& in) {
  TopGeometry g;
  double w = sane(in.viewportWidth, 0);
  const double edge = 8;
  double content = kMinTarget; /* zen toggle */
  int items = 1;
  if (in.mcpKillSwitchVisible) {
    content += sane(in.mcpKillSwitchWidth, 112);
    items++;
  }
  if (in.zenMode) {
    content += 2 * kMinTarget; /* mute + bell */
    items += 2;
  }
  content += (items - 1) * 8;
  g.topEnd = {std::max(w - edge - content, 0.0), edge, w - edge,
              edge + kMinTarget};
  g.topStartEndPadding =
      computeTopStartEndPadding(content + edge);
  double startHeight = sane(in.topStartContentHeight, 48);
  if (!in.zenMode) {
    g.topStart = HudRect{edge, edge,
                         std::max(w - g.topStartEndPadding, edge),
                         edge + startHeight};
  }
  double measured = in.zenMode ? 0 : edge + startHeight;
  g.hudTopClearance = computeTopClearance(measured);
  if (in.bannerActive) {
    double bannerWidth = std::clamp(w - 24, 0.0, 460.0);
    double bannerLeft =
        std::max((w - bannerWidth) * 0.5, 12.0);
    double h = std::max(sane(in.bannerHeight, 0),
                        kMinTopBannerHeight);
    g.banner = HudRect{bannerLeft, g.hudTopClearance,
                       bannerLeft + bannerWidth,
                       g.hudTopClearance + h};
  }
  if (in.minimapVisible && !in.zenMode) {
    bool compact = isCompactMinimap(w);
    double mw = compact ? kMinimapCompactWidth
                        : kMinimapStandardWidth;
    double mh = compact ? kMinimapCompactHeight
                        : kMinimapStandardHeight;
    double top = computeMinimapTopClearance(
        g.hudTopClearance,
        in.bannerActive ? in.bannerHeight : 0, in.bannerActive);
    double right = w - 10;
    g.minimap = HudRect{std::max(right - mw, 0.0), top, right,
                        top + mh};
  }
  return g;
}

enum class Placement { Left, Right, AutoHide };
inline bool autoHideWhenIdle(Placement p) {
  return p == Placement::AutoHide;
}
inline bool padAtStart(Placement p) { return p != Placement::Right; }

struct BottomGeometry {
  HudRect movementPad;
  HudRect actionCluster;
  std::optional<HudRect> standButton;
  std::optional<HudRect> chatBar;
  double standButtonBottomPadding = 0;
  bool compactActionRows = false;
  int actionRows = 0;
  double actionWidth = 0;
  double actionHeight = 0;
  double padWidth = 0;
  double padHeight = 0;
};
struct BottomInput {
  double viewportWidth = 0;
  double viewportHeight = 0;
  Placement placement = Placement::Left;
  bool useDpad = false;
  bool movementPadRevealed = true;
  bool isSeated = false;
  bool isFlying = false;
  bool hasWornHud = false;
  bool hudAdjustActive = false;
  bool chatBarVisible = true;
};
inline BottomGeometry solveBottomSlots(const BottomInput& in) {
  BottomGeometry g;
  double w = sane(in.viewportWidth, 0);
  double h = sane(in.viewportHeight, 0);
  g.compactActionRows = isNarrowActionStack(w);
  const double edge = 12;
  double clearance = in.chatBarVisible ? 70 : 16;
  double bottomY = h - clearance;
  if (in.chatBarVisible) {
    double chatWidth = std::clamp(w - 16, 0.0, 680.0);
    double chatLeft = (w - chatWidth) * 0.5;
    g.chatBar = HudRect{chatLeft, h - 58, chatLeft + chatWidth,
                        h - 6};
  }
  double joystick = isCompactPhone(w) ? 112 : 136;
  if (autoHideWhenIdle(in.placement) && !in.movementPadRevealed) {
    g.padWidth = g.padHeight = 48;
  } else if (in.useDpad) {
    g.padWidth = 152;
    g.padHeight = 208;
  } else {
    g.padWidth = joystick;
    g.padHeight = 48 + 8 + joystick;
  }
  int rows;
  double actionWidth;
  if (g.compactActionRows) {
    rows = 1; /* [Cam, Fly] */
    if ((!in.isSeated && !in.isFlying) || in.hasWornHud) rows++;
    if (!in.isSeated) rows++; /* Jump/Crouch */
    if (in.hasWornHud) {
      rows++; /* [Adjust HUD] */
      if (in.hudAdjustActive) rows += 2;
    }
    if (in.hasWornHud && in.hudAdjustActive) {
      actionWidth = 166;
    } else if (!in.isSeated) {
      actionWidth = 158;
    } else if (in.hasWornHud) {
      actionWidth = 162;
    } else {
      actionWidth = 156;
    }
  } else {
    rows = 1;
    if (!in.isSeated) rows++;
    if (in.hasWornHud) rows++;
    if (in.hasWornHud) {
      actionWidth = 312;
    } else if (!in.isSeated && !in.isFlying) {
      actionWidth = 228;
    } else {
      actionWidth = 160;
    }
  }
  g.actionRows = rows;
  g.actionWidth = actionWidth;
  g.actionHeight = rows * 48 + std::max(rows - 1, 0) * 6;
  if (padAtStart(in.placement)) {
    g.movementPad = {edge, bottomY - g.padHeight,
                     edge + g.padWidth, bottomY};
    g.actionCluster = {w - edge - actionWidth,
                       bottomY - g.actionHeight, w - edge, bottomY};
  } else {
    g.movementPad = {w - edge - g.padWidth,
                     bottomY - g.padHeight, w - edge, bottomY};
    g.actionCluster = {edge, bottomY - g.actionHeight,
                       edge + actionWidth, bottomY};
  }
  g.standButtonBottomPadding =
      computeBottomCenterBandBottomPadding(
          clearance, g.padHeight, g.actionHeight, true);
  if (in.isSeated) {
    double standLeft = (w - 128) * 0.5;
    double standBottom = h - g.standButtonBottomPadding;
    g.standButton = HudRect{standLeft, standBottom - 48,
                            standLeft + 128, standBottom};
  }
  return g;
}

/* D-C528-5: gate first, then size selection. */
struct MinimapForm {
  bool shown = false;
  bool compact = false;
  double width = 0;
  double canvas = 0;
  bool hintSingleLineEllipsis = true;
};
inline MinimapForm minimapForm(double viewportWidth, bool visible,
                               bool rlvaCanShow) {
  MinimapForm f;
  f.shown = visible && rlvaCanShow;
  f.compact = isCompactMinimap(viewportWidth);
  f.width = f.compact ? kMinimapCompactWidth
                      : kMinimapStandardWidth;
  f.canvas = f.compact ? kMinimapCompactCanvas
                       : kMinimapStandardCanvas;
  return f;
}

/* D-C528-6: compact chat pill. */
enum class ChatRange { Say, Shout, Whisper };
inline ChatRange nextRange(ChatRange r) {
  switch (r) {
    case ChatRange::Say: return ChatRange::Shout;
    case ChatRange::Shout: return ChatRange::Whisper;
    case ChatRange::Whisper: return ChatRange::Say;
  }
  return ChatRange::Say;
}
inline const char* rangeLabel(ChatRange r) {
  switch (r) {
    case ChatRange::Say: return "Say";
    case ChatRange::Shout: return "Shout";
    case ChatRange::Whisper: return "Whisper";
  }
  return "Say";
}
struct ChatPill {
  bool compact = false;
  bool stacked = false;       /* channel inside the pill */
  bool separateChannelBadge = false;
  double minWidth = kMinTarget;
  double minHeight = kMinTarget;
  std::string rangeText;
  std::string channelText;
  std::string accessibleName;
  const char* rangeTag = "world_chat_range_toggle";
  const char* channelTag = "world_chat_channel_label";
  const char* inputTag = "world_chat_input";
};
inline ChatPill chatPill(double viewportWidth, ChatRange range,
                         const std::string& channelLabel,
                         bool uppercaseHeaders = false) {
  ChatPill p;
  p.compact = isCompactChatBar(viewportWidth);
  p.stacked = p.compact;
  p.separateChannelBadge = !p.compact;
  p.rangeText = rangeLabel(range);
  if (uppercaseHeaders) {
    for (char& ch : p.rangeText) {
      if (ch >= 'a' && ch <= 'z') ch = char(ch - 'a' + 'A');
    }
  }
  p.channelText = channelLabel;
  p.accessibleName = std::string("Chat range: ") +
                     rangeLabel(range) +
                     (p.compact ? ", " + channelLabel : "") +
                     ". Activate to switch.";
  return p;
}

inline bool planOk(bool strictThresholds, bool measuredClearance,
                   bool topSolver, bool bottomSolver,
                   bool compactMinimap, bool compactChatPill,
                   bool honestInputWidth, bool focusSurvivesResize,
                   bool linuxTranslation,
                   bool contractOnlyLabelled) {
  return strictThresholds && measuredClearance && topSolver &&
         bottomSolver && compactMinimap && compactChatPill &&
         honestInputWidth && focusSurvivesResize &&
         linuxTranslation && contractOnlyLabelled;
}

}  // namespace linkpoint::hudslots
