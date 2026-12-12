/* Mirror cycle 484 (Linux): Android PR #278 merge
 * 7ba8e83b00402c58b68d4054ed9e5ce2b42d5e48 (head
 * 979a28e9, base c66e14bc, 19f +2243/-1947): slot-
 * managed World HUD + categorized tool hub. Android
 * main had moved to b28b84cb at read time (briefed
 * cbe5c2df ancestor); PR read exact via PAT gh.py.
 * Credits c472 WorldHud coordinator (measured
 * clearance, overlay exclusivity, themed chrome),
 * c468 ShellChrome, c477 EntityA11y (>=48 targets).
 * Qt-free exact contract; Qt wiring pending.
 *
 * D-C484-1 FOUR SLOTS + INSETS: WindowInsets.
 *   safeDrawing applied UNCONDITIONALLY to the HUD
 *   container, normal and Zen alike. Slot1 top-start
 *   compact pill bar (Voice, Quick, Tools; the audio-
 *   mute chip also sits there), Slot2 top-end 1-tap
 *   Zen (+ MCP kill chip, notification badge), Slot3
 *   top-centre single banner, Slot4 bottom thumb
 *   zone: movement pad + opposing Cam/Fly cluster.
 *   Every interactive control >=48x48dp. Chat bar
 *   visible iff !zen && no pick; bottom clearance
 *   70dp with chat, else 16dp. Joystick diameter
 *   112dp when width<600dp else 136dp. Bottom pad
 *   hidden in Zen or while IME visible.
 * D-C484-2 BANNER QUEUE: TopCenterBannerKind strict
 *   priority HUD_ADJUST > DIAGNOSTIC_PICK >
 *   MCP_APPROVAL > LOVENSE_CONSENT > RENDER_FALLBACK
 *   > AUTOPILOT > CAPTURE_STATUS; at most one
 *   renders, none when all inputs false. Call-site
 *   gating: every kind requires !zen EXCEPT MCP
 *   approval (visible in Zen); Lovense consent also
 *   requires !doNotDisturb && enabled && pending
 *   prompts; autopilot = waypoint or not Idle;
 *   capture = non-blank status.
 * D-C484-3 THUMBSTICK PLACEMENT: ThumbstickPlacement
 *   LEFT/RIGHT/AUTO_HIDE, labels Left/Right/
 *   Auto-Hide, short Left/Right/Auto. fromKey trims,
 *   case-insensitive name match, else LEFT (null and
 *   unknown included). Persisted Prefs key
 *   "thumbstick_placement" as enum name; ViewerHost
 *   StateFlow seeded from prefs, setter persists
 *   then publishes. resolve(): LEFT pad BottomStart/
 *   Start, CamFly BottomEnd/End, autoHide=false;
 *   RIGHT mirrored; AUTO_HIDE = LEFT corners with
 *   autoHideWhenIdle=true. Auto-hide UI: reveal
 *   button when hidden, hide button when shown,
 *   movementPadRevealed starts false and resets on
 *   Zen-mode change. QuickPrefs exposes the three
 *   placements (quick_prefs_thumbstick_*).
 * D-C484-4 CHROME COVERAGE MODEL: defaultChrome
 *   CoverageFraction(w,h,joy=112 if w<600 else 136):
 *   non-positive viewport => 1. Areas: top-start
 *   210x48, Zen 48x48, joystick circle pi*(d/2)^2,
 *   style toggle 48x48, Cam/Fly 132x48, chat bar
 *   min(max(w-16,0),680)x48; sum/(w*h) clamped
 *   0..1. 390x844 => ~0.1483 <= 0.15 guardrail
 *   (>=85% unobstructed viewport claim).
 * D-C484-5 CAM + TOOLS SHEETS: Cam ModalBottomSheet
 *   (world_cam_bottom_sheet, skipPartiallyExpanded,
 *   shown iff !zen && no pick && camControlsExpanded)
 *   replaces floating 336dp camera panel + 300dp
 *   hover popover: Camera Mode (Follow/Free Orbit/
 *   Pan Only/Mouselook), Angle Presets (+custom
 *   set/my angle, bookmarks only when non-empty),
 *   Zoom & Pitch steppers, Hover Height single
 *   canonical home (slider -0.5..+0.5m, +/-0.01m,
 *   reset enabled iff |h|>0.004, zero-snap band
 *   |h|<0.005). Tools ModalBottomSheet
 *   (world_tools_drawer; other tools
 *   world_active_tool_sheet; dismiss => NONE)
 *   replaces flat 13-chip FlowRow + top drawers:
 *   (i) In-World Daily 3-column 48dp grid: Photo,
 *   Poser, Mini-Map, AO, Quick-Touch, Teleports
 *   (+expandable searchable teleport history),
 *   Body Shape, Stats, Inspect (developer mode
 *   only); toggles carry ON/slot suffixes, Mini-Map
 *   enabling closes the sheet. (ii) Safety &
 *   Integrations, section shown iff rlvaEnabled ||
 *   lovenseEnabled || mcpRunning || killEngaged:
 *   RLVa (count suffix when restrictions non-empty),
 *   Lovense (+Paused) and destructive Panic Stop
 *   (lovense enabled), destructive Kill Switch
 *   (MCP running or engaged; triggers with source
 *   "World Tools", closes sheet) -- <=2 taps claim.
 *   (iii) Open in More: Gestures/Area Search/MCP
 *   Agent/Diagnostics pills close sheet and route
 *   onOpenMoreDestination("GESTURES"|"AREA_SEARCH"|
 *   "MCP_AGENT"|"DIAGNOSTICS") to canonical
 *   MoreScreen; Root sets returnTab=WORLD first
 *   (1-tap Return to World); "MCP_CENTER" aliases
 *   to MCP_AGENT. anyBottomSheetExpanded =
 *   camExpanded || activeTool!=NONE || pick ||
 *   sharedMedia; showMinimap = !anyBottomSheet
 *   Expanded (further gated !zen, visible, RLVa).
 *   Duplicates removed: world_stand_up_chip (keep
 *   bottom world_stand_up_button), world_camera_
 *   mode_chip, QuickPrefs Movement Style/Joystick
 *   Axis/Always Run/Flight/Hover/Camera Presets
 *   (retains Presence, Thumbstick, Sky & Lighting,
 *   Graphics & Performance); 6 orphan strings pruned
 *   (hover chip/panel/close, camera panel title +2).
 * D-C484-6 LINUX/Qt + DEFECTS NOT COPIED: desktop
 *   translation, never bottom-sheet/Compose copy:
 *   Filament-Vulkan viewport central widget; Slot1
 *   QToolBar, Slot2 corner toolbar, Slot3 single
 *   banner strip under the toolbar (role=alert for
 *   approvals/consent), Slot4 bottom dock corners
 *   mirrored by the same placement enum persisted
 *   in QSettings key thumbstick_placement, shared
 *   across windows, keyboard-first (Tab order slot
 *   order, Esc closes sheet/dock, shortcuts for
 *   Tools/Cam/Zen), AT-SPI names = labels, >=48
 *   logical-px targets, Cam/Tools as QDockWidget/
 *   QDialog (resizable, non-modal where safe),
 *   insets = available-geometry/panel struts
 *   applied in Zen too. Defects recorded, Linux
 *   hardens: (a) coverage is a MODEL, not measured
 *   -- omits mute chip, stats strip, stand button,
 *   XR/beacon chips, banner, minimap, insets and
 *   padding, so 14.83% understates real chrome;
 *   Linux measures actual widget rects. (b)
 *   AUTO_HIDE has no idle timer -- manual reveal/
 *   hide only, revealed state survives placement
 *   and tool changes; Linux adds idle timeout +
 *   reset on placement change. (c) "Queue" has no
 *   queueing/aging -- lower banners starve while a
 *   higher one persists, and Lovense consent is
 *   Zen/DND-suppressed while MCP approval is not;
 *   Linux never suppresses consent/safety banners
 *   and ages capture status out. (d) safety pills
 *   keyed on config-enabled, not active output --
 *   Panic Stop vanishes if Lovense disabled while
 *   output active; Kill Switch absent when MCP
 *   stopped-but-engaged is covered, stopped-clean
 *   has no pill; <=2 taps fails in Zen (Tools pill
 *   hidden). (e) QuickPrefs dedup orphans Always
 *   Run / Joystick Axis (no canonical surface in
 *   this PR; pad keeps style toggle + Fly cluster).
 *   (f) source-contract tests assert substrings,
 *   not rendered layout; on-device rendering
 *   explicitly not executed in the PR. */
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace linkpoint::hudslots {

inline constexpr int kPrFiles = 19;
inline constexpr int kPrAdditions = 2243;
inline constexpr int kPrDeletions = 1947;
inline constexpr int kMinTargetDp = 48;
inline constexpr int kCompactWidthDp = 600;
inline constexpr int kJoystickCompactDp = 112;
inline constexpr int kJoystickWideDp = 136;
inline constexpr int kChatClearanceDp = 70;
inline constexpr int kNoChatClearanceDp = 16;
inline constexpr double kCoverageLimit = 0.15;
inline constexpr int kSlotCount = 4;
inline constexpr int kTopPillCount = 3;
inline constexpr double kHoverMinM = -0.5;
inline constexpr double kHoverMaxM = 0.5;
inline constexpr double kHoverStepM = 0.01;
inline constexpr const char* kPlacementKey =
    "thumbstick_placement";

enum class ThumbstickPlacement { Left, Right, AutoHide };

inline std::string_view placementName(
    ThumbstickPlacement p) {
  switch (p) {
    case ThumbstickPlacement::Right: return "RIGHT";
    case ThumbstickPlacement::AutoHide:
      return "AUTO_HIDE";
    default: return "LEFT";
  }
}
inline std::string_view placementLabel(
    ThumbstickPlacement p) {
  switch (p) {
    case ThumbstickPlacement::Right: return "Right";
    case ThumbstickPlacement::AutoHide:
      return "Auto-Hide";
    default: return "Left";
  }
}
inline std::string_view placementShortLabel(
    ThumbstickPlacement p) {
  switch (p) {
    case ThumbstickPlacement::Right: return "Right";
    case ThumbstickPlacement::AutoHide: return "Auto";
    default: return "Left";
  }
}
/* fromKey: trim, case-insensitive, default LEFT. */
inline ThumbstickPlacement placementFromKey(
    std::string_view raw) {
  while (!raw.empty() && (raw.front() == ' ' ||
         raw.front() == '\t')) raw.remove_prefix(1);
  while (!raw.empty() && (raw.back() == ' ' ||
         raw.back() == '\t')) raw.remove_suffix(1);
  auto eq = [&](std::string_view want) {
    if (raw.size() != want.size()) return false;
    for (size_t i = 0; i < raw.size(); i++) {
      char a = raw[i], b = want[i];
      if (a >= 'a' && a <= 'z') a = char(a - 32);
      if (a != b) return false;
    }
    return true;
  };
  if (eq("RIGHT")) return ThumbstickPlacement::Right;
  if (eq("AUTO_HIDE"))
    return ThumbstickPlacement::AutoHide;
  return ThumbstickPlacement::Left;
}

enum class Corner { BottomStart, BottomEnd };
enum class HAlign { Start, End };
struct BottomSlots {
  Corner padCorner; HAlign padAlign;
  Corner camFlyCorner; HAlign camFlyAlign;
  bool autoHideWhenIdle;
};
inline BottomSlots resolveSlots(ThumbstickPlacement p) {
  if (p == ThumbstickPlacement::Right)
    return {Corner::BottomEnd, HAlign::End,
            Corner::BottomStart, HAlign::Start, false};
  return {Corner::BottomStart, HAlign::Start,
          Corner::BottomEnd, HAlign::End,
          p == ThumbstickPlacement::AutoHide};
}

enum class BannerKind { None, HudAdjust,
  DiagnosticPick, McpApproval, LovenseConsent,
  RenderFallback, Autopilot, CaptureStatus };
struct BannerInputs {
  bool hudAdjust = false, diagnosticPick = false,
       mcpApproval = false, lovenseConsent = false,
       renderFallback = false, autopilot = false,
       captureStatus = false;
};
inline BannerKind selectBanner(const BannerInputs& in) {
  if (in.hudAdjust) return BannerKind::HudAdjust;
  if (in.diagnosticPick)
    return BannerKind::DiagnosticPick;
  if (in.mcpApproval) return BannerKind::McpApproval;
  if (in.lovenseConsent)
    return BannerKind::LovenseConsent;
  if (in.renderFallback)
    return BannerKind::RenderFallback;
  if (in.autopilot) return BannerKind::Autopilot;
  if (in.captureStatus)
    return BannerKind::CaptureStatus;
  return BannerKind::None;
}
/* Call-site gating (D-C484-2). */
struct BannerRaw {
  bool zen = false, hudEditLayout = false,
       hasDisplayedHud = false, diagnosticPickMode =
       false, mcpPending = false, doNotDisturb =
       false, lovenseEnabled = false,
       lovensePending = false, renderFallback = false,
       hasWaypoint = false, autopilotIdle = true,
       captureBlank = true;
};
inline BannerInputs gateBanner(const BannerRaw& r) {
  BannerInputs in;
  in.hudAdjust = !r.zen && r.hudEditLayout &&
                 r.hasDisplayedHud;
  in.diagnosticPick = !r.zen && r.diagnosticPickMode;
  in.mcpApproval = r.mcpPending; /* Zen-visible */
  in.lovenseConsent = !r.zen && !r.doNotDisturb &&
      r.lovenseEnabled && r.lovensePending;
  in.renderFallback = !r.zen && r.renderFallback;
  in.autopilot = !r.zen &&
      (r.hasWaypoint || !r.autopilotIdle);
  in.captureStatus = !r.zen && !r.captureBlank;
  return in;
}

inline double chromeCoverage(double w, double h,
                             double joy = -1) {
  if (w <= 0 || h <= 0) return 1.0;
  if (joy < 0) joy = w < kCompactWidthDp
      ? kJoystickCompactDp : kJoystickWideDp;
  const double pi = 3.141592653589793;
  double chatW = w - 16;
  if (chatW < 0) chatW = 0;
  if (chatW > 680) chatW = 680;
  double total = 210.0 * 48 + 48.0 * 48 +
      pi * (joy / 2) * (joy / 2) + 48.0 * 48 +
      132.0 * 48 + chatW * 48;
  double f = total / (w * h);
  return f < 0 ? 0 : (f > 1 ? 1 : f);
}

struct SlotInputs {
  bool zen = false, imeVisible = false,
       camExpanded = false, activeToolNone = true,
       hasPick = false, sharedMedia = false,
       minimapVisible = false, rlvaCanShowMinimap =
       true;
  int widthDp = 390;
};
struct SlotPlan {
  bool insetsApplied = true; /* unconditional */
  bool topStartVisible, topEndVisible, bottomVisible,
       chatVisible, anySheetExpanded, showMinimap,
       camSheetVisible;
  int bottomClearanceDp, joystickDiameterDp;
};
inline SlotPlan planSlots(const SlotInputs& in) {
  SlotPlan p;
  p.topStartVisible = !in.zen;
  p.topEndVisible = true; /* Zen toggle always */
  p.bottomVisible = !in.zen && !in.imeVisible;
  p.chatVisible = !in.zen && !in.hasPick;
  p.anySheetExpanded = in.camExpanded ||
      !in.activeToolNone || in.hasPick ||
      in.sharedMedia;
  p.showMinimap = !p.anySheetExpanded && !in.zen &&
      in.minimapVisible && in.rlvaCanShowMinimap;
  p.camSheetVisible = !in.zen && !in.hasPick &&
                      in.camExpanded;
  p.bottomClearanceDp = p.chatVisible
      ? kChatClearanceDp : kNoChatClearanceDp;
  p.joystickDiameterDp = in.widthDp < kCompactWidthDp
      ? kJoystickCompactDp : kJoystickWideDp;
  return p;
}

enum class ToolSection { Daily, Safety, More };
struct ToolEntry {
  const char* id; const char* label;
  ToolSection section; bool developerOnly;
  bool destructive;
};
inline const std::vector<ToolEntry>& toolCatalogue() {
  static const std::vector<ToolEntry> v = {
    {"photo", "Photo", ToolSection::Daily, false,
     false},
    {"poser", "Poser", ToolSection::Daily, false,
     false},
    {"minimap", "Mini-Map", ToolSection::Daily,
     false, false},
    {"ao", "AO", ToolSection::Daily, false, false},
    {"quick_touch", "Quick-Touch", ToolSection::Daily,
     false, false},
    {"teleports", "Teleports", ToolSection::Daily,
     false, false},
    {"body_shape", "Body Shape", ToolSection::Daily,
     false, false},
    {"stats", "Stats", ToolSection::Daily, false,
     false},
    {"inspect", "Inspect", ToolSection::Daily, true,
     false},
    {"rlva", "RLVa", ToolSection::Safety, false,
     false},
    {"lovense", "Lovense", ToolSection::Safety,
     false, false},
    {"panic_stop", "Panic Stop", ToolSection::Safety,
     false, true},
    {"kill_switch", "Kill Switch",
     ToolSection::Safety, false, true},
    {"gestures", "Gestures", ToolSection::More, false,
     false},
    {"area_search", "Area Search", ToolSection::More,
     false, false},
    {"mcp_agent", "MCP Agent", ToolSection::More,
     false, false},
    {"diagnostics", "Diagnostics", ToolSection::More,
     false, false},
  };
  return v;
}
inline int countSection(ToolSection s, bool devMode) {
  int n = 0;
  for (auto& t : toolCatalogue())
    if (t.section == s &&
        (devMode || !t.developerOnly)) n++;
  return n;
}
inline bool safetySectionVisible(bool rlva,
    bool lovenseEnabled, bool mcpRunning,
    bool killEngaged) {
  return rlva || lovenseEnabled || mcpRunning ||
         killEngaged;
}
inline bool safetyPillVisible(std::string_view id,
    bool rlva, bool lovenseEnabled, bool mcpRunning,
    bool killEngaged) {
  if (id == "rlva") return rlva;
  if (id == "lovense" || id == "panic_stop")
    return lovenseEnabled;
  if (id == "kill_switch")
    return mcpRunning || killEngaged;
  return false;
}
/* Canonical More destination, "" when unknown. */
inline std::string_view moreDestination(
    std::string_view raw) {
  if (raw == "GESTURES") return "GESTURES";
  if (raw == "AREA_SEARCH") return "AREA_SEARCH";
  if (raw == "MCP_AGENT" || raw == "MCP_CENTER")
    return "MCP_AGENT";
  if (raw == "DIAGNOSTICS") return "DIAGNOSTICS";
  return "";
}

inline bool hoverResetEnabled(double h) {
  return std::fabs(h) > 0.004;
}
inline double clampHover(double h) {
  return h < kHoverMinM ? kHoverMinM
       : (h > kHoverMaxM ? kHoverMaxM : h);
}

/* Linux/Qt plan invariant (D-C484-6). */
inline bool planOk(int windows, int slotsPerWindow,
                   bool bannerSingle,
                   bool insetsAlways, bool coalesced) {
  return windows >= 1 &&
         slotsPerWindow == kSlotCount && bannerSingle &&
         insetsAlways && coalesced;
}

}  // namespace linkpoint::hudslots
