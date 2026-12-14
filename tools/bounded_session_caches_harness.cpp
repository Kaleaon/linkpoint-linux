#include "linkpoint_linux/BoundedSessionCaches.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
using namespace linkpoint::boundedcaches;
static int ok = 0, bad = 0;
static void ck(const char* n, long long got, long long want) {
  if (got == want) { ++ok; std::printf("[ok] %s\n", n); }
  else { ++bad; std::printf("[FAIL] %s got %lld want %lld\n", n, got, want); }
}
static void cks(const char* n, const std::string& got, const std::string& want) {
  ck(n, got == want ? 1 : 0, 1);
}
int main() {
  ck("cycle", kCycle, 585); ck("decisions", kDecisions, 8);
  ck("tip files", kTipFiles, 7); ck("tip add", kTipAdd, 598);
  ck("tip del", kTipDel, 11); ck("cache count", kSessionCacheCount, 9);
  cks("merge sha", kMergeSha, "73d869cb58b9141924f19171264d3d5282c439d6");
  cks("head sha", kHeadSha, "e955bb26349d1fd685d295aa2eaed26d114542b8");
  cks("base sha", kBaseSha, "1a30b9f52f2da1d4b293ee5bcb057e11f54f1b57");
  /* D1 caps exact */
  const long long caps[9] = {4096,4096,4096,8192,512,8192,8192,2048,2048};
  const char* names[9] = {"objectProperties","objectOwners",
    "groupOwnedObjects","requestedObjectProps","landmarkAssetCache",
    "knownNames","requestedNames","groupNames","requestedGroupNames"};
  for (int i = 0; i < 9; ++i) {
    ck("cap", capFor(SessionCache(i)), caps[i]);
    cks("cache name", cacheName(SessionCache(i)), names[i]);
    ck("pending cap bounded", pendingCapFor(SessionCache(i)), caps[i]);
  }
  ck("cap oob", capFor(SessionCache(99)), 0);
  cks("name oob", cacheName(SessionCache(-1)), "");
  ck("valid cap 1", validCap(1), 1); ck("valid cap 0", validCap(0), 0);
  ck("valid cap neg", validCap(-5), 0); ck("clamped 0", clampedCap(0), 1);
  /* D2 LRU map: Android test shape cap 2 */
  { SynchronizedLruMap<int, std::string> m(2);
    m.put(1, "one"); m.put(2, "two");
    cks("get refreshes", m.get(1).value_or(""), "one");
    m.put(3, "three");
    ck("size capped", m.size(), 2);
    ck("lru evicted", m.get(2).has_value(), 0);
    auto snap = m.toMap();
    ck("snap size", (long long)snap.size(), 2);
    ck("snap lru first", snap[0].first, 1);
    ck("snap mru last", snap[1].first, 3);
    snap[0].second = "mutated";
    cks("snapshot isolated", m.get(1).value_or(""), "one");
    ck("contains no refresh setup", m.containsKey(3), 1);
    m.put(1, "uno"); ck("reput no grow", m.size(), 2);
    cks("reput value", m.get(1).value_or(""), "uno");
    auto old = m.put(1, "one-again");
    cks("put returns old", old.value_or(""), "uno");
    ck("put new null", m.put(9, "nine").has_value(), 0);
    ck("after put evict size", m.size(), 2); }
  { SynchronizedLruMap<int, int> m(3);
    m.putAll({{1,10},{2,20},{3,30},{4,40}});
    ck("putAll capped", m.size(), 3);
    ck("putAll eldest gone", m.containsKey(1), 0);
    auto c = m.compute(2, [](int, std::optional<int> v) {
      return std::optional<int>(v.value_or(0) + 1); });
    ck("compute", c.value_or(0), 21);
    auto cn = m.compute(2, [](int, std::optional<int>) {
      return std::optional<int>(); });
    ck("compute null removes", cn.has_value(), 0);
    ck("compute removed", m.containsKey(2), 0);
    ck("computeIfPresent absent", m.computeIfPresent(77,
      [](int, int v) { return std::optional<int>(v); }).has_value(), 0);
    auto cp = m.computeIfPresent(3, [](int, int v) {
      return std::optional<int>(v * 2); });
    ck("computeIfPresent", cp.value_or(0), 60);
    ck("remove", m.remove(3).value_or(0), 60);
    ck("remove absent", m.remove(3).has_value(), 0);
    m.clear(); ck("clear", m.size(), 0); }
  { SynchronizedLruSet<long long> s(2);
    ck("set add", s.add(10), 1); ck("set add2", s.add(20), 1);
    ck("set readd false", s.add(10), 0);
    ck("set add3", s.add(30), 1);
    ck("set size", s.size(), 2);
    ck("set lru gone", s.contains(20), 0);
    ck("set keeps refreshed", s.contains(10), 1);
    auto snap = s.toSet();
    ck("set snap size", (long long)snap.size(), 2);
    ck("set remove", s.remove(10), 1);
    ck("set remove absent", s.remove(10), 0);
    s.clear(); ck("set clear", s.size(), 0); }
  { SynchronizedLruMap<int, int> m(0);
    m.put(1, 10); ck("cap0 clamped keeps one", m.size(), 1);
    m.put(2, 20); ck("cap0 clamped evicts", m.containsKey(1), 0); }
  /* full-size cap enforcement shape (objectProperties 4096) */
  { SynchronizedLruMap<int, int> m(capFor(SessionCache::ObjectProperties));
    for (int i = 0; i < 4096 + 64; ++i) m.put(i, i);
    ck("4096 cap exact", m.size(), 4096);
    ck("eldest 64 gone", m.containsKey(63), 0);
    ck("newest kept", m.containsKey(4096 + 63), 1); }
  /* D3 estimate + anim byte cache */
  ck("anim default cap", kDefaultMaxAnimCacheBytes, 8388608);
  ck("estimate empty", estimateAnimBytes(0, {}, {}), 128);
  ck("estimate emote", estimateAnimBytes(5, {}, {}), 138);
  ck("estimate joint", estimateAnimBytes(0, {{4, 10, 2}}, {}),
     128 + 64 + 8 + 480 + 96);
  ck("estimate constraint", estimateAnimBytes(0, {}, {{3, 7}}),
     128 + 128 + 6 + 14);
  ck("estimate negative zero", estimateAnimBytes(-9, {{-1,-2,-3}}, {}),
     128 + 64);
  { int64_t single = estimateAnimBytes(4, {{6, 20, 20}}, {{2, 2}});
    ck("estimate positive", single > 0, 1);
    AnimByteCache cache(2 * single);
    cache.put(1, {single, true}); cache.put(2, {single, true});
    ck("peek refresh", cache.peek(1), 1);
    cache.put(3, {single, true});
    ck("peeked kept", cache.peek(1), 1);
    ck("lru anim evicted", cache.peek(2), 0);
    ck("new anim kept", cache.peek(3), 1);
    ck("total within cap", cache.totalBytes() <= 2 * single, 1); }
  { AnimByteCache cache;
    ck("default cap wired", cache.cap(), 8388608);
    cache.put(1, {1000, true}); cache.put(2, {64, false});
    cache.trimMemory();
    ck("trim drops completed", cache.peek(1), 0);
    ck("trim preserves failure", cache.hasFailure(2), 1);
    cache.clear(); ck("clear all", cache.size(), 0);
    ck("clear total", cache.totalBytes(), 0); }
  { AnimByteCache cache(100);
    cache.put(1, {500, true});
    ck("oversize not retained", cache.peek(1), 0);
    ck("oversize total", cache.totalBytes(), 0); }
  /* D4 reset plans */
  { auto p = enterSimulatorPlan();
    ck("hop clears props", p.clearObjectProperties, 1);
    ck("hop clears owners", p.clearObjectOwners, 1);
    ck("hop clears groupOwned", p.clearGroupOwned, 1);
    ck("hop clears requested", p.clearRequestedObjectProps, 1);
    ck("hop cancels flush", p.cancelMetadataFlush, 1);
    ck("hop keeps known names", p.clearKnownNames, 0);
    ck("hop clears pending", p.clearPendingRegionRequests, 1);
    auto f = fullResetPlan();
    ck("full clears names", f.clearKnownNames, 1);
    ck("full clears props", f.clearObjectProperties, 1); }
  /* D5-D7 hints */
  { HintState h; h.hasHints = h.wantSrgb = h.wantLinear = true;
    h.residentFullSrgb = h.residentVariantSrgb = true;
    ck("partial full no prune", pruneCompletedHints(h), 0);
    ck("hints retained partial", h.hasHints, 1);
    h.residentFullLinear = h.residentVariantLinear = true;
    ck("all full prunes", pruneCompletedHints(h), 1);
    ck("hints gone", h.hasHints, 0);
    ck("prune idempotent", pruneCompletedHints(h), 0); }
  { HintState h; h.hasHints = h.wantLinear = true;
    h.allowRgb565Linear = false; h.deferredThisId = true;
    ck("deferred retains", pruneCompletedHints(h), 0);
    ck("rgb565 restriction kept", uploadAllowRgb565(h, ColorSpace::Linear), 0);
    h.deferredThisId = false; h.previewAwaitingPromotion = true;
    h.residentVariantLinear = true; /* preview mip resident */
    ck("preview retains", pruneCompletedHints(h), 0);
    ck("restriction on promotion", uploadAllowRgb565(h, ColorSpace::Linear), 0);
    h.previewAwaitingPromotion = false; h.residentFullLinear = true;
    ck("promotion prunes", pruneCompletedHints(h), 1);
    ck("restriction lifted after", uploadAllowRgb565(h, ColorSpace::Linear), 1); }
  { HintState h; h.hasHints = h.wantSrgb = h.wantLinear = true;
    h.residentVariantSrgb = h.residentVariantLinear = true;
    h.residentFullSrgb = h.residentFullLinear = true;
    ck("evict one keeps hints", onVariantEvicted(h, ColorSpace::Srgb), 0);
    ck("hints stay other variant", h.hasHints, 1);
    ck("evict last drops hints", onVariantEvicted(h, ColorSpace::Linear), 1);
    ck("hints removed", h.hasHints, 0); }
  { HintState h; h.hasHints = h.wantSrgb = true;
    h.mediaResident = true; h.residentVariantSrgb = true;
    ck("media alone no retain", onVariantEvicted(h, ColorSpace::Srgb), 1); }
  { HintState h; h.hasHints = true; /* no variants wanted */
    ck("empty want prunes", pruneCompletedHints(h), 1); }
  /* D8 keys + defects + plan */
  cks("xdg0", xdgKey(0), "anim_cache_max_bytes");
  cks("xdg1", xdgKey(1), "session_cache_caps_enabled");
  cks("xdg oob", xdgKey(9), ""); cks("xdg neg", xdgKey(-1), "");
  ck("defects not copied", defectsNotCopied(), 1);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("plan missing", planOk(1,1,1,1,1,1,1,1,1,0), 0);
  /* C ABI */
  { int64_t v = 0;
    ck("abi const rc", lp_c585_boundedcaches_constant(0, &v), LP_OK);
    ck("abi const cycle", v, 585);
    ck("abi const oob", lp_c585_boundedcaches_constant(99, &v),
       LP_INVALID_ARGUMENT);
    ck("abi const null", lp_c585_boundedcaches_constant(0, nullptr),
       LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    ck("abi str rc", lp_c585_boundedcaches_string(1, &s), LP_OK);
    cks("abi str harness", s ? s : "", "bounded_session_caches_harness");
    int32_t d = 0;
    for (int k = 0; k < 4; ++k) {
      ck("abi decision rc", lp_c585_boundedcaches_decision(k, &d), LP_OK);
      ck("abi decision true", d, 1);
    }
    ck("abi decision oob", lp_c585_boundedcaches_decision(9, &d),
       LP_INVALID_ARGUMENT);
    int32_t p = 0;
    ck("abi plan rc",
       lp_c585_boundedcaches_plan(1,1,1,1,1,1,1,1,1,1,&p), LP_OK);
    ck("abi plan true", p, 1); }
  std::printf("bounded_session_caches: %d ok, %d bad\n", ok, bad);
  return bad ? 1 : 0;
}
