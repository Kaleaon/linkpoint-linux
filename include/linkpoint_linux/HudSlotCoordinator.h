/* Mirror cycle 472: PR #238 measured HUD slot coordinator +
 * ThemedHudSurface / persistent-overlay themed chrome.
 * Qt-free exact contract, translated to Linux desktop.
 * Android origin: merge 8741f096f50939599249590c0d18e82c3193a3e1,
 * feature c833b7a83753250b10ce6b96f1ab7d746be45be0, base
 * 1878bf86046526e2c07fdd06578894fa37484ec4, 8 files +700/-187,
 * read exact via PAT compare (gh.py GET, GH_LIMIT=1000000).
 * Credits cycle-468 ShellChrome (17-chrome panel token table,
 * SurfaceMod, elevations -- reused, not duplicated) and
 * cycle-470 SystemDialog segmented chrome.
 * No Android Compose is copied into this shell.
 *
 * D-C472-1: measured slot clearance exact. Gutter 8, minimum
 * top-bar height 58; clearance = max(measured, 58) + 8, so
 * unmeasured/compact = 66 and the top-end persistent controls
 * (Zen toggle, MCP kill switch) are always cleared. Every
 * floating drawer, the mini-map/autopilot column and the MCP
 * approval card sit at this ONE measured clearance; the old
 * hardcoded 60/64/112 tops are gone. Zen-mode approval uses
 * clearance(0) = 66. Linux: measured height is the top HUD
 * widget's sizeHint/height in logical px (devicePixelRatio
 * applied by Qt, never raw device px), recomputed on
 * resizeEvent; drawers are QDockWidget/QFrame children of the
 * viewport window, clamped to the resizable window, mouse +
 * keyboard focusable, Esc closes (D-C472-2 order).
 * D-C472-2: overlay exclusivity exact. One immutable state
 * (activeTool, hasSelectedPick, camControlsExpanded,
 * showHoverPopover, hudMenuOpen, hudEditLayoutMode,
 * diagnosticPickMode). openTool(non-NONE)/openPick clear pick
 * or tool + camera + hover; openTool(NONE) clears ONLY the
 * tool; toggleTool same->NONE else openTool; expanding camera
 * clears tool + pick (hover survives expansion), collapsing
 * camera clears hover; hover setter is plain. Dismissal
 * (Android Back) order: diagnostic > edit-layout > hover >
 * hud-menu > camera > pick > tool; the WorldScreen handler
 * inserts shared-media between camera and pick (shared media
 * is NOT in the coordinator state). anyTransientOverlayOpen
 * includes camera; zen reset is the default state. Linux:
 * Esc key (and a Close action) walks the same order, focus
 * returns to the viewport/invoker after the last dismissal;
 * per-window state in multi-window use.
 * D-C472-3: ThemedHudSurface exact. Compact surface reusing
 * the cycle-468 panelChromeStyle tokens (shape, container,
 * border, elevation, decorators) with NO header bar.
 * Overrides: container/content/border replace style values;
 * showTopStrip draws the accent strip only when requested
 * AND style.topStrip > 0. Decorators: LIQUID_GLASS liquid
 * glass (cornerLarge, alpha 0.82, refraction 0.95) only with
 * NO container override, PIP_BOY corner brackets,
 * WINAMP/WIN95 bevel frame raised 2, FRUTIGER_AERO gloss
 * 14 (tint = override else surfaceContainerHigh), else none.
 * Elevated chrome: tonal 6 + shadow 8, else 0/0. Linux: one
 * QFrame subclass painting from QPalette roles + these
 * tokens; stylesheet geometry only, never hardcoded colours.
 * D-C472-4: WCAG 2.2 AA colours exact. Reference background:
 * container override (alpha forced 1) > LCARS black >
 * BOTTOM_TERMINAL/PIP_BOY background > LIQUID_GLASS
 * surfaceContainerHigh > style container (alpha 1).
 * Foreground = bestOnColor(refBg, preferred = content
 * override else onSurface, alternate = onSurface, min 4.5).
 * The guarantee mechanism here: preferred if it reaches
 * 4.5, else alternate if it does, else black/white whichever
 * ratios higher (always >= ~4.58) -- so every palette x
 * 17-pack pair, default and semantic-override alike, meets
 * AA text contrast. Linux: same computation over QColor
 * palette roles; AT-SPI accessible name/state carry the
 * chip descriptions below.
 * D-C472-5: persistent overlays adopt themed chrome exact.
 * Mini-map: ThemedHudSurface width 196 (was 176), top strip,
 * close 48x48 icon 18, zoom + rotate ThemedHudChips min
 * height 48 spacing 6 (was 36/4); rotate label Cam / N-up,
 * checked = !rotateWithCamera, state text Rotate with
 * camera / North up; autopilot strip max width 196 paired.
 * Autopilot: tertiary container/content override, border 1
 * tertiary, min height 48, stop 48x48. Performance monitor:
 * ThemedHudSurface 240..360, accent = fps colour, top strip
 * (hudScrim/trackOutline border retired). Camera panel
 * 248..336 top strip; hover popover 240..300 no strip.
 * MCP kill chip: ThemedHudChip accent error, labels MCP
 * Halted / Kill MCP (n) / Kill MCP, active = !engaged, state
 * Halted/Active, description MCP Halted / MCP Emergency
 * Kill Switch, min 48x48, click opens centre when engaged
 * else kills. MCP approval: ThemedHudSurface max 460,
 * padding 14, border 1.5 + accent error when <=10 s remain
 * else primary, top strip, assertive alert. Quick-touch
 * open-sheet min height 48 (was 40). ThemedHudChip row is
 * centred, spacing 6. Linux: 48 logical px is the retained
 * accessibility floor (mouse targets may be larger, never
 * smaller); objectName carries the test tags; tooltips =
 * descriptions; widths are maxima inside resizable windows.
 * D-C472-6: contract-only honestly. src/ has only
 * LoginDialog/SessionController/main -- no viewport/HUD Qt
 * surface exists and no Qt6 is on this VM, so no Qt build or
 * native parity is claimed. Catch-up: QMainWindow viewport
 * HUD + measured-clearance layout, QFrame ThemedHudSurface,
 * chip wiring, AT-SPI check, base .so link. Base untouched
 * (U-67). */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include "linkpoint_linux/ShellChrome.h"
namespace linkpoint::hudslot {
inline constexpr int32_t kFiles = 8;
inline constexpr int32_t kAdditions = 700;
inline constexpr int32_t kDeletions = 187;
inline constexpr int32_t kGutter = 8;
inline constexpr int32_t kMinTopBarHeight = 58;
inline constexpr int32_t kMinTarget = 48;
inline constexpr double kWcagAaText = 4.5;
inline constexpr const char* kMergeSha =
  "8741f096f50939599249590c0d18e82c3193a3e1";
inline constexpr const char* kFeatureSha =
  "c833b7a83753250b10ce6b96f1ab7d746be45be0";
inline constexpr const char* kBaseSha =
  "1878bf86046526e2c07fdd06578894fa37484ec4";

/* D-C472-1: measured clearance, exact formula. */
inline double topClearance(double measured,
                           double gutter = kGutter,
                           double minTopBar = kMinTopBarHeight) {
  return std::max(measured, minTopBar) + gutter;
}
inline bool clearanceClears(double measured) {
  return topClearance(measured) >= measured + kGutter &&
         topClearance(measured) >= kMinTopBarHeight + kGutter;
}

/* ActiveWorldTool, exact order (16). */
enum class Tool : int32_t {
  None, ToolsMenu, QuickPrefs, Ao, AreaSearch, Phototools,
  EepEditor, Poser, BodyShape, McpCenter, VoiceMixer,
  RlvaAudit, LovenseControl, BuildStudio, Diagnostics,
  Gestures
};
inline constexpr const char* kToolNames[] = {
  "NONE","TOOLS_MENU","QUICK_PREFS","AO","AREA_SEARCH",
  "PHOTOTOOLS","EEP_EDITOR","POSER","BODY_SHAPE","MCP_CENTER",
  "VOICE_MIXER","RLVA_AUDIT","LOVENSE_CONTROL","BUILD_STUDIO",
  "DIAGNOSTICS","GESTURES"};
inline constexpr int32_t kTools = 16;
/* MCP navigation request: case-insensitive name match. */
inline Tool toolFromName(const std::string& name) {
  std::string u = name;
  for (auto& c : u) if (c >= 'a' && c <= 'z') c -= 32;
  for (int32_t i = 0; i < kTools; i++)
    if (u == kToolNames[i]) return (Tool)i;
  return Tool::None;
}

/* D-C472-2: immutable overlay state, exact transitions. */
struct OverlayState {
  Tool activeTool = Tool::None;
  bool hasSelectedPick = false;
  bool camControlsExpanded = false;
  bool showHoverPopover = false;
  bool hudMenuOpen = false;
  bool hudEditLayoutMode = false;
  bool diagnosticPickMode = false;
  bool anyTransientOverlayOpen() const {
    return hasSelectedPick || activeTool != Tool::None ||
           camControlsExpanded || hudMenuOpen ||
           hudEditLayoutMode || showHoverPopover ||
           diagnosticPickMode;
  }
  bool hasBackDismissibleOverlay() const {
    return diagnosticPickMode || hudEditLayoutMode ||
           showHoverPopover || hudMenuOpen ||
           camControlsExpanded || hasSelectedPick ||
           activeTool != Tool::None;
  }
  OverlayState openTool(Tool t) const {
    OverlayState s = *this;
    s.activeTool = t;
    if (t != Tool::None) {
      s.hasSelectedPick = false;
      s.camControlsExpanded = false;
      s.showHoverPopover = false;
    }
    return s;
  }
  OverlayState toggleTool(Tool t) const {
    if (activeTool == t) {
      OverlayState s = *this; s.activeTool = Tool::None;
      return s;
    }
    return openTool(t);
  }
  OverlayState openPick() const {
    OverlayState s = *this;
    s.hasSelectedPick = true;
    s.activeTool = Tool::None;
    s.camControlsExpanded = false;
    s.showHoverPopover = false;
    return s;
  }
  OverlayState dismissPick() const {
    OverlayState s = *this; s.hasSelectedPick = false;
    return s;
  }
  OverlayState setCameraControlsExpanded(bool expanded) const {
    OverlayState s = *this;
    if (expanded) {
      s.camControlsExpanded = true;
      s.activeTool = Tool::None;
      s.hasSelectedPick = false;
    } else {
      s.camControlsExpanded = false;
      s.showHoverPopover = false;
    }
    return s;
  }
  OverlayState setHoverPopoverVisible(bool visible) const {
    OverlayState s = *this; s.showHoverPopover = visible;
    return s;
  }
  OverlayState dismissTopOverlayOnBack() const {
    OverlayState s = *this;
    if (diagnosticPickMode) s.diagnosticPickMode = false;
    else if (hudEditLayoutMode) s.hudEditLayoutMode = false;
    else if (showHoverPopover) s.showHoverPopover = false;
    else if (hudMenuOpen) s.hudMenuOpen = false;
    else if (camControlsExpanded) s.camControlsExpanded = false;
    else if (hasSelectedPick) s.hasSelectedPick = false;
    else if (activeTool != Tool::None) s.activeTool = Tool::None;
    return s;
  }
  OverlayState resetForZenMode() const { return OverlayState{}; }
  bool operator==(const OverlayState& o) const {
    return activeTool == o.activeTool &&
           hasSelectedPick == o.hasSelectedPick &&
           camControlsExpanded == o.camControlsExpanded &&
           showHoverPopover == o.showHoverPopover &&
           hudMenuOpen == o.hudMenuOpen &&
           hudEditLayoutMode == o.hudEditLayoutMode &&
           diagnosticPickMode == o.diagnosticPickMode;
  }
};
/* WorldScreen Esc/Back order incl. shared media (not in
 * coordinator state): diagnostic, edit, hover, menu, camera,
 * sharedMedia, pick, tool. Returns step index or -1. */
inline int32_t worldDismissStep(const OverlayState& s,
                                bool sharedMedia) {
  if (s.diagnosticPickMode) return 0;
  if (s.hudEditLayoutMode) return 1;
  if (s.showHoverPopover) return 2;
  if (s.hudMenuOpen) return 3;
  if (s.camControlsExpanded) return 4;
  if (sharedMedia) return 5;
  if (s.hasSelectedPick) return 6;
  if (s.activeTool != Tool::None) return 7;
  return -1;
}

/* D-C472-4: WCAG contrast over sRGB triples (0..255). */
struct Rgb { int32_t r, g, b; };
inline double linearChannel(int32_t v) {
  double c = v / 255.0;
  return c <= 0.03928 ? c / 12.92
                      : std::pow((c + 0.055) / 1.055, 2.4);
}
inline double luminance(Rgb c) {
  return 0.2126 * linearChannel(c.r) +
         0.7152 * linearChannel(c.g) +
         0.0722 * linearChannel(c.b);
}
inline double contrastRatio(Rgb a, Rgb b) {
  double la = luminance(a), lb = luminance(b);
  double hi = std::max(la, lb), lo = std::min(la, lb);
  return (hi + 0.05) / (lo + 0.05);
}
inline Rgb bestOnColor(Rgb container, Rgb preferred,
                       Rgb alternate,
                       double minRatio = kWcagAaText) {
  if (contrastRatio(preferred, container) >= minRatio)
    return preferred;
  if (contrastRatio(alternate, container) >= minRatio)
    return alternate;
  Rgb black{0, 0, 0}, white{255, 255, 255};
  return contrastRatio(black, container) >=
                 contrastRatio(white, container)
             ? black : white;
}

/* D-C472-3: ThemedHudSurface plan from cycle-468 tokens. */
using Chrome = shellchrome::Chrome;
enum class RefBg : int32_t {
  Override, Black, Background, SurfaceContainerHigh, StyleContainer
};
inline RefBg referenceBackground(Chrome c, bool hasOverride) {
  if (hasOverride) return RefBg::Override;
  if (c == Chrome::LcarsSplitFrame) return RefBg::Black;
  if (c == Chrome::BottomTerminal || c == Chrome::PipBoy)
    return RefBg::Background;
  if (c == Chrome::LiquidGlass)
    return RefBg::SurfaceContainerHigh;
  return RefBg::StyleContainer;
}
enum class Decorator : int32_t {
  None, LiquidGlass, PipBrackets, BevelFrame, AeroGloss
};
struct SurfacePlan {
  Decorator decorator;
  int32_t tonalElevation, shadowElevation;
  bool topStripShown;
  int32_t topStripHeight;
  bool containerIsOverride, borderIsOverride;
};
inline SurfacePlan surfacePlan(Chrome c, bool hasContainerOverride,
                               bool hasBorderOverride,
                               bool showTopStrip) {
  const auto* st = shellchrome::panelStyle(c);
  SurfacePlan p{Decorator::None, 0, 0, false, 0,
                hasContainerOverride, hasBorderOverride};
  if (!st) return p;
  switch (c) {
    case Chrome::LiquidGlass:
      if (!hasContainerOverride) p.decorator = Decorator::LiquidGlass;
      break;
    case Chrome::PipBoy: p.decorator = Decorator::PipBrackets; break;
    case Chrome::WinampClassic:
    case Chrome::Win95Classic: p.decorator = Decorator::BevelFrame; break;
    case Chrome::FrutigerAero: p.decorator = Decorator::AeroGloss; break;
    default: break;
  }
  if (st->elevated) { p.tonalElevation = 6; p.shadowElevation = 8; }
  p.topStripHeight = st->topStripDp;
  p.topStripShown = showTopStrip && st->topStripDp > 0;
  return p;
}
/* Liquid-glass / bevel / gloss geometry constants. */
inline constexpr double kLiquidAlpha = 0.82;
inline constexpr double kLiquidRefraction = 0.95;
inline constexpr int32_t kBevelThickness = 2;
inline constexpr int32_t kAeroGlossRadius = 14;

/* D-C472-5: persistent overlay geometry/labels, exact. */
struct OverlaySpec {
  const char* tag; int32_t width, minWidth, maxWidth;
  int32_t minHeight; bool topStrip;
};
inline constexpr OverlaySpec kOverlays[] = {
  {"world_minimap_overlay", 196, 0, 0, 0, true},
  {"world_autopilot_strip", 0, 0, 196, 48, false},
  {"world_performance_monitor_overlay", 0, 240, 360, 0, true},
  {"world_camera_controls_panel", 0, 248, 336, 0, true},
  {"world_hover_popover", 0, 240, 300, 0, false},
  {"mcp_approval_card", 0, 0, 460, 0, true},
  {"world_mcp_kill_switch_chip", 0, 48, 0, 48, false},
};
inline constexpr int32_t kOverlayCount = 7;
inline const OverlaySpec* overlaySpec(const char* tag) {
  for (auto& o : kOverlays)
    if (std::string(o.tag) == tag) return &o;
  return nullptr;
}
inline std::string killChipLabel(bool engaged, int32_t pending) {
  if (engaged) return "MCP Halted";
  if (pending > 0) return "Kill MCP (" + std::to_string(pending) + ")";
  return "Kill MCP";
}
inline const char* killChipDescription(bool engaged) {
  return engaged ? "MCP Halted" : "MCP Emergency Kill Switch";
}
inline const char* killChipState(bool engaged) {
  return engaged ? "Halted" : "Active";
}
/* Approval accent/border: error at <=10 s, else primary. */
inline bool approvalUrgent(int64_t remainingSec) {
  return remainingSec <= 10;
}
inline constexpr double kApprovalBorderWidth = 1.5;
inline constexpr int32_t kApprovalPadding = 14;
inline const char* rotateLabel(bool rotateWithCamera) {
  return rotateWithCamera ? "Cam" : "N\xE2\x86\x91";
}
inline const char* rotateState(bool rotateWithCamera) {
  return rotateWithCamera ? "Rotate with camera" : "North up";
}
inline bool rotateChecked(bool rotateWithCamera) {
  return !rotateWithCamera;
}
/* ThemedHudChip row: centred, spacing 6, padding 12x8. */
inline constexpr int32_t kChipSpacing = 6;
inline constexpr int32_t kChipPadH = 12;
inline constexpr int32_t kChipPadV = 8;
inline constexpr bool kChipCentered = true;

inline bool planOk(bool clearance, bool exclusivity,
                   bool surface, bool contrast, bool overlays,
                   bool targets, bool desktop, bool noCopy) {
  return clearance && exclusivity && surface && contrast &&
         overlays && targets && desktop && noCopy;
}
}  // namespace linkpoint::hudslot
