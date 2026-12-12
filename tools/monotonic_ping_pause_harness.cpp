/* monotonic_ping_pause_harness — cycle 481 (PR #233). */
#include "linkpoint_base.h"
#include "linkpoint_linux/MonotonicPingPause.h"
#include <cstdio>
#include <string>
using namespace linkpoint::pingpause;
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
  ck("files", kFiles, 6); ck("additions", kAdditions, 850);
  ck("deletions", kDeletions, 148);
  cks("merge sha", kMergeSha,
      "164de5e84c78736d0624bc073993885ecad51ae3");
  cks("head sha", kHeadSha,
      "203e0da701bb3c1ee709469abb50d9e06d312171");
  ck("ping interval", (long long)kPingIntervalMs, 5000);
  ck("silence default", (long long)kPingSilenceDefaultMs, 10000);
  ck("timeout default", (long long)kPingTimeoutDefaultMs, 5000);
  ck("max unanswered", kMaxUnansweredPings, 3);
  ck("resend", (long long)kResendIntervalMs, 1000);
  ck("max resends", kMaxResends, 5);
  ck("ack", (long long)kAckIntervalMs, 200);
  ck("soTimeout", (long long)kSocketTimeoutMs, 500);
  ck("silence timeout", (long long)kSilenceTimeoutMs, 60000);
  ck("watchdog", (long long)kWatchdogIntervalMs, 5000);
  ck("pause delay", (long long)kBackgroundPauseDelayMs, 10000);
  ck("fg idle", (long long)kForegroundIdleUpdateMs, 1000);
  ck("bg idle", (long long)kBackgroundIdleUpdateMs, 2000);
  ck("active", (long long)kActiveUpdateMs, 100);
  ck("pause low", kAgentPauseLow, 78);
  ck("resume low", kAgentResumeLow, 79);
  ck("pause body", kPauseBodyBytes, 36);
  ck("pause id", (long long)lowMsgId(78),
     (long long)(0xFFFF0000u | 78u));
  ck("resume id", (long long)lowMsgId(79),
     (long long)(0xFFFF0000u | 79u));
  ck("eff silence -1", (long long)effectiveSilenceMs(-1,5000), 10000);
  ck("eff silence 0", (long long)effectiveSilenceMs(0,5000), 0);
  ck("eff silence set", (long long)effectiveSilenceMs(3000,5000), 3000);
  ck("eff silence custom interval",
     (long long)effectiveSilenceMs(-1,2000), 4000);

  /* Ping probes at +10s/+15s/+20s, timeout +25s. */
  PingConfig cfg; PingState s; pingStart(s, 1000);
  ck("anchor start", (long long)s.anchorAt, 1000);
  ck("no probe 9999", (int)pingCheck(s,cfg,10999).action, 0);
  auto p1 = pingCheck(s,cfg,11000);
  ck("probe1 action", (int)p1.action, 1);
  ck("probe1 id", p1.pingId, 1);
  ck("probe1 unanswered", s.unanswered, 1);
  ck("awaiting", s.awaitingPong, 1);
  ck("no probe 14999", (int)pingCheck(s,cfg,15999).action, 0);
  auto p2 = pingCheck(s,cfg,16000);
  ck("probe2 action", (int)p2.action, 1);
  ck("probe2 id", p2.pingId, 2);
  ck("probe2 unanswered", s.unanswered, 2);
  /* Valid packet resets everything. */
  pingOnValidPacket(s, 16000);
  ck("reset unanswered", s.unanswered, 0);
  ck("reset awaiting", s.awaitingPong, 0);
  ck("reset anchor", (long long)s.anchorAt, 16000);
  ck("reset lastReceived", (long long)s.lastReceivedAt, 16000);
  ck("no probe after reset 9999",
     (int)pingCheck(s,cfg,25999).action, 0);
  ck("probe after reset", (int)pingCheck(s,cfg,26000).action, 1);
  ck("probe id continues", s.lastPingId, 3);
  ck("probe2nd", (int)pingCheck(s,cfg,31000).action, 1);
  ck("probe3rd", (int)pingCheck(s,cfg,36000).action, 1);
  ck("unanswered 3", s.unanswered, 3);
  ck("no timeout 40999", (int)pingCheck(s,cfg,40999).action, 0);
  auto to = pingCheck(s,cfg,41000);
  ck("timeout action", (int)to.action, 2);
  ck("timeout count", to.timedOutCount, 3);
  ck("isTimedOut", s.isTimedOut, 1);
  ck("timeout emits once", (int)pingCheck(s,cfg,46000).action, 0);
  ck("timeout still once", (int)pingCheck(s,cfg,99000).action, 0);
  pingOnValidPacket(s, 99000);
  ck("packet clears timeout", s.isTimedOut, 0);

  /* CompletePingCheck RTT gating. */
  PingState s2; pingStart(s2, 0);
  pingCheck(s2,cfg,10000);
  pingOnComplete(s2, 1, 10120);
  ck("rtt", (long long)s2.lastPingRttMs, 120);
  ck("lastPong", (long long)s2.lastPongAt, 10120);
  ck("complete resets unanswered", s2.unanswered, 0);
  PingState s3; pingStart(s3, 0); pingCheck(s3,cfg,10000);
  pingOnComplete(s3, 99, 10500);
  ck("wrong id no rtt", (long long)s3.lastPingRttMs, -1);
  ck("wrong id resets (pinned)", s3.unanswered, 0);
  /* Disabled / closed. */
  PingConfig off; off.intervalMs = 0;
  PingState s4; pingStart(s4, 0);
  ck("interval 0 disabled", (int)pingCheck(s4,off,99999).action, 0);
  s4.closed = true;
  ck("closed no probe", (int)pingCheck(s4,cfg,99999).action, 0);
  /* Id wrap 255 -> 0 -> 1. */
  PingState s5; pingStart(s5, 0); s5.nextPingId = 254;
  pingCheck(s5,cfg,10000); ck("id 255", s5.lastPingId, 255);
  pingOnValidPacket(s5,10000); pingCheck(s5,cfg,20000);
  ck("id wraps 0", s5.lastPingId, 0);
  pingOnValidPacket(s5,20000); pingCheck(s5,cfg,30000);
  ck("id after wrap 1", s5.lastPingId, 1);
  /* Custom max / timeout. */
  PingConfig c1; c1.maxUnanswered = 1;
  PingState s6; pingStart(s6,0); pingCheck(s6,c1,10000);
  ck("max1 timeout", (int)pingCheck(s6,c1,15000).action, 2);

  /* Watchdog. */
  ck("wd ping signal", watchdogRecover(true,true,false,0,0), 1);
  ck("wd timedOut flag", watchdogRecover(true,false,true,0,0), 1);
  ck("wd silence exact 60000 no",
     watchdogRecover(true,false,false,60000,0), 0);
  ck("wd silence 60001 yes",
     watchdogRecover(true,false,false,60001,0), 1);
  ck("wd disconnected no",
     watchdogRecover(false,true,true,999999,0), 0);
  ck("wd healthy no", watchdogRecover(true,false,false,1000,0), 0);

  /* Pause lifecycle + serials. */
  PauseState ps;
  ck("init foreground", ps.inForeground, 1);
  ck("init not paused", ps.agentPaused, 0);
  auto r0 = pauseSetForeground(ps,false,true,1000);
  ck("bg no immediate action", (int)r0.action, 0);
  ck("bg timer active", ps.timerActive, 1);
  ck("bg deadline", (long long)ps.timerDeadline, 11000);
  ck("timer early no fire", (int)pauseTimerFired(ps,true,10999).action, 0);
  ck("timer still active", ps.timerActive, 1);
  auto r1 = pauseSetForeground(ps,true,true,6000);
  ck("return before 10s no resume", (int)r1.action, 0);
  ck("return cancels timer", ps.timerActive, 0);
  ck("timer after cancel no fire",
     (int)pauseTimerFired(ps,true,20000).action, 0);
  pauseSetForeground(ps,false,true,20000);
  auto rp = pauseTimerFired(ps,true,30000);
  ck("pause fires", (int)rp.action, 1);
  ck("pause serial 1", rp.serial, 1);
  ck("paused flag", ps.agentPaused, 1);
  ck("sim paused", ps.simPaused, 1);
  pauseSetForeground(ps,false,true,31000);
  ck("repeat bg no timer", ps.timerActive, 0);
  ck("idle paused 2000", (long long)idleUpdateMs(true), 2000);
  ck("idle fg 1000", (long long)idleUpdateMs(false), 1000);
  auto rr = pauseSetForeground(ps,true,true,32000);
  ck("resume+update", (int)rr.action, 3);
  ck("resume serial 2", rr.serial, 2);
  ck("resumed flag", ps.agentPaused, 0);
  ck("sim resumed", ps.simPaused, 0);
  /* Background while disconnected: no timer. */
  PauseState pd;
  pauseSetForeground(pd,false,false,0);
  ck("bg disconnected no timer", pd.timerActive, 0);
  ck("bg disconnected state kept", pd.inForeground, 0);
  /* Reset while sim-paused resumes (Linux fix). */
  PauseState pr; pauseSetForeground(pr,false,true,0);
  pauseTimerFired(pr,true,10000);
  auto rres = pauseReset(pr,true,true,11000);
  ck("reset resumes sim", (int)rres.action, 2);
  ck("reset resume serial", rres.serial, 2);
  ck("reset reschedules bg timer", pr.timerActive, 1);
  ck("reset deadline", (long long)pr.timerDeadline, 21000);
  PauseState pt; pauseSetForeground(pt,false,true,0);
  pauseTimerFired(pt,true,10000);
  pauseReset(pt,false,true,11000);
  ck("teardown reset no timer", pt.timerActive, 0);
  /* AgentUpdate delay matrix. */
  ck("delay idle fg", (long long)agentUpdateDelayMs(false,false,false,false), 1000);
  ck("delay idle paused", (long long)agentUpdateDelayMs(true,false,false,false), 2000);
  ck("delay control active", (long long)agentUpdateDelayMs(true,true,false,false), 100);
  ck("delay autopilot active", (long long)agentUpdateDelayMs(true,false,true,false), 100);
  ck("delay latch active", (long long)agentUpdateDelayMs(true,false,false,true), 100);

  /* Linux foreground resolver. */
  WindowVisibility good{true,false,false,true};
  WindowVisibility mini{true,true,false,true};
  WindowVisibility tray{false,false,true,false};
  WindowVisibility occl{true,false,false,false};
  ck("win good", windowForeground(good), 1);
  ck("win minimised", windowForeground(mini), 0);
  ck("win tray", windowForeground(tray), 0);
  ck("win occluded", windowForeground(occl), 0);
  WindowVisibility two[2] = {mini, good};
  ck("multi one good fg", appForeground(true,false,false,two,2), 1);
  WindowVisibility none[2] = {mini, tray};
  ck("multi none bg", appForeground(true,false,false,none,2), 0);
  ck("app inactive bg", appForeground(false,false,false,two,2), 0);
  ck("locked bg", appForeground(true,true,false,two,2), 0);
  ck("suspend imminent bg", appForeground(true,false,true,two,2), 0);
  ck("no windows bg", appForeground(true,false,false,nullptr,0), 0);
  ck("boottime deadline expired", deadlineExpired(10000,10000), 1);
  ck("boottime deadline pending", deadlineExpired(10000,9999), 0);
  ck("suspend counts", deadlineExpired(10000, 10000+3600000), 1);

  /* C ABI */
  int64_t cv = 0; const char* sv = nullptr; int32_t ov = 0;
  ck("abi const rc", lp_c481_pingpause_constant(3,&cv), LP_OK);
  ck("abi const val", (long long)cv, 5000);
  ck("abi const bad", lp_c481_pingpause_constant(99,&cv),
     LP_INVALID_ARGUMENT);
  ck("abi string rc", lp_c481_pingpause_string(1,&sv), LP_OK);
  cks("abi string val", sv, "monotonic_ping_pause_harness");
  ck("abi plan rc", lp_c481_pingpause_plan(1,1,1,1,1,1,1,1,&ov), LP_OK);
  ck("abi plan val", ov, 1);
  ck("abi ping rc", lp_c481_pingpause_ping(&ov), LP_OK);
  ck("abi ping val", ov, 1);
  ck("abi pause rc", lp_c481_pingpause_pause(&ov), LP_OK);
  ck("abi pause val", ov, 1);
  ck("abi watchdog rc",
     lp_c481_pingpause_watchdog(1,0,0,60001,0,&ov), LP_OK);
  ck("abi watchdog val", ov, 1);
  ck("abi foreground rc",
     lp_c481_pingpause_foreground(1,0,0,1,&ov), LP_OK);
  ck("abi foreground val", ov, 1);
  ck("abi null out", lp_c481_pingpause_ping(nullptr),
     LP_INVALID_ARGUMENT);

  std::printf("%d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
