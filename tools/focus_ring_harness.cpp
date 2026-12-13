/* Mirror cycle 510 harness: PR #368 focus ring tokens. */
#include "linkpoint_linux/FocusRing.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
using namespace linkpoint::focusring;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b, double e = 0.01) {
  return std::fabs(a - b) < e;
}
int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  /* D-C510-1/2 constants + math */
  ck("chrome 3.0", kWcagAaChrome == 3.0);
  ck("text 4.5", kWcagAaText == 4.5);
  ck("halo target 9", kHaloTarget == 9.0);
  ck("ring 2 halo 1", kRingWidth == 2 && kHaloWidth == 1);
  ck("combos 1302", kPalettes * kLayoutPacks == kCombos);
  ck("sites 16/3/4", kSliderThumbBranches >= 16 &&
     kCanvasSites == 3 && kHeaderSites == 4);
  ck("lum black 0", luminance(kBlack) == 0);
  ck("lum white 1", near(luminance(kWhite), 1, 1e-9));
  ck("ratio bw 21", near(contrastRatio(kBlack, kWhite), 21));
  ck("ratio same 1", near(contrastRatio(kWhite, kWhite), 1));
  ck("ratio symmetric", near(contrastRatio({1,0,0},{0,0,1}),
     contrastRatio({0,0,1},{1,0,0}), 1e-9));
  ck("linearize 0", linearize(0) == 0);
  ck("linearize low seg", near(linearize(0.04045),
     0.04045 / 12.92, 1e-9));
  ck("linearize 1", near(linearize(1), 1, 1e-9));
  ck("linearize clamp hi", near(linearize(2), 1, 1e-9));
  ck("linearize clamp lo", linearize(-1) == 0);
  ck("nan channel hardened", luminance({nan, 0, 0}) == 0);
  ck("hexRgb navy", near(hexRgb(0xFF000080).b, 128/255.0, 1e-9));
  ck("blend half grey", near(blend(kBlack, kWhite, 0.5).r, 0.5));
  ck("blend clamp", eq(blend(kBlack, kWhite, 2), kWhite));
  ck("opaque clamps", eq(opaque({2,-1,nan}), Rgb{1,0,0}));
  /* D-C510-3 ensure */
  ck("ensure already ok untouched",
     eq(ensureMinContrast(kWhite, kBlack, 3), kWhite));
  { Rgb c = ensureMinContrast({0.2,0.2,0.2}, kBlack, 4.5);
    ck("ensure dark bg lightens", contrastRatio(c, kBlack) >= 4.5 &&
       c.r > 0.2); }
  { Rgb c = ensureMinContrast({0.8,0.8,0.8}, kWhite, 4.5);
    ck("ensure light bg darkens", contrastRatio(c, kWhite) >= 4.5 &&
       c.r < 0.8); }
  { Rgb c = ensureMinContrast({0.5,0.5,0.5}, {0.5,0.5,0.5}, 21);
    ck("ensure impossible max contrast",
       eq(c, kBlack) || eq(c, kWhite)); }
  { Rgb c = ensureMinContrast({1,0,0}, kWhite, 4.5);
    ck("ensure preserves hue channel order",
       c.r > c.g && c.g == c.b && contrastRatio(c, kWhite) >= 4.5); }
  ck("ensureAll empty returns fg",
     eq(ensureMinContrastAgainstAll({1,0,0}, {}, 3), Rgb{1,0,0}));
  { Rgb c = ensureMinContrastAgainstAll({0.5,0.5,0.5},
        {kBlack, kWhite}, 4.5);
    ck("ensureAll impossible extremes best effort",
       eq(c, kBlack) || eq(c, kWhite)); }
  { Rgb c = ensureMinContrastAgainstAll({0.9,0.9,0.9},
        {{0.1,0.1,0.1},{0.2,0.2,0.2}}, 3);
    ck("ensureAll dark surfaces ok",
       contrastRatio(c, {0.1,0.1,0.1}) >= 3 &&
       contrastRatio(c, {0.2,0.2,0.2}) >= 3); }
  ck("bestOn preferred", eq(bestOnColor(kBlack, kWhite, false, {}),
     kWhite));
  ck("bestOn alternate", eq(bestOnColor(kBlack, {0.1,0.1,0.1},
     true, kWhite), kWhite));
  { Rgb c = bestOnColor(kBlack, {0.1,0.1,0.1}, false, {});
    ck("bestOn adjusts", contrastRatio(c, kBlack) >= 4.5); }
  /* D-C510-4 pair resolution */
  { auto p = resolveFocusRingPair({0.2,0.4,1}, {0.1,0.1,0.12},
        {0.15,0.15,0.18}, {0.05,0.05,0.08});
    ck("pair dark theme guarantees",
       pairGuarantees(p, {0.1,0.1,0.12}, {0.15,0.15,0.18},
                      {0.05,0.05,0.08})); }
  { auto p = resolveFocusRingPair({0,0,0.5}, kWhite,
        {0.93,0.93,0.93}, {0.85,0.85,0.85});
    ck("pair light theme guarantees",
       pairGuarantees(p, kWhite, {0.93,0.93,0.93},
                      {0.85,0.85,0.85})); }
  { /* LCARS-like: dark card, bright accent header */
    Rgb card{0.02,0.02,0.05}, panel{0.1,0.05,0.2},
        header{1,0.6,0.1};
    auto p = resolveFocusRingPair({0.6,0.4,1}, card, panel, header);
    ck("pair extreme header guarantees",
       pairGuarantees(p, card, panel, header));
    ck("pair extreme ring vs card strong",
       contrastRatio(p.ring, card) >= 3); }
  { auto p = resolveFocusRingPair(kWhite, kWhite, kBlack, kWhite);
    ck("pair white on white fixed",
       pairGuarantees(p, kWhite, kBlack, kWhite)); }
  { auto p = resolveFocusRingPair(kBlack, kBlack, kWhite, kBlack);
    ck("pair black on black fixed",
       pairGuarantees(p, kBlack, kWhite, kBlack)); }
  { /* grid sweep: every guarantee, all combos */
    int bad = 0, total = 0;
    double v[] = {0, 0.25, 0.5, 0.75, 1};
    for (double pr : v) for (double pg : v) for (double pb : v)
    for (double cr : v) for (double cg : v)
    for (double hr : v) {
      Rgb pref{pr, pg, pb}, card{cr, cg, cr},
          panel{cg, cr, cg}, header{hr, hr, 1 - hr};
      auto p = resolveFocusRingPair(pref, card, panel, header);
      total++;
      if (!pairGuarantees(p, card, panel, header)) bad++;
    }
    ck("pair grid sweep guarantees", bad == 0 && total == 15625); }
  { /* halo vs ring always >=3 even when 9 unattainable */
    int bad = 0;
    for (int i = 0; i <= 20; i++) {
      double g = i / 20.0;
      auto p = resolveFocusRingPair({g,g,g}, {g,g,g},
                                    {g,g,g}, {g,g,g});
      if (contrastRatio(p.halo, p.ring) < 3 - 0.01) bad++;
    }
    ck("halo vs ring grey sweep", bad == 0); }
  { /* defect (j): black card + mid-bright header */
    Rgb card{0,0,0}, panel{0,0,0}, header{0.75,0.75,0.25};
    auto p = resolveFocusRingPair(kBlack, card, panel, header);
    ck("pair extreme repair guarantees",
       p.repaired && pairGuarantees(p, card, panel, header));
    ck("pair repair is extreme pair",
       (eq(p.ring, kWhite) && eq(p.halo, kBlack)) ||
       (eq(p.ring, kBlack) && eq(p.halo, kWhite))); }
  /* D-C510-5 geometry */
  { auto p = ringPlan(true, true, 100, 40);
    ck("plan draws", p.draw && p.ringPx == 2 &&
       p.haloStrokePx == 4 && p.bandPx == 4 && p.insetPx == 2); }
  ck("plan unfocused no draw", !ringPlan(false, true, 100, 40).draw);
  ck("plan disabled no draw", !ringPlan(true, false, 100, 40).draw);
  ck("plan tiny no draw", !ringPlan(true, true, 6, 6).draw);
  { auto p = ringPlan(true, true, 100, 40, 2.0);
    ck("plan dpr2 scales", p.ringPx == 4 && p.bandPx == 8); }
  { auto p = ringPlan(true, true, 100, 40, 0.5);
    ck("plan ring floor 2px", p.ringPx == 2 && p.haloStrokePx == 4); }
  ck("plan nan dpr safe", ringPlan(true, true, 100, 40, nan).draw);
  /* D-C510-6 policy */
  ck("ring tab", shouldShowRing(true, FocusReason::Tab));
  ck("ring backtab", shouldShowRing(true, FocusReason::Backtab));
  ck("ring shortcut", shouldShowRing(true, FocusReason::Shortcut));
  ck("ring programmatic",
     shouldShowRing(true, FocusReason::Programmatic));
  ck("no ring mouse (defect c)",
     !shouldShowRing(true, FocusReason::Mouse));
  ck("no ring other", !shouldShowRing(true, FocusReason::Other));
  ck("no ring unfocused", !shouldShowRing(false, FocusReason::Tab));
  { auto h = headerPlan(true);
    ck("header plan", h.focusable && h.heading && h.ringOnLanding); }
  { auto h = headerPlan(false);
    ck("header disabled", !h.focusable && !h.heading); }
  /* D-C510-7 guardrail */
  ck("bare focusable empty", isBareFocusableLine("  .focusable()"));
  ck("bare focusable args (defect d)",
     isBareFocusableLine(".focusable(enabled = true)"));
  ck("linkpoint exempt",
     !isBareFocusableLine(".linkpointFocusable(shape = s)"));
  ck("header exempt",
     !isBareFocusableLine(".linkpointFocusableHeader(req)"));
  ck("comment exempt", !isBareFocusableLine("// .focusable()"));
  ck("kdoc exempt", !isBareFocusableLine(" * .focusable()"));
  ck("empty line", !isBareFocusableLine(""));
  ck("plain code", !isBareFocusableLine("val x = 1"));
  /* ABI */
  { int64_t v = 0;
    ck("abi const pr", lp_c510_focus_constant(0, &v) == LP_OK &&
       v == 368);
    ck("abi const files", lp_c510_focus_constant(1, &v) == LP_OK &&
       v == 17);
    ck("abi const combos", lp_c510_focus_constant(2, &v) == LP_OK &&
       v == 1302);
    ck("abi const bad", lp_c510_focus_constant(99, &v) != LP_OK);
    ck("abi const null", lp_c510_focus_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c510_focus_string(0, &s) == LP_OK &&
       std::strstr(s, "FocusRing.h"));
    ck("abi string harness", lp_c510_focus_string(1, &s) == LP_OK &&
       std::strcmp(s, "focus_ring_harness") == 0);
    ck("abi string bad", lp_c510_focus_string(9, &s) != LP_OK); }
  { int32_t out = -1; /* white pref on white card -> ring dark */
    ck("abi decision", lp_c510_focus_decision(255,255,255,
       255,255,255, &out) == LP_OK && out == 1);
    ck("abi decision null", lp_c510_focus_decision(0,0,0,0,0,0,
       nullptr) != LP_OK); }
  { int32_t out = 0;
    ck("abi plan all", lp_c510_focus_plan(1,1,1,1,1,1,1,1,1,1,
       &out) == LP_OK && out == 1);
    ck("abi plan missing", lp_c510_focus_plan(1,1,1,1,1,1,1,1,1,0,
       &out) == LP_OK && out == 0); }
  ck("planOk all", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("planOk missing", !planOk(1,1,1,1,1,1,1,1,1,0));
  printf("%s focus_ring_harness\n", fails ? "FAILURES" : "ALL OK");
  return fails ? 1 : 0;
}
