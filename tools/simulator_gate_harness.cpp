/* Mirror cycle 542 harness: PR #374 simulator-controls
 * connection-state gating. Behavioural, no source-string
 * checks, no sockets. */
#include "linkpoint_linux/SimulatorGate.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
using namespace linkpoint::simgate;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr shape", kPrNumber == 374 && kPrFiles == 9 &&
                     kPrAdd == 980 && kPrDel == 201);
  ck("merge sha", std::strcmp(kMergeSha,
      "44013776dca9b1a356f6cefb5a27e1a70d76a6e4") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "9a249e6449bea28603d737442094243cf760470e") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "8707335db3a7b5bb7c63dc38e854e88017e84f53") == 0);
  ck("defects 8", kDefectCount == 8);
  ck("notice text", std::strcmp(kNoticeText,
      "Reconnecting to simulator. Simulator actions pause "
      "until connected.") == 0);
  ck("action text", std::strcmp(kActionText,
      "Reconnecting to simulator. Please wait until "
      "connected.") == 0);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* D1 predicate: only CONNECTED */
  ck("connected only",
     isConnected(ConnectionState::Connected) &&
     !isConnected(ConnectionState::Disconnected) &&
     !isConnected(ConnectionState::Connecting) &&
     !isConnected(ConnectionState::LoggingOut));
  /* D2 skipped dispatch: body never runs, callback once
   * per rejection, Android four-action vector */
  {
    Gate g;  /* Disconnected */
    std::vector<std::string> reported;
    bool executed = false;
    std::string msg = kActionText;
    std::function<void(const std::string&)> cb =
        [&](const std::string& m) { reported.push_back(m); };
    Outcome o1 = g.runConnected(
        [&] { executed = true; }, &msg, &cb);
    Outcome o2 = g.runConnected(
        [&] { executed = true; }, &msg, &cb);
    Outcome o3 = g.runConnected(
        [&] { executed = true; }, &msg, &cb);
    Outcome o4 = g.runConnected(
        [&] { executed = true; }, &msg, &cb);
    ck("skipped x4", o1 == Outcome::SkippedNotConnected &&
       o2 == o1 && o3 == o1 && o4 == o1);
    ck("body never ran", !executed);
    ck("callback x4 exact", reported.size() == 4 &&
       reported[0] == msg && reported[3] == msg);
    /* no message => no callback, still skipped */
    Outcome o5 = g.runConnected([&] { executed = true; });
    ck("silent skip", o5 == Outcome::SkippedNotConnected &&
       reported.size() == 4 && !executed);
    /* connecting + logging-out also skip */
    g.setState(ConnectionState::Connecting);
    ck("connecting skips",
       g.runConnected([&] { executed = true; }) ==
           Outcome::SkippedNotConnected && !executed);
    g.setState(ConnectionState::LoggingOut);
    ck("logging-out skips",
       g.runConnected([&] { executed = true; }) ==
           Outcome::SkippedNotConnected && !executed);
  }
  /* D2 connected dispatch + race + cancellation + other */
  {
    Gate g;
    g.setState(ConnectionState::Connected);
    std::string status;
    std::string msg = kActionText;
    std::function<void(const std::string&)> cb =
        [&](const std::string& m) { status = m; };
    bool ran = false;
    Outcome ok = g.runConnected([&] { ran = true; },
                                &msg, &cb);
    ck("connected dispatch",
       ok == Outcome::Dispatched && ran && status.empty());
    bool optimisticRunning = true;
    Outcome race = g.runConnected(
        [&] { throw NotConnectedError{}; }, &msg, &cb);
    applyOptimistic(race,
                    [&] { optimisticRunning = false; });
    ck("race rejected", race == Outcome::RaceRejected);
    ck("no optimistic mutation", optimisticRunning);
    ck("race status", status == msg);
    bool cancelled = false;
    try {
      g.runConnected([&] { throw CancellationError{}; },
                     &msg, &cb);
    } catch (const CancellationError&) { cancelled = true; }
    ck("cancellation propagates", cancelled);
    bool other = false;
    try {
      g.runConnected(
          [&] { throw std::logic_error("bug"); }, &msg, &cb);
    } catch (const std::logic_error&) { other = true; }
    ck("programming error not relabelled", other);
    /* throwing callback cannot crash the boundary */
    Gate g2;
    std::function<void(const std::string&)> bad =
        [](const std::string&) {
          throw std::runtime_error("cb");
        };
    Outcome o = g2.runConnected([] {}, &msg, &bad);
    ck("callback error counted",
       o == Outcome::SkippedNotConnected &&
       g2.callbackErrors == 1);
    /* optimistic applies on success */
    bool applied = false;
    ck("optimistic on dispatch",
       applyOptimistic(Outcome::Dispatched,
                       [&] { applied = true; }) && applied);
  }
  /* D4 control kinds */
  for (auto s : {ConnectionState::Disconnected,
                 ConnectionState::Connecting,
                 ConnectionState::LoggingOut}) {
    ck("mutating gated",
       !controlEnabled(s, ControlKind::SimulatorMutating));
    ck("local input open",
       controlEnabled(s, ControlKind::LocalInput));
    ck("inspection open",
       controlEnabled(s, ControlKind::Inspection));
    ck("dismissal open",
       controlEnabled(s, ControlKind::Dismissal));
    ck("cached open",
       controlEnabled(s, ControlKind::CachedOpen));
  }
  ck("mutating connected",
     controlEnabled(ConnectionState::Connected,
                    ControlKind::SimulatorMutating));
  ck("extra gate still binds",
     !controlEnabled(ConnectionState::Connected,
                     ControlKind::SimulatorMutating, false));
  /* named gates */
  auto C = ConnectionState::Connected;
  auto D = ConnectionState::Connecting;
  ck("link gate", linkEnabled(C, true) &&
     !linkEnabled(C, false) && !linkEnabled(D, true));
  ck("broadcast blank", !broadcastEnabled(C, "") &&
     !broadcastEnabled(C, "  \t ") &&
     broadcastEnabled(C, " hi ") && !broadcastEnabled(D, "hi"));
  ck("confirm gate", confirmEnabled(C, true) &&
     !confirmEnabled(C, false) && !confirmEnabled(D, true));
  ck("save gate", saveCompileEnabled(C, true) &&
     !saveCompileEnabled(C, false) &&
     !saveCompileEnabled(D, true));
  ck("pbr gate", pbrCommitEnabled(C, true) &&
     !pbrCommitEnabled(C, false) && !pbrCommitEnabled(D, true));
  ck("copy gate", contentsCopyEnabled(C, false) &&
     !contentsCopyEnabled(C, true) &&
     !contentsCopyEnabled(D, false));
  ck("permission bit", permissionEnabled(C, 0x4, 0x4) &&
     !permissionEnabled(C, 0x2, 0x4) &&
     !permissionEnabled(D, 0x4, 0x4));
  /* D5 banner surfaces + honest keys */
  ck("banner build reconnecting",
     bannerKey(D, Surface::BuildStudio, true) ==
         BannerKey::Reconnecting);
  ck("banner lsl reconnecting",
     bannerKey(D, Surface::LslEditor, true) ==
         BannerKey::Reconnecting);
  ck("banner estate reconnecting",
     bannerKey(D, Surface::Estate, true) ==
         BannerKey::Reconnecting);
  ck("first connect not reconnecting",
     bannerKey(D, Surface::BuildStudio, false) ==
         BannerKey::Connecting);
  ck("disconnected named",
     bannerKey(ConnectionState::Disconnected,
               Surface::Estate, true) ==
         BannerKey::Disconnected);
  ck("logging-out named",
     bannerKey(ConnectionState::LoggingOut,
               Surface::LslEditor, true) ==
         BannerKey::LoggingOut);
  ck("no banner connected",
     bannerKey(C, Surface::BuildStudio, true) ==
         BannerKey::None);
  ck("no banner balance",
     bannerKey(D, Surface::Balance, true) == BannerKey::None);
  ck("no banner world",
     bannerKey(D, Surface::WorldLink, true) ==
         BannerKey::None);
  ck("i18n key", std::strcmp(
      bannerI18nKey(BannerKey::Reconnecting),
      "shell_reconnecting_simulator_notice") == 0);
  /* D6 auto-refresh edge + coalesce */
  {
    AutoRefresh ar;
    ck("refresh on connect edge",
       ar.onTransition(D, C, 10000));
    ck("no refresh staying connected",
       !ar.onTransition(C, C, 11000));
    ck("flap coalesced",
       !ar.onTransition(D, C, 10500) && ar.suppressed == 1);
    ck("refresh after window",
       ar.onTransition(D, C, 12000) && ar.fired == 2);
    ck("no refresh into gated",
       !ar.onTransition(C, D, 20000));
    ck("extra gate blocks",
       !ar.onTransition(D, C, 30000, false));
    ck("task inventory gate",
       taskInventoryGate(true, true) &&
       !taskInventoryGate(false, true) &&
       !taskInventoryGate(true, false));
  }
  /* D7 epoch guard */
  {
    Gate g;
    g.setState(C);
    uint64_t tok = g.token();
    bool ran = false;
    ck("fresh token dispatch",
       g.runConnected([&] { ran = true; }, nullptr, nullptr,
                      &tok) == Outcome::Dispatched && ran);
    g.setState(D);
    g.setState(C);  /* reconnect: new epoch */
    ran = false;
    std::string msg = kActionText;
    std::vector<std::string> rep;
    std::function<void(const std::string&)> cb =
        [&](const std::string& m) { rep.push_back(m); };
    Outcome o = g.runConnected([&] { ran = true; }, &msg,
                               &cb, &tok);
    ck("stale epoch rejected",
       o == Outcome::StaleEpoch && !ran && rep.size() == 1);
    uint64_t tok2 = g.token();
    ck("new token dispatch",
       g.runConnected([&] { ran = true; }, nullptr, nullptr,
                      &tok2) == Outcome::Dispatched && ran);
    /* D8 announcement dedupe per epoch */
    ck("announce once", g.announceOnce() &&
       !g.announceOnce() && g.announcements == 1);
    g.setState(D); g.setState(C);
    ck("announce new epoch", g.announceOnce() &&
       g.announcements == 2);
  }
  /* C ABI */
  {
    int64_t v = 0;
    ck("abi constant", lp_c542_simgate_constant(0, &v) ==
       LP_OK && v == 374);
    const char* s = nullptr;
    ck("abi string", lp_c542_simgate_string(1, &s) == LP_OK &&
       std::strcmp(s, "simulator_gate_harness") == 0);
    int32_t d = -1;
    ck("abi decision connected",
       lp_c542_simgate_decision(2, &d) == LP_OK && d == 1);
    ck("abi decision connecting",
       lp_c542_simgate_decision(1, &d) == LP_OK && d == 0);
    int32_t p = 0;
    ck("abi plan", lp_c542_simgate_plan(1,1,1,1,1,1,1,1,1,1,
       &p) == LP_OK && p == 1);
    ck("abi null rejected",
       lp_c542_simgate_constant(0, nullptr) != LP_OK);
  }
  printf("%s\n", fails ? "FAILURES" : "ALL OK");
  return fails ? 1 : 0;
}
