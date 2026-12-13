/* Mirror cycle 529 harness: derender/blacklist. */
#include "linkpoint_linux/AssetBlacklist.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::assetblacklist;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static const char* A = "11111111-1111-1111-1111-111111111111";
static const char* B = "22222222-2222-2222-2222-222222222222";
static const char* C = "33333333-3333-3333-3333-333333333333";
static const char* D = "44444444-4444-4444-4444-444444444444";
static const char* SELF = "99999999-9999-9999-9999-999999999999";
static Entry mk(const char* id, const char* name, Type t,
                std::int64_t ts) {
  Entry e; e.id = id; e.name = name; e.type = t;
  e.regionName = "Da Boom"; e.timestampMs = ts; return e;
}
int main() {
  ck("pr 388", kPr == 388);
  ck("merge short", std::strcmp(kMergeShaShort, "2969e570") == 0);
  ck("caps", kMaxEntries == 5000 && kMaxNameLength == 160 &&
     kMaxRegionLength == 120 && kMaxParentDepth == 8);
  ck("wire keys", std::strcmp(wireKey(Type::Object), "object") == 0 &&
     std::strcmp(wireKey(Type::Avatar), "avatar") == 0 &&
     std::strcmp(wireKey(Type::Texture), "texture") == 0 &&
     std::strcmp(wireKey(Type::Sound), "sound") == 0);
  ck("labels", std::strcmp(label(Type::Object), "Object") == 0 &&
     std::strcmp(label(Type::Sound), "Sound") == 0);
  ck("parse type case/trim", parseType(" Avatar ") == Type::Avatar &&
     parseType("TEXTURE") == Type::Texture);
  ck("parse unknown null", !parseType("bogus") && !parseType(""));
  ck("uuid normalize", normalizeUuid(
       "AAAAAAAA-AAAA-AAAA-AAAA-AAAAAAAAAAAA").value_or("") ==
       "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa");
  ck("uuid invalid", !normalizeUuid("xyz") &&
     !normalizeUuid("11111111111111111111111111111111"));
  ck("valid target", isValidTarget(A, SELF));
  ck("zero invalid", !isValidTarget(kZeroUuid, SELF));
  ck("self invalid", !isValidTarget(SELF, SELF));
  ck("sanitize trim/clamp", [] {
    Entry e = mk(A, "  Spam  ", Type::Object, -5);
    e.regionName = "  Home ";
    auto s = sanitize(e);
    return s && s->name == "Spam" && s->regionName == "Home" &&
           s->timestampMs == 0;
  }());
  ck("sanitize cap", sanitize(mk(A, std::string(300, 'x').c_str(),
       Type::Object, 1))->name.size() == 160);

  Store store;
  ck("empty snapshot", store.snapshot().isEmpty() &&
     store.version() == 0);
  ck("add temp", store.addTemporary(mk(A, "Obj", Type::Object, 10), SELF));
  ck("temp scope", store.snapshot().isTemporary(A) &&
     !store.snapshot().isPermanent(A) && store.snapshot().contains(A));
  ck("version 1", store.version() == 1);
  ck("identical re-add no bump",
     store.addTemporary(mk(A, "Obj", Type::Object, 10), SELF) &&
     store.version() == 1);
  ck("self temp rejected",
     !store.addTemporary(mk(SELF, "Me", Type::Avatar, 1), SELF));
  ck("zero perm rejected",
     !store.addPermanent(mk(kZeroUuid, "Z", Type::Object, 1), SELF));
  ck("add perm", store.addPermanent(mk(B, "Av", Type::Avatar, 20), SELF));
  ck("temp rejected when perm",
     !store.addTemporary(mk(B, "Av", Type::Avatar, 21), SELF));
  ck("promote temp to perm",
     store.addPermanent(mk(A, "Obj", Type::Object, 30), SELF) &&
     store.snapshot().isPermanent(A) &&
     !store.snapshot().isTemporary(A));
  ck("sorted desc", store.snapshot().permanentEntries[0].id == A &&
     store.snapshot().permanentEntries[1].id == B);
  ck("object/avatar set", store.snapshot().objectAndAvatarIds.size() == 2);
  store.addTemporary(mk(C, "Tex", Type::Texture, 40), SELF);
  store.addTemporary(mk(D, "Snd", Type::Sound, 50), SELF);
  ck("texture set", store.snapshot().textureIds.count(C) == 1 &&
     store.snapshot().objectAndAvatarIds.count(C) == 0);
  ck("sound set", store.snapshot().soundIds.count(D) == 1);
  ck("all ids", store.snapshot().allIds.size() == 4);
  ck("clear temp", store.clearTemporary() &&
     store.snapshot().temporaryEntries.empty() &&
     store.snapshot().permanentEntries.size() == 2);
  ck("clear temp again false", !store.clearTemporary());
  ck("remove perm", store.remove(B) && !store.snapshot().contains(B));
  ck("remove absent false", !store.remove(B));
  ck("remove invalid false", !store.remove("nope"));

  Store loaded({mk(A, "Obj", Type::Object, 10),
                mk(SELF, "Me", Type::Avatar, 9),
                mk(kZeroUuid, "Z", Type::Object, 8)}, SELF);
  ck("initial self/zero filtered",
     loaded.snapshot().permanentEntries.size() == 1);
  loaded.addTemporary(mk(B, "Temp", Type::Object, 5), SELF);
  std::int64_t v = loaded.version();
  ck("loadPermanent drops temp dup",
     loaded.loadPermanent({mk(B, "NowPerm", Type::Object, 6)}, false, SELF) &&
     loaded.snapshot().isPermanent(B) &&
     !loaded.snapshot().isTemporary(B) && loaded.version() == v + 1);
  ck("loadPermanent identical no bump",
     !loaded.loadPermanent({mk(B, "NowPerm", Type::Object, 6)}, false, SELF) &&
     loaded.version() == v + 1);
  loaded.addTemporary(mk(C, "T", Type::Object, 1), SELF);
  ck("loadPermanent clear temp",
     loaded.loadPermanent({mk(D, "P", Type::Object, 2)}, true, SELF) &&
     loaded.snapshot().temporaryEntries.empty());
  ck("clear all", loaded.clearAll() && loaded.snapshot().isEmpty());
  ck("clear all again false", !loaded.clearAll());

  /* parent chain */
  std::map<std::int64_t, Node> scene;
  scene[1] = {1, A, 0, false};
  scene[2] = {2, B, 1, false};
  scene[3] = {3, C, 2, false};
  scene[4] = {4, SELF, 0, true};
  scene[5] = {5, D, 4, false};
  std::set<std::string> der{A};
  ck("root derendered", isObjectDerendered(scene[1], scene, der, SELF));
  ck("child follows root", isObjectDerendered(scene[2], scene, der, SELF));
  ck("grandchild follows", isObjectDerendered(scene[3], scene, der, SELF));
  ck("self never", !isObjectDerendered(scene[4], scene, {SELF}, SELF));
  ck("self attachment not via self",
     !isObjectDerendered(scene[5], scene, {SELF}, SELF));
  ck("empty set false", !isObjectDerendered(scene[1], scene, {}, SELF));
  ck("missing parent safe", !isObjectDerendered(
       Node{9, B, 77, false}, scene, der, SELF));
  {
    std::map<std::int64_t, Node> deep;
    for (int i = 1; i <= 12; i++)
      deep[i] = {i, i == 1 ? A : B, i - 1, false};
    /* node 9: ancestor A is 8 hops up; node 10: 9 hops */
    ck("depth 8 reaches", isObjectDerendered(deep[9], deep, der, SELF));
    ck("depth 9 stops", !isObjectDerendered(deep[10], deep, der, SELF));
    std::map<std::int64_t, Node> cyc;
    cyc[1] = {1, B, 2, false}; cyc[2] = {2, C, 1, false};
    ck("cycle safe", !isObjectDerendered(cyc[1], cyc, der, SELF));
  }

  /* codec */
  std::vector<Entry> entries = {
      mk(A, "Obj \"x\"", Type::Object, 10),
      mk(B, "Av", Type::Avatar, 20),
      mk(C, "Tex", Type::Texture, 30),
      mk(D, "Snd", Type::Sound, 40)};
  std::string wire = encode(entries);
  auto back = decode(wire);
  ck("codec roundtrip", back.size() == 4 && back[0].name == "Obj \"x\"" &&
     back[3].type == Type::Sound && back[1].timestampMs == 20);
  ck("decode blank/malformed", decode("").empty() &&
     decode("not-json").empty() && decode("{}").empty());
  ck("decode per-entry skip", decode(
       "[{\"id\":\"bad\"},{\"id\":\"" + std::string(A) +
       "\",\"type\":\"avatar\"}]").size() == 1);
  ck("decode unknown type skipped", decode(
       "[{\"id\":\"" + std::string(A) +
       "\",\"type\":\"bogus\"}]").empty());
  ck("decode missing type object", decode(
       "[{\"id\":\"" + std::string(A) + "\"}]")[0].type == Type::Object);
  ck("decode dedupe first", decode(
       "[{\"id\":\"" + std::string(A) + "\",\"name\":\"one\"},"
       "{\"id\":\"" + std::string(A) + "\",\"name\":\"two\"}]")
       [0].name == "one");
  ck("decode zero skipped", decode(
       "[{\"id\":\"" + std::string(kZeroUuid) + "\"}]").empty());
  ck("decode negative ts clamp", decode(
       "[{\"id\":\"" + std::string(A) +
       "\",\"timestampMs\":-9}]")[0].timestampMs == 0);
  ck("encode dedupe", decode(encode({entries[0], entries[0]})).size() == 1);

  /* key/lifecycle/manager */
  ck("key prefix", persistenceKey("Joe Resident@agni").rfind(
       kKeyPrefix, 0) == 0);
  ck("key collision-safe",
     persistenceKey("a/b") != persistenceKey("a_b"));
  ck("key empty default",
     persistenceKey("").find("default") != std::string::npos);
  ck("lifecycle connected", lifecyclePlan(Lifecycle::Connected)
       .loadPermanent && lifecyclePlan(Lifecycle::Connected).clearTemporary);
  ck("lifecycle disconnect/logout/region",
     lifecyclePlan(Lifecycle::Disconnected).clearTemporary &&
     lifecyclePlan(Lifecycle::Logout).clearTemporary &&
     lifecyclePlan(Lifecycle::RegionChanged).clearTemporary);
  ck("lifecycle same region", !lifecyclePlan(Lifecycle::SameRegion)
       .clearTemporary && !lifecyclePlan(Lifecycle::SameRegion).loadPermanent);
  Store mgr;
  mgr.addTemporary(mk(A, "Spam Cube", Type::Object, 10), SELF);
  mgr.addPermanent(mk(B, "Griefer", Type::Avatar, 20), SELF);
  auto snap = mgr.snapshot();
  ck("filter all", filterRows(snap, Scope::All, std::nullopt, "").size() == 2);
  ck("filter temp", filterRows(snap, Scope::Temporary, std::nullopt, "")
       .size() == 1);
  ck("filter perm", filterRows(snap, Scope::Permanent, std::nullopt, "")
       .size() == 1);
  ck("filter type", filterRows(snap, Scope::All, Type::Avatar, "")
       .size() == 1);
  ck("filter search name", filterRows(snap, Scope::All, std::nullopt,
       " spam ").size() == 1);
  ck("filter search region", filterRows(snap, Scope::All, std::nullopt,
       "boom").size() == 2);
  ck("filter search type label", filterRows(snap, Scope::All,
       std::nullopt, "avatar").size() == 1);
  ck("filter search uuid", filterRows(snap, Scope::All, std::nullopt,
       "2222").size() == 1);
  ck("resolve attach root",
     resolveDerenderTarget(A, B, C, SELF).value_or("") == A);
  ck("resolve skips self root",
     resolveDerenderTarget(SELF, B, C, SELF).value_or("") == B);
  ck("resolve none self", !resolveDerenderTarget(SELF, SELF, SELF, SELF));
  ck("cache version match", preparedCacheMatches(3, 3) &&
     !preparedCacheMatches(3, 4));
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
     !planOk(1,1,1,1,1,1,1,1,1,0));

  /* C ABI */
  std::int64_t cv = 0; const char* cs = nullptr; std::int32_t dv = 0;
  ck("abi constant", lp_c529_blacklist_constant(0, &cv) == LP_OK && cv == 388);
  ck("abi constant cap", lp_c529_blacklist_constant(1, &cv) == LP_OK && cv == 5000);
  ck("abi constant bad", lp_c529_blacklist_constant(99, &cv) != LP_OK);
  ck("abi string", lp_c529_blacklist_string(0, &cs) == LP_OK &&
     std::strcmp(cs, "include/linkpoint_linux/AssetBlacklist.h") == 0);
  ck("abi decision temp", lp_c529_blacklist_decision(0, &dv) == LP_OK && dv == 1);
  ck("abi decision self", lp_c529_blacklist_decision(1, &dv) == LP_OK && dv == 0);
  ck("abi plan", lp_c529_blacklist_plan(1,1,1,1,1,1,1,1,1,1,&dv) == LP_OK && dv == 1);
  ck("abi plan false", lp_c529_blacklist_plan(1,1,1,1,1,1,1,1,1,0,&dv) == LP_OK && dv == 0);

  printf("%s asset_blacklist_harness\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
