/* Mirror cycle 602 harness: PlatformFloor. */
#include <cstdio>
#include <string>
#include "linkpoint_linux/PlatformFloor.h"
#include "linkpoint_base.h"
using namespace linkpoint::platformfloor;
static int ok = 0, fail = 0;
static void ck(const char* n, long long got, long long want) {
  if (got == want) { ok++; std::printf("  [ok] %s\n", n); }
  else { fail++; std::printf("  [FAIL] %s got=%lld want=%lld\n", n, got, want); }
}
static Host good() {
  Host h; h.qt = {6, 5}; h.cxx = 17; h.cmake = {3, 28};
  h.arch = Arch::X64; return h;
}
int main() {
  ck("cycle", kCycle, 602);
  ck("origin files", kOriginFiles, 18);
  ck("origin +74", kOriginAdditions, 74);
  ck("origin -155", kOriginDeletions, 155);
  ck("origin sha len", (long long)std::string(kOriginSha).size(), 40);
  ck("base sha len", (long long)std::string(kBaseSha).size(), 40);
  ck("minsdk before", kOriginMinSdkBefore, 26);
  ck("minsdk after", kOriginMinSdkAfter, 29);
  /* D-1 floor table */
  ck("qt floor major", kQtFloor.major, 6);
  ck("qt floor minor", kQtFloor.minor, 0);
  ck("cxx floor", kCxxFloor, 17);
  ck("cmake floor major", kCmakeFloor.major, 3);
  ck("cmake floor minor", kCmakeFloor.minor, 21);
  /* version compare */
  ck("atleast equal", atLeast({6,0},{6,0}), 1);
  ck("atleast above minor", atLeast({6,5},{6,0}), 1);
  ck("atleast above major", atLeast({7,0},{6,9}), 1);
  ck("atleast below", atLeast({5,15},{6,0}), 0);
  ck("atleast unknown", atLeast({-1,-1},{6,0}), 0);
  ck("known yes", known({6,0}), 1);
  ck("known no", known({6,-1}), 0);
  /* D-2 gate admits good host both arches */
  { Gate g = evaluate(good());
    ck("good admitted", g.admitted, 1);
    ck("good no refusal", (int)g.refusal, 0);
    ck("good consistent", gateConsistent(g), 1);
    Host a = good(); a.arch = Arch::Arm64;
    ck("arm64 admitted", evaluate(a).admitted, 1);
    Host edge = good(); edge.qt = {6,0};
    ck("qt exactly floor admitted", evaluate(edge).admitted, 1);
  }
  /* below floor / unknown refuse named, fail closed */
  { Host h = good(); h.qt = {5,15};
    Gate g = evaluate(h);
    ck("qt5 refused", g.admitted, 0);
    ck("qt5 refusal kind", (int)g.refusal, 1);
    ck("qt5 named", g.missing == "Qt 6", 1);
    ck("qt5 consistent", gateConsistent(g), 1);
    h = good(); h.qt = {-1,-1};
    g = evaluate(h);
    ck("qt unknown refused", g.admitted, 0);
    ck("qt unknown kind", (int)g.refusal, 2);
    h = good(); h.cxx = 14;
    g = evaluate(h);
    ck("cxx14 refused", g.admitted, 0);
    ck("cxx14 kind", (int)g.refusal, 3);
    ck("cxx14 named", g.missing == "C++17", 1);
    h = good(); h.cxx = -1;
    ck("cxx unknown refused", evaluate(h).admitted, 0);
    h = good(); h.arch = Arch::Other;
    g = evaluate(h);
    ck("arch refused", g.admitted, 0);
    ck("arch kind", (int)g.refusal, 4);
    ck("arch named", g.missing == "linuxX64/linuxArm64", 1);
    /* first failure wins, still named */
    h = good(); h.qt = {5,0}; h.arch = Arch::Other;
    ck("first failure qt", (int)evaluate(h).refusal, 1);
  }
  /* D-3 guaranteed direct when admitted, never when refused */
  { Gate g = evaluate(good());
    for (int i = 0; i < 5; i++)
      ck("guaranteed admitted", guaranteed((Guaranteed)i, g), 1);
    Host h = good(); h.qt = {5,15};
    Gate r = evaluate(h);
    for (int i = 0; i < 5; i++)
      ck("guaranteed refused", guaranteed((Guaranteed)i, r), 0);
  }
  /* D-4 optionals probed, floor is not a promise */
  { Gate g = evaluate(good());
    Optionals o; o.wayland = true;
    ck("wayland probed usable", optionalUsable(o.wayland, g), 1);
    ck("portals unprobed unusable", optionalUsable(o.portals, g), 0);
    ck("vulkan unprobed unusable", optionalUsable(o.vulkanDevice, g), 0);
    Host h = good(); h.arch = Arch::Other;
    ck("optional refused host", optionalUsable(true, evaluate(h)), 0);
  }
  /* D-5 raise audit */
  { RaisePlan p;
    ck("empty raise not ok", raiseOk(p), 0);
    p.tableUpdated = p.readmeUpdated = p.packagingUpdated = true;
    p.shimAuditDone = p.userNotice = p.belowFloorVector = true;
    ck("full raise ok", raiseOk(p), 1);
    RaisePlan q = p; q.userNotice = false;
    ck("raise no notice not ok", raiseOk(q), 0);
    q = p; q.shimAuditDone = false;
    ck("raise no shim audit not ok", raiseOk(q), 0);
    q = p; q.belowFloorVector = false;
    ck("raise no vector not ok", raiseOk(q), 0);
    q = p; q.lowering = true;
    ck("silent lowering not ok", raiseOk(q), 0);
    q.reversalAuditDone = true;
    ck("audited lowering ok", raiseOk(q), 1);
  }
  ck("defects not copied", defectsNotCopied(), 1);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("plan fail closed", planOk(1,1,1,1,1,1,1,1,1,0), 0);
  /* ABI */
  { int64_t v = 0; const char* str = nullptr; int32_t d = 0;
    ck("abi const cycle", lp_c602_platformfloor_constant(1, &v) == LP_OK && v == 602, 1);
    ck("abi const null", lp_c602_platformfloor_constant(0, nullptr) != LP_OK, 1);
    ck("abi const oob", lp_c602_platformfloor_constant(99, &v) != LP_OK, 1);
    ck("abi string", lp_c602_platformfloor_string(1, &str) == LP_OK && std::string(str) == "platform_floor_harness", 1);
    ck("abi string oob", lp_c602_platformfloor_string(99, &str) != LP_OK, 1);
    for (int i = 0; i < 4; i++) ck("abi decision", lp_c602_platformfloor_decision(i, &d) == LP_OK && d == 1, 1);
    ck("abi decision oob", lp_c602_platformfloor_decision(99, &d) != LP_OK, 1);
    ck("abi plan", lp_c602_platformfloor_plan(1,1,1,1,1,1,1,1,1,1,&d) == LP_OK && d == 1, 1);
    ck("abi plan fail", lp_c602_platformfloor_plan(1,1,1,1,1,1,1,1,1,0,&d) == LP_OK && d == 0, 1);
  }
  std::printf("platform_floor: %d [ok], %d [FAIL]\n", ok, fail);
  return fail ? 1 : 0;
}
