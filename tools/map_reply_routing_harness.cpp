/* Mirror cycle 563 harness: PR #579 map-reply routing.
 * Behavioural, no sockets. */
#include "linkpoint_linux/MapReplyRouting.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace linkpoint::mapreply;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr 579", kPr == 579);
  ck("cycle 563", kCycle == 563);
  ck("files 6", kFiles == 6);
  ck("additions 78", kAdditions == 78);
  ck("deletions 33", kDeletions == 33);
  ck("root formats 8", kLocaleRootFormats == 8);
  ck("merged version 9", kMergedVersionVector == 9);
  /* D2 sentinel definitions */
  ck("sentinel canonical", canonicalSentinel({{0, 0, ""}}));
  ck("sentinel blank ws", canonicalSentinel({{0, 0, "  "}}));
  ck("sentinel tab blank", canonicalSentinel({{0, 0, "\t"}}));
  ck("named 0,0 not sentinel", !canonicalSentinel({{0, 0, "Ahern"}}));
  ck("blank nonzero not sentinel", !canonicalSentinel({{1, 0, ""}}));
  ck("blank nonzero y", !canonicalSentinel({{0, 1, ""}}));
  ck("sentinel among blocks",
     canonicalSentinel({{1050, 1060, "TargetSim"}, {0, 0, ""}}));
  ck("no blocks no sentinel", !canonicalSentinel({}));
  ck("empty after window", emptyReplySentinel({}, 100, 100));
  ck("empty past window", emptyReplySentinel({}, 101, 100));
  ck("empty inside window", !emptyReplySentinel({}, 99, 100));
  ck("nonempty never empty-sentinel",
     !emptyReplySentinel({{1, 1, "X"}}, 999, 0));
  /* D1/D3 worked vector: search Ahern + teleport TargetSim */
  RouteInput in;
  in.searchActive = true; in.target = "TargetSim";
  in.blocks = {}; in.monotonicMs = 10000; in.activeUntilMs = 0;
  ck("empty mid-search no teleport", !completeTeleportWaiter(in));
  ck("empty mid-search legacy bug",
     legacyCompleteTeleportWaiter(in, false));
  ck("sentinelForTeleport suppressed", !sentinelForTeleport(in));
  in.blocks = {{0, 0, ""}};
  ck("canonical mid-search no teleport", !completeTeleportWaiter(in));
  in.blocks = {{1050, 1060, "TargetSim"}};
  ck("target block completes mid-search", completeTeleportWaiter(in));
  in.blocks = {{1050, 1060, "targetsim"}};
  ck("target ignore-case", completeTeleportWaiter(in));
  in.blocks = {{1050, 1060, "TARGETSIM"}};
  ck("target upper ignore-case", completeTeleportWaiter(in));
  in.blocks = {{1000, 1000, "Ahern"}, {0, 0, ""}};
  ck("search reply no teleport", !completeTeleportWaiter(in));
  /* no search: sentinel completes */
  in.searchActive = false;
  ck("sentinel completes no search", completeTeleportWaiter(in));
  ck("sentinelForTeleport no search", sentinelForTeleport(in));
  in.blocks = {};
  ck("empty completes no search past window",
     completeTeleportWaiter(in));
  in.monotonicMs = 50; in.activeUntilMs = 100;
  ck("empty inside window waits", !completeTeleportWaiter(in));
  in.blocks = {{1000, 1000, "Elsewhere"}};
  ck("other region waits", !completeTeleportWaiter(in));
  /* target null: any reply completes */
  in.targetNull = true; in.searchActive = true; in.blocks = {};
  ck("null target any reply", completeTeleportWaiter(in));
  /* no waiter: never */
  in.hasWaiter = false;
  ck("no waiter never", !completeTeleportWaiter(in));
  in.hasWaiter = true; in.targetNull = false;
  in.blocks = {{1050, 1060, "TargetSim"}};
  ck("matched still completes", completeTeleportWaiter(in));
  /* legacy equivalence when search completes this packet */
  RouteInput done; done.searchActive = true;
  done.target = "TargetSim"; done.blocks = {{0, 0, ""}};
  ck("completed-packet both suppress",
     !completeTeleportWaiter(done) &&
     !legacyCompleteTeleportWaiter(done, true));
  /* D5 diagnostic formats */
  ck("scale fmt", std::strcmp(diagFormat(DiagField::ScaleX), "%.3f") == 0);
  ck("scale y fmt", std::strcmp(diagFormat(DiagField::ScaleY), "%.3f") == 0);
  ck("scale z fmt", std::strcmp(diagFormat(DiagField::ScaleZ), "%.3f") == 0);
  ck("det fmt",
     std::strcmp(diagFormat(DiagField::BindShapeDet), "%.3f") == 0);
  ck("revNormals fmt",
     std::strcmp(diagFormat(DiagField::RevNormalsPct), "%.1f%%") == 0);
  ck("invUVs fmt",
     std::strcmp(diagFormat(DiagField::InvUvsPct), "%.1f%%") == 0);
  ck("uv fmt", std::strcmp(diagFormat(DiagField::UvMin0), "%.2f") == 0);
  ck("uv max fmt", std::strcmp(diagFormat(DiagField::UvMax1), "%.2f") == 0);
  ck("diag locale root",
     std::string(numberLocale(NumberKind::Diagnostic))
         .find("ROOT") != std::string::npos);
  ck("protocol locale root",
     std::string(numberLocale(NumberKind::Protocol))
         .find("ROOT") != std::string::npos);
  ck("user locale user",
     std::string(numberLocale(NumberKind::UserFacing))
         .find("user") != std::string::npos);
  ck("no Locale.US anywhere", !localeUsAllowedAnywhere());
  ck("no line allowlist", !lineRangeAllowlistAllowed());
  /* C-locale formatting sanity (decimal point) */
  { char buf[32]; std::snprintf(buf, sizeof buf, "%.3f", 1.5);
    ck("c locale decimal point", std::string(buf) == "1.500"); }
  { char buf[32]; std::snprintf(buf, sizeof buf, "%.1f%%", 12.34);
    ck("pct format", std::string(buf) == "12.3%"); }
  /* D6 source sets */
  ck("core liveTest kotlin",
     inCompiledTree("core/src/liveTest/kotlin/FooTest.kt"));
  ck("core liveTest java",
     inCompiledTree("core/src/liveTest/java/FooTest.java"));
  ck("app liveTest stray",
     !inCompiledTree("app/src/liveTest/kotlin/FooTest.kt"));
  ck("app main", inCompiledTree("app/src/main/kotlin/Foo.kt"));
  ck("core test", inCompiledTree("core/src/test/kotlin/Foo.kt"));
  ck("testFixtures", inCompiledTree("app/src/testFixtures/kotlin/F.kt"));
  ck("stray root", !inCompiledTree("Foo.kt"));
  ck("stray other src", !inCompiledTree("app/src/other/kotlin/F.kt"));
  /* D7 monotonic observation */
  ck("monotonic to 9", monotonicEndingAt({1, 3, 9}, 9));
  ck("oscillation rejected", !monotonicEndingAt({1, 9, 3, 9}, 9));
  ck("wrong end rejected", !monotonicEndingAt({1, 3}, 9));
  ck("empty rejected", !monotonicEndingAt({}, 9));
  ck("collector precedes", collectorMustPrecedeAction());
  /* ABI */
  std::int64_t v = 0;
  ck("abi const pr", lp_c563_map_constant(0, &v) == LP_OK && v == 579);
  ck("abi const cycle", lp_c563_map_constant(1, &v) == LP_OK && v == 563);
  ck("abi const files", lp_c563_map_constant(2, &v) == LP_OK && v == 6);
  ck("abi const bad", lp_c563_map_constant(99, &v) != LP_OK);
  ck("abi const null", lp_c563_map_constant(0, nullptr) != LP_OK);
  const char* s = nullptr;
  ck("abi string header", lp_c563_map_string(0, &s) == LP_OK &&
     std::string(s).find("MapReplyRouting.h") != std::string::npos);
  ck("abi string harness", lp_c563_map_string(1, &s) == LP_OK &&
     std::string(s) == "map_reply_routing_harness");
  ck("abi string bad", lp_c563_map_string(99, &s) != LP_OK);
  std::int32_t d = 0;
  ck("abi decision routing", lp_c563_map_decision(0, &d) == LP_OK && d == 1);
  ck("abi decision locale", lp_c563_map_decision(1, &d) == LP_OK && d == 1);
  ck("abi decision sourceset",
     lp_c563_map_decision(2, &d) == LP_OK && d == 1);
  ck("abi decision monotonic",
     lp_c563_map_decision(3, &d) == LP_OK && d == 1);
  ck("abi decision bad", lp_c563_map_decision(99, &d) != LP_OK);
  std::int32_t ok = 0;
  ck("abi plan ok", lp_c563_map_plan(1,1,1,1,1,1,1,1,1,1,&ok) == LP_OK && ok == 1);
  ck("abi plan missing", lp_c563_map_plan(1,1,1,1,1,1,1,1,1,0,&ok) == LP_OK && ok == 0);
  ck("planOk direct", planOk(1,1,1,1,1,1,1,1,1,1));
  printf("%d failures\n", fails);
  return fails ? 1 : 0;
}
