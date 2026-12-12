/* inventory_parent_index_harness — cycle 483
 * (PR #194; PR #197 tooling-only, fell through). */
#include "linkpoint_base.h"
#include "linkpoint_linux/InventoryParentIndex.h"
#include <cstdio>
#include <string>
using namespace linkpoint::invindex;
using linkpoint::invstream::uuidFromHex;
static int checks = 0, failures = 0;
static void ck(const char* n, long long got, long long want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %lld want %lld\n", n, got, want); }
  else std::printf("[ok] %s\n", n);
}
static Uuid U(int n) { Uuid u{}; u.b[15] = uint8_t(n);
  u.b[0] = 0x11; return u; }
static InventoryItem item(int id, int parent,
                          const char* name, uint32_t crc = 1) {
  InventoryItem it; it.id = U(id); it.parentId = U(parent);
  it.name = name; it.assetType = 6; it.invType = 6;
  it.crc32 = crc; return it; }
static std::string names(const State& st, int f) {
  std::string s; auto it = st.items.find(U(f));
  if (it != st.items.end())
    for (auto& x : it->second) { if (!s.empty()) s += ",";
      s += x.name; }
  return s; }
static void cks(const char* n, const std::string& got,
                const char* want) {
  checks++;
  if (got != want) { failures++;
    std::printf("[FAIL] %s got %s want %s\n", n,
                got.c_str(), want); }
  else std::printf("[ok] %s\n", n);
}
int main() {
  ck("pr files", kPrFiles, 4);
  ck("pr additions", kPrAdditions, 462);
  ck("pr deletions", kPrDeletions, 73);
  ck("bench folders", kBenchFolders, 200);
  ck("bench per folder", kBenchPerFolder, 100);
  ck("bench total", kBenchFolders * kBenchPerFolder, 20000);
  ck("bench batch", kBenchBatch, 100);
  ck("bench warmup", kBenchWarmup, 50);
  ck("bench samples", kBenchSamples, 25);
  ck("bench bound x10", (long long)(kBenchMedianBoundMs * 10), 100);
  ck("plan ok", planOk(2, 3, 3, true, true), 1);
  ck("plan sort gap", planOk(2, 3, 2, true, true), 0);
  ck("plan lock gap", planOk(2, 3, 3, false, true), 0);
  for (int m = 0; m < (int)Mutation::Count; m++)
    ck("mutation catalogue", mutationMaintainsIndex(
        (Mutation)m) ? 1 : 0,
       (m == (int)Mutation::RenameItem ||
        m == (int)Mutation::UpdateProps ||
        m == (int)Mutation::FolderMeta) ? 0 : 1);

  /* Cross-folder move + case-insensitive sort + event */
  State st;
  FolderRec fa; fa.id = U(1); fa.name = "A"; fa.version = 1;
  FolderRec fb; fb.id = U(2); fb.name = "B"; fb.version = 1;
  FolderRec fc; fc.id = U(3); fc.name = "C"; fc.version = 1;
  auto ev = mergeBatch(st, {fa, fb, fc},
      {item(10,1,"zeta",101), item(11,1,"middle",102),
       item(12,1,"Alpha",103), item(13,2,"delta",201),
       item(14,2,"Beta",202)});
  ck("event present", ev.has_value() ? 1 : 0, 1);
  cks("A sorted", names(st,1), "Alpha,middle,zeta");
  cks("B sorted", names(st,2), "Beta,delta");
  ck("index middle", st.itemParentIndex[U(11)] == U(1), 1);
  ck("touched count", (long long)ev->touched.size(), 3);
  ck("validate clean", validateIndex(st), 0);
  ev = mergeBatch(st, {}, {item(11,2,"Charlie",0)});
  cks("A after move", names(st,1), "Alpha,zeta");
  cks("B after move", names(st,2), "Beta,Charlie,delta");
  ck("crc fallback nonzero",
     st.items[U(2)][1].crc32 != 0 ? 1 : 0, 1);
  ck("index moved", st.itemParentIndex[U(11)] == U(2), 1);
  ck("touched dest only", (long long)ev->touched.size(), 1);
  ev = mergeBatch(st, {}, {item(11,3,"Echo",303)});
  cks("B after hop2", names(st,2), "Beta,delta");
  cks("C after hop2", names(st,3), "Echo");
  ck("crc kept", st.items[U(3)][0].crc32, 303);

  /* Duplicate replace + multi-hop in one batch + nulls */
  State s2;
  mergeBatch(s2, {}, {item(20,1,"Original",1),
      item(21,1,"Hopper",2), item(22,1,"banana",3)});
  InventoryItem nullId = item(0,1,"Ignored",1); nullId.id = Uuid{};
  InventoryItem nullParent = item(23,1,"Ignored2",1);
  nullParent.parentId = Uuid{};
  ev = mergeBatch(s2, {}, {nullId, nullParent,
      item(20,1,"Intermediate",10), item(20,1,"Apricot",20),
      item(21,2,"HopMid",30), item(21,3,"HopEnd",40),
      item(24,2,"zebra",50), item(25,2,"Apple",51),
      item(26,2,"cherry",52)});
  cks("dup A", names(s2,1), "Apricot,banana");
  ck("dup crc last wins", s2.items[U(1)][0].crc32, 20);
  cks("hop B", names(s2,2), "Apple,cherry,zebra");
  cks("hop C", names(s2,3), "HopEnd");
  ck("raw items in event", (long long)ev->items.size(), 9);
  ck("validate s2", validateIndex(s2), 0);

  /* Stability: equal lowercased names keep order */
  State s3;
  mergeBatch(s3, {}, {item(30,1,"same",1),
      item(31,1,"SAME",2), item(32,1,"Same",3),
      item(33,1,"aaa",4)});
  cks("stable ties", names(s3,1), "aaa,same,SAME,Same");
  /* Same-folder replace in place keeps tie position */
  mergeBatch(s3, {}, {item(31,1,"SAME",22)});
  cks("replace in place", names(s3,1), "aaa,same,SAME,Same");
  ck("replace crc", s3.items[U(1)][2].crc32, 22);

  /* replaceItemIds first, then re-add same batch */
  State s4;
  mergeBatch(s4, {}, {item(40,1,"keep",1), item(41,1,"gone",2),
      item(42,2,"other",3)});
  ev = mergeBatch(s4, {}, {item(41,2,"back",9)}, {U(41), U(99)});
  cks("replace A", names(s4,1), "keep");
  cks("replace B", names(s4,2), "back,other");
  ck("replace index", s4.itemParentIndex[U(41)] == U(2), 1);
  ck("replace touched", (long long)ev->touched.size(), 2);
  /* Defect (h): empty folders+items returns before
   * replaceItemIds are processed — replace-only no-op. */
  ev = mergeBatch(s4, {}, {}, {U(40)});
  ck("replace only no event", ev.has_value() ? 1 : 0, 0);
  cks("replace only kept (defect h)", names(s4,1), "keep");
  ck("replace only index kept",
     (long long)s4.itemParentIndex.count(U(40)), 1);
  ck("empty batch no event",
     mergeBatch(s4, {}, {}).has_value() ? 1 : 0, 0);
  ck("folder-only event",
     mergeBatch(s4, {fa}, {}).has_value() ? 1 : 0, 1);

  /* Folder merge inheritance */
  State s5; FolderRec f0; f0.id = U(1); f0.parentId = U(9);
  f0.name = "Keep"; f0.typeDefault = 8; f0.version = 7;
  f0.descendents = 42;
  mergeBatch(s5, {f0}, {});
  FolderRec f1; f1.id = U(1); /* all inherit */
  ev = mergeBatch(s5, {f1}, {});
  ck("inherit type", s5.folders[U(1)].typeDefault, 8);
  ck("inherit version", s5.folders[U(1)].version, 7);
  ck("inherit descendents", s5.folders[U(1)].descendents, 42);
  cks("inherit name", s5.folders[U(1)].name, "Keep");
  ck("inherit parent", s5.folders[U(1)].parentId == U(9), 1);
  ck("touched folder+parent", (long long)ev->touched.size(), 2);
  FolderRec nullF; /* null id skipped */
  ev = mergeBatch(s5, {nullF}, {});
  ck("null folder no touch", (long long)ev->touched.size(), 0);

  /* Login reset clears index */
  loginReset(s5, U(1), {f0});
  ck("login index cleared",
     (long long)s5.itemParentIndex.size(), 0);
  ck("login root", s5.rootId == U(1), 1);

  /* COF callbacks + conditional remove */
  State s6; mergeBatch(s6, {}, {item(50,1,"x",1)});
  cofAdded(s6, U(2), {U(51)});
  ck("cof add index", s6.itemParentIndex[U(51)] == U(2), 1);
  cofRemoved(s6, U(1), {U(51)}); /* wrong folder: kept */
  ck("cof remove wrong folder kept",
     (long long)s6.itemParentIndex.count(U(51)), 1);
  cofRemoved(s6, U(2), {U(51)});
  ck("cof remove", (long long)s6.itemParentIndex.count(U(51)), 0);
  dropFolderItemsFromIndex(s6, U(1));
  ck("drop folder index",
     (long long)s6.itemParentIndex.count(U(50)), 0);

  /* Fetched items: prior-folder removal + per-item sort */
  State s7; mergeBatch(s7, {}, {item(60,1,"zeta",1),
      item(61,1,"beta",2)});
  mergeFetchedItems(s7, {item(60,2,"alpha",3)});
  cks("fetched A", names(s7,1), "beta");
  cks("fetched B", names(s7,2), "alpha");
  ck("fetched index", s7.itemParentIndex[U(60)] == U(2), 1);

  /* Defect (a): duplicate elsewhere not cleaned */
  State s8; mergeBatch(s8, {}, {item(70,1,"dup",1)});
  s8.items[U(2)].push_back(item(70,2,"dup",1)); /* stale dup */
  ck("validate sees dup", validateIndex(s8) > 0 ? 1 : 0, 1);
  mergeBatch(s8, {}, {item(70,3,"dup",2)});
  ck("dup survives in B (defect a)",
     (long long)s8.items[U(2)].size(), 1);
  ck("rebuild fixes", (long long)rebuildIndex(s8), 1);
  /* Defect (e): replaceId absent from list drops index */
  State s9; s9.itemParentIndex[U(80)] = U(1);
  mergeBatch(s9, {}, {item(81,1,"y",1)}, {U(80)});
  ck("replace absent drops index",
     (long long)s9.itemParentIndex.count(U(80)), 0);

  /* Texture dedup decision (stray hunk) */
  auto t1 = textureDedup(false, false, false);
  ck("tex release", t1.release, 1);
  ck("tex drop active full", t1.dropActive, 1);
  ck("tex early return", t1.earlyReturn, 1);
  auto t2 = textureDedup(false, true, false);
  ck("tex release mip", t2.releaseMip, 1);
  ck("tex preview keep active", t2.dropActive, 0);
  auto t3 = textureDedup(false, true, true);
  ck("tex prefetch drop", t3.dropActive, 1);
  auto t4 = textureDedup(true, false, false);
  ck("tex stored no-op", t4.earlyReturn, 0);

  /* Scale shape: 200x100 seed, 100-item batch */
  State big;
  std::vector<InventoryItem> seed;
  for (int f = 0; f < 200; f++)
    for (int i = 0; i < 100; i++) {
      InventoryItem it; it.id.b[0] = 0x22;
      it.id.b[14] = uint8_t(f); it.id.b[15] = uint8_t(i);
      it.parentId.b[0] = 0x33; it.parentId.b[15] = uint8_t(f);
      char buf[32]; std::snprintf(buf, sizeof buf,
          "Item_%d_%03d", f, i);
      it.name = buf; it.crc32 = uint32_t(f * 1000 + i + 1);
      seed.push_back(it); }
  mergeBatch(big, {}, seed);
  std::size_t total = 0;
  for (auto& kv : big.items) total += kv.second.size();
  ck("big total", (long long)total, 20000);
  ck("big index", (long long)big.itemParentIndex.size(), 20000);
  ck("big validate", validateIndex(big), 0);
  std::vector<InventoryItem> batch;
  for (int i = 0; i < 30; i++) { auto it = seed[i * 100];
    it.parentId.b[15] = uint8_t((i % 3) + 1);
    it.name = "moved_" + std::to_string(i); batch.push_back(it); }
  for (int i = 0; i < 30; i++) { auto it = seed[(30 + i % 3) * 100 + i / 3];
    it.name = "updated_" + std::to_string(i); batch.push_back(it); }
  for (int i = 0; i < 40; i++) {
    InventoryItem it; it.id.b[0] = 0x44; it.id.b[15] = uint8_t(i);
    it.parentId.b[0] = 0x33;
    it.parentId.b[15] = uint8_t(i < 20 ? 60 : 61);
    it.name = "new_" + std::to_string(i); it.crc32 = 7000 + i;
    batch.push_back(it); }
  mergeBatch(big, {}, batch);
  total = 0; int unsorted = 0, dupIds = 0;
  for (auto& kv : big.items) {
    total += kv.second.size();
    std::set<Uuid> seen;
    for (std::size_t i = 0; i < kv.second.size(); i++) {
      if (!seen.insert(kv.second[i].id).second) dupIds++;
      if (i && lower(kv.second[i-1].name) >
               lower(kv.second[i].name)) unsorted++; } }
  ck("big after total", (long long)total, 20040);
  ck("big sorted", unsorted, 0);
  ck("big no dups", dupIds, 0);
  ck("big validate after", validateIndex(big), 0);

  /* C ABI */
  { int64_t v = 0;
    ck("abi const rc", lp_c483_invindex_constant(0, &v), 0);
    ck("abi const files", (long long)v, 4);
    ck("abi const bad", lp_c483_invindex_constant(99, &v) != 0, 1);
    const char* s = nullptr;
    ck("abi string rc", lp_c483_invindex_string(1, &s), 0);
    cks("abi string harness", s,
        "inventory_parent_index_harness");
    int32_t out = 0;
    ck("abi plan rc", lp_c483_invindex_plan(2,3,3,1,1,&out), 0);
    ck("abi plan", out, 1);
    ck("abi merge rc", lp_c483_invindex_merge(&out), 0);
    ck("abi merge", out, 1);
    ck("abi index rc", lp_c483_invindex_index(&out), 0);
    ck("abi index", out, 1);
    ck("abi texture rc",
       lp_c483_invindex_texture(0,1,0,&out), 0);
    ck("abi texture preview keep", out, 0); }

  std::printf("%d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
