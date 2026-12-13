#include "linkpoint_linux/DisconnectOrdering.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
using namespace linkpoint::disconnect;
static int fails = 0;
static void ck(const char* n, bool c) {
  printf("%s %s\n", c ? "[ok]" : "[FAIL]", n);
  if (!c) fails++;
}
int main() {
  ck("pr 380", kPrNumber == 380);
  ck("slice files 8", kSliceFiles == 8);
  ck("additions 678", kAdditions == 678);
  ck("deletions 93", kDeletions == 93);
  ck("commits 2", kCommits == 2);
  ck("defects 10", kDefectCount == 10);
  ck("merge len", std::strlen(kMergeSha) == 40);
  ck("head len", std::strlen(kHeadSha) == 40);
  ck("timeout 45s", kAttemptTimeoutMs == 45000);
  ck("poll 500ms", kAttemptPollMs == 500);
  ck("polls 90", pollCountForTimeout() == 90);

  /* D-C507-1 notice before state */
  ck("kick reason wire", kickReason("banned") == "banned");
  ck("kick reason blank fallback",
     kickReason("") == kKickFallbackReason);
  ck("kick reason spaces fallback",
     kickReason("  ") == kKickFallbackReason);
  ck("fallback exact",
     std::strcmp(kKickFallbackReason,
                 "You were disconnected by the "
                 "simulator") == 0);
  ck("order notice-teardown-state",
     kickOrderingOk({Step::KickNotice, Step::Teardown,
                     Step::DisconnectedState}));
  ck("order state-first rejected",
     !kickOrderingOk({Step::DisconnectedState,
                      Step::KickNotice}));
  ck("order schedule after notice ok",
     kickOrderingOk({Step::KickNotice,
                     Step::DisconnectedState,
                     Step::ReconnectSchedule}));
  ck("order schedule before notice rejected",
     !kickOrderingOk({Step::ReconnectSchedule,
                      Step::KickNotice,
                      Step::DisconnectedState}));
  ck("order missing notice rejected",
     !kickOrderingOk({Step::DisconnectedState}));
  ck("order missing state rejected",
     !kickOrderingOk({Step::KickNotice}));
  ck("teardown preserves voice intent",
     teardownPreservesVoiceIntent());

  /* D-C507-2 kick stops reconnect + service */
  { auto a = onDisconnectNotice(true, true);
    ck("kick flag set", a.lastDisconnectWasKick);
    ck("kick clears userWants", !a.userWantsConnected);
    ck("kick cancels reconnect", a.cancelAutoReconnect);
    ck("kick stops service", a.stopService); }
  { auto a = onDisconnectNotice(false, true);
    ck("non-kick no flag", !a.lastDisconnectWasKick);
    ck("non-kick keeps userWants", a.userWantsConnected);
    ck("non-kick no cancel", !a.cancelAutoReconnect);
    ck("non-kick no stop", !a.stopService); }
  { auto a = onDisconnectNotice(false, false);
    ck("non-kick keeps unwanted", !a.userWantsConnected); }

  /* D-C507-3 attempt poll + timeout cleanup */
  ck("poll connected",
     pollAttempt(ConnState::Connected, LoginUi::Working) ==
         Attempt::Connected);
  ck("poll connected beats mfa",
     pollAttempt(ConnState::Connected, LoginUi::NeedsMfa) ==
         Attempt::Connected);
  ck("poll mfa abort",
     pollAttempt(ConnState::Connecting, LoginUi::NeedsMfa) ==
         Attempt::Abort);
  ck("poll failed+disconnected retry",
     pollAttempt(ConnState::Disconnected, LoginUi::Failed) ==
         Attempt::Retry);
  ck("poll failed+connecting waits",
     pollAttempt(ConnState::Connecting, LoginUi::Failed) ==
         Attempt::Wait);
  ck("poll working waits",
     pollAttempt(ConnState::Connecting, LoginUi::Working) ==
         Attempt::Wait);
  ck("poll idle disconnected waits",
     pollAttempt(ConnState::Disconnected, LoginUi::Idle) ==
         Attempt::Wait);
  ck("exit connected wins",
     exitAttempt(ConnState::Connected) ==
         Attempt::Connected);
  ck("exit connecting cleanup retry",
     exitAttempt(ConnState::Connecting) ==
         Attempt::RetryWithCleanup);
  ck("exit disconnected cleanup retry",
     exitAttempt(ConnState::Disconnected) ==
         Attempt::RetryWithCleanup);
  ck("cleanup cancels login job",
     cleanupCancelsLoginJob(Attempt::RetryWithCleanup));
  ck("cleanup cancels session",
     cleanupCancelsSession(Attempt::RetryWithCleanup));
  ck("cleanup resets ui idle",
     cleanupResetsLoginUiIdle(Attempt::RetryWithCleanup));
  ck("plain retry no cleanup",
     !cleanupCancelsLoginJob(Attempt::Retry) &&
         !cleanupCancelsSession(Attempt::Retry));
  ck("abort stops service", abortStopsService(Attempt::Abort));
  ck("retry does not stop service",
     !abortStopsService(Attempt::Retry));

  /* D-C507-4 credentials + remember */
  using Opt = std::optional<std::string>;
  ck("creds secret ok",
     canAutoReconnectCredentials(Opt("agni"), "Joe Resident",
                                 "s3cret", false));
  ck("creds no secret no local",
     !canAutoReconnectCredentials(Opt("agni"), "Joe", "",
                                  false));
  ck("creds local secret ok",
     canAutoReconnectCredentials(Opt("local"), "Joe", "",
                                 true));
  ck("creds local without secret no",
     !canAutoReconnectCredentials(Opt("local"), "Joe", "",
                                  false));
  ck("creds non-local local-secret ignored",
     !canAutoReconnectCredentials(Opt("agni"), "Joe", "",
                                  true));
  ck("creds null grid no",
     !canAutoReconnectCredentials(std::nullopt, "Joe", "x",
                                  true));
  ck("creds blank name no",
     !canAutoReconnectCredentials(Opt("local"), "  ", "x",
                                  true));
  ck("creds empty name no",
     !canAutoReconnectCredentials(Opt("agni"), "", "x",
                                  false));
  ck("local key exact",
     std::strcmp(kLocalGridKey, "local") == 0);
  { Retained r = onLogin({}, false, "pw", true);
    ck("login retains secret", r.secret == "pw");
    ck("login retains remember true", r.remember);
    ck("reconnect remember true", reconnectRemember(r)); }
  { Retained r = onLogin({}, false, "pw", false);
    ck("remember false retained, not hardcoded",
       !reconnectRemember(r)); }
  { Retained r = onLogin({}, true, "pw", true);
    ck("local login secret blanked", r.secret.empty());
    ck("local login remember kept", r.remember); }
  { Retained r = onLogoutOrSwitch({"pw", true});
    ck("logout clears secret", r.secret.empty());
    ck("logout clears remember", !r.remember); }

  /* D-C507-5 single sync + explicit clears */
  ck("one sync path", statusSyncPaths() == 1);
  ck("reconnecting status ellipsis",
     std::string(kReconnectingStatus) ==
         "Reconnecting\xe2\x80\xa6");
  ck("status clear -> default",
     resolveStatus(true, Opt("Reconnecting"), Opt("old"),
                   "Connected") == "Connected");
  ck("status provided wins",
     resolveStatus(false, Opt("Reconnecting"), Opt("old"),
                   "Connected") == "Reconnecting");
  ck("status blank provided -> default",
     resolveStatus(false, Opt(" "), Opt("old"),
                   "Connected") == "Connected");
  ck("status absent keeps last",
     resolveStatus(false, std::nullopt, Opt("old"),
                   "Connected") == "old");
  ck("status absent no last -> default",
     resolveStatus(false, std::nullopt, std::nullopt,
                   "Connected") == "Connected");
  ck("label clear -> null",
     !resolveLabel(true, Opt("song"), Opt("old")));
  ck("label provided wins",
     resolveLabel(false, Opt("song"), Opt("old")) ==
         Opt("song"));
  ck("label blank provided -> null",
     !resolveLabel(false, Opt(" "), Opt("old")));
  ck("label absent keeps last",
     resolveLabel(false, std::nullopt, Opt("old")) ==
         Opt("old"));
  ck("label absent no last -> null",
     !resolveLabel(false, std::nullopt, std::nullopt));
  ck("sync blank banner null",
     !syncResolved(Opt("  ")));
  ck("sync banner kept",
     syncResolved(Opt("song")) == Opt("song"));
  ck("sync absent null", !syncResolved(std::nullopt));
  ck("sync clear flag when null",
     syncClearFlag(std::nullopt));
  ck("sync clear flag off when value",
     !syncClearFlag(Opt("song")));

  /* D-C507-6 refcounted wake reasons */
  { WakeReasons w;
    ck("wake starts unheld", !w.underlyingHeld);
    w.acquire("network_handover");
    w.acquire("network_handover");
    ck("wake count 2", w.count("network_handover") == 2);
    ck("wake held", w.underlyingHeld);
    ck("wake active one key", w.active().size() == 1);
    w.release("network_handover");
    ck("wake still held after one release",
       w.underlyingHeld && w.count("network_handover") == 1);
    ck("wake no underlying release yet",
       w.underlyingReleases == 0);
    w.release("network_handover");
    ck("wake released at zero", !w.underlyingHeld);
    ck("wake underlying released once",
       w.underlyingReleases == 1);
    ck("wake active empty", w.active().empty()); }
  { WakeReasons w;
    w.acquire("  ");
    ck("wake blank -> handshake",
       w.count("handshake") == 1);
    w.acquire(" session_reconnecting ");
    ck("wake reason trimmed",
       w.count("session_reconnecting") == 1);
    ck("wake two keys", w.active().size() == 2);
    w.release("handshake");
    ck("wake held for other reason", w.underlyingHeld);
    w.release("unknown_reason");
    ck("wake unknown release no-op while held",
       w.underlyingHeld && w.underlyingReleases == 0);
    w.release("session_reconnecting");
    ck("wake final release", !w.underlyingHeld); }
  { WakeReasons w;
    w.release("never_acquired");
    ck("wake release-before-acquire safe",
       !w.underlyingHeld && w.underlyingReleases == 0); }
  ck("default wake reason",
     std::strcmp(kDefaultWakeReason, "handshake") == 0);

  /* plan + ABI */
  ck("plan ok",
     planOk(1, 1, 1, 1, 1, 1, 1, 1, 1, 1));
  ck("plan false",
     !planOk(1, 1, 1, 1, 1, 1, 1, 1, 1, 0));
  int64_t cv = -1;
  ck("abi constant pr",
     lp_c507_disconnect_constant(0, &cv) == LP_OK &&
         cv == 380);
  ck("abi constant timeout",
     lp_c507_disconnect_constant(1, &cv) == LP_OK &&
         cv == 45000);
  ck("abi constant defects",
     lp_c507_disconnect_constant(3, &cv) == LP_OK &&
         cv == 10);
  ck("abi constant bad index",
     lp_c507_disconnect_constant(99, &cv) ==
         LP_INVALID_ARGUMENT);
  ck("abi constant null out",
     lp_c507_disconnect_constant(0, nullptr) ==
         LP_INVALID_ARGUMENT);
  const char* sv = nullptr;
  ck("abi string header",
     lp_c507_disconnect_string(0, &sv) == LP_OK && sv &&
         std::strstr(sv, "DisconnectOrdering.h") != nullptr);
  ck("abi string fallback",
     lp_c507_disconnect_string(3, &sv) == LP_OK && sv &&
         std::strcmp(sv, kKickFallbackReason) == 0);
  ck("abi string bad index",
     lp_c507_disconnect_string(9, &sv) ==
         LP_INVALID_ARGUMENT);
  int32_t dv = -1;
  ck("abi decision kick",
     lp_c507_disconnect_decision(1, 1, 0, 0, &dv) == LP_OK &&
         dv == 1);
  ck("abi decision non-kick",
     lp_c507_disconnect_decision(0, 1, 0, 0, &dv) == LP_OK &&
         dv == 0);
  ck("abi decision mfa abort",
     lp_c507_disconnect_decision(0, 0, 1, 2, &dv) == LP_OK &&
         dv == 2);
  ck("abi decision bad state",
     lp_c507_disconnect_decision(0, 0, 99, 0, &dv) ==
         LP_INVALID_ARGUMENT);
  int32_t pv = -1;
  ck("abi plan ok",
     lp_c507_disconnect_plan(1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                             &pv) == LP_OK && pv == 1);
  ck("abi plan false",
     lp_c507_disconnect_plan(1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
                             &pv) == LP_OK && pv == 0);
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
