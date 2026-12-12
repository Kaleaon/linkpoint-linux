/* Mirror cycle 475: PR #306 Build Studio inventory asset
 * picker + transactional batch PBR commits. Qt-free checks. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/BuildStudioPicker.h"
using namespace linkpoint::bspicker;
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
  ck("additions 1501", kAdditions == 1501);
  ck("deletions 175", kDeletions == 175);
  ck("merge sha", std::string(kMergeSha) ==
     "4fba852fbf97b1c7f738f32adf3ff05a16d25a43");
  ck("head sha", std::string(kHeadSha) ==
     "5e74083e2606e825624dbb9258cdb1cc64404540");
  ck("base sha", std::string(kBaseSha) ==
     "c33aa3bd95d2e77b53967e9842694b5d6cfec808");
  ck("default max faces 8", kDefaultMaxFaces == 8);
  ck("asset texture 0", kAssetTexture == 0);
  ck("asset material 57", kAssetMaterial == 57);
  ck("asset link 24", kAssetLink == 24);
  ck("min target 48", kMinTargetDp == 48);
  ck("browse surfaces 6", kBrowseSurfaces == 6);
  ck("cap name", std::string(kModifyMaterialParamsCap) ==
     "ModifyMaterialParams");
  ck("slot names", std::string(kPbrSlotNames[0]) == "Base Color" &&
     std::string(kPbrSlotNames[1]) == "Metallic-Roughness" &&
     std::string(kPbrSlotNames[2]) == "Normal" &&
     std::string(kPbrSlotNames[3]) == "Emissive");

  /* D-C475-1 resolvedFaceCount */
  ck("mesh decoded wins", resolvedFaceCount(6, SculptKind::Mesh, 0, {}, 0) == 6);
  ck("mesh decoded wins over sculpt",
     resolvedFaceCount(3, SculptKind::Sculpt, 0, {}, 0) == 3);
  ck("mesh zero ignored", resolvedFaceCount(0, SculptKind::Sculpt, 0, {}, 0) == 1);
  ck("mesh negative ignored",
     resolvedFaceCount(-2, SculptKind::None, 0, {}, 5) == 5);
  ck("sculpt 1 face", resolvedFaceCount(std::nullopt, SculptKind::Sculpt, 9, {7}, 9) == 1);
  ck("mesh materialIds", resolvedFaceCount(std::nullopt, SculptKind::Mesh, 4, {}, 0) == 4);
  ck("mesh explicit faces", resolvedFaceCount(std::nullopt, SculptKind::Mesh, 2, {0, 5}, 0) == 6);
  ck("mesh unknown 8", resolvedFaceCount(std::nullopt, SculptKind::Mesh, 0, {}, 0) == 8);
  ck("prim volume faces", resolvedFaceCount(std::nullopt, SculptKind::None, 0, {}, 6) == 6);
  ck("prim at least 1", resolvedFaceCount(std::nullopt, SculptKind::None, 0, {}, 0) == 1);

  /* D-C475-2 targeting */
  ck("all faces 6", resolveTargetFaces(-1, 6) ==
     std::vector<int>({0,1,2,3,4,5}));
  ck("all faces 3", resolveTargetFaces(-1, 3) == std::vector<int>({0,1,2}));
  ck("all faces 1", resolveTargetFaces(-1, 1) == std::vector<int>({0}));
  ck("all faces default 8", resolveTargetFaces(-1).size() == 8);
  ck("face clamp high", resolveTargetFaces(7, 6) == std::vector<int>({5}));
  ck("face exact", resolveTargetFaces(3, 6) == std::vector<int>({3}));
  ck("faceCount floor 1", resolveTargetFaces(-1, 0) == std::vector<int>({0}));
  ck("inspect explicit clamp",
     resolveInspectionFaceIndex(9, {}, 6) == 5);
  ck("inspect first assigned",
     resolveInspectionFaceIndex(-1, {kNilUuid, kNilUuid, "m2"}, 6) == 2);
  ck("inspect none assigned 0",
     resolveInspectionFaceIndex(-1, {kNilUuid, kNilUuid}, 6) == 0);
  ck("inspect assigned beyond count 0",
     resolveInspectionFaceIndex(-1, {kNilUuid,kNilUuid,kNilUuid,"m3"}, 3) == 0);
  ck("label all 6", formatTargetFaceLabel(-1, 6) == "All Faces (6 faces)");
  ck("label all 1", formatTargetFaceLabel(-1, 1) == "All Faces (1 face)");
  ck("label all unknown", formatTargetFaceLabel(-1) == "All Faces");
  ck("label face", formatTargetFaceLabel(3, 6) == "Face F3");
  Status good{"done"}, bad{"nope", true};
  ck("status default success", !good.isError &&
     bannerTone(good) == BannerTone::Primary);
  ck("status error tone", bad.isError &&
     bannerTone(bad) == BannerTone::Error);
  ck("uuid canonical", parseRequiredUuid(
     " 10000000-0000-4000-8000-000000000001 ").has_value());
  ck("uuid lowercased", parseRequiredUuid(
     "AAAAAAAA-BBBB-CCCC-DDDD-EEEEEEEEEEEE").value() ==
     "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee");
  ck("uuid blank rejected", !parseRequiredUuid("   "));
  ck("uuid short rejected (defect a)", !parseRequiredUuid("1-1-1-1-1"));
  ck("uuid no dashes rejected",
     !parseRequiredUuid("10000000000040008000000000000001"));
  ck("uuid bad hex rejected",
     !parseRequiredUuid("zzzzzzzz-0000-4000-8000-000000000001"));
  ck("uuid bad dash rejected",
     !parseRequiredUuid("100000000-000-4000-8000-000000000001"));

  /* D-C475-3 picker (Android test fixture shape) */
  Inventory inv;
  inv.rootId = "root";
  inv.folders = {{"root","","My Inventory",8},
                 {"tex","root","Textures",0},
                 {"mat","root","Materials",57},
                 {"fav","mat","Favorites",-1}};
  inv.items = {
    {"i1","tex","Copper Albedo","Warm brushed copper","tex1",0,0,""},
    {"i2","tex","Broken Texture","",kNilUuid,0,0,""},
    {"i3","mat","Brushed Copper PBR","Metallic glTF material","mat1",57,57,""},
    {"i4","fav","Copper Material Shortcut","","i3",24,57,"i3"},
    {"i5","tex","ReadMe","","tex2",7,7,""}};
  inv.loaded = {"root","tex","mat","fav"};
  ck("default folder texture",
     defaultFolderIdForAssetType(inv, 0).value() == "tex");
  ck("default folder material",
     defaultFolderIdForAssetType(inv, 57).value() == "mat");
  ck("default folder fallback root",
     defaultFolderIdForAssetType(inv, 7).value() == "root");
  auto texE = filterPickerEntries(inv, "tex", 0, "");
  ck("browse not global", !texE.isGlobalSearch);
  ck("browse tex only valid", texE.items.size() == 1 &&
     texE.items[0].id == "i1");
  auto matE = filterPickerEntries(inv, "mat", 57, "");
  ck("browse mat folders", matE.folders.size() == 1 &&
     matE.folders[0].id == "fav");
  ck("browse mat items", matE.items.size() == 1 &&
     matE.items[0].id == "i3");
  auto linkE = filterPickerEntries(inv, "fav", 57, "");
  ck("link item listed", linkE.items.size() == 1 &&
     linkE.items[0].id == "i4");
  ck("link unwraps asset",
     resolvePickerAssetId(inv, inv.items[3]).value() == "mat1");
  ck("nil asset unpickable", !resolvePickerAssetId(inv, inv.items[1]));
  Item dangling = inv.items[3]; dangling.linkTargetId = "gone";
  ck("dangling link unpickable", !resolvePickerAssetId(inv, dangling));
  auto search = filterPickerEntries(inv, "root", 57, "copper");
  ck("search global", search.isGlobalSearch && search.folders.empty());
  ck("search copper 2", search.items.size() == 2);
  ck("search case-insensitive",
     filterPickerEntries(inv, "root", 0, "COPPER").items.size() == 1);
  ck("search description",
     filterPickerEntries(inv, "root", 0, "brushed").items.size() == 1);
  ck("search blank query browses",
     !filterPickerEntries(inv, "tex", 0, "  ").isGlobalSearch);
  ck("display name tex",
     resolveAssetDisplayName(inv, std::string("tex1"), "blank").value() ==
     "Copper Albedo");
  ck("display name mat",
     resolveAssetDisplayName(inv, std::string("mat1"), "blank").value() ==
     "Brushed Copper PBR");
  ck("display name blank",
     resolveAssetDisplayName(inv, std::string("blank"), "blank").value() ==
     "Blank Texture");
  ck("display name nil none",
     !resolveAssetDisplayName(inv, std::string(kNilUuid), "blank"));
  ck("display name null none",
     !resolveAssetDisplayName(inv, std::nullopt, "blank"));
  auto crumbs = breadcrumbPath(inv, "fav");
  ck("breadcrumbs root-first", crumbs.size() == 3 &&
     crumbs[0].name == "My Inventory" && crumbs[1].name == "Materials" &&
     crumbs[2].name == "Favorites");
  Inventory cyclic = inv;
  cyclic.folders[0].parentId = "fav";
  ck("breadcrumbs cycle-safe", breadcrumbPath(cyclic, "fav").size() == 3);
  ck("fetch unloaded", pickerShouldFetch(inv, "newfolder", 0));
  ck("no fetch loaded", !pickerShouldFetch(inv, "tex", 0));
  ck("fetch on refresh", pickerShouldFetch(inv, "tex", 1));

  /* D-C475-4 batch commit */
  auto batch = planBatchCommit({0,1,2,3,4,5}, false,
                               {true,true,true,true,true,true});
  ck("batch valid sides", batch.validSides.size() == 6);
  ck("batch can commit", batch.canCommit);
  ck("batch single flush", batch.flushCount == 1);
  ck("batch not partial", !batch.partialQueue);
  auto dedup = planBatchCommit({2,2,-1,0,2}, false, {true,true});
  ck("batch distinct non-negative order",
     dedup.validSides == std::vector<int>({2,0}));
  ck("batch in-flight blocked",
     !planBatchCommit({0}, true, {true}).canCommit);
  ck("batch empty blocked",
     !planBatchCommit({-1}, false, {}).canCommit);
  ck("batch none queued blocked",
     !planBatchCommit({0,1}, false, {false,false}).canCommit);
  auto partial = planBatchCommit({0,1}, false, {true,false});
  ck("batch partial flagged (defect b)",
     partial.canCommit && partial.partialQueue && partial.flushCount == 1);
  ck("single delegates to batch",
     planBatchCommit({4}, false, {true}).validSides ==
     std::vector<int>({4}));

  /* D-C475-5 rollback + strings */
  EditorState prev{0.25f, 0.70f, "m"}, next{0.90f, 0.70f, "m"};
  ck("rollback success keeps next",
     resolvePbrCommitOutcome(prev, next, true) == next);
  ck("rollback failure restores prev",
     resolvePbrCommitOutcome(prev, next, false) == prev);
  ck("rollback values exact",
     resolvePbrCommitOutcome(prev, next, false).metallicFactor == 0.25f);
  ck("string browse", std::string(kPickerStrings[0]) == "Browse");
  ck("string manual", std::string(kPickerStrings[1]) == "Manual UUID");
  ck("string invalid uuid", has(kPickerStrings[5], "36-character"));
  ck("string pick texture", std::string(kPickerStrings[6]) == "Pick Texture");
  ck("string pick material",
     std::string(kPickerStrings[7]) == "Pick PBR Material");
  ck("string empty loaded-only", has(kPickerStrings[12], "search loaded"));
  ck("plan ok", planOk(1,1,1,1,1,1,1,1));
  ck("plan rejects zero", !planOk(1,1,1,1,1,1,1,0));

  /* C ABI stub */
  { int64_t v = 0;
    ck("abi constant files", lp_c475_bspicker_constant(0, &v) == LP_OK && v == 8);
    ck("abi constant additions",
       lp_c475_bspicker_constant(1, &v) == LP_OK && v == 1501);
    ck("abi constant bad", lp_c475_bspicker_constant(99, &v) != LP_OK);
    const char* s = nullptr;
    ck("abi string header", lp_c475_bspicker_string(0, &s) == LP_OK &&
       std::string(s).find("BuildStudioPicker.h") != std::string::npos);
    int32_t o = 0;
    ck("abi plan", lp_c475_bspicker_plan(1,1,1,1,1,1,1,1,&o) == LP_OK && o == 1);
    ck("abi face count mesh",
       lp_c475_bspicker_face_count(6, 2, 0, 0, &o) == LP_OK && o == 6);
    ck("abi face count sculpt",
       lp_c475_bspicker_face_count(0, 1, 0, 0, &o) == LP_OK && o == 1);
    ck("abi target count",
       lp_c475_bspicker_target_count(-1, 6, &o) == LP_OK && o == 6);
    ck("abi batch flush",
       lp_c475_bspicker_batch(6, 0, 6, &o) == LP_OK && o == 1);
    ck("abi batch blocked",
       lp_c475_bspicker_batch(6, 1, 6, &o) == LP_OK && o == 0);
    ck("abi uuid ok", lp_c475_bspicker_uuid(
       "10000000-0000-4000-8000-000000000001", &o) == LP_OK && o == 1);
    ck("abi uuid bad", lp_c475_bspicker_uuid("nope", &o) == LP_OK && o == 0); }

  std::string hdr = readf("include/linkpoint_linux/BuildStudioPicker.h");
  std::string doc = readf("docs/C475-BUILD-STUDIO-PICKER-PARAMETERS.md");
  ck("header D-C475", has(hdr, "D-C475-1") && has(hdr, "D-C475-6"));
  ck("header Qt translation", has(hdr, "QDialog") &&
     has(hdr, "QDockWidget") && has(hdr, "AT-SPI"));
  ck("header credits c473", has(hdr, "cycle-473"));
  ck("header defects recorded", has(hdr, "defects NOT copied"));
  ck("doc present", has(doc, "C475") && has(doc, "4fba852f"));
  ck("doc Qt pending honest", has(doc, "PENDING"));

  printf("[ok] build_studio_picker_harness %d/%d\n", ok, ok + fail);
  return fail ? 1 : 0;
}
