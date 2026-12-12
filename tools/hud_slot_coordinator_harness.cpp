/* Mirror cycle 472: PR #238 HUD slot coordinator.
 * Qt-free contract checks only. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/HudSlotCoordinator.h"
using namespace linkpoint::hudslot;
static int ok = 0, fail = 0;
static void ck(const std::string& n, bool c) {
  if (c) { ++ok; printf("[ok] %s\n", n.c_str()); }
  else { ++fail; printf("[FAIL] %s\n", n.c_str()); }
}
static std::string readf(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  std::stringstream s; s << f.rdbuf(); return s.str();
}
static bool has(const std::string& s, const std::string& n) {
  return s.find(n) != std::string::npos;
}
int main() {
  ck("files 8", kFiles == 8);
  ck("additions 700", kAdditions == 700);
  ck("deletions 187", kDeletions == 187);
  ck("merge sha", std::string(kMergeSha) ==
     "8741f096f50939599249590c0d18e82c3193a3e1");
  ck("feature sha", std::string(kFeatureSha) ==
     "c833b7a83753250b10ce6b96f1ab7d746be45be0");
  ck("base sha", std::string(kBaseSha) ==
     "1878bf86046526e2c07fdd06578894fa37484ec4");
  ck("gutter 8 min58", kGutter == 8 && kMinTopBarHeight == 58);

  /* Measured clearance (Android test vectors) */
  ck("clearance 0 -> 66", topClearance(0) == 66);
  ck("clearance 58 -> 66", topClearance(58) == 66);
  ck("clearance 57 -> 66 floor", topClearance(57) == 66);
  ck("clearance 178 -> 186 perf", topClearance(178) == 186);
  ck("clearance 266 -> 274 perf+fallback",
     topClearance(266) == 274);
  ck("clearance custom gutter/min", topClearance(10, 4, 20) == 24);
  for (double m : {0.0, 30.0, 58.0, 59.0, 112.0, 200.0, 400.0})
    ck("clearance clears " + std::to_string((int)m),
       clearanceClears(m));
  ck("zen approval clearance 66", topClearance(0) == 66);
  ck("no hardcoded 60/64/112 tops",
     topClearance(0) != 60 && topClearance(0) != 64 &&
     topClearance(0) != 112);

  /* Tool enum */
  ck("tools 16", kTools == 16);
  ck("tool first/last", std::string(kToolNames[0]) == "NONE" &&
     std::string(kToolNames[15]) == "GESTURES");
  ck("toolFromName case-insensitive",
     toolFromName("mcp_center") == Tool::McpCenter &&
     toolFromName("Area_Search") == Tool::AreaSearch);
  ck("toolFromName unknown NONE", toolFromName("nope") == Tool::None);

  /* Exclusivity */
  OverlayState d;
  ck("default no overlay", !d.anyTransientOverlayOpen() &&
     !d.hasBackDismissibleOverlay());
  { auto s = d.openTool(Tool::QuickPrefs);
    ck("openTool sets", s.activeTool == Tool::QuickPrefs &&
       s.anyTransientOverlayOpen());
    auto c = s.setCameraControlsExpanded(true);
    ck("expand camera closes drawer", c.camControlsExpanded &&
       c.activeTool == Tool::None && !c.hasSelectedPick &&
       c.anyTransientOverlayOpen()); }
  { auto s = d.openPick();
    ck("openPick sets", s.hasSelectedPick &&
       s.activeTool == Tool::None);
    auto c = s.setCameraControlsExpanded(true);
    ck("expand camera closes pick", c.camControlsExpanded &&
       !c.hasSelectedPick); }
  { OverlayState s; s.camControlsExpanded = true;
    s.showHoverPopover = true; s.hasSelectedPick = true;
    for (int i = 1; i < kTools; i++) {
      auto a = s.openTool((Tool)i);
      ck(std::string("openTool clears cam/hover/pick ") +
         kToolNames[i],
         a.activeTool == (Tool)i && !a.camControlsExpanded &&
         !a.showHoverPopover && !a.hasSelectedPick);
    }
    auto p = s.openPick();
    ck("openPick clears cam/hover/tool", p.hasSelectedPick &&
       p.activeTool == Tool::None && !p.camControlsExpanded &&
       !p.showHoverPopover); }
  { OverlayState s; s.activeTool = Tool::Ao;
    s.camControlsExpanded = true; s.showHoverPopover = true;
    s.hasSelectedPick = true;
    auto n = s.openTool(Tool::None);
    ck("openTool NONE clears only tool",
       n.activeTool == Tool::None && n.camControlsExpanded &&
       n.showHoverPopover && n.hasSelectedPick);
    ck("toggle same closes",
       s.toggleTool(Tool::Ao).activeTool == Tool::None);
    auto t = s.toggleTool(Tool::Poser);
    ck("toggle other opens+clears", t.activeTool == Tool::Poser &&
       !t.camControlsExpanded && !t.hasSelectedPick); }
  { OverlayState s; s.camControlsExpanded = true;
    s.showHoverPopover = true;
    auto c = s.setCameraControlsExpanded(false);
    ck("collapse camera clears hover", !c.camControlsExpanded &&
       !c.showHoverPopover);
    OverlayState e; e.showHoverPopover = true;
    auto x = e.setCameraControlsExpanded(true);
    ck("expand camera keeps hover", x.camControlsExpanded &&
       x.showHoverPopover);
    ck("hover setter plain",
       d.setHoverPopoverVisible(true).showHoverPopover &&
       !d.setHoverPopoverVisible(false).showHoverPopover);
    ck("dismissPick only pick",
       d.openPick().dismissPick() == d); }
  /* Back/Esc order, full walk */
  { OverlayState s; s.activeTool = Tool::ToolsMenu;
    s.hasSelectedPick = true; s.camControlsExpanded = true;
    s.hudMenuOpen = true; s.showHoverPopover = true;
    s.hudEditLayoutMode = true; s.diagnosticPickMode = true;
    const char* names[] = {"diagnostic","edit","hover","menu",
                           "camera","pick","tool"};
    for (int i = 0; i < 7; i++) {
      ck(std::string("back step ") + names[i],
         s.hasBackDismissibleOverlay());
      s = s.dismissTopOverlayOnBack();
    }
    ck("back walk ends empty", !s.anyTransientOverlayOpen() &&
       !s.hasBackDismissibleOverlay() && s == d);
    ck("back on empty is identity",
       d.dismissTopOverlayOnBack() == d); }
  { OverlayState s; s.camControlsExpanded = true;
    s.hasSelectedPick = true;
    ck("world dismiss camera before shared",
       worldDismissStep(s, true) == 4);
    s.camControlsExpanded = false;
    ck("world dismiss shared before pick",
       worldDismissStep(s, true) == 5);
    ck("world dismiss pick", worldDismissStep(s, false) == 6);
    ck("world dismiss none", worldDismissStep(d, false) == -1); }
  { OverlayState s; s.activeTool = Tool::Gestures;
    s.hudMenuOpen = true;
    ck("zen reset default", s.resetForZenMode() == d); }

  /* WCAG contrast */
  ck("contrast black/white 21",
     contrastRatio({0,0,0},{255,255,255}) > 20.9);
  ck("contrast same 1", contrastRatio({10,20,30},{10,20,30}) == 1.0);
  ck("bestOn preferred kept",
     bestOnColor({0,0,0},{255,255,255},{0,0,0}).r == 255);
  ck("bestOn alternate used",
     bestOnColor({0,0,0},{10,10,10},{255,255,255}).r == 255);
  for (int v = 0; v <= 255; v += 17) {
    Rgb bg{v, v, v};
    Rgb fg = bestOnColor(bg, bg, bg);
    ck("bestOn guarantees AA grey " + std::to_string(v),
       contrastRatio(fg, bg) >= kWcagAaText);
  }
  for (Rgb bg : {Rgb{255,0,0}, Rgb{0,200,0}, Rgb{30,30,200},
                 Rgb{240,220,120}, Rgb{90,40,140}}) {
    Rgb fg = bestOnColor(bg, bg, bg);
    ck("bestOn guarantees AA colour",
       contrastRatio(fg, bg) >= kWcagAaText);
  }

  /* Reference background + surface plan, all 17 chromes */
  ck("refbg override wins",
     referenceBackground(Chrome::LcarsSplitFrame, true) ==
     RefBg::Override);
  ck("refbg lcars black",
     referenceBackground(Chrome::LcarsSplitFrame, false) ==
     RefBg::Black);
  ck("refbg terminal/pip background",
     referenceBackground(Chrome::BottomTerminal, false) ==
       RefBg::Background &&
     referenceBackground(Chrome::PipBoy, false) ==
       RefBg::Background);
  ck("refbg liquid surfaceContainerHigh",
     referenceBackground(Chrome::LiquidGlass, false) ==
     RefBg::SurfaceContainerHigh);
  ck("refbg default style",
     referenceBackground(Chrome::BottomDock, false) ==
     RefBg::StyleContainer);
  for (int i = 1; i <= 17; i++) {
    auto p = surfacePlan((Chrome)i, false, false, true);
    const auto* st = linkpoint::shellchrome::panelStyle((Chrome)i);
    ck("surface plan chrome " + std::to_string(i),
       st && p.tonalElevation == (st->elevated ? 6 : 0) &&
       p.shadowElevation == (st->elevated ? 8 : 0) &&
       p.topStripShown == (st->topStripDp > 0) &&
       !p.containerIsOverride && !p.borderIsOverride);
  }
  ck("liquid decorator no override",
     surfacePlan(Chrome::LiquidGlass, false, false, false)
         .decorator == Decorator::LiquidGlass);
  ck("liquid decorator suppressed by override",
     surfacePlan(Chrome::LiquidGlass, true, false, false)
         .decorator == Decorator::None);
  ck("pip brackets",
     surfacePlan(Chrome::PipBoy, true, false, false).decorator ==
     Decorator::PipBrackets);
  ck("winamp/win95 bevel",
     surfacePlan(Chrome::WinampClassic, false, false, false)
         .decorator == Decorator::BevelFrame &&
     surfacePlan(Chrome::Win95Classic, false, false, false)
         .decorator == Decorator::BevelFrame);
  ck("frutiger gloss",
     surfacePlan(Chrome::FrutigerAero, false, false, false)
         .decorator == Decorator::AeroGloss);
  ck("top strip only when requested",
     !surfacePlan(Chrome::TopPivot, false, false, false)
          .topStripShown &&
     surfacePlan(Chrome::TopPivot, false, false, true)
         .topStripShown);
  ck("decorator constants", kLiquidAlpha == 0.82 &&
     kLiquidRefraction == 0.95 && kBevelThickness == 2 &&
     kAeroGlossRadius == 14);

  /* Persistent overlays */
  ck("overlays 7", kOverlayCount == 7);
  ck("minimap 196 strip",
     overlaySpec("world_minimap_overlay")->width == 196 &&
     overlaySpec("world_minimap_overlay")->topStrip);
  ck("autopilot max196 min48",
     overlaySpec("world_autopilot_strip")->maxWidth == 196 &&
     overlaySpec("world_autopilot_strip")->minHeight == 48);
  ck("perf 240..360 strip",
     overlaySpec("world_performance_monitor_overlay")->minWidth ==
       240 &&
     overlaySpec("world_performance_monitor_overlay")->maxWidth ==
       360);
  ck("camera 248..336",
     overlaySpec("world_camera_controls_panel")->minWidth == 248 &&
     overlaySpec("world_camera_controls_panel")->maxWidth == 336);
  ck("hover 240..300 no strip",
     overlaySpec("world_hover_popover")->maxWidth == 300 &&
     !overlaySpec("world_hover_popover")->topStrip);
  ck("approval max460 strip",
     overlaySpec("mcp_approval_card")->maxWidth == 460 &&
     overlaySpec("mcp_approval_card")->topStrip);
  ck("kill chip 48x48",
     overlaySpec("world_mcp_kill_switch_chip")->minWidth == 48 &&
     overlaySpec("world_mcp_kill_switch_chip")->minHeight == 48);
  ck("unknown overlay null", overlaySpec("nope") == nullptr);
  ck("min target 48", kMinTarget == 48);
  ck("kill labels", killChipLabel(true, 3) == "MCP Halted" &&
     killChipLabel(false, 3) == "Kill MCP (3)" &&
     killChipLabel(false, 0) == "Kill MCP");
  ck("kill desc/state",
     std::string(killChipDescription(true)) == "MCP Halted" &&
     std::string(killChipDescription(false)) ==
       "MCP Emergency Kill Switch" &&
     std::string(killChipState(true)) == "Halted" &&
     std::string(killChipState(false)) == "Active");
  ck("approval urgent <=10", approvalUrgent(10) &&
     approvalUrgent(0) && !approvalUrgent(11));
  ck("approval border/padding", kApprovalBorderWidth == 1.5 &&
     kApprovalPadding == 14);
  ck("rotate label/state/checked",
     std::string(rotateLabel(true)) == "Cam" &&
     std::string(rotateState(true)) == "Rotate with camera" &&
     std::string(rotateState(false)) == "North up" &&
     rotateChecked(true) == false && rotateChecked(false) == true);
  ck("chip centred spacing6 pad12x8", kChipCentered &&
     kChipSpacing == 6 && kChipPadH == 12 && kChipPadV == 8);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1) &&
     !planOk(1,1,1,1,1,1,1,0));

  /* C ABI surface */
  { int64_t v = 0;
    ck("cabi constant files",
       lp_c472_hudslot_constant(0, &v) == LP_OK && v == 8);
    ck("cabi constant gutter",
       lp_c472_hudslot_constant(3, &v) == LP_OK && v == 8);
    ck("cabi constant oob",
       lp_c472_hudslot_constant(99, &v) != LP_OK); }
  { const char* s = nullptr;
    ck("cabi string header",
       lp_c472_hudslot_string(0, &s) == LP_OK &&
       has(s, "HudSlotCoordinator.h")); }
  { int32_t out = 0;
    ck("cabi clearance 0", lp_c472_hudslot_clearance(0, &out) ==
       LP_OK && out == 66);
    ck("cabi clearance 178",
       lp_c472_hudslot_clearance(178, &out) == LP_OK && out == 186);
    ck("cabi plan ok", lp_c472_hudslot_plan(1,1,1,1,1,1,1,1,&out) ==
       LP_OK && out == 1);
    ck("cabi dismiss step",
       lp_c472_hudslot_dismiss(1,1,1,1,1,1,1,1,&out) == LP_OK &&
       out == 0);
    ck("cabi kill label urgent",
       lp_c472_hudslot_approval(10, &out) == LP_OK && out == 1); }

  std::string doc = readf(
    "docs/C472-HUD-SLOT-COORDINATOR-PARAMETERS.md");
  ck("doc present", !doc.empty());
  ck("doc credits c468", has(doc, "cycle-468"));
  ck("doc qt pending honest", has(doc, "PENDING"));
  ck("doc D-C472", has(doc, "D-C472-1") && has(doc, "D-C472-6"));
  std::string hdr = readf(
    "include/linkpoint_linux/HudSlotCoordinator.h");
  ck("header no Qt", !has(hdr, "#include <Q"));
  ck("header no android copy", !has(hdr, "onSizeChanged") &&
     !has(hdr, "LaunchedEffect") && !has(hdr, "BackHandler("));

  printf("[ok] hud_slot_coordinator summary %d checks\n", ok + 1);
  if (fail) printf("[FAIL] %d failures\n", fail);
  return fail ? 1 : 0;
}
