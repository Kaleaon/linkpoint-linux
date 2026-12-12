/* entity_a11y_harness — mirror cycle 477 (PR #182). */
#include "linkpoint_base.h"
#include "linkpoint_linux/EntityA11y.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace linkpoint::entitya11y;
static int checks = 0, failures = 0;
static void ck(const char* n, long long got, long long want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %lld want %lld\n", n, got, want); }
  else std::printf("[ok] %s\n", n);
}
static void cks(const char* n, const std::string& got,
                const char* want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %s want %s\n", n, got.c_str(), want); }
  else std::printf("[ok] %s\n", n);
}
static void ckd(const char* n, double got, double want) {
  checks++;
  if (std::fabs(got - want) > 1e-9) { failures++;
    std::printf("[FAIL] %s got %f want %f\n", n, got, want); }
  else std::printf("[ok] %s\n", n);
}
int main() {
  ck("plan", planOk(1,1,1,1,1,1,1,1), 1);
  ck("plan gap", planOk(1,1,1,1,1,1,1,0), 0);
  ck("files", kFiles, 19); ck("additions", kAdditions, 1342);
  ck("deletions", kDeletions, 376);
  cks("merge sha", kMergeSha,
      "97ce9b903bce4328a74f01fa5f96c7215f3e6da1");
  cks("queued sha", kQueuedSha,
      "d92d55df7a0a33e9bc695bebff4e8322c852df00");
  ck("call icon", kCallIcon, 23); ck("call action", kCallAction, 13);
  ck("call chip", kCallChip, 1); ck("call badge", kCallBadge, 8);
  ck("call format direct", kCallFormatDirect, 23);
  /* D-C477-1 Android vectors exact */
  cks("label teleport", formatEntityActionLabel("Teleport",
      std::string("Maya Vance")), "Teleport, Maya Vance");
  cks("label trim", formatEntityActionLabel("  Offer TP ",
      std::string("  Alex Resident ")), "Offer TP, Alex Resident");
  cks("label emdash fallback", formatEntityActionLabel("Pay L$",
      std::string("\xE2\x80\x94"), "resident"), "Pay L$, resident");
  cks("label blank entity", formatEntityActionLabel("Copy UUID",
      std::string("   ")), "Copy UUID");
  cks("label dedupe", formatEntityActionLabel("Remove Alice",
      std::string("Alice")), "Remove Alice");
  cks("label dedupe ci", formatEntityActionLabel("Remove ALICE",
      std::string("alice")), "Remove ALICE");
  cks("label null entity", formatEntityActionLabel("Teleport",
      std::nullopt, "resident"), "Teleport, resident");
  cks("label empty action exact", formatEntityActionLabel("",
      std::string("Maya")), "Maya");
  cks("label both empty", formatEntityActionLabel(" ",
      std::string(" ")), "");
  cks("label fallback trim", formatEntityActionLabel("Pay",
      std::nullopt, "  resident "), "Pay, resident");
  /* D-C477-6a boundary divergence */
  cks("label no-boundary exact defect", formatEntityActionLabel(
      "Remove Alice", std::string("lice"), "", true), "Remove Alice");
  cks("label no-boundary linux", formatEntityActionLabel(
      "Remove Alice", std::string("lice")), "Remove Alice, lice");
  ck("label-in-name ok", labelInNameOk("Teleport",
      "Teleport, Maya"), 1);
  ck("label-in-name reversed no", labelInNameOk("Teleport",
      "Maya, Teleport"), 0);
  ck("label-in-name empty action no", labelInNameOk("", "Maya"), 0);
  /* D-C477-2 semantics */
  auto sem = buildStatusSemantics("Mesh health", "Flagged");
  cks("sem name", sem.name.value_or(""), "Mesh health");
  cks("sem state", sem.state, "Flagged");
  ck("sem state published", sem.statePublished, 1);
  auto sem2 = buildStatusSemantics("  ", "  ");
  ck("sem blank name omitted", sem2.name.has_value(), 0);
  cks("sem blank state still set", sem2.state, "");
  auto sem3 = buildStatusSemantics(" Speaking ", " Speaking ");
  cks("sem trim name", sem3.name.value_or(""), "Speaking");
  /* badge colours: light + dark representative palettes, all tones */
  BadgePalette light{{255,255,255},{230,230,235},{20,20,25},
    {90,90,100},{40,90,200},{190,30,30},{20,140,60},
    {180,120,10},{180,180,190}};
  BadgePalette dark{{18,18,22},{45,45,55},{235,235,240},
    {170,170,180},{130,170,255},{255,130,130},{110,220,150},
    {255,200,90},{70,70,85}};
  for (auto* p : {&light, &dark}) {
    for (int t = 0; t < 5; t++) {
      auto c = resolveStatusBadgeColors((StatusBadgeTone)t, *p);
      ck("badge text >=4.5 full",
         contrastRatio(c.text, c.effectiveBackground) >= 4.5, 1);
      ck("badge icon >=3.0 full",
         contrastRatio(c.icon, c.effectiveBackground) >= 3.0, 1);
      ck("badge border vs surface >=3.0",
         contrastRatio(c.border, p->surface) >= 3.0, 1);
      ck("badge border vs inner >=3.0",
         contrastRatio(c.border, c.effectiveBackground) >= 3.0, 1);
      ckd("badge blend fraction", c.blendFraction,
          t == 0 ? 0.35 : 0.16);
    }
  }
  auto neu = resolveStatusBadgeColors(StatusBadgeTone::Neutral, light);
  ck("badge neutral tint surfaceVariant",
     neu.containerTint == light.surfaceVariant, 1);
  auto pos = resolveStatusBadgeColors(StatusBadgeTone::Positive, light);
  ck("badge positive tint ok", pos.containerTint == light.ok, 1);
  ck("badge alpha tint flag", pos.containerIsAlphaTint, 1);
  ck("contrast bw ~21", contrastRatio({0,0,0},{255,255,255}) > 20.9, 1);
  ckd("contrast same 1", contrastRatio({9,9,9},{9,9,9}), 1.0);
  ck("ensure lifts", contrastRatio(
      ensureMinContrast({200,200,200},{255,255,255},4.5),
      {255,255,255}) >= 4.5, 1);
  /* D-C477-3 controls */
  ck("min target", kMinTarget, 48);
  auto ip = iconButtonPlan();
  ck("icon plan w", ip.minWidth, 48); ck("icon plan h", ip.minHeight, 48);
  ck("icon plan size", ip.iconSize, 20);
  ck("icon plan custom", iconButtonPlan(24).iconSize, 24);
  auto ap = actionButtonPlan(true);
  ck("action merged", ap.mergedSemantics, 1);
  ck("action visible cleared", ap.visibleTextCleared, 1);
  ck("action icon 16", ap.iconSize, 16);
  ck("action no icon 0", actionButtonPlan(false).iconSize, 0);
  ck("action spacer", kActionIconSpacer, 4);
  ck("chip selected check", filterChipPlan(true,true).iconSize, 16);
  ck("chip unselected no check", filterChipPlan(false,true).iconSize, 0);
  ck("chip hide check", filterChipPlan(true,false).iconSize, 0);
  ck("chip linux min width", filterChipPlan(true,true).minWidth, 48);
  ck("badge icon 14", kBadgeIcon, 14); ck("badge border 1", kBadgeBorder, 1);
  ck("badge pad x", kBadgePadX, 8); ck("badge pad y", kBadgePadY, 3);
  ck("variant filled", variantFor(EntityActionStyle::Filled), 0);
  ck("variant tonal", variantFor(EntityActionStyle::Tonal), 1);
  ck("variant outlined default", variantFor(EntityActionStyle::Outlined), 2);
  ck("variant text", variantFor(EntityActionStyle::Text), 3);
  cks("toolchrome cd wins", toolChromeName(
      std::string("A"), std::string("B")).value_or(""), "A");
  cks("toolchrome label fallback", toolChromeName(
      std::nullopt, std::string("B")).value_or(""), "B");
  ck("toolchrome blank label none", toolChromeName(
      std::nullopt, std::string("  ")).has_value(), 0);
  /* D-C477-4 radar Android vectors */
  std::set<std::string> friends{"f","both"}, muted{"b","both"};
  ck("kind friend", (int)resolveMarkerKind("f",friends,muted),
     (int)RadarMarkerKind::Friend);
  ck("kind blocked", (int)resolveMarkerKind("b",friends,muted),
     (int)RadarMarkerKind::Blocked);
  ck("kind resident", (int)resolveMarkerKind("r",friends,muted),
     (int)RadarMarkerKind::Resident);
  ck("kind blocked precedence",
     (int)resolveMarkerKind("both",friends,muted),
     (int)RadarMarkerKind::Blocked);
  std::vector<Nearby> avatars{{"f",128,140,25},{"b",148,128,25},
                              {"r",128,98,25}};
  std::string summary = summarizeRadar("3 nearby", avatars,
      std::array<double,3>{128,128,25}, friends, muted);
  ck("summary friend", summary.find("1 friend") != std::string::npos, 1);
  ck("summary blocked", summary.find("1 blocked") != std::string::npos, 1);
  ck("summary nearest", summary.find(
      "nearest 12 meters North") != std::string::npos, 1);
  cks("summary exact form", summary,
      "Region radar: 3 nearby, nearest 12 meters North, "
      "1 friend, 1 blocked");
  cks("summary no self", summarizeRadar("3 nearby", avatars,
      std::nullopt, friends, muted),
      "Region radar: 3 nearby, 1 friend, 1 blocked");
  cks("summary empty sets no roles", summarizeRadar("3 nearby",
      avatars, std::nullopt, {}, {}), "Region radar: 3 nearby");
  std::vector<Nearby> twoFriends{{"f",0,10,0},{"both",0,20,0}};
  cks("roles friend excludes muted", roleBreakdown(
      twoFriends, friends, muted), "1 friend, 1 blocked");
  cks("bearing north", bearing8(0, 5), "North");
  cks("bearing east", bearing8(5, 0), "East");
  cks("bearing south", bearing8(0, -5), "South");
  cks("bearing west", bearing8(-5, 0), "West");
  cks("bearing ne", bearing8(5, 5), "North-East");
  auto gf = markerGeometry(RadarMarkerKind::Friend);
  ckd("friend halo", gf.halo, 10); ckd("friend inner", gf.inner, 7.5);
  ckd("friend stroke", gf.stroke, 1.25); ck("friend diamond", gf.shape, 0);
  auto gb = markerGeometry(RadarMarkerKind::Blocked);
  ckd("blocked halo", gb.halo, 9); ckd("blocked inner", gb.inner, 7);
  ckd("blocked cross", gb.cross, 4.5); ck("blocked square", gb.shape, 1);
  auto gr = markerGeometry(RadarMarkerKind::Resident);
  ckd("resident halo", gr.halo, 9); ckd("resident fill", gr.inner, 7);
  ck("resident circle", gr.shape, 2);
  /* C ABI */
  int64_t cv = -1;
  ck("abi constant status", (int)lp_c477_entitya11y_constant(1,&cv), 0);
  ck("abi additions", cv, 1342);
  const char* sv = nullptr;
  ck("abi string status", (int)lp_c477_entitya11y_string(0,&sv), 0);
  cks("abi header path", sv, "include/linkpoint_linux/EntityA11y.h");
  int32_t ov = -1;
  lp_c477_entitya11y_plan(1,1,1,1,1,1,1,1,&ov); ck("abi plan", ov, 1);
  lp_c477_entitya11y_kind(1,1,&ov);
  ck("abi kind blocked precedence", ov, (int)RadarMarkerKind::Blocked);
  lp_c477_entitya11y_kind(1,0,&ov);
  ck("abi kind friend", ov, (int)RadarMarkerKind::Friend);
  lp_c477_entitya11y_label(1,1,0,&ov); ck("abi label qualified", ov, 1);
  lp_c477_entitya11y_label(1,0,1,&ov); ck("abi label fallback", ov, 1);
  lp_c477_entitya11y_badge(2,&ov); ck("abi badge contrast ok", ov, 1);
  std::printf("entity_a11y_harness: %d checks, %d failures\n",
              checks, failures);
  return failures ? 1 : 0;
}
