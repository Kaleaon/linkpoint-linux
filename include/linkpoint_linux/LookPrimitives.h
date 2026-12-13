/* LookPrimitives.h — mirror cycle 544 (Linux leg).
 * Target: Android PR #345 "Wire semantic look primitives and sync
 * canonical layout tokens", merge
 * c13261d7493172464249422f3f6e756dbf651a42, head
 * 03a2ce769563ac5c2ab4445c693d1fdec8f85141, base
 * 391adaa481bd08f8fd3a102863756f2a311b95cc, 2 commits, 15 files
 * +698/-414, read exact via PAT gh.py pulls/345+files.
 *
 * Android semantics (exact): ThemedCard (static + clickable)
 * resolves shape/container/content/border/tonal+shadow elevation/
 * accent bar/top+bottom rules from LocalLinkpointLook, explicit
 * overrides win, border falls back only when useDefaultBorder,
 * clickable guarantees >=48dp + Role.Button; ThemedContentColumn
 * enforces look.measure (centred max width) + listSpacing;
 * ThemedSegmentedSubViewBar dispatches on look.seg
 * (FILL/PIVOT/TEXT), not navChrome, consuming segShape + active/
 * inactive container/content, preserving hideOnLcars, >=48dp,
 * selectableGroup, Role.Tab; ChatScreen gates both thread/group
 * switcher strips on look.chips && non-empty; hub adoption across
 * Chat/ChatRich/People/Outfits/More/Info + non-HUD World cards.
 * Canonical sync: retro_os becomes canonical (androidKey win95,
 * alias retro_os->win95, WIN95 leaves Android extensions,
 * LayoutPacks.RETRO_OS alias, 14 canonical + 7 extension = 21);
 * SWISS head STACK gap 16; BRUTALIST seg TEXT chips false gap 4;
 * CYBERPUNK gap 4; METRO useVoidBackground true.
 *
 * Credits: c478 DesignTokens (13+8 catalogue this supersedes to
 * 14+7), c468 ShellChrome, c472/c477 WCAG contrast. Not duplicated.
 * Linux translation: Qt-free value structs; QFrame card +
 * QVBoxLayout column + QTabBar/QButtonGroup segmented, mouse+
 * keyboard (focusable clickable card, Enter/Space), AT-SPI roles,
 * app-wide look across multi-window desktop, logical px scaled by
 * devicePixelRatio, pack key persisted alias-normalised in XDG
 * config. Contract-only: Qt6/.so/live pending U-66.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::lookprim {

inline constexpr int32_t kPrNumber = 345;
inline constexpr int32_t kPrFiles = 15;
inline constexpr int32_t kPrAdd = 698;
inline constexpr int32_t kPrDel = 414;
inline constexpr int32_t kPrCommits = 2;
inline constexpr int32_t kDefectCount = 8;
inline constexpr int32_t kCanonicalPacks = 14;
inline constexpr int32_t kExtensionPacks = 7;
inline constexpr int32_t kTotalPacks = 21;
inline constexpr double kMinTarget = 48.0;
inline constexpr const char* kMergeSha =
    "c13261d7493172464249422f3f6e756dbf651a42";
inline constexpr const char* kHeadSha =
    "03a2ce769563ac5c2ab4445c693d1fdec8f85141";
inline constexpr const char* kBaseSha =
    "391adaa481bd08f8fd3a102863756f2a311b95cc";

/* D-C544-1 canonical token sync. */
enum class Head { Rule, Stack, Sweep, Other };
enum class Card { Rule, Box, Chamfer, Other };
enum class Seg { Fill, Pivot, Text };
struct PackLook {
  const char* key; Head head; Card card; Seg seg;
  bool chips; double gap; bool useVoid;
};
/* Only fields changed/asserted by #345 are contractual;
 * Head/Card::Other and metro seg/gap are placeholders. */
inline const PackLook* packLook(const std::string& key) {
  static const PackLook kPacks[] = {
      {"swiss", Head::Stack, Card::Rule, Seg::Text, false, 16, false},
      {"brutalist", Head::Stack, Card::Box, Seg::Text, false, 4, false},
      {"cyberpunk", Head::Other, Card::Chamfer, Seg::Fill, true, 4, false},
      {"metro", Head::Other, Card::Other, Seg::Text, false, 0, true},
      {"win95", Head::Sweep, Card::Box, Seg::Fill, false, 8, false},
  };
  for (const auto& p : kPacks) if (key == p.key) return &p;
  return nullptr;
}
/* Alias -> canonical androidKey; unknown non-empty passes through,
 * empty rejected (empty string). retro_os is new in #345; the rest
 * are the c478 aliases, credited not re-derived. */
inline std::string resolveLayoutKey(const std::string& key) {
  if (key.empty()) return "";
  if (key == "retro_os") return "win95";
  if (key == "art_deco" || key == "rules") return "rule_rail";
  if (key == "modern_glass") return "liquid_glass";
  if (key == "material3") return "m3_expressive";
  if (key == "sweep") return "lcars";
  if (key == "tiles") return "metro";
  if (key == "glass") return "frutiger_aero";
  return key;
}
struct Win95Pack {
  const char* canonicalId = "retro_os";
  const char* key = "win95";
  const char* constName = "WIN95";
  const char* name = "Windows 95";
  const char* canonicalName = "Retro OS";
  const char* subtitle =
      "Chiseled 3D beveled frames, classic titlebars & Start taskbar";
  const char* navChrome = "WIN95_CLASSIC";
  double cornerSmall = 0, cornerMedium = 0, cornerLarge = 0;
  double borderWidth = 1.5;
  bool useVoid = false, uppercaseHeaders = false;
  double spacingUnit = 8, headerLetterSpacing = 0;
};
/* ALL contains WIN95 exactly once; RETRO_OS is the same pack. */
inline bool aliasIsSamePack(const std::string& a, const std::string& b) {
  return !a.empty() && resolveLayoutKey(a) == resolveLayoutKey(b);
}

inline double clampNonNeg(double v) {
  return (!std::isfinite(v) || v < 0) ? 0 : v;
}

/* D-C544-2 ThemedCard resolution. Colours are opaque ids; -1 =
 * transparent/none sentinel in this contract. */
struct Look {
  int32_t cardShape = 1, cardSurface = 2, cardContent = 3;
  int32_t cardBorder = 4;           /* -1 = no border */
  double cardElevation = 2;
  double accentWidth = 0; int32_t accentColor = -1;
  double topRule = 0, bottomRule = 0; int32_t ruleColor = 5;
  double measure = -1;              /* <0 = no max measure */
  double listSpacing = 8;
  Seg seg = Seg::Fill; bool chips = true;
  bool uppercaseLabels = false; bool lcars = false;
};
struct CardOverrides {
  bool hasShape = false; int32_t shape = 0;
  bool hasContainer = false; int32_t container = 0;
  bool hasContent = false; int32_t content = 0;
  bool hasBorder = false; int32_t border = -1;
  bool useDefaultBorder = true;
  bool hasTonal = false; double tonal = 0;
  bool hasShadow = false; double shadow = 0;
  bool hasAccentColor = false; int32_t accentColor = -1;
  bool clickable = false; bool rtl = false;
};
struct CardPlan {
  int32_t shape, container, content, border;
  double tonal, shadow;
  bool drawAccent; double accentWidth; int32_t accentColor;
  bool accentAtEnd; double contentInsetStart, contentInsetEnd;
  bool drawTopRule, drawBottomRule;
  double topRule, bottomRule; int32_t ruleColor;
  double minHeight; bool roleButton; bool keyboardFocusable;
};
inline CardPlan resolveCard(const Look& look, const CardOverrides& o) {
  CardPlan p{};
  p.shape = o.hasShape ? o.shape : look.cardShape;
  p.container = o.hasContainer ? o.container : look.cardSurface;
  p.content = o.hasContent ? o.content : look.cardContent;
  p.border = o.hasBorder ? o.border
             : (o.useDefaultBorder ? look.cardBorder : -1);
  p.tonal = clampNonNeg(o.hasTonal ? o.tonal : look.cardElevation);
  p.shadow = clampNonNeg(o.hasShadow ? o.shadow : look.cardElevation);
  p.accentWidth = clampNonNeg(look.accentWidth);
  p.accentColor = o.hasAccentColor ? o.accentColor : look.accentColor;
  p.drawAccent = p.accentWidth > 0 && p.accentColor != -1;
  /* Hardened vs Android: bar side and content inset agree in RTL,
   * and a transparent/zero accent reserves no inset. */
  p.accentAtEnd = o.rtl;
  p.contentInsetStart = (p.drawAccent && !o.rtl) ? p.accentWidth : 0;
  p.contentInsetEnd = (p.drawAccent && o.rtl) ? p.accentWidth : 0;
  p.topRule = clampNonNeg(look.topRule);
  p.bottomRule = clampNonNeg(look.bottomRule);
  p.drawTopRule = p.topRule > 0;
  p.drawBottomRule = p.bottomRule > 0;
  p.ruleColor = look.ruleColor;
  p.minHeight = o.clickable ? kMinTarget : 0;
  p.roleButton = o.clickable;
  p.keyboardFocusable = o.clickable;  /* desktop translation */
  return p;
}

/* D-C544-3 ThemedContentColumn. */
struct ColumnPlan {
  bool hasMeasure; double maxWidth; bool centred;
  double spacing;
};
inline ColumnPlan resolveColumn(const Look& look, bool hasSpacing,
                                double spacing) {
  ColumnPlan p{};
  p.hasMeasure = std::isfinite(look.measure) && look.measure > 0;
  p.maxWidth = p.hasMeasure ? look.measure : 0;
  p.centred = p.hasMeasure;
  p.spacing = clampNonNeg(hasSpacing ? spacing : look.listSpacing);
  return p;
}

/* D-C544-4 segmented bar: dispatch on seg, never navChrome. */
struct SegPlan {
  bool visible;
  bool containerTransparent; bool containerBorder;
  bool containerUsesSegShape;
  double outerH, outerV, inner, itemSpacing;
  bool scroll; double underline;      /* selected only */
  bool containerBottomRule; double bottomRuleAlpha;
  bool headlineText;                  /* PIVOT headlineSmall */
  double itemPadH, minItemW, minItemH; bool itemsWeighted;
  bool roleTab; bool selectableGroup;
};
inline SegPlan resolveSeg(const Look& look, int32_t entries,
                          bool hideOnLcars, bool scrollable) {
  SegPlan p{};
  p.visible = entries > 0 && !(hideOnLcars && look.lcars);
  p.roleTab = true; p.selectableGroup = true;
  p.minItemH = kMinTarget;
  switch (look.seg) {
    case Seg::Fill:
      p.containerTransparent = false; p.containerBorder = true;
      p.containerUsesSegShape = true;
      p.outerH = 8; p.outerV = 4; p.inner = 4; p.itemSpacing = 4;
      p.scroll = scrollable; p.underline = 0;
      p.containerBottomRule = false; p.bottomRuleAlpha = 0;
      p.headlineText = false; p.itemPadH = 10;
      break;
    case Seg::Pivot:
      p.containerTransparent = true; p.containerBorder = false;
      p.containerUsesSegShape = false;
      p.outerH = 12; p.outerV = 2; p.inner = 0; p.itemSpacing = 16;
      p.scroll = true; p.underline = 3;
      p.containerBottomRule = false; p.bottomRuleAlpha = 0;
      p.headlineText = true; p.itemPadH = 4;
      break;
    case Seg::Text:
      p.containerTransparent = true; p.containerBorder = false;
      p.containerUsesSegShape = false;
      p.outerH = 8; p.outerV = 0; p.inner = 0; p.itemSpacing = 8;
      p.scroll = scrollable; p.underline = 2;
      p.containerBottomRule = true; p.bottomRuleAlpha = 0.45;
      p.headlineText = false; p.itemPadH = 10;
      break;
  }
  p.minItemW = p.scroll ? 64 : 0;
  p.itemsWeighted = !p.scroll;
  return p;
}
/* Locale-independent ASCII case (Android lowercase()/uppercase()
 * are locale-sensitive; not copied). Non-ASCII bytes pass through;
 * shell uses Qt locale-aware casing for display only. */
inline std::string segLabel(const Look& look, const std::string& raw) {
  std::string s = raw;
  if (look.seg == Seg::Pivot) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c += 32;
  } else if (look.uppercaseLabels) {
    for (auto& c : s) if (c >= 'a' && c <= 'z') c -= 32;
  }
  return s;
}
inline double segLetterSpacing(const Look& look) {
  if (look.seg == Seg::Pivot) return -0.25;
  return look.uppercaseLabels ? 0.8 : 0;
}
inline int32_t segWeight(const Look& look, bool selected) {
  /* 300 light / 400 normal / 500 medium / 700 bold */
  if (look.seg == Seg::Pivot) return selected ? 400 : 300;
  return selected ? 700 : 500;
}

/* D-C544-5 chips gating: strip iff chips && non-empty; hiding the
 * strip never hides conversation, back handling, or test tags.
 * Desktop keeps a menu/keyboard switcher when chips are off. */
struct ChipStripPlan {
  bool stripVisible; bool conversationVisible;
  bool backHandlerLive; bool altSwitcherAvailable;
};
inline ChipStripPlan chipStrip(const Look& look, int32_t threads) {
  ChipStripPlan p{};
  p.stripVisible = look.chips && threads > 0;
  p.conversationVisible = true;
  p.backHandlerLive = true;
  p.altSwitcherAvailable = !p.stripVisible && threads > 0;
  return p;
}

/* D-C544-6 hub adoption surfaces (non-HUD World cards only). */
inline bool hubAdopts(const std::string& surface) {
  static const char* kHub[] = {"chat", "chat_rich", "people",
      "outfits", "more", "info", "world_non_hud"};
  for (auto* s : kHub) if (surface == s) return true;
  return false;  /* world_hud and anything else: not adopted */
}

/* D-C544-7/8 plan gate + defects not copied (8): RTL accent inset
 * on wrong side; transparent accent still insetting content;
 * negative/NaN measure+spacing+elevation unclamped; locale-
 * sensitive label casing; source-string contract test
 * (chat.contains("look.chips")); chips-off removing the only
 * thread switcher; clickable card with no keyboard focus/pressed
 * state; RETRO_OS/WIN95 double-listing risk in ALL. */
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::lookprim
