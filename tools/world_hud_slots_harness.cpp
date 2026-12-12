/* world_hud_slots_harness — cycle 484 (PR #278). */
#include "linkpoint_base.h"
#include "linkpoint_linux/WorldHudSlots.h"
#include <cmath>
#include <cstdio>
#include <string>
using namespace linkpoint::hudslots;
static int checks = 0, failures = 0;
static void ck(const char* n, long long got,
               long long want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %lld want %lld\n", n,
                got, want); }
  else std::printf("[ok] %s\n", n);
}
static void cks(const char* n, std::string_view got,
                const char* want) {
  ck(n, got == want ? 1 : 0, 1);
}
int main() {
  ck("pr files", kPrFiles, 19);
  ck("pr additions", kPrAdditions, 2243);
  ck("pr deletions", kPrDeletions, 1947);
  ck("min target", kMinTargetDp, 48);
  ck("slots", kSlotCount, 4);
  ck("top pills", kTopPillCount, 3);
  ck("compact width", kCompactWidthDp, 600);
  ck("joy compact", kJoystickCompactDp, 112);
  ck("joy wide", kJoystickWideDp, 136);
  cks("placement key", kPlacementKey,
      "thumbstick_placement");
  /* placement parse/labels */
  ck("fromKey left", (int)placementFromKey("left"),
     (int)ThumbstickPlacement::Left);
  ck("fromKey right", (int)placementFromKey("right"),
     (int)ThumbstickPlacement::Right);
  ck("fromKey auto", (int)placementFromKey("auto_hide"),
     (int)ThumbstickPlacement::AutoHide);
  ck("fromKey empty", (int)placementFromKey(""),
     (int)ThumbstickPlacement::Left);
  ck("fromKey unknown", (int)placementFromKey("x"),
     (int)ThumbstickPlacement::Left);
  ck("fromKey trim/case",
     (int)placementFromKey("  Right "),
     (int)ThumbstickPlacement::Right);
  cks("name left", placementName(
      ThumbstickPlacement::Left), "LEFT");
  cks("name auto", placementName(
      ThumbstickPlacement::AutoHide), "AUTO_HIDE");
  cks("label auto", placementLabel(
      ThumbstickPlacement::AutoHide), "Auto-Hide");
  cks("short auto", placementShortLabel(
      ThumbstickPlacement::AutoHide), "Auto");
  cks("label right", placementLabel(
      ThumbstickPlacement::Right), "Right");
  /* slot mirroring */
  auto l = resolveSlots(ThumbstickPlacement::Left);
  ck("left pad corner", (int)l.padCorner,
     (int)Corner::BottomStart);
  ck("left pad align", (int)l.padAlign,
     (int)HAlign::Start);
  ck("left camfly corner", (int)l.camFlyCorner,
     (int)Corner::BottomEnd);
  ck("left camfly align", (int)l.camFlyAlign,
     (int)HAlign::End);
  ck("left autohide", l.autoHideWhenIdle, 0);
  auto r = resolveSlots(ThumbstickPlacement::Right);
  ck("right pad corner", (int)r.padCorner,
     (int)Corner::BottomEnd);
  ck("right camfly corner", (int)r.camFlyCorner,
     (int)Corner::BottomStart);
  ck("right autohide", r.autoHideWhenIdle, 0);
  auto a = resolveSlots(ThumbstickPlacement::AutoHide);
  ck("auto pad corner", (int)a.padCorner,
     (int)Corner::BottomStart);
  ck("auto camfly corner", (int)a.camFlyCorner,
     (int)Corner::BottomEnd);
  ck("auto autohide", a.autoHideWhenIdle, 1);
  /* banner priority */
  ck("banner none", (int)selectBanner({}),
     (int)BannerKind::None);
  BannerInputs all{true,true,true,true,true,true,true};
  ck("banner hud first", (int)selectBanner(all),
     (int)BannerKind::HudAdjust);
  all.hudAdjust = false;
  ck("banner diag", (int)selectBanner(all),
     (int)BannerKind::DiagnosticPick);
  all.diagnosticPick = false;
  ck("banner mcp", (int)selectBanner(all),
     (int)BannerKind::McpApproval);
  all.mcpApproval = false;
  ck("banner lovense", (int)selectBanner(all),
     (int)BannerKind::LovenseConsent);
  all.lovenseConsent = false;
  ck("banner fallback", (int)selectBanner(all),
     (int)BannerKind::RenderFallback);
  all.renderFallback = false;
  ck("banner autopilot", (int)selectBanner(all),
     (int)BannerKind::Autopilot);
  all.autopilot = false;
  ck("banner capture", (int)selectBanner(all),
     (int)BannerKind::CaptureStatus);
  /* banner gating */
  BannerRaw raw; raw.zen = true; raw.mcpPending = true;
  raw.lovenseEnabled = true; raw.lovensePending = true;
  raw.captureBlank = false;
  auto g = gateBanner(raw);
  ck("zen mcp visible", g.mcpApproval, 1);
  ck("zen lovense suppressed", g.lovenseConsent, 0);
  ck("zen capture suppressed", g.captureStatus, 0);
  ck("zen banner is mcp", (int)selectBanner(g),
     (int)BannerKind::McpApproval);
  BannerRaw raw2; raw2.doNotDisturb = true;
  raw2.lovenseEnabled = true; raw2.lovensePending = true;
  ck("dnd lovense suppressed",
     gateBanner(raw2).lovenseConsent, 0);
  BannerRaw raw3; raw3.hudEditLayout = true;
  ck("hud needs displayed", gateBanner(raw3).hudAdjust,
     0);
  raw3.hasDisplayedHud = true;
  ck("hud gated on", gateBanner(raw3).hudAdjust, 1);
  BannerRaw raw4; raw4.hasWaypoint = true;
  ck("autopilot waypoint", gateBanner(raw4).autopilot,
     1);
  BannerRaw raw5; raw5.autopilotIdle = false;
  ck("autopilot busy", gateBanner(raw5).autopilot, 1);
  /* coverage model */
  double cov = chromeCoverage(390, 844);
  ck("coverage <=15%", cov <= kCoverageLimit, 1);
  ck("coverage ~14.83%",
     (long long)std::llround(cov * 10000), 1483);
  ck("coverage degenerate", chromeCoverage(0, 844),
     1);
  ck("coverage degenerate h", chromeCoverage(390, 0),
     1);
  ck("coverage wide joy bigger",
     chromeCoverage(800, 600) >
     chromeCoverage(800, 600, 112), 1);
  ck("coverage clamped", chromeCoverage(100, 100),
     1);
  /* slot plan */
  SlotInputs si; si.minimapVisible = true;
  auto p = planSlots(si);
  ck("insets always", p.insetsApplied, 1);
  ck("top-start visible", p.topStartVisible, 1);
  ck("top-end visible", p.topEndVisible, 1);
  ck("bottom visible", p.bottomVisible, 1);
  ck("chat visible", p.chatVisible, 1);
  ck("clearance chat", p.bottomClearanceDp, 70);
  ck("joy phone", p.joystickDiameterDp, 112);
  ck("minimap shown", p.showMinimap, 1);
  ck("no sheet", p.anySheetExpanded, 0);
  SlotInputs zen; zen.zen = true;
  zen.minimapVisible = true;
  auto pz = planSlots(zen);
  ck("zen insets still", pz.insetsApplied, 1);
  ck("zen top-start hidden", pz.topStartVisible, 0);
  ck("zen top-end kept", pz.topEndVisible, 1);
  ck("zen bottom hidden", pz.bottomVisible, 0);
  ck("zen chat hidden", pz.chatVisible, 0);
  ck("zen clearance", pz.bottomClearanceDp, 16);
  ck("zen minimap hidden", pz.showMinimap, 0);
  SlotInputs sheet; sheet.camExpanded = true;
  sheet.minimapVisible = true;
  auto ps = planSlots(sheet);
  ck("cam sheet expanded", ps.anySheetExpanded, 1);
  ck("cam sheet hides minimap", ps.showMinimap, 0);
  ck("cam sheet visible", ps.camSheetVisible, 1);
  SlotInputs tool; tool.activeToolNone = false;
  tool.minimapVisible = true;
  ck("tool hides minimap", planSlots(tool).showMinimap,
     0);
  SlotInputs pick; pick.hasPick = true;
  pick.camExpanded = true; pick.minimapVisible = true;
  auto pp = planSlots(pick);
  ck("pick hides chat", pp.chatVisible, 0);
  ck("pick hides cam sheet", pp.camSheetVisible, 0);
  ck("pick hides minimap", pp.showMinimap, 0);
  SlotInputs media; media.sharedMedia = true;
  media.minimapVisible = true;
  ck("media hides minimap",
     planSlots(media).showMinimap, 0);
  SlotInputs ime; ime.imeVisible = true;
  ck("ime hides bottom", planSlots(ime).bottomVisible,
     0);
  SlotInputs wide; wide.widthDp = 800;
  ck("joy wide plan", planSlots(wide).joystickDiameterDp,
     136);
  SlotInputs rlva; rlva.minimapVisible = true;
  rlva.rlvaCanShowMinimap = false;
  ck("rlva hides minimap", planSlots(rlva).showMinimap,
     0);
  /* tool catalogue */
  ck("daily count dev", countSection(ToolSection::Daily,
     true), 9);
  ck("daily count nodev",
     countSection(ToolSection::Daily, false), 8);
  ck("safety count", countSection(ToolSection::Safety,
     true), 4);
  ck("more count", countSection(ToolSection::More,
     true), 4);
  ck("catalogue total", (long long)toolCatalogue().size(),
     17);
  ck("safety section none",
     safetySectionVisible(false,false,false,false), 0);
  ck("safety section rlva",
     safetySectionVisible(true,false,false,false), 1);
  ck("safety section kill",
     safetySectionVisible(false,false,false,true), 1);
  ck("pill rlva off",
     safetyPillVisible("rlva",false,true,true,true), 0);
  ck("pill panic lovense",
     safetyPillVisible("panic_stop",false,true,false,
     false), 1);
  ck("pill panic no lovense",
     safetyPillVisible("panic_stop",true,false,true,
     true), 0);
  ck("pill kill engaged",
     safetyPillVisible("kill_switch",false,false,false,
     true), 1);
  ck("pill kill clean stopped",
     safetyPillVisible("kill_switch",true,true,false,
     false), 0);
  cks("more gestures", moreDestination("GESTURES"),
      "GESTURES");
  cks("more area", moreDestination("AREA_SEARCH"),
      "AREA_SEARCH");
  cks("more mcp alias", moreDestination("MCP_CENTER"),
      "MCP_AGENT");
  cks("more diag", moreDestination("DIAGNOSTICS"),
      "DIAGNOSTICS");
  ck("more unknown", moreDestination("NOPE").empty(), 1);
  /* hover */
  ck("hover reset off", hoverResetEnabled(0.0), 0);
  ck("hover reset edge", hoverResetEnabled(0.004), 0);
  ck("hover reset on", hoverResetEnabled(0.01), 1);
  ck("hover clamp hi",
     (long long)(clampHover(2.0) * 100), 50);
  ck("hover clamp lo",
     (long long)(clampHover(-2.0) * 100), -50);
  /* plan invariant */
  ck("plan ok", planOk(2, 4, true, true, true), 1);
  ck("plan slots gap", planOk(1, 3, true, true, true),
     0);
  ck("plan banner gap", planOk(1, 4, false, true, true),
     0);
  ck("plan insets gap", planOk(1, 4, true, false, true),
     0);
  /* C ABI */
  int64_t v = 0; const char* s = nullptr; int32_t o = 0;
  ck("cabi const rc", lp_c484_hudslots_constant(0, &v),
     LP_OK);
  ck("cabi const files", v, 19);
  ck("cabi const bad", lp_c484_hudslots_constant(99, &v),
     LP_INVALID_ARGUMENT);
  ck("cabi string rc", lp_c484_hudslots_string(1, &s),
     LP_OK);
  cks("cabi string harness", s ? s : "",
      "world_hud_slots_harness");
  ck("cabi plan rc",
     lp_c484_hudslots_plan(2, 4, 1, 1, 1, &o), LP_OK);
  ck("cabi plan ok", o, 1);
  ck("cabi banner rc",
     lp_c484_hudslots_banner(0,0,1,1,1, &o), LP_OK);
  ck("cabi banner mcp", o, (int)BannerKind::McpApproval);
  ck("cabi slots rc",
     lp_c484_hudslots_slots(2, &o), LP_OK);
  ck("cabi slots autohide", o, 1);
  ck("cabi coverage rc",
     lp_c484_hudslots_coverage(390, 844, &o), LP_OK);
  ck("cabi coverage bp", o, 1483);
  std::printf("%d checks, %d failures\n", checks,
              failures);
  return failures ? 1 : 0;
}
