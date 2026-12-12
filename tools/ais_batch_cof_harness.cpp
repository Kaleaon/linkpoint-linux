/* ais_batch_cof_harness — mirror cycle 480 (PR #259). */
#include "linkpoint_base.h"
#include "linkpoint_linux/AisBatchCof.h"
#include <cstdio>
#include <string>
#include <vector>
using namespace linkpoint::aisbatch;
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
int main() {
  ck("plan", planOk(1,1,1,1,1,1,1,1), 1);
  ck("plan gap", planOk(1,1,1,1,1,1,1,0), 0);
  ck("files", kFiles, 9); ck("additions", kAdditions, 1130);
  ck("deletions", kDeletions, 213);
  cks("merge sha", kMergeSha,
      "d92d55df7a0a33e9bc695bebff4e8322c852df00");
  cks("head sha", kHeadSha,
      "43d196df4a4a3b2f4d7781a32c40ab0417db4a55");
  ck("max batch", kMaxLinksPerBatch, 50);
  ck("delete conc", kDefaultDeleteConcurrency, 6);
  ck("at link", kAtLink, 24); ck("at link folder", kAtLinkFolder, 25);
  ck("inv link", kInvTypeLink, 18);
  ck("inv folder", kInvTypeFolderLink, 8);
  cks("content type", kContentTypeLlsdXml, "application/llsd+xml");
  cks("no id msg", kNoLinkIdMsg,
      "AIS link creation response did not include a new link ID");
  cks("save fail", kSaveCofFailMsg,
      "Failed to save Current Outfit Folder link on server");
  cks("delete fail", kDeleteCofFailMsg,
      "Failed to delete Current Outfit Folder link on server");

  LinkRequest def; def.targetId = "t"; def.name = "n";
  ck("req asset default", def.assetType, 24);
  ck("req inv default", def.invType, 18);
  cks("req desc default", def.description, "");
  ck("batch size ok", validBatchSize(50), 1);
  ck("batch size zero", validBatchSize(0), 0);
  ck("batch size neg", validBatchSize(-3), 0);
  cks("batch size err", batchSizeError(0),
      "maxLinksPerBatch must be positive, got 0");
  ck("chunks empty", (long long)chunkSizes(0).size(), 0);
  ck("chunks 3", (long long)chunkSizes(3).size(), 1);
  ck("chunks 50", chunkCount(50), 1);
  ck("chunks 51", chunkCount(51), 2);
  ck("chunks 120", chunkCount(120), 3);
  ck("chunk 120 last", chunkSizes(120)[2], 20);
  ck("chunk custom", chunkCount(10, 3), 4);
  cks("category path", categoryPath("cof-1", "tid-9"),
      "/category/cof-1?tid=tid-9");
  auto v = mergeVersions({{"a",1},{"b",5}}, {{"a",3},{"b",2},{"c",7}});
  ck("ver a max", v["a"], 3); ck("ver b keep", v["b"], 5);
  ck("ver c new", v["c"], 7);
  ck("rt old", roundTripsOld(12, 5), 20);
  ck("rt new 12", roundTripsNew(12), 4);
  ck("rt new 13", roundTripsNew(13), 5);
  ck("rt new 0", roundTripsNew(0), 2);

  /* matching: out-of-order JSON */
  std::vector<ParsedEntry> parsed = {
    parsedFrom("link-2","","target-2",""),
    parsedFrom("link-1","","","target-1"),
    parsedFrom("","link-3","target-3","")};
  auto m = matchLinkIds("cof-1",
      {"target-1","target-2","target-3"}, parsed);
  cks("match 1", m[0].value_or(""), "link-1");
  cks("match 2", m[1].value_or(""), "link-2");
  cks("match 3", m[2].value_or(""), "link-3");
  /* case-insensitive target */
  auto mci = matchLinkIds("cof",
      {"TARGET-1"}, {parsedFrom("L1","","target-1","")});
  cks("match ci", mci[0].value_or(""), "L1");
  /* positional fallback, no targets */
  auto mp = matchLinkIds("cof", {"t1","t2"},
      {parsedFrom("a","","",""), parsedFrom("b","","","")});
  cks("pos 1", mp[0].value_or(""), "a");
  cks("pos 2", mp[1].value_or(""), "b");
  /* missing entry -> null */
  auto mm = matchLinkIds("cof", {"t1","t2"},
      {parsedFrom("a","","t1","")});
  cks("missing first", mm[0].value_or(""), "a");
  ck("missing null", mm[1].has_value(), 0);
  /* candidate == folder / target -> null, entry consumed */
  auto mf = matchLinkIds("cof", {"t1"},
      {parsedFrom("cof","","t1","")});
  ck("folder id null", mf[0].has_value(), 0);
  auto mt = matchLinkIds("cof", {"t1"},
      {parsedFrom("T1","","t1","")});
  ck("target id null", mt[0].has_value(), 0);
  /* blank body / no parsed */
  auto mb = matchLinkIds("cof", {"t1","t2"}, {});
  ck("blank multi null1", mb[0].has_value(), 0);
  ck("blank multi null2", mb[1].has_value(), 0);
  auto ms = matchLinkIds("cof", {"t1"}, {}, "solo-link");
  cks("single fallback", ms[0].value_or(""), "solo-link");
  auto msb = matchLinkIds("cof", {"t1"}, {}, "cof");
  ck("single fallback invalid", msb[0].has_value(), 0);
  /* map-key fallback */
  auto mk = parsedFrom("","","t1","","key-id");
  cks("map key id", mk.linkId, "key-id");
  ck("single ok", singleLinkOk(std::string("x"), "cof", "t1"), 1);
  ck("single blank", singleLinkOk(std::string(" "), "cof", "t1"), 0);
  ck("single none", singleLinkOk(std::nullopt, "cof", "t1"), 0);

  /* routing */
  ck("route ais", (int)route(true,false,std::nullopt), 0);
  ck("route no ais", (int)route(false,false,std::nullopt), 1);
  ck("route capability", (int)route(true,true,std::nullopt), 1);
  for (int s : {400,405,415,501})
    ck("route fallback status", (int)route(true,false,s), 1);
  for (int s : {401,403,404,500})
    ck("route rethrow status", (int)route(true,false,s), 2);
  ck("route cancel", (int)route(true,true,405,true), 2);
  ck("conc clamp 0", deleteConcurrency(0), 1);
  ck("conc clamp neg", deleteConcurrency(-9), 1);
  ck("conc keep", deleteConcurrency(6), 6);
  ck("conc unbounded", deleteConcurrency(500), 500);
  ck("waves 18/6", deleteWaves(18,6), 3);
  ck("waves 19/6", deleteWaves(19,6), 4);
  ck("waves 0", deleteWaves(0,6), 0);
  ck("peak 18/6", deletePeak(18,6), 6);
  ck("peak 3/6", deletePeak(3,6), 3);
  ck("udp del notify", udpDeleteNotifyCount({1,0,1}, true), 2);
  ck("udp del notify noparent",
     udpDeleteNotifyCount({1,1}, false), 0);
  ck("udp create notify", udpCreateNotifyCount(3), 3);

  /* COF stale + pending */
  std::vector<CofEntry> cof = {
    {"l1",24,std::string("old1"),true},
    {"old2",6,std::nullopt,false},
    {"keep",24,std::string("keepT"),true},
    {"fold",25,std::string("baseOld"),true}};
  auto stale = staleLinks(cof, {"old1","old2"}, true);
  ck("stale count", (long long)stale.size(), 3);
  cks("stale 0", stale[0], "l1");
  cks("stale 1", stale[1], "old2");
  cks("stale 2", stale[2], "fold");
  ck("stale no base",
     (long long)staleLinks(cof, {"old1"}, false).size(), 1);
  ck("stale distinct",
     (long long)staleLinks(cof, {"l1","old1"}, true).size(), 2);
  ck("inv eff5", linkInvType(5, 6), 18);
  ck("inv eff13", linkInvType(13, 6), 18);
  ck("inv eff other", linkInvType(6, 6), 6);
  std::vector<PendingItem> items = {
    {"keepT",6,6,"dup","",0},
    {"new1",5,6,"shirt","d",3},
    {"new1",5,6,"dup2","",0},
    {"new2",6,7,"obj","",1}};
  auto pend = pendingLinks(cof, items,
      std::make_pair(std::string("base1"), std::string("Base")));
  ck("pending count", (long long)pend.size(), 3);
  cks("pending 0 target", pend[0].targetId, "new1");
  ck("pending 0 inv", pend[0].invType, 18);
  ck("pending 0 asset", pend[0].assetType, 24);
  cks("pending 1 target", pend[1].targetId, "new2");
  ck("pending 1 inv", pend[1].invType, 7);
  cks("pending base target", pend[2].targetId, "base1");
  ck("pending base asset", pend[2].assetType, 25);
  ck("pending base inv", pend[2].invType, 8);
  cks("pending base desc", pend[2].description, "");
  ck("pending no base",
     (long long)pendingLinks(cof, items, std::nullopt).size(), 2);

  /* batch id classification */
  const char* good = "11111111-2222-4333-8444-555555555555";
  const char* tgt  = "aaaaaaaa-0000-4000-8000-000000000001";
  const char* cofId= "bbbbbbbb-0000-4000-8000-000000000002";
  ck("classify added", (int)classifyBatchId(good,tgt,cofId), 0);
  ck("classify empty", (int)classifyBatchId("",tgt,cofId), 1);
  ck("classify blank", (int)classifyBatchId("  ",tgt,cofId), 1);
  ck("classify null uuid",
     (int)classifyBatchId(kNullUuid,tgt,cofId), 1);
  ck("classify target", (int)classifyBatchId(tgt,tgt,cofId), 1);
  ck("classify cof", (int)classifyBatchId(cofId,tgt,cofId), 1);
  ck("classify invalid", (int)classifyBatchId("nope",tgt,cofId), 2);
  cks("invalid msg", invalidUuidMsg(" nope "),
      "Inventory service returned invalid COF link UUID: 'nope'");
  ck("uuid ok", isUuid(good), 1);
  ck("uuid bad", isUuid("11111111222243338444555555555555"), 0);
  ck("batch err 2xx", (int)batchError(201), 0);
  ck("batch err 500", (int)batchError(500), 1);
  ck("batch err none", (int)batchError(std::nullopt), 1);
  ck("batch err cancel", (int)batchError(201,true), 2);

  /* delete plan */
  auto dp = deletePlan({"l1","keep","ghost","l1","old2"}, cof);
  ck("deletable count", (long long)dp.deletable.size(), 2);
  ck("local only count", (long long)dp.localOnly.size(), 2);
  cks("local only ghost", dp.localOnly[0], "ghost");
  std::vector<CofEntry> selfCof = {
    {"self",24,std::string("self"),true}};
  ck("self link local",
     (long long)deletePlan({"self"}, selfCof).localOnly.size(), 1);
  ck("del all true", deleteAnyFailed({true,true}, false), 0);
  ck("del one false", deleteAnyFailed({true,false}, false), 1);
  ck("del missing", deleteAnyFailed({true,std::nullopt}, false), 1);
  ck("del threw", deleteAnyFailed({}, true), 1);

  /* fetch plan */
  ck("fetch concurrent", (int)fetchPlan(false,true,false,false), 3);
  ck("fetch outfit only", (int)fetchPlan(false,true,false,true), 1);
  ck("fetch cof only", (int)fetchPlan(true,true,false,false), 2);
  ck("fetch none loaded", (int)fetchPlan(true,true,false,true), 0);
  ck("fetch cof is outfit", (int)fetchPlan(false,true,true,false), 1);
  ck("fetch no cof", (int)fetchPlan(false,false,false,false), 1);
  cks("load fail blank", loadFailureMsg(""),
      "Could not load outfit folder");
  cks("load fail msg", loadFailureMsg("boom"), "boom");

  /* C ABI */
  int64_t cv = 0; const char* sv = nullptr; int32_t ov = 0;
  ck("abi const rc", lp_c480_aisbatch_constant(3,&cv), LP_OK);
  ck("abi const val", cv, 50);
  ck("abi const bad", lp_c480_aisbatch_constant(99,&cv),
     LP_INVALID_ARGUMENT);
  ck("abi string rc", lp_c480_aisbatch_string(1,&sv), LP_OK);
  cks("abi string val", sv, "ais_batch_cof_harness");
  ck("abi plan rc", lp_c480_aisbatch_plan(1,1,1,1,1,1,1,1,&ov), LP_OK);
  ck("abi plan val", ov, 1);
  ck("abi chunk rc", lp_c480_aisbatch_chunks(120,&ov), LP_OK);
  ck("abi chunk val", ov, 3);
  ck("abi route rc", lp_c480_aisbatch_route(1,0,405,&ov), LP_OK);
  ck("abi route val", ov, 1);
  ck("abi match rc", lp_c480_aisbatch_match(&ov), LP_OK);
  ck("abi match val", ov, 1);
  ck("abi cof rc", lp_c480_aisbatch_cof(&ov), LP_OK);
  ck("abi cof val", ov, 1);
  ck("abi null out", lp_c480_aisbatch_chunks(1,nullptr),
     LP_INVALID_ARGUMENT);

  std::printf("%d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
