/* Mirror cycle 517 harness: PR #378 EQ backoff slice. */
#include "linkpoint_linux/EventQueueBackoff.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::eqbackoff;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr 378", kPr == 378);
  ck("merge sha len", std::strlen(kMergeSha) == 40);
  ck("head sha len", std::strlen(kHeadSha) == 40);
  ck("constants exact", kDefaultMinHeldPollMs == 5000 &&
     kMaxBackoffMs == 30000 && kDefaultBaseBackoffMs == 1000 &&
     kPollTimeoutMs == 45000 &&
     kDefaultMaxTransientFailures == 15);
  ck("remainder constants", kMaxSeedTransientRetries == 15 &&
     kSeedFetchMaxBackoffMs == 30000 && kStaleTimeoutMs == 90000 &&
     kMaxWatchdogRecoveries == 2);
  /* D-C517-1 classification */
  ck("404 gone any duration",
     classify(404, false, 0) == Outcome::Gone &&
     classify(404, false, 60000) == Outcome::Gone);
  ck("410 gone any duration",
     classify(410, false, 0) == Outcome::Gone &&
     classify(410, false, 60000) == Outcome::Gone);
  for (int st : {499, 502}) {
    ck("held idle at threshold",
       classify(st, false, 5000) == Outcome::IdleHeld);
    ck("held idle above threshold",
       classify(st, false, 45000) == Outcome::IdleHeld);
    ck("immediate transient below threshold",
       classify(st, false, 4999) == Outcome::Transient);
    ck("immediate transient zero elapsed",
       classify(st, false, 0) == Outcome::Transient);
  }
  for (int st : {503, 504}) {
    ck("gateway transient immediate",
       classify(st, false, 0) == Outcome::Transient);
    ck("gateway transient held",
       classify(st, false, 45000) == Outcome::Transient);
  }
  ck("other non-ok transient",
     classify(500, false, 45000) == Outcome::Transient &&
     classify(403, false, 45000) == Outcome::Transient);
  ck("ok events", classify(200, true, 10) == Outcome::Events);
  ck("ok held events", classify(200, true, 45000) == Outcome::Events);
  ck("custom threshold honoured",
     classify(502, false, 100, 100) == Outcome::IdleHeld &&
     classify(502, false, 99, 100) == Outcome::Transient);
  /* D-C517-5 guards */
  ck("zero threshold falls back",
     sanitizeMinHeldPollMs(0) == 5000 &&
     classify(502, false, 0, 0) == Outcome::Transient);
  ck("negative threshold falls back",
     sanitizeMinHeldPollMs(-5) == 5000 &&
     classify(499, false, 10, -5) == Outcome::Transient);
  ck("elapsed clamp", elapsedMs(100, 50) == 0 &&
     elapsedMs(100, 100) == 0 && elapsedMs(100, 5100) == 5000);
  /* D-C517-2 backoff table, default base */
  { const int64_t want[] = {1000, 2000, 4000, 8000, 16000,
                            30000, 30000, 30000};
    for (int f = 1; f <= 8; f++)
      ck("backoff default table",
         transientBackoffMs(1000, f) == want[f - 1]); }
  ck("backoff zero base", transientBackoffMs(0, 5) == 0);
  ck("backoff negative base", transientBackoffMs(-100, 5) == 0);
  ck("backoff failures 0 clamps shift",
     transientBackoffMs(1000, 0) == 1000);
  ck("backoff small base cap base*30",
     transientBackoffMs(100, 20) == 3000);
  ck("backoff cap 30000 binds",
     transientBackoffMs(2000, 20) == 30000);
  ck("backoff base over cap pinned",
     transientBackoffMs(40000, 1) == 30000);
  ck("backoff saturates no wrap",
     transientBackoffMs(INT64_MAX / 2, 11) == 30000 &&
     transientBackoffMs(INT64_MAX / 2, 1) == 30000);
  ck("satMul exact", satMul(6, 7) == 42 && satMul(0, 7) == 0 &&
     satMul(INT64_MAX, 2) == INT64_MAX);
  /* D-C517-4 read timeout */
  ck("read timeout delay", readTimeoutDelayMs(1000) == 250 &&
     readTimeoutDelayMs(100) == 100 && readTimeoutDelayMs(0) == 0 &&
     readTimeoutDelayMs(-1) == 0);
  /* D-C517-3 supervisor */
  { Supervisor s;
    auto st = s.onOutcome(Outcome::Transient);
    ck("first transient", st.action == Action::Repoll &&
       st.failures == 1 && st.delayMs == 1000 &&
       st.transientSignal && !st.pollSuccess);
    st = s.onOutcome(Outcome::Transient);
    ck("second transient doubles", st.failures == 2 &&
       st.delayMs == 2000);
    st = s.onOutcome(Outcome::IdleHeld);
    ck("idle resets failures", st.failures == 0 &&
       st.pollSuccess && st.delayMs == 0 && !st.transientSignal);
    st = s.onOutcome(Outcome::Transient);
    ck("after idle backoff restarts", st.failures == 1 &&
       st.delayMs == 1000);
    st = s.onOutcome(Outcome::Events);
    ck("events reset failures", st.failures == 0 && st.pollSuccess);
    st = s.onOutcome(Outcome::Gone);
    ck("gone exits", st.action == Action::ExitGone); }
  { Supervisor s;
    Step st;
    for (int i = 0; i < 14; i++) st = s.onTransient();
    ck("14 failures still repoll", st.action == Action::Repoll &&
       st.failures == 14 && st.delayMs == 30000);
    st = s.onTransient();
    ck("15th failure exits max", st.action == Action::ExitMaxFailures &&
       st.failures == 15 && st.transientSignal); }
  { Supervisor s; s.maxTransientFailures = 0;
    ck("max 0 exits first failure pinned",
       s.onTransient().action == Action::ExitMaxFailures); }
  { Supervisor s; s.baseBackoffMs = 0;
    auto st = s.onTransient();
    ck("zero base no delay", st.delayMs == 0 &&
       st.action == Action::Repoll); }
  { Supervisor s; s.failures = 7;
    auto st = s.onSocketTimeout(false);
    ck("read timeout success reset", st.failures == 0 &&
       st.pollSuccess && st.delayMs == 250);
    st = s.onSocketTimeout(true);
    ck("connect timeout transient", st.failures == 1 &&
       st.transientSignal && st.delayMs == 1000); }
  { Supervisor s; s.failures = 9; s.onOfflineWaited();
    ck("offline resets budget", s.failures == 0); }
  ck("telemetry codes 5", telemetryCodes().size() == 5 &&
     telemetryCodes()[4] == "EVENT_QUEUE_WATCHDOG_RECOVERY");
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan rejects ungated", !planOk(0,1,1,1,1,1,1,1,1,1));
  ck("plan rejects wall clock", !planOk(1,1,1,0,1,1,1,1,1,1));
  ck("plan rejects user toggle", !planOk(1,1,1,1,1,1,1,1,1,0));
  /* C ABI */
  { int64_t v = -1;
    ck("abi constant pr", lp_c517_eq_constant(0, &v) == LP_OK && v == 378);
    ck("abi constant min held",
       lp_c517_eq_constant(1, &v) == LP_OK && v == 5000);
    ck("abi constant max backoff",
       lp_c517_eq_constant(2, &v) == LP_OK && v == 30000);
    ck("abi constant bad", lp_c517_eq_constant(99, &v) != LP_OK);
    ck("abi constant null", lp_c517_eq_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c517_eq_string(0, &s) == LP_OK &&
       std::strstr(s, "EventQueueBackoff.h") != nullptr);
    ck("abi string bad", lp_c517_eq_string(99, &s) != LP_OK); }
  { int32_t out = -1;
    ck("abi decision held idle",
       lp_c517_eq_decision(502, 5000, 0, &out) == LP_OK && out == 1);
    ck("abi decision immediate transient",
       lp_c517_eq_decision(502, 10, 0, &out) == LP_OK && out == 3);
    ck("abi decision gone",
       lp_c517_eq_decision(410, 10, 0, &out) == LP_OK && out == 2);
    ck("abi decision held 503 transient",
       lp_c517_eq_decision(503, 45000, 0, &out) == LP_OK && out == 3);
    ck("abi decision bad status",
       lp_c517_eq_decision(99, 10, 0, &out) != LP_OK); }
  { int32_t out = -1;
    ck("abi plan", lp_c517_eq_plan(1,1,1,1,1,1,1,1,1,1,&out) == LP_OK &&
       out == 1);
    ck("abi plan reject", lp_c517_eq_plan(1,1,1,1,1,1,1,1,1,0,&out) == LP_OK &&
       out == 0); }
  printf("%s event_queue_backoff_harness\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
