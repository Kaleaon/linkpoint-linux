/* localization_restore_harness — cycle 487 (owed
 * PR #223 delta; #192 verify-already separate). */
#include "linkpoint_base.h"
#include "linkpoint_linux/LocalizationRestore.h"
#include <cstdio>
#include <string>
using namespace linkpoint::l10nrestore;
static int checks = 0, failures = 0;
static void ck(const char* n, long long got, long long want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %lld want %lld\n", n, got, want); }
  else std::printf("[ok] %s\n", n);
}
static void cks(const char* n, const std::string& got,
                const std::string& want) {
  ck(n, got == want ? 1 : 0, 1);
}
int main() {
  ck("pr223 files", kPrFiles, 6);
  ck("pr223 additions", kPrAdditions, 286);
  ck("pr223 deletions", kPrDeletions, 57);
  ck("commerce strings", kCommerceNewStrings, 17);
  ck("commerce plurals", kCommerceNewPlurals, 1);
  ck("shell strings", kShellNewStrings, 20);
  ck("ratchet ceiling", kRatchetCeiling, 488);
  ck("zero surfaces", kZeroLiteralSurfaces, 4);
  ck("new keys total", (long long)newKeys().size(), 37);
  ck("commerce count", countDomain("commerce"), 17);
  ck("shell count", countDomain("shell"), 20);
  // every key: domain prefix matches, English non-blank,
  // format args numbered-positional only (c457 rule)
  for (auto& k : newKeys()) {
    ck("key domain prefix",
       keyDomain(k.name) == k.domain ? 1 : 0, 1);
    ck("key english nonblank",
       std::string(k.english).empty() ? 0 : 1, 1);
    ck("key format positional",
       linkpoint::l10n::hasUnnumberedFormat(k.english)
         ? 0 : 1, 1);
  }
  ck("no duplicate keys",
     linkpoint::l10n::duplicateKey([&] {
       std::vector<std::pair<std::string,std::string>> v;
       for (auto& k : newKeys())
         v.push_back({"string", k.name});
       v.push_back({"plurals", contentsPlural().name});
       return v; }()) ? 0 : 1, 1);
  cks("plural name", contentsPlural().name,
      "commerce_object_buy_contents_count");
  cks("plural one", contentsPlural().one,
      "Contents (%1$d item)");
  cks("plural other", contentsPlural().other,
      "Contents (%1$d items)");
  cks("plural form 1",
      linkpoint::l10n::pluralText(contentsPlural(), 1),
      "Contents (%1$d item)");
  cks("plural form 0",
      linkpoint::l10n::pluralText(contentsPlural(), 0),
      "Contents (%1$d items)");
  cks("plural form 7",
      linkpoint::l10n::pluralText(contentsPlural(), 7),
      "Contents (%1$d items)");
  ck("plural complete",
     linkpoint::l10n::pluralComplete({"one","other"}), 1);
  // exact spot English
  cks("close preview en",
      findKey("commerce_object_buy_close_preview")->english,
      "Close purchase preview");
  cks("confirm en",
      findKey("commerce_object_buy_confirm")->english,
      "Confirm Buy %1$s");
  cks("insufficient short en",
      findKey("commerce_object_buy_insufficient_balance_short")
        ->english,
      "Insufficient balance (have L$%1$d, need L$%2$d).");
  cks("update progress en",
      findKey("shell_update_downloading_progress")->english,
      "%1$d%% of Linkpoint %2$s");
  ck("update progress qt",
     linkpoint::l10n::toQtFormat(
       "%1$d%% of Linkpoint %2$s") ==
       "%1% of Linkpoint %2" ? 1 : 0, 1);
  ck("unknown key null", findKey("nope") == nullptr, 1);
  // D-C487-1 selection logic
  ck("contents loaded plural",
     (int)contentsHeader(true, false),
     (int)ContentsHeader::Plural);
  ck("contents loaded beats error (defect b)",
     (int)contentsHeader(true, true),
     (int)ContentsHeader::Plural);
  ck("contents error unavailable",
     (int)contentsHeader(false, true),
     (int)ContentsHeader::Unavailable);
  ck("contents loading",
     (int)contentsHeader(false, false),
     (int)ContentsHeader::Loading);
  cks("empty sale3", emptyContentsKey(3),
      "commerce_object_buy_no_contained_items");
  cks("empty sale1", emptyContentsKey(1),
      "commerce_object_buy_no_extra_items");
  cks("empty sale0", emptyContentsKey(0),
      "commerce_object_buy_no_extra_items");
  cks("delivery 1", deliveryKey(1),
      "commerce_object_buy_delivery_original");
  cks("delivery 3", deliveryKey(3),
      "commerce_object_buy_delivery_contents");
  cks("delivery 2", deliveryKey(2),
      "commerce_object_buy_delivery_received_items");
  cks("folder props", deliveryFolderName("Box", "Disp"),
      "Box");
  cks("folder display", deliveryFolderName("", "Disp"),
      "Disp");
  cks("folder fallback", deliveryFolderName("", ""),
      "Purchased Contents");
  cks("feedback purchased",
      feedbackKey(BuyFeedback::Purchased),
      "commerce_object_buy_purchased");
  cks("feedback insufficient",
      feedbackKey(BuyFeedback::Insufficient),
      "commerce_object_buy_insufficient_balance_short");
  cks("feedback disconnected",
      feedbackKey(BuyFeedback::Disconnected),
      "commerce_object_buy_disconnected");
  cks("feedback failed", feedbackKey(BuyFeedback::Failed),
      "commerce_object_buy_failed");
  cks("feedback invalid passthrough",
      feedbackKey(BuyFeedback::InvalidSale), "");
  cks("confirm submitting", confirmKey(true),
      "commerce_object_buy_processing");
  cks("confirm idle", confirmKey(false),
      "commerce_object_buy_confirm");
  // D-C487-2 update gate
  ck("downloading non-dismissible",
     updateDismissible(UpdateState::Downloading), 0);
  ck("available dismissible",
     updateDismissible(UpdateState::Available), 1);
  ck("permission dismissible",
     updateDismissible(UpdateState::NeedsInstallPermission),
     1);
  ck("failed dismissible",
     updateDismissible(UpdateState::Failed), 1);
  cks("title available",
      updateTitleKey(UpdateState::Available),
      "shell_update_available_title");
  cks("title downloading",
      updateTitleKey(UpdateState::Downloading),
      "shell_update_downloading_title");
  cks("title permission",
      updateTitleKey(UpdateState::NeedsInstallPermission),
      "shell_update_permission_title");
  cks("title failed", updateTitleKey(UpdateState::Failed),
      "shell_update_failed_title");
  cks("title idle none", updateTitleKey(UpdateState::Idle),
      "");
  cks("progress determinate", downloadProgressKey(100),
      "shell_update_downloading_progress");
  cks("progress indeterminate", downloadProgressKey(0),
      "shell_update_downloading_indeterminate");
  cks("progress negative indeterminate",
      downloadProgressKey(-1),
      "shell_update_downloading_indeterminate");
  // D-C487-3 teleport domain
  cks("teleport key", kLandmarkTeleportKey,
      "social_info_teleport");
  cks("teleport old key", kLandmarkTeleportOldKey,
      "commerce_grid_search_teleport");
  cks("teleport english same", kTeleportEnglish, "Teleport");
  cks("teleport domain social",
      keyDomain(kLandmarkTeleportKey), "social");
  cks("teleport old domain commerce",
      keyDomain(kLandmarkTeleportOldKey), "commerce");
  // D-C487-4 zero-literal surfaces
  ck("surfaces listed",
     (long long)zeroLiteralSurfaces().size(), 4);
  cks("surface 0", zeroLiteralSurfaces()[0],
      "ui/InfoScreens.kt");
  cks("surface 3", zeroLiteralSurfaces()[3],
      "update/UpdateGate.kt");
  ck("clean surface ok", zeroLiteralSurfaceOk(
       "Text(stringResource(R.string.x))"), 1);
  ck("hardcoded surface fails", zeroLiteralSurfaceOk(
       "Text(\"Hello world\") "
       "Text(stringResource(R.string.x))"), 0);
  ck("no localized call fails", zeroLiteralSurfaceOk(
       "Text(label)"), 0);
  ck("exempt literal ok", zeroLiteralSurfaceOk(
       "Text(\"L$\") Text(stringResource(R.string.x))"), 1);
  ck("named text literal counted",
     hardcodedTextLiterals("Text(text = \"Hello there\")"),
     1);
  ck("coverage floor credited",
     linkpoint::l10n::coverage(95, 5).pass, 1);
  ck("coverage below floor",
     linkpoint::l10n::coverage(94, 6).pass, 0);
  // D-C487-5 scanner + ratchet
  ck("extract args",
     (long long)extractCallArgs(
       "ThemedHudChip(label = \"Hi\", x = f(1,2))",
       "ThemedHudChip").size(), 1);
  ck("extract excludes decl",
     (long long)extractCallArgs(
       "fun ThemedHudChip(label: String) {}",
       "ThemedHudChip").size(), 0);
  ck("extract ident boundary",
     (long long)extractCallArgs(
       "MyThemedHudChip(\"Hi\")", "ThemedHudChip").size(),
     0);
  ck("split args",
     (long long)splitTopLevelArgs(
       "\"a,b\", f(1,2), [3,4], {5,6}").size(), 4);
  ck("split empty",
     (long long)splitTopLevelArgs("").size(), 0);
  {
    auto r = ratchetCount(
      "ThemedSwitchRow(title = \"Enable thing\", "
      "summary = \"Does stuff\")\n"
      "ThemedRadioRow(\"Pick one\")\n"
      "ThemedSectionTitle(title = stringResource(R.string.a))\n"
      "ThemedHudChip(label = \"L$\")\n"
      "showSnackbar(message = \"Saved\", "
      "actionLabel = \"Undo\")\n"
      "Icon(contentDescription = \"Close panel\")\n"
      "Icon(contentDescription = stringResource(R.string.b))");
    ck("ratchet total", r.total, 6);
    ck("ratchet switch", r.perWrapper[0], 2);
    ck("ratchet radio", r.perWrapper[1], 1);
    ck("ratchet section", r.perWrapper[2], 0);
    ck("ratchet chip exempt", r.perWrapper[3], 0);
    ck("ratchet snackbar", r.perWrapper[4], 2);
    ck("ratchet contentdesc", r.contentDescription, 1);
    ck("ratchet pass", r.pass, 1);
  }
  {
    std::string big;
    for (int i = 0; i < 489; ++i)
      big += "ThemedHudChip(label = \"Chip label\")\n";
    auto r = ratchetCount(big);
    ck("ratchet 489 counted", r.total, 489);
    ck("ratchet 489 fails", r.pass, 0);
  }
  ck("plan ok", planOk(2, true, true, true, true, true), 1);
  ck("plan no windows",
     planOk(0, true, true, true, true, true), 0);
  ck("plan no guardrail",
     planOk(2, true, true, true, false, true), 0);

  int64_t v = 0; const char* s = nullptr; int32_t o = 0;
  ck("cabi const rc", lp_c487_l10nrestore_constant(0, &v),
     LP_OK);
  ck("cabi const val", (long long)v, 6);
  ck("cabi const oob",
     lp_c487_l10nrestore_constant(99, &v),
     LP_INVALID_ARGUMENT);
  ck("cabi string rc", lp_c487_l10nrestore_string(1, &s),
     LP_OK);
  ck("cabi string val",
     std::string(s) == "localization_restore_harness", 1);
  ck("cabi plan rc",
     lp_c487_l10nrestore_plan(2, 1, 1, 1, 1, 1, &o), LP_OK);
  ck("cabi plan val", o, 1);
  ck("cabi keys rc", lp_c487_l10nrestore_keys(&o), LP_OK);
  ck("cabi keys val", o, 37);
  ck("cabi ratchet rc",
     lp_c487_l10nrestore_ratchet(&o), LP_OK);
  ck("cabi ratchet val", o, 488);
  ck("cabi null out",
     lp_c487_l10nrestore_keys(nullptr),
     LP_INVALID_ARGUMENT);

  std::printf("%d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
