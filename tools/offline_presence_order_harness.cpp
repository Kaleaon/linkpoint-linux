/* Mirror cycle 601 harness: OfflinePresenceOrder. */
#include <cstdio>
#include <string>
#include "linkpoint_linux/OfflinePresenceOrder.h"
#include "linkpoint_base.h"
using namespace linkpoint::offlinepresence;
static int ok = 0, fail = 0;
static void ck(const char* n, long long got, long long want) {
  if (got == want) { ok++; std::printf("  [ok] %s\n", n); }
  else { fail++; std::printf("  [FAIL] %s got=%lld want=%lld\n", n, got, want); }
}
static Config busy() { Config c; c.status = Presence::Busy; c.busyMessage = "Currently busy"; c.busyAutoDeclineTp = true; return c; }
int main() {
  ck("cycle", kCycle, 601);
  ck("origin files", kOriginFiles, 1);
  ck("origin +11", kOriginAdditions, 11);
  ck("origin -2", kOriginDeletions, 2);
  ck("origin sha len", (long long)std::string(kOriginSha).size(), 40);
  ck("parent sha len", (long long)std::string(kParentSha).size(), 40);
  /* D-1 pre-connect Busy lost on connect, reported */
  { Session s; s = configurePreConnect(s, busy());
    ck("preconnect recorded", s.preConnectConfigured, 1);
    s = connect(s);
    ck("connect resets online", (int)s.effective, 0);
    ck("phase connected-reset", (int)s.phase, 1);
    ck("lost preconnect reported", s.lostPreConnect, 1);
    ck("generation 1", (long long)s.generation, 1);
    ck("ordering consistent", orderingConsistent(s), 1);
    /* gate held until applied */
    ck("gate held pre-apply", canReleaseOffline(s, 1), 0);
    Session held = releaseOffline(s, 1);
    ck("early release ignored", (int)held.phase, 1);
    s = applyPresence(s, busy(), 1);
    ck("busy effective after apply", (int)s.effective, 2);
    ck("phase applied", (int)s.phase, 2);
    ck("gate releasable", canReleaseOffline(s, 1), 1);
    ck("stale gen cannot release", canReleaseOffline(s, 0), 0);
    ck("future gen cannot release", canReleaseOffline(s, 2), 0);
    s = releaseOffline(s, 1);
    ck("phase released", (int)s.phase, 3);
    /* D-3 offline suppression while Busy */
    Route im = route(s, Provenance::Offline, Kind::Im);
    ck("offline im delivered", im.deliver, 1);
    ck("offline im no autoreply", im.autoReply, 0);
    ck("offline im consistent", routeConsistent(im, Provenance::Offline), 1);
    Route lure = route(s, Provenance::Offline, Kind::Lure);
    ck("offline lure delivered", lure.deliver, 1);
    ck("offline lure no autodecline", lure.autoDecline, 0);
    /* D-4 live while Busy */
    Route live = route(s, Provenance::Live, Kind::Im);
    ck("live im autoreply", live.autoReply, 1);
    ck("live reply text verbatim", live.replyText == "Currently busy", 1);
    Route ll = route(s, Provenance::Live, Kind::Lure);
    ck("live lure autodecline", ll.autoDecline, 1);
    ck("live group im no reply", route(s, Provenance::Live, Kind::Im, true).autoReply, 0);
    /* D-5 reconnect re-resets */
    s = disconnect(s);
    ck("disconnect phase", (int)s.phase, 0);
    ck("disconnect online", (int)s.effective, 0);
    ck("disconnected no deliver", route(s, Provenance::Live, Kind::Im).deliver, 0);
    s = connect(s);
    ck("reconnect generation 2", (long long)s.generation, 2);
    ck("reconnect resets busy", (int)s.effective, 0);
    ck("reconnect gate held", canReleaseOffline(s, 2), 0);
    ck("stale apply ignored", (int)applyPresence(s, busy(), 1).effective, 0);
  }
  /* explicit Online counts as applied */
  { Session s = connect(Session{});
    ck("no preconnect no loss", s.lostPreConnect, 0);
    s = applyPresence(s, Config{}, s.generation);
    ck("explicit online applied", (int)s.phase, 2);
    ck("online gate releasable", canReleaseOffline(s, s.generation), 1);
    s = releaseOffline(s, s.generation);
    ck("online live im no reply", route(s, Provenance::Live, Kind::Im).autoReply, 0);
    ck("online live lure no decline", route(s, Provenance::Live, Kind::Lure).autoDecline, 0);
    ck("online offline im delivered", route(s, Provenance::Offline, Kind::Im).deliver, 1);
  }
  /* Away + blank-message fail-closed + decline off */
  { Session s = connect(Session{});
    Config c; c.status = Presence::Away; c.awayMessage = "Away now"; c.busyMessage = "B";
    s = applyPresence(s, c, s.generation);
    Route r = route(s, Provenance::Live, Kind::Im);
    ck("away live autoreply", r.autoReply, 1);
    ck("away text", r.replyText == "Away now", 1);
    ck("away lure no decline", route(s, Provenance::Live, Kind::Lure).autoDecline, 0);
    ck("away offline suppressed", route(s, Provenance::Offline, Kind::Im).autoReply, 0);
    Config blank; blank.status = Presence::Busy; blank.busyAutoDeclineTp = false;
    Session s2 = applyPresence(connect(Session{}), blank, 1);
    ck("blank busy no reply", route(s2, Provenance::Live, Kind::Im).autoReply, 0);
    ck("decline off no decline", route(s2, Provenance::Live, Kind::Lure).autoDecline, 0);
  }
  /* matrix: offline never replies/declines */
  for (int p = 0; p < 3; p++) for (int k = 0; k < 2; k++) {
    Config c; c.status = (Presence)p; c.awayMessage = "A"; c.busyMessage = "B";
    Session s = applyPresence(connect(Session{}), c, 1);
    Route r = route(s, Provenance::Offline, (Kind)k);
    ck("matrix offline delivered", r.deliver, 1);
    ck("matrix offline silent", r.autoReply || r.autoDecline, 0);
  }
  ck("defects not copied", defectsNotCopied(), 1);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("plan fail closed", planOk(1,1,1,1,1,1,1,1,1,0), 0);
  /* ABI */
  { int64_t v = 0; const char* str = nullptr; int32_t d = 0;
    ck("abi const cycle", lp_c601_offlinepresence_constant(1, &v) == LP_OK && v == 601, 1);
    ck("abi const null", lp_c601_offlinepresence_constant(0, nullptr) != LP_OK, 1);
    ck("abi const oob", lp_c601_offlinepresence_constant(99, &v) != LP_OK, 1);
    ck("abi string", lp_c601_offlinepresence_string(1, &str) == LP_OK && std::string(str) == "offline_presence_order_harness", 1);
    ck("abi string oob", lp_c601_offlinepresence_string(99, &str) != LP_OK, 1);
    for (int i = 0; i < 4; i++) ck("abi decision", lp_c601_offlinepresence_decision(i, &d) == LP_OK && d == 1, 1);
    ck("abi decision oob", lp_c601_offlinepresence_decision(99, &d) != LP_OK, 1);
    ck("abi plan", lp_c601_offlinepresence_plan(1,1,1,1,1,1,1,1,1,1,&d) == LP_OK && d == 1, 1);
    ck("abi plan fail", lp_c601_offlinepresence_plan(1,1,1,1,1,1,1,1,1,0,&d) == LP_OK && d == 0, 1);
  }
  std::printf("offline_presence_order: %d [ok], %d [FAIL]\n", ok, fail);
  return fail ? 1 : 0;
}
