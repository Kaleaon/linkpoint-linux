/* Mirror cycle 544 harness: PR #345 semantic look primitives.
 * Behavioural, no source-string checks, no sockets. */
#include "linkpoint_linux/LookPrimitives.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
using namespace linkpoint::lookprim;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr shape", kPrNumber == 345 && kPrFiles == 15 &&
                     kPrAdd == 698 && kPrDel == 414 &&
                     kPrCommits == 2);
  ck("merge sha", std::strcmp(kMergeSha,
      "c13261d7493172464249422f3f6e756dbf651a42") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "03a2ce769563ac5c2ab4445c693d1fdec8f85141") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "391adaa481bd08f8fd3a102863756f2a311b95cc") == 0);
  ck("defects 8", kDefectCount == 8);
  ck("packs 14+7=21", kCanonicalPacks == 14 &&
                          kExtensionPacks == 7 && kTotalPacks == 21);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* D1 canonical sync */
  ck("retro alias", resolveLayoutKey("retro_os") == "win95");
  ck("win95 identity", resolveLayoutKey("win95") == "win95");
  ck("alias same pack", aliasIsSamePack("retro_os", "win95"));
  ck("empty key rejected", resolveLayoutKey("").empty() &&
                               !aliasIsSamePack("", ""));
  ck("c478 aliases kept", resolveLayoutKey("tiles") == "metro" &&
                              resolveLayoutKey("sweep") == "lcars" &&
                              resolveLayoutKey("glass") == "frutiger_aero");
  const PackLook* sw = packLook("swiss");
  ck("swiss stack/text/no-chips/gap16", sw && sw->head == Head::Stack &&
      sw->card == Card::Rule && sw->seg == Seg::Text && !sw->chips &&
      sw->gap == 16);
  const PackLook* br = packLook("brutalist");
  ck("brutalist text/no-chips/gap4", br && br->head == Head::Stack &&
      br->card == Card::Box && br->seg == Seg::Text && !br->chips &&
      br->gap == 4);
  const PackLook* cy = packLook("cyberpunk");
  ck("cyberpunk chamfer/fill/chips/gap4", cy &&
      cy->card == Card::Chamfer && cy->seg == Seg::Fill && cy->chips &&
      cy->gap == 4);
  const PackLook* me = packLook("metro");
  ck("metro void/no-chips", me && me->useVoid && !me->chips);
  const PackLook* w = packLook("win95");
  ck("win95 sweep/box/fill/no-chips/gap8", w &&
      w->head == Head::Sweep && w->card == Card::Box &&
      w->seg == Seg::Fill && !w->chips && w->gap == 8 && !w->useVoid);
  ck("unknown pack null", packLook("nope") == nullptr);
  Win95Pack wp;
  ck("win95 identity fields", std::string(wp.canonicalId) == "retro_os" &&
      std::string(wp.key) == "win95" &&
      std::string(wp.constName) == "WIN95" &&
      std::string(wp.name) == "Windows 95" &&
      std::string(wp.canonicalName) == "Retro OS");
  ck("win95 chrome/geometry", std::string(wp.navChrome) == "WIN95_CLASSIC" &&
      wp.cornerSmall == 0 && wp.cornerMedium == 0 &&
      wp.cornerLarge == 0 && wp.borderWidth == 1.5 &&
      wp.spacingUnit == 8 && wp.headerLetterSpacing == 0 &&
      !wp.uppercaseHeaders);
  /* D2 card */
  Look look; look.accentWidth = 4; look.accentColor = 9;
  look.topRule = 1; look.bottomRule = 2;
  CardPlan c = resolveCard(look, CardOverrides{});
  ck("card defaults from look", c.shape == 1 && c.container == 2 &&
      c.content == 3 && c.border == 4 && c.tonal == 2 && c.shadow == 2);
  ck("card accent+rules", c.drawAccent && c.accentWidth == 4 &&
      c.accentColor == 9 && c.drawTopRule && c.drawBottomRule &&
      c.topRule == 1 && c.bottomRule == 2 && c.ruleColor == 5);
  ck("card static no role/min", !c.roleButton && c.minHeight == 0 &&
      !c.keyboardFocusable);
  ck("card ltr inset start", c.contentInsetStart == 4 &&
      c.contentInsetEnd == 0 && !c.accentAtEnd);
  CardOverrides rtl; rtl.rtl = true;
  CardPlan cr = resolveCard(look, rtl);
  ck("card rtl inset end (hardened)", cr.accentAtEnd &&
      cr.contentInsetEnd == 4 && cr.contentInsetStart == 0);
  CardOverrides click; click.clickable = true;
  CardPlan cc = resolveCard(look, click);
  ck("card clickable 48+role+focus", cc.minHeight == 48 &&
      cc.roleButton && cc.keyboardFocusable);
  CardOverrides ov; ov.hasShape = true; ov.shape = 7;
  ov.hasContainer = true; ov.container = 8;
  ov.hasContent = true; ov.content = 9;
  ov.hasTonal = true; ov.tonal = 5;
  CardPlan co = resolveCard(look, ov);
  ck("card overrides win", co.shape == 7 && co.container == 8 &&
      co.content == 9 && co.tonal == 5 && co.shadow == 2);
  CardOverrides nb; nb.useDefaultBorder = false;
  ck("card border suppressed", resolveCard(look, nb).border == -1);
  CardOverrides eb; eb.hasBorder = true; eb.border = 6;
  eb.useDefaultBorder = false;
  ck("card explicit border wins", resolveCard(look, eb).border == 6);
  Look tr = look; tr.accentColor = -1;
  CardPlan ct = resolveCard(tr, CardOverrides{});
  ck("transparent accent no draw/inset", !ct.drawAccent &&
      ct.contentInsetStart == 0);
  Look neg = look; neg.accentWidth = -3; neg.topRule =
      std::numeric_limits<double>::quiet_NaN(); neg.cardElevation = -1;
  CardPlan cn = resolveCard(neg, CardOverrides{});
  ck("negative/NaN clamped", !cn.drawAccent && !cn.drawTopRule &&
      cn.tonal == 0 && cn.shadow == 0);
  /* D3 column */
  Look col; col.measure = 520; col.listSpacing = 12;
  ColumnPlan cp = resolveColumn(col, false, 0);
  ck("column measure centred", cp.hasMeasure && cp.maxWidth == 520 &&
      cp.centred && cp.spacing == 12);
  ck("column spacing override", resolveColumn(col, true, 4).spacing == 4);
  Look nom; nom.measure = -1;
  ck("column no measure fills", !resolveColumn(nom, false, 0).hasMeasure &&
      !resolveColumn(nom, false, 0).centred);
  Look badm; badm.measure = std::numeric_limits<double>::quiet_NaN();
  ck("column NaN measure none", !resolveColumn(badm, false, 0).hasMeasure);
  ck("column negative spacing clamped",
     resolveColumn(col, true, -5).spacing == 0);
  /* D4 segmented */
  Look fill; fill.seg = Seg::Fill;
  SegPlan sf = resolveSeg(fill, 3, true, false);
  ck("seg fill geometry", sf.visible && !sf.containerTransparent &&
      sf.containerBorder && sf.containerUsesSegShape &&
      sf.outerH == 8 && sf.outerV == 4 && sf.inner == 4 &&
      sf.itemSpacing == 4 && sf.underline == 0 && sf.itemPadH == 10);
  ck("seg fill weighted 48 tab", sf.itemsWeighted && !sf.scroll &&
      sf.minItemH == 48 && sf.roleTab && sf.selectableGroup);
  SegPlan sfs = resolveSeg(fill, 3, true, true);
  ck("seg scrollable min64", sfs.scroll && sfs.minItemW == 64 &&
      !sfs.itemsWeighted);
  Look piv; piv.seg = Seg::Pivot;
  SegPlan sp = resolveSeg(piv, 3, true, false);
  ck("seg pivot geometry", sp.containerTransparent &&
      !sp.containerBorder && sp.outerH == 12 && sp.outerV == 2 &&
      sp.inner == 0 && sp.itemSpacing == 16 && sp.underline == 3 &&
      sp.headlineText && sp.itemPadH == 4);
  ck("seg pivot forced scroll", sp.scroll && sp.minItemW == 64);
  Look txt; txt.seg = Seg::Text;
  SegPlan st = resolveSeg(txt, 3, true, false);
  ck("seg text geometry", st.containerTransparent &&
      st.outerH == 8 && st.outerV == 0 && st.itemSpacing == 8 &&
      st.underline == 2 && st.containerBottomRule &&
      std::fabs(st.bottomRuleAlpha - 0.45) < 1e-9 && !st.headlineText);
  ck("seg empty hidden", !resolveSeg(fill, 0, true, false).visible);
  Look lc = fill; lc.lcars = true;
  ck("seg lcars hidden", !resolveSeg(lc, 3, true, false).visible &&
      resolveSeg(lc, 3, false, false).visible);
  ck("seg pivot label lower", segLabel(piv, "Chat NOW") == "chat now");
  Look up = fill; up.uppercaseLabels = true;
  ck("seg fill label upper", segLabel(up, "Chat") == "CHAT");
  ck("seg fill label raw", segLabel(fill, "Chat") == "Chat");
  ck("seg letter spacing", segLetterSpacing(piv) == -0.25 &&
      segLetterSpacing(up) == 0.8 && segLetterSpacing(fill) == 0);
  ck("seg weights", segWeight(piv, true) == 400 &&
      segWeight(piv, false) == 300 && segWeight(fill, true) == 700 &&
      segWeight(fill, false) == 500);
  /* D5 chips */
  Look chips; chips.chips = true;
  ChipStripPlan on = chipStrip(chips, 2);
  ck("chips strip on", on.stripVisible && on.conversationVisible &&
      on.backHandlerLive && !on.altSwitcherAvailable);
  ck("chips empty no strip", !chipStrip(chips, 0).stripVisible);
  Look nochips; nochips.chips = false;
  ChipStripPlan off = chipStrip(nochips, 2);
  ck("chips off strip hidden alt kept", !off.stripVisible &&
      off.conversationVisible && off.backHandlerLive &&
      off.altSwitcherAvailable);
  /* D6 hub adoption */
  ck("hub surfaces", hubAdopts("chat") && hubAdopts("chat_rich") &&
      hubAdopts("people") && hubAdopts("outfits") && hubAdopts("more") &&
      hubAdopts("info") && hubAdopts("world_non_hud"));
  ck("hud not adopted", !hubAdopts("world_hud") && !hubAdopts("login"));
  /* ABI */
  int64_t v = 0; const char* s = nullptr; int32_t d = -1;
  ck("abi constant", lp_c544_look_constant(0, &v) == LP_OK && v == 345 &&
      lp_c544_look_constant(5, &v) == LP_OK && v == 544 &&
      lp_c544_look_constant(6, &v) != LP_OK &&
      lp_c544_look_constant(0, nullptr) != LP_OK);
  ck("abi string", lp_c544_look_string(0, &s) == LP_OK && s &&
      std::string(s).find("LookPrimitives") != std::string::npos &&
      lp_c544_look_string(4, &s) != LP_OK);
  ck("abi decision", lp_c544_look_decision(0, &d) == LP_OK && d == 1 &&
      lp_c544_look_decision(1, &d) == LP_OK && d == 0 &&
      lp_c544_look_decision(2, &d) == LP_OK && d == 1 &&
      lp_c544_look_decision(3, &d) == LP_OK && d == 1 &&
      lp_c544_look_decision(9, &d) != LP_OK);
  int32_t plan = -1;
  ck("abi plan", lp_c544_look_plan(1,1,1,1,1,1,1,1,1,1,&plan) == LP_OK &&
      plan == 1 &&
      lp_c544_look_plan(1,1,1,1,1,1,1,1,1,0,&plan) == LP_OK && plan == 0);
  printf(fails ? "FAILURES %d\n" : "ALL PASS\n", fails);
  return fails ? 1 : 0;
}
