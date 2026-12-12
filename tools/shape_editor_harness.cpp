/* shape_editor_harness — cycle 486 (PR #223 -> #192). */
#include "linkpoint_base.h"
#include "linkpoint_linux/ShapeEditor.h"
#include <cmath>
#include <cstdio>
#include <string>
using namespace linkpoint::shapeeditor;
static int checks = 0, failures = 0;
static void ck(const char* n, long long got, long long want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %lld want %lld\n", n, got, want); }
  else std::printf("[ok] %s\n", n);
}
static void ckd(const char* n, double got, double want, double tol) {
  ck(n, std::fabs(got - want) <= tol ? 1 : 0, 1);
}
int main() {
  ck("pr223 files", kPr223Files, 6);
  ck("pr223 additions", kPr223Additions, 286);
  ck("pr223 deletions", kPr223Deletions, 57);
  ck("pr192 files", kPrFiles, 14);
  ck("pr192 additions", kPrAdditions, 2301);
  ck("pr192 deletions", kPrDeletions, 13);
  ck("categories", (long long)categories().size(), 9);
  ck("cat0", categories()[0] == "Body", 1);
  ck("cat8", categories()[8] == "Chin", 1);
  ck("cat arms absent (body claim wrong)", isCategory("Arms"), 0);
  ck("cat extremities absent", isCategory("Extremities"), 0);
  for (auto c : categories()) {
    ck("cat known", isCategory(c), 1);
    ck("cat key", categoryLabelKey(c).has_value(), 1);
  }
  ck("unknown cat no key (defect c fixed)",
     categoryLabelKey("Arms").has_value(), 0);
  ck("min sliders", kMinSliderCount, 80);
  ck("claimed sliders", kClaimedSliderCount, 83);
  ck("egg head idx", kIdxEggHead, 102);
  ck("egg head id", kEggHeadParamId, 646);
  ck("name cap", kNameCap, 63);
  ck("stem cap", kDefaultNameStemCap, 56);
  ck("desc cap", kDescriptionCap, 127);
  ck("msg update item", kMsgUpdateInventoryItem, 266);
  ck("msg upload req", kMsgAssetUploadRequest, 333);
  ck("msg upload complete", kMsgAssetUploadComplete, 334);
  ck("strings", kStringCount, 34);

  SliderSpec height{33, 33, "Body", 0.5, -1, 0.0, 2.0};
  ck("wearable id defaults to id",
     height.effectiveWearableParamId(), 33);
  SliderSpec egg{646, kIdxEggHead, "Head", 0.5, 646, -0.5, 0.5};
  ck("egg wearable id", egg.effectiveWearableParamId(), 646);
  ck("spec valid", specValid(egg, 249), 1);
  ck("spec idx oob", specValid(egg, 102), 0);
  SliderSpec bad = egg; bad.valueMax = bad.valueMin;
  ck("spec span invalid", specValid(bad, 249), 0);
  SliderSpec badcat = egg; badcat.category = "Arms";
  ck("spec cat invalid", specValid(badcat, 249), 0);
  std::vector<SliderSpec> all = {height, egg,
      {682, 119, "Head", 0.5, 682, -1.0, 1.0}};
  ck("filter head", (long long)slidersForCategory(all, "Head").size(), 2);
  ck("filter body", (long long)slidersForCategory(all, "Body").size(), 1);
  ck("filter unknown empty",
     (long long)slidersForCategory(all, "Arms").size(), 0);

  ckd("norm->float mid", normalizedToWearableFloat(height, 0.5), 1.0, 1e-9);
  ckd("norm clamp hi", normalizedToWearableFloat(height, 2.0), 2.0, 1e-9);
  ckd("norm clamp lo", normalizedToWearableFloat(height, -1.0), 0.0, 1e-9);
  ckd("negative range", normalizedToWearableFloat(egg, 0.25), -0.25, 1e-9);
  ckd("float->norm", wearableFloatToNormalized(egg, -0.25), 0.25, 1e-9);
  ckd("float clamp", wearableFloatToNormalized(egg, 99.0), 1.0, 1e-9);
  SliderSpec flat = egg; flat.valueMax = flat.valueMin;
  ckd("flat span default", wearableFloatToNormalized(flat, 0.0), 0.5, 1e-9);
  ckd("nan default",
      wearableFloatToNormalized(egg, NAN), 0.5, 1e-9);
  for (double n : {0.0, 0.17, 0.5, 0.83, 1.0})
    ckd("round trip",
        wearableFloatToNormalized(
            egg, normalizedToWearableFloat(egg, n)), n, 0.005);

  std::vector<uint8_t> base(249, 128), cur = base;
  ck("clean", hasUnsavedChanges(all, cur, base), 0);
  cur[119] = 129;
  ck("dirty slider byte", hasUnsavedChanges(all, cur, base), 1);
  cur = base; cur[200] = 1;
  ck("non-slider byte ignored", hasUnsavedChanges(all, cur, base), 0);
  std::vector<uint8_t> shorty(10, 128);
  ck("short array differs", hasUnsavedChanges(all, shorty, base), 1);
  ck("both short same",
     hasUnsavedChanges(all, shorty, shorty), 0);

  ck("save dirty mod", canSaveInPlace(true, true, false), 1);
  ck("save clean", canSaveInPlace(false, true, false), 0);
  ck("save nomod", canSaveInPlace(true, false, false), 0);
  ck("save saving", canSaveInPlace(true, true, true), 0);
  ck("highlight nomod", shouldHighlightSaveAs(false, true), 1);
  ck("highlight clean", shouldHighlightSaveAs(true, false), 1);
  ck("highlight dirty mod", shouldHighlightSaveAs(true, true), 0);

  ck("default name blank",
     defaultSaveAsName(std::nullopt) == "Custom Shape", 1);
  ck("default name spaces",
     defaultSaveAsName(std::string("  ")) == "Custom Shape", 1);
  ck("default name copy",
     defaultSaveAsName(std::string(" Classic ")) ==
         "Classic Copy", 1);
  std::string longName(80, 'x');
  ck("default name capped 61",
     (long long)defaultSaveAsName(longName).size(), 61);
  ck("sanitize blank", sanitizeSaveAsName("  ").has_value(), 0);
  ck("sanitize trim",
     sanitizeSaveAsName("  Foo ") == std::optional<std::string>("Foo"), 1);
  ck("sanitize cap",
     (long long)sanitizeSaveAsName(longName)->size(), 63);
  ck("saveas default",
     sanitizeSaveAsNameOrDefault("") == "Custom Shape", 1);
  ck("desc cap",
     (long long)sanitizeDescription(std::string(200, 'y')).size(), 127);

  ck("prompt leaving dirty", shouldPromptOnTabSwitch(2, 0, 2, true), 1);
  ck("no prompt clean", shouldPromptOnTabSwitch(2, 0, 2, false), 0);
  ck("no prompt same tab", shouldPromptOnTabSwitch(2, 2, 2, true), 0);
  ck("no prompt other tab", shouldPromptOnTabSwitch(0, 2, 2, true), 0);
  PendingLeave sw{PendingLeaveKind::SwitchTab, 0};
  PendingLeave rs{PendingLeaveKind::ResetNeutral, -1};
  ck("pending completes", pendingCompletes(true, sw), 1);
  ck("pending reset completes", pendingCompletes(true, rs), 1);
  ck("pending cancels switch", pendingCancels(false, sw), 1);
  ck("pending reset not cancel", pendingCancels(false, rs), 0);

  ck("rlva all allowed", rlvaShapeBlocked(true, true, true), 0);
  ck("rlva modify blocked", rlvaShapeBlocked(false, true, true), 1);
  ck("rlva add blocked", rlvaShapeBlocked(true, false, true), 1);
  ck("rlva remove blocked", rlvaShapeBlocked(true, true, false), 1);
  ck("gate rlva first",
     (int)gateSave(true, false, false).kind,
     (int)ShapeSaveKind::BlockedByRlva);
  ck("gate no item", (int)gateSave(false, false, true).kind,
     (int)ShapeSaveKind::Error);
  ck("gate nomod", (int)gateSave(false, true, false).kind,
     (int)ShapeSaveKind::NotModifiable);
  ck("gate ok", (int)gateSave(false, true, true).kind,
     (int)ShapeSaveKind::Success);
  ck("gate reason nomod",
     gateSave(false, true, false).reason.find("no-modify") !=
         std::string::npos, 1);
  ck("saveas rlva", (int)gateSaveAs(true, true).kind,
     (int)ShapeSaveKind::BlockedByRlva);
  ck("saveas no folder", (int)gateSaveAs(false, false).kind,
     (int)ShapeSaveKind::Error);
  ck("saveas ok", (int)gateSaveAs(false, true).kind,
     (int)ShapeSaveKind::Success);

  ck("route cap", (int)uploadRoute(true, false),
     (int)UploadRoute::UpdateAgentInventoryCap);
  ck("route udp", (int)uploadRoute(false, true),
     (int)UploadRoute::UdpFallback);
  ck("route offline", (int)uploadRoute(false, false),
     (int)UploadRoute::NotConnected);
  ck("accept asset", acceptNewAssetId(true, false), 1);
  ck("reject missing asset (defect f)", acceptNewAssetId(false, false), 0);
  ck("reject null asset (defect g)", acceptNewAssetId(true, true), 0);
  ck("cache key", wearableCacheKey("abc") == "wearable_abc", 1);
  ck("viewer asset url",
     viewerAssetUrl("https://x/cap", "abc") ==
         "https://x/cap?bodypart_id=abc", 1);
  ck("viewer asset url amp",
     viewerAssetUrl("https://x/cap?a=1", "abc") ==
         "https://x/cap?a=1&bodypart_id=abc", 1);
  ck("plan ok", planOk(2, true, true, true, true), 1);
  ck("plan no windows", planOk(0, true, true, true, true), 0);
  ck("plan no keyboard", planOk(1, true, false, true, true), 0);

  int64_t v = 0; const char* s = nullptr; int32_t o = 0;
  ck("cabi const rc", lp_c486_shapeeditor_constant(0, &v), LP_OK);
  ck("cabi const val", (long long)v, 14);
  ck("cabi const oob", lp_c486_shapeeditor_constant(99, &v),
     LP_INVALID_ARGUMENT);
  ck("cabi string rc", lp_c486_shapeeditor_string(1, &s), LP_OK);
  ck("cabi string val",
     std::string(s) == "shape_editor_harness", 1);
  ck("cabi plan rc",
     lp_c486_shapeeditor_plan(2, 1, 1, 1, 1, &o), LP_OK);
  ck("cabi plan val", o, 1);
  ck("cabi gate rc", lp_c486_shapeeditor_gate(0, 1, 0, &o), LP_OK);
  ck("cabi gate nomod", o, (int)ShapeSaveKind::NotModifiable);
  ck("cabi route rc", lp_c486_shapeeditor_route(0, 1, &o), LP_OK);
  ck("cabi route udp", o, (int)UploadRoute::UdpFallback);
  ck("cabi null out", lp_c486_shapeeditor_gate(0, 1, 1, nullptr),
     LP_INVALID_ARGUMENT);

  std::printf("%d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
