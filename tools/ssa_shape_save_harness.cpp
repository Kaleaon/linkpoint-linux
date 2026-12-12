/* ssa_shape_save_harness — mirror cycle 479 (PR #304). */
#include "linkpoint_base.h"
#include "linkpoint_linux/SsaShapeSave.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace linkpoint::ssashape;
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
static bool has(const std::string& s, const std::string& sub) {
  return s.find(sub) != std::string::npos;
}
int main() {
  ck("plan", planOk(1,1,1,1,1,1,1,1), 1);
  ck("plan gap", planOk(1,1,1,1,1,1,1,0), 0);
  ck("files", kFiles, 11); ck("additions", kAdditions, 1831);
  ck("deletions", kDeletions, 81);
  cks("merge sha", kMergeSha,
      "259a70ea1466eed53c544404cff69161e2b1552f");
  cks("head sha", kHeadSha,
      "dc38899c20593a86b4a53e5bf895e987f9978be3");
  ck("version", kWearableVersion, 22);
  ck("shape code", kShapeTypeCode, 0);
  ck("asset bodypart", kAssetTypeBodypart, 13);
  ck("inv wearable", kInvTypeWearable, 18);
  ck("folder bodypart", kFolderTypeBodypart, 13);
  ck("name max", kNameMax, 63);
  ck("perm modify", kPermModify, 0x4000);
  ck("full mask", kFullMask, 0x7fffffff);
  ck("fetch timeout", kFetchTimeoutMs, 15000);
  ck("step1 timeout", kUpdateStep1TimeoutMs, 30000);
  ck("step2 timeout", kUpdateStep2TimeoutMs, 45000);
  ck("strings", kNewStrings, 18);
  cks("description", kDescription,
      "Edited in Linkpoint Body Shape Studio");

  /* sync state */
  ck("idle kind", (int)idle().kind, 0);
  ck("idle inactive", idle().isActive(), 0);
  ck("uploading active", uploading().isActive(), 1);
  ck("baking active", baking().isActive(), 1);
  ck("succeeded inactive", succeeded().isActive(), 0);
  ck("failed inactive", failed("x").isActive(), 0);
  cks("uploading msg", uploading().message,
      "Uploading Shape wearable\xE2\x80\xA6");
  cks("baking msg", baking().message,
      "Requesting grid bake\xE2\x80\xA6");
  cks("succeeded msg", succeeded().message,
      "Appearance synced to grid");
  ck("failed defaults req", failed("x").requiresSaveAsNew, 0);
  ck("failed defaults retry", failed("x").retryable, 1);
  cks("disconnected msg", disconnected().message,
      "Not connected to a grid.");
  ck("disconnected retry", disconnected().retryable, 1);
  ck("disconnected not reqnew", disconnected().requiresSaveAsNew, 0);
  ck("clear active kept", (int)clearStatus(baking()).kind, 2);
  ck("clear failed idle", (int)clearStatus(failed("x")).kind, 0);
  ck("clear succeeded idle", (int)clearStatus(succeeded()).kind, 0);
  cks("bake http", bakeHttpFailed(503).message,
      "Grid bake request failed (HTTP 503). Please try again.");
  cks("bake io blank", bakeIoFailed("  ").message,
      "Grid bake request failed. Please try again.");
  cks("bake io msg", bakeIoFailed("boom").message, "boom");
  cks("msgOr blank", msgOr("", "fb"), "fb");
  cks("msgOr keep", msgOr("m", "fb"), "m");

  /* serializer defaults */
  std::string s = serializeShape({{33, 0.5f}, {36, 0.25f}});
  ck("ser header", has(s, "LLWearable version 22\nMy Shape\n\n"), 1);
  ck("ser perms tab", has(s, "\tpermissions 0\n\t{\n"), 1);
  ck("ser base mask", has(s, "base_mask\t7fffffff"), 1);
  ck("ser next owner", has(s, "next_owner_mask\t00082000"), 1);
  ck("ser sale", has(s, "\tsale_info\t0\n"), 1);
  ck("ser sale type", has(s, "sale_type\tnot"), 1);
  ck("ser sale price", has(s, "sale_price\t10"), 1);
  ck("ser type0", has(s, "\ntype 0\nparameters 2\n"), 1);
  ck("ser param fmt", has(s, "33 0.5000\n36 0.2500\n"), 1);
  ck("ser textures0", has(s, "textures 0\n"), 1);
  ck("ser sorted", serializeShape({{37,1.f},{33,0.f}})
      .find("33 ") < serializeShape({{37,1.f},{33,0.f}}).find("37 "), 1);

  /* parse + preserve */
  std::string orig =
    "LLWearable version 22\nOld Shape\n\n"
    "\tpermissions 0\n\t{\n\t\tbase_mask\t0000ffff\n\t}\n"
    "\tsale_info\t0\n\t{\n\t\tsale_type\tnot\n\t}\n"
    "type 0\nparameters 3\n33 0.1000\n36 0.2000\n99 0.9000\n"
    "textures 1\n5 abc-uuid\n";
  auto p = parseWearable(orig);
  ck("parse ok", p.has_value(), 1);
  ck("parse version", p->version, 22);
  cks("parse name", p->name, "Old Shape");
  ck("parse type", p->typeCode, 0);
  ck("parse params", (long long)p->parameters.size(), 3);
  ck("parse textures", (long long)p->textures.size(), 1);
  ck("parse perms kept", p->permissionsBlock.has_value(), 1);
  ck("parse sale kept", p->saleInfoBlock.has_value(), 1);
  ck("parse perms tab restored",
     p->permissionsBlock->rfind("\tpermissions", 0) == 0, 1);
  std::string s2 = serializeShape({{33, 0.75f}}, "", &*p,
                                  "owner-1", "creator-1");
  ck("ser keeps name", has(s2, "\nOld Shape\n"), 1);
  ck("ser slider wins", has(s2, "33 0.7500"), 1);
  ck("ser unedited kept", has(s2, "99 0.9000"), 1);
  ck("ser other kept", has(s2, "36 0.2000"), 1);
  ck("ser perms preserved", has(s2, "base_mask\t0000ffff"), 1);
  ck("ser texture preserved", has(s2, "5 abc-uuid"), 1);
  ck("parse garbage", parseWearable("nope").has_value(), 0);
  ck("parse empty", parseWearable("").has_value(), 0);
  auto p2 = parseWearable("LLWearable\nN\ntype 0\nparameters 0\n");
  ck("parse version default", p2->version, 22);
  cks("sanitize crlf", sanitizeName(" A\rB\nC "), "A B C");
  ck("sanitize take63",
     (long long)sanitizeName(std::string(80, 'x')).size(), 63);
  std::string s3 = serializeShape({}, "Named", nullptr,
                                  "owner-1", "creator-1");
  ck("ser creator id", has(s3, "creator_id\tcreator-1"), 1);
  ck("ser owner id", has(s3, "owner_id\towner-1"), 1);
  ck("ser last owner null",
     has(s3, std::string("last_owner_id\t") + kNullUuid), 1);

  /* route */
  RouteInput in;
  ck("route disconnected", (int)decideRoute(in).route, 0);
  in.connected = true;
  ck("route legacy", (int)decideRoute(in).route, 1);
  cks("legacy baking msg", decideRoute(in).state.message,
      "Syncing body shape to grid\xE2\x80\xA6");
  in.hasSsaCap = true; in.hasShapeItem = true;
  in.canModify = false; in.hasUpdateCap = true;
  auto nm = decideRoute(in);
  ck("route nomodify", (int)nm.route, 2);
  ck("nomodify reqnew", nm.state.requiresSaveAsNew, 1);
  ck("nomodify not retry", nm.state.retryable, 0);
  ck("nomodify msg", has(nm.state.message, "no-modify"), 1);
  in.canModify = true;
  ck("route inplace", (int)decideRoute(in).route, 3);
  cks("inplace uploading", decideRoute(in).uploadingMessage,
      "Uploading Shape wearable\xE2\x80\xA6");
  in.hasShapeItem = false; in.hasWornItemId = true;
  in.hasNewFileCap = false;
  ck("unknown modify not inplace",
     (int)decideRoute(in).route, 5);
  in.hasNewFileCap = true; in.saveAsNew = true;
  ck("route create new", (int)decideRoute(in).route, 4);
  cks("create uploading", decideRoute(in).uploadingMessage,
      "Saving new Shape wearable\xE2\x80\xA6");
  in.hasNewFileCap = false;
  ck("missing caps saveasnew msg",
     has(decideRoute(in).state.message,
         "NewFileAgentInventory to save a new Shape"), 1);
  in.saveAsNew = false;
  ck("missing caps msg",
     has(decideRoute(in).state.message,
         "UpdateAgentInventory or NewFileAgentInventory"), 1);

  cks("target inplace", targetName("Base", false, "X"), "Base");
  cks("target edited", targetName("Base", true, ""),
      "Base (Edited)");
  cks("target named", targetName("Base", true, " New "), "New");
  ck("target take63",
     (long long)targetName(std::string(70,'y'), true, "").size(), 63);
  cks("base item", baseName("I", "W", "A"), "I");
  cks("base worn", baseName("", "W", "A"), "W");
  cks("base asset", baseName("", "", "A"), "A");
  cks("base default", baseName("", "", ""), "My Shape");
  ck("canmodify mask", canModifyMask(0x4000), 1);
  ck("canmodify nomask", canModifyMask(0x8000), 0);
  ck("resolve worn first", resolveWornShape(true, 3), 0);
  ck("resolve cof", resolveWornShape(false, 3), 1);
  ck("resolve none", resolveWornShape(false, -1), -1);
  cks("viewerasset body",
      viewerAssetUrl("https://x/cap", "abc", true),
      "https://x/cap?bodypart_id=abc");
  cks("viewerasset clothing sep",
      viewerAssetUrl("https://x/cap?z=1", "abc", false),
      "https://x/cap?z=1&clothing_id=abc");
  cks("viewerasset null", viewerAssetUrl("https://x", kNullUuid, true),
      "");
  cks("viewerasset nocap", viewerAssetUrl("", "abc", true), "");

  /* two-step */
  ck("step1 http", evalStep1({false,500,"","","",""}).ok, 0);
  ck("step1 http msg",
     has(evalStep1({false,500,"","","",""}).error, "HTTP 500"), 1);
  cks("step1 err chain1",
      evalStep1({true,200,"","denied","m","st"}).error, "denied");
  cks("step1 err chain2",
      evalStep1({true,200,"","","m","st"}).error, "m");
  cks("step1 err chain3",
      evalStep1({true,200,"","","","st"}).error, "st");
  cks("step1 err default",
      evalStep1({true,200,"","","",""}).error,
      "Shape upload denied by region.");
  ck("step1 ok", evalStep1({true,200,"https://up","","",""}).ok, 1);
  ck("step2 http", evalStep2({false,502,"","","","",""}).ok, 0);
  ck("step2 complete",
     evalStep2({true,200,"complete","","","new-1",""}).ok, 1);
  cks("step2 asset pref",
      evalStep2({true,200,"complete","","","new-1","old"}).assetId,
      "new-1");
  cks("step2 asset fallback",
      evalStep2({true,200,"complete","","","","old"}).assetId, "old");
  ck("step2 bad state",
     evalStep2({true,200,"error","bad","","",""}).ok, 0);
  cks("step2 bad state msg",
      evalStep2({true,200,"error","bad","","",""}).error, "bad");
  ck("step2 absent state no asset rejected",
     evalStep2({true,200,"","","","",""}).ok, 0);
  ck("step2 absent state with asset",
     evalStep2({true,200,"","","","new-1",""}).ok, 1);

  cks("afterbake new", afterBake(true, "N", true).message,
      "Saved \"N\" and baked on grid");
  cks("afterbake inplace", afterBake(false, "N", true).message,
      "Saved and synced Shape to grid");
  ck("afterbake fail retry", afterBake(false, "N", false).retryable, 1);
  ck("afterbake fail msg",
     has(afterBake(false, "N", false).message, "Tap Retry"), 1);

  /* UI */
  ck("canSave shape cap", canSaveInPlace(1,1,0,1,1), 1);
  ck("canSave wearable cap", canSaveInPlace(1,1,1,0,0), 1);
  ck("canSave no cap", canSaveInPlace(1,1,0,0,1), 0);
  ck("canSave nomodify", canSaveInPlace(1,0,1,1,1), 0);
  ck("save enabled", saveEnabled(1,1,0,0,0), 1);
  ck("save blocked sync", saveEnabled(1,1,0,1,0), 0);
  ck("save blocked clean", saveEnabled(0,1,0,0,0), 0);
  ck("guard disconnected", guardError(false).has_value(), 1);
  ck("guard connected", guardError(true).has_value(), 0);
  ck("show saveasnew", showSaveAsNew(failed("x",true,false), true), 1);
  ck("show saveasnew wrong slot",
     showSaveAsNew(failed("x",true,false), false), 0);
  ck("chip takeoff optional", chipTakeOff(false), 1);
  ck("chip takeoff mandatory", chipTakeOff(true), 0);
  cks("string retry", stringAt(17), "Retry");
  cks("string save wear", stringAt(4), "Save & Wear");
  cks("string oob", stringAt(99), "");
  ck("caps wanted order",
     capsWantedHasUpdate({"NewFileAgentInventory",
                          "UpdateAgentInventory"}), 1);
  ck("caps wanted wrong order",
     capsWantedHasUpdate({"UpdateAgentInventory",
                          "NewFileAgentInventory"}), 0);
  ck("caps wanted absent", capsWantedHasUpdate({"ObjectMedia"}), 0);

  /* C ABI */
  int64_t v = 0; int32_t o = 0; const char* str = nullptr;
  ck("abi constant", lp_c479_ssashape_constant(0, &v), 0);
  ck("abi constant val", v, 11);
  ck("abi constant bad", lp_c479_ssashape_constant(99, &v) != 0, 1);
  ck("abi string", lp_c479_ssashape_string(1, &str), 0);
  cks("abi string val", str, "ssa_shape_save_harness");
  ck("abi plan", lp_c479_ssashape_plan(1,1,1,1,1,1,1,1,&o), 0);
  ck("abi plan val", o, 1);
  ck("abi route inplace",
     lp_c479_ssashape_route(1,1,0,1,1,1,0,&o), 0);
  ck("abi route val", o, 3);
  ck("abi serialize", lp_c479_ssashape_serialize(&o), 0);
  ck("abi serialize val", o, 1);
  ck("abi state", lp_c479_ssashape_state(&o), 0);
  ck("abi state val", o, 1);

  std::printf("%d checks, %d [FAIL]\n", checks, failures);
  return failures ? 1 : 0;
}
