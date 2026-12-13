/* Mirror cycle 528 harness: PR #347 measured HUD slots. */
#include "linkpoint_linux/HudLayoutSlots.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::hudslots;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }
int main() {
  ck("pr 347", kPr == 347);
  ck("merge sha", std::strcmp(kMergeSha,
     "0b6df8fa2dfe11b4496d0fd33623366b7d414af9") == 0);
  ck("head sha", std::strcmp(kHeadSha,
     "6b0493e156700b2812ff48ea60342025e193958f") == 0);
  ck("base sha", std::strcmp(kBaseSha,
     "3bb6ed93c20416397c8834dbabe09b0ec6b39301") == 0);
  ck("files/add/del", kFiles == 6 && kAdditions == 928 &&
     kDeletions == 170);
  ck("gutters 8/8", kVerticalGutter == 8 &&
     kHorizontalGutter == 8);
  ck("minimums 58/56/48", kMinTopBarHeight == 58 &&
     kMinTopEndWidth == 56 && kMinTopBannerHeight == 48);
  ck("thresholds 600/430/420/420",
     kCompactPhoneMaxWidth == 600 &&
     kNarrowActionStackMaxWidth == 430 &&
     kCompactMinimapMaxWidth == 420 &&
     kCompactChatBarMaxWidth == 420);
  ck("minimap sizes", kMinimapCompactWidth == 168 &&
     kMinimapStandardWidth == 196 &&
     kMinimapCompactCanvas == 140 &&
     kMinimapStandardCanvas == 160);
  ck("strict thresholds", isCompactPhone(599) &&
     !isCompactPhone(600) && isNarrowActionStack(429) &&
     !isNarrowActionStack(430) && isCompactMinimap(419) &&
     !isCompactMinimap(420) && isCompactChatBar(419) &&
     !isCompactChatBar(420));
  ck("nan width not compact", !isCompactPhone(NAN) &&
     !isCompactChatBar(INFINITY));

  ck("top clearance min", near(computeTopClearance(0), 66));
  ck("top clearance measured",
     near(computeTopClearance(100), 108));
  ck("top clearance nan sane",
     near(computeTopClearance(NAN), 66) &&
     near(computeTopClearance(-5), 66));
  ck("top-start padding min",
     near(computeTopStartEndPadding(0), 64));
  ck("top-start padding measured",
     near(computeTopStartEndPadding(200), 208));
  ck("minimap clearance no banner",
     near(computeMinimapTopClearance(66, 180, false), 66));
  ck("minimap clearance banner min",
     near(computeMinimapTopClearance(66, 0, true), 122));
  ck("minimap clearance banner measured",
     near(computeMinimapTopClearance(66, 180, true), 254));
  ck("stand band hidden clusters",
     near(computeBottomCenterBandBottomPadding(
              70, 168, 156, false), 70));
  ck("stand band max cluster",
     near(computeBottomCenterBandBottomPadding(
              70, 168, 156, true), 246));
  ck("stand band min cluster",
     near(computeBottomCenterBandBottomPadding(
              16, 0, 0, true, 48), 72));

  ck("chat input 360 = 182",
     near(computeChatBarInputWidth(360), 182));
  ck("chat input 390 = 212",
     near(computeChatBarInputWidth(390), 212));
  ck("chat input 412 = 234",
     near(computeChatBarInputWidth(412), 234));
  ck("chat input >=180 at 360",
     computeChatBarInputWidth(360) >= 180);
  ck("chat input wide formula",
     near(computeChatBarInputWidth(800), 680 - 232));
  ck("chat input capped bar",
     near(computeChatBarInputWidth(2000), 448));
  ck("chat input tiny floor",
     near(computeChatBarInputWidth(100), 0) &&
     near(computeChatBarInputWidth(0), 0) &&
     near(computeChatBarInputWidth(NAN), 0));
  { ChatBarChrome c; c.compactRangeChannelWidth = 72;
    ck("chat input honest wide pill",
       near(computeChatBarInputWidth(360, c), 158)); }
  { ChatBarChrome c; c.compactRangeChannelWidth = 20;
    ck("chat pill floor 48",
       near(computeChatBarInputWidth(360, c), 182)); }

  HudRect a{0, 0, 100, 48}, b{108, 0, 156, 48}, c{0, 56, 100, 104};
  ck("rect width/height", near(a.width(), 100) &&
     near(a.height(), 48));
  ck("rect touching not overlap", !a.overlaps(b) &&
     !a.overlaps(c));
  ck("rect overlap", a.overlaps(HudRect{99, 0, 150, 48}));
  ck("rect gaps", near(a.horizontalGapTo(b), 8) &&
     near(a.verticalGapTo(c), 8));
  ck("rect inverted clamp",
     near(HudRect{10, 10, 5, 5}.width(), 0));

  /* Origin top matrix: 3 viewports x MCP x banner. */
  bool topOk = true, gapOk = true, miniOk = true;
  for (double w : {360.0, 390.0, 412.0}) {
    for (auto [mcp, mcpW] : {std::pair{false, 0.0},
                             {true, 112.0}, {true, 124.0}}) {
      for (auto [banner, bh] : {std::pair{false, 0.0},
                                {true, 56.0}, {true, 180.0}}) {
        TopInput in; in.viewportWidth = w;
        in.mcpKillSwitchVisible = mcp;
        in.mcpKillSwitchWidth = mcpW;
        in.bannerActive = banner; in.bannerHeight = bh;
        in.minimapVisible = true;
        TopGeometry g = solveTopSlots(in);
        topOk &= g.topStart && g.minimap &&
                 !g.topStart->overlaps(g.topEnd) &&
                 !g.minimap->overlaps(g.topEnd) &&
                 !g.minimap->overlaps(*g.topStart);
        gapOk &= g.topStart->horizontalGapTo(g.topEnd) >= 8;
        miniOk &= near(g.minimap->width(), 168);
        if (g.banner) {
          topOk &= !g.banner->overlaps(*g.topStart) &&
                   !g.banner->overlaps(g.topEnd) &&
                   !g.minimap->overlaps(*g.banner);
          gapOk &= g.banner->verticalGapTo(*g.minimap) >= 8;
        }
      }
    }
  }
  ck("top matrix zero overlap", topOk);
  ck("top matrix gaps >=8", gapOk);
  ck("top matrix minimap 168", miniOk);
  { TopInput in; in.viewportWidth = 800; in.bannerActive = true;
    in.bannerHeight = 56; in.minimapVisible = true;
    TopGeometry g = solveTopSlots(in);
    ck("wide minimap below banner (defect fixed)",
       g.minimap && g.banner &&
       !g.minimap->overlaps(*g.banner) &&
       near(g.minimap->width(), 196)); }
  { TopInput in; in.viewportWidth = 390; in.zenMode = true;
    in.minimapVisible = true;
    TopGeometry g = solveTopSlots(in);
    ck("zen: no top-start/minimap, mute+bell+zen",
       !g.topStart && !g.minimap &&
       near(g.topEnd.width(), 48 * 3 + 16) &&
       near(g.hudTopClearance, 66)); }
  { TopInput in; in.viewportWidth = 390;
    in.mcpKillSwitchVisible = true;
    in.mcpKillSwitchWidth = 124;
    TopGeometry g = solveTopSlots(in);
    ck("mcp halted width in top-end",
       near(g.topEnd.width(), 124 + 8 + 48)); }
  { TopInput in; in.viewportWidth = 1000;
    in.bannerActive = true;
    TopGeometry g = solveTopSlots(in);
    ck("banner capped 460 centred",
       g.banner && near(g.banner->width(), 460) &&
       near(g.banner->left, 270)); }

  /* Origin bottom matrix. */
  bool botOk = true, standOk = true, compactOk = true;
  for (auto [w, h] : {std::pair{360.0, 780.0},
                      {390.0, 844.0}, {412.0, 915.0}}) {
    for (Placement p : {Placement::Left, Placement::Right,
                        Placement::AutoHide}) {
      for (bool dpad : {false, true})
        for (bool seated : {false, true})
          for (bool worn : {false, true}) {
            BottomInput in; in.viewportWidth = w;
            in.viewportHeight = h; in.placement = p;
            in.useDpad = dpad; in.isSeated = seated;
            in.hasWornHud = worn;
            BottomGeometry g = solveBottomSlots(in);
            compactOk &= g.compactActionRows;
            botOk &= !g.movementPad.overlaps(g.actionCluster) &&
                     g.chatBar &&
                     !g.movementPad.overlaps(*g.chatBar) &&
                     !g.actionCluster.overlaps(*g.chatBar);
            if (seated) {
              standOk &= g.standButton &&
                  !g.standButton->overlaps(g.movementPad) &&
                  !g.standButton->overlaps(g.actionCluster) &&
                  !g.standButton->overlaps(*g.chatBar) &&
                  g.standButton->verticalGapTo(
                      g.movementPad) >= 8 &&
                  g.standButton->verticalGapTo(
                      g.actionCluster) >= 8;
            }
          }
    }
  }
  ck("bottom matrix zero overlap", botOk);
  ck("bottom matrix stand band", standOk);
  ck("bottom matrix compact rows", compactOk);
  { BottomInput in; in.viewportWidth = 800;
    in.viewportHeight = 600; in.isSeated = true;
    BottomGeometry g = solveBottomSlots(in);
    ck("wide stand band (defect fixed)",
       !g.compactActionRows && g.standButton &&
       !g.standButton->overlaps(g.movementPad) &&
       !g.standButton->overlaps(g.actionCluster)); }
  { BottomInput in; in.viewportWidth = 390;
    in.viewportHeight = 844;
    in.placement = Placement::AutoHide;
    in.movementPadRevealed = false;
    BottomGeometry g = solveBottomSlots(in);
    ck("auto-hide unrevealed pad 48",
       near(g.padWidth, 48) && near(g.padHeight, 48) &&
       near(g.movementPad.left, 12)); }
  { BottomInput in; in.viewportWidth = 390;
    in.viewportHeight = 844; in.useDpad = true;
    BottomGeometry g = solveBottomSlots(in);
    ck("dpad 152x208", near(g.padWidth, 152) &&
       near(g.padHeight, 208)); }
  { BottomInput in; in.viewportWidth = 390;
    in.viewportHeight = 844;
    BottomGeometry g = solveBottomSlots(in);
    ck("joystick compact 112x168 rows",
       near(g.padWidth, 112) && near(g.padHeight, 168) &&
       g.actionRows == 3 && near(g.actionWidth, 158) &&
       near(g.actionHeight, 156)); }
  { BottomInput in; in.viewportWidth = 390;
    in.viewportHeight = 844; in.hasWornHud = true;
    in.hudAdjustActive = true;
    BottomGeometry g = solveBottomSlots(in);
    ck("adjust hud expanded rows",
       g.actionRows == 6 && near(g.actionWidth, 166)); }
  { BottomInput in; in.viewportWidth = 800;
    in.viewportHeight = 600; in.hasWornHud = true;
    BottomGeometry g = solveBottomSlots(in);
    ck("wide worn hud cluster",
       g.actionRows == 3 && near(g.actionWidth, 312) &&
       near(g.padWidth, 136)); }
  { BottomInput in; in.viewportWidth = 390;
    in.viewportHeight = 844; in.chatBarVisible = false;
    BottomGeometry g = solveBottomSlots(in);
    ck("no chat clearance 16",
       !g.chatBar && near(g.movementPad.bottom, 844 - 16)); }
  { BottomInput in; in.viewportWidth = 390;
    in.viewportHeight = 844;
    in.placement = Placement::Right;
    BottomGeometry g = solveBottomSlots(in);
    ck("right placement mirrored",
       near(g.movementPad.right, 390 - 12) &&
       near(g.actionCluster.left, 12)); }

  ck("minimap form compact",
     minimapForm(390, true, true).shown &&
     minimapForm(390, true, true).compact &&
     near(minimapForm(390, true, true).width, 168) &&
     near(minimapForm(390, true, true).canvas, 140));
  ck("minimap form standard",
     !minimapForm(800, true, true).compact &&
     near(minimapForm(800, true, true).width, 196) &&
     near(minimapForm(800, true, true).canvas, 160));
  ck("minimap rlva gate",
     !minimapForm(390, true, false).shown &&
     !minimapForm(390, false, true).shown);
  ck("minimap hint ellipsis",
     minimapForm(390, true, true).hintSingleLineEllipsis);

  ck("range cycle", nextRange(ChatRange::Say) ==
         ChatRange::Shout &&
     nextRange(ChatRange::Shout) == ChatRange::Whisper &&
     nextRange(ChatRange::Whisper) == ChatRange::Say);
  { ChatPill p = chatPill(360, ChatRange::Say, "Ch 0");
    ck("compact pill stacked",
       p.compact && p.stacked && !p.separateChannelBadge &&
       p.rangeText == "Say" && p.channelText == "Ch 0" &&
       p.minWidth == 48 && p.minHeight == 48);
    ck("compact pill accessible name",
       p.accessibleName ==
           "Chat range: Say, Ch 0. Activate to switch.");
    ck("pill tags preserved",
       std::strcmp(p.rangeTag, "world_chat_range_toggle") == 0 &&
       std::strcmp(p.channelTag,
                   "world_chat_channel_label") == 0 &&
       std::strcmp(p.inputTag, "world_chat_input") == 0); }
  { ChatPill p = chatPill(800, ChatRange::Shout, "Ch 0", true);
    ck("wide pill separate badge uppercase",
       !p.compact && !p.stacked && p.separateChannelBadge &&
       p.rangeText == "SHOUT" &&
       p.accessibleName ==
           "Chat range: Shout. Activate to switch."); }
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan reject", !planOk(1,1,1,1,1,1,0,1,1,1));

  int64_t v = 0; const char* s = nullptr; int32_t out = 0;
  ck("abi constant pr",
     lp_c528_hudslots_constant(0, &v) == LP_OK && v == 347);
  ck("abi constant thresholds",
     lp_c528_hudslots_constant(1, &v) == LP_OK && v == 600 &&
     lp_c528_hudslots_constant(2, &v) == LP_OK && v == 430 &&
     lp_c528_hudslots_constant(3, &v) == LP_OK && v == 420);
  ck("abi constant bad",
     lp_c528_hudslots_constant(99, &v) != LP_OK &&
     lp_c528_hudslots_constant(0, nullptr) != LP_OK);
  ck("abi string header",
     lp_c528_hudslots_string(0, &s) == LP_OK &&
     std::strcmp(s,
       "include/linkpoint_linux/HudLayoutSlots.h") == 0);
  ck("abi string harness",
     lp_c528_hudslots_string(1, &s) == LP_OK &&
     std::strcmp(s, "hud_layout_slots_harness") == 0);
  ck("abi string bad",
     lp_c528_hudslots_string(9, &s) != LP_OK);
  ck("abi decision input 360",
     lp_c528_hudslots_decision(360, 48, &out) == LP_OK &&
     out == 182);
  ck("abi decision bad",
     lp_c528_hudslots_decision(-1, 48, &out) != LP_OK);
  ck("abi plan",
     lp_c528_hudslots_plan(1,1,1,1,1,1,1,1,1,1,&out)
       == LP_OK && out == 1);
  ck("abi plan reject",
     lp_c528_hudslots_plan(1,1,1,1,1,1,1,1,1,0,&out)
       == LP_OK && out == 0);

  printf("%s\n", fails ? "FAILURES" : "ALL OK");
  return fails ? 1 : 0;
}
