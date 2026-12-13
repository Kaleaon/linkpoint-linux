/* Mirror cycle 546 harness: PR #371 WebRTC ICE-restart
 * renegotiation + grid-aware voice reconnect. Behavioural,
 * no source-string checks, no sockets. */
#include "linkpoint_linux/IceRestart.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace linkpoint::icerestart;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool before(Step a, Step b) {
  auto seq = restartSequence();
  int ia = -1, ib = -1;
  for (int i = 0; i < (int)seq.size(); i++) {
    if (seq[i] == a) ia = i;
    if (seq[i] == b) ib = i;
  }
  return ia >= 0 && ib >= 0 && ia < ib;
}
int main() {
  ck("pr shape", kPrNumber == 371 && kPrFiles == 10 &&
                     kPrAdd == 745 && kPrDel == 69 &&
                     kPrCommits == 1);
  ck("merge sha", std::strcmp(kMergeSha,
      "28352ca33f9d7920df752dbf8eb8920a63d156ed") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "5d5a773b7350e5f1ff6b767bcac6b76aa3eaeafb") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e") == 0);
  ck("defects 8", kDefectCount == 8);
  ck("constants exact", kTrickleFlushIntervalMs == 150 &&
                         kIceDisconnectGraceMs == 5000 &&
                         kIceGatheringTimeoutMs == 15000);
  ck("cap + server type",
     std::string(kSignalingCap) == "VoiceSignalingRequest" &&
     std::string(kVoiceServerType) == "webrtc");
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* D2 grid transition */
  ck("initial adopt", gridTransition("", " Agni ").kind ==
                          GridTransition::InitialAdopt &&
                      gridTransition("", " Agni ").next == "agni");
  ck("same grid preserve", gridTransition("agni", "AGNI").kind ==
                               GridTransition::SameGridPreserve &&
                           !gridTransition(" agni", "agni ").clearIntent);
  ck("cross grid reset", gridTransition("agni", "aditi").kind ==
                             GridTransition::CrossGridReset &&
                         gridTransition("agni", "aditi").clearIntent);
  ck("blank target rejected",
     gridTransition("agni", "").kind ==
         GridTransition::RejectedBlankTarget &&
     gridTransition("agni", "  ").next == "agni" &&
     !gridTransition("agni", "").clearIntent);
  ck("blank both rejected", gridTransition("", " ").kind ==
                                GridTransition::RejectedBlankTarget);
  /* D3 intent */
  ck("gone404 preserves",
     intentOutcome(TeardownKind::EventQueueGoneExhausted)
             .preserveRejoinIntent &&
     intentOutcome(TeardownKind::EventQueueGoneExhausted)
             .preserveChannelLabel &&
     intentOutcome(TeardownKind::EventQueueGoneExhausted)
             .preserveMultiagentCall);
  ck("same-grid preserves",
     intentOutcome(TeardownKind::SameGridReconnect)
             .preserveChannelLabel);
  ck("logout clears", !intentOutcome(TeardownKind::ExplicitLogout)
                           .preserveRejoinIntent &&
                      !intentOutcome(TeardownKind::ExplicitLogout)
                           .preserveMultiagentCall);
  ck("manual leave clears",
     !intentOutcome(TeardownKind::ManualLeaveVoice)
          .preserveChannelLabel);
  ck("cross-grid clears",
     !intentOutcome(TeardownKind::CrossGridSwitch)
          .preserveRejoinIntent);
  ck("pending outgoing always cleared",
     intentOutcome(TeardownKind::EventQueueGoneExhausted)
             .clearPendingOutgoing &&
     intentOutcome(TeardownKind::ExplicitLogout)
             .clearPendingOutgoing);
  ck("preserved window edge",
     preservedIntentUsable(1000, 1000 + kPreservedIntentWindowMs,
                           "agni", "AGNI"));
  ck("preserved window expired",
     !preservedIntentUsable(1000, 1001 + kPreservedIntentWindowMs,
                            "agni", "agni"));
  ck("preserved wrong grid",
     !preservedIntentUsable(1000, 2000, "agni", "aditi"));
  ck("preserved clock backwards",
     !preservedIntentUsable(2000, 1000, "agni", "agni"));
  /* D4 scheduler */
  { Scheduler s; int64_t ep = 0;
    ck("ignored not connected",
       s.request(SessionState::Connecting, true, &ep) ==
           ScheduleDecision::IgnoredNotConnected && ep == 0);
    ck("ignored not owner",
       s.request(SessionState::Connected, false, &ep) ==
           ScheduleDecision::IgnoredNotSessionOwner);
    ck("start attempt epoch1",
       s.request(SessionState::Connected, true, &ep) ==
               ScheduleDecision::StartAttempt && ep == 1);
    ck("coalesced in flight",
       s.request(SessionState::Connected, true, &ep) ==
               ScheduleDecision::CoalescedIntoInFlight && ep == 1);
    ck("coalesced again no duplicate",
       s.request(SessionState::Connected, true, &ep) ==
               ScheduleDecision::CoalescedIntoInFlight && ep == 1);
    ck("isCurrent peer match", s.isCurrent(1, true) &&
                                   !s.isCurrent(1, false) &&
                                   !s.isCurrent(2, true));
    ck("recovered drops follow-up",
       !s.finish(1, true, SessionState::Connected, true, &ep) &&
       s.inFlightEpoch == 0);
    ck("start epoch2",
       s.request(SessionState::Connected, true, &ep) ==
               ScheduleDecision::StartAttempt && ep == 2);
    s.request(SessionState::Connected, true, &ep);
    ck("still down one follow-up",
       s.finish(2, false, SessionState::Connected, true, &ep) &&
       ep == 3);
    ck("stale finish ignored",
       !s.finish(2, false, SessionState::Connected, true, &ep));
    ck("finish no follow-up wanted",
       !s.finish(3, false, SessionState::Connected, true, &ep)); }
  /* D5 sequence */
  ck("sequence 14", restartSequence().size() == 14);
  ck("clear stale before offer",
     before(Step::ClearStalePendingCandidates,
            Step::CreateOfferIceRestart));
  ck("offer munge setlocal order",
     before(Step::CreateOfferIceRestart, Step::MungeOpusSdp) &&
     before(Step::MungeOpusSdp, Step::SetLocalDescription));
  ck("reoffer validate peer setremote order",
     before(Step::SetLocalDescription, Step::ReofferToSignalingCap) &&
     before(Step::ValidateAnswer,
            Step::VerifySamePeerStillConnected) &&
     before(Step::VerifySamePeerStillConnected,
            Step::SetRemoteDescription));
  ck("grace after answer",
     before(Step::SetRemoteDescription, Step::StartGraceTimer) &&
     before(Step::RestartTrickleFlush, Step::StartGraceTimer));
  /* D6 eligibility / offer / reoffer / answer */
  { Preconditions ok{SessionState::Connected, true, "sess",
                     "https://example.invalid/cap"};
    Failure f = Failure::None;
    ck("eligible", eligibility(ok, &f) == Eligibility::Eligible);
    Preconditions p = ok; p.viewerSession = "  ";
    ck("missing session escalates",
       eligibility(p, &f) == Eligibility::Escalate &&
       f == Failure::MissingViewerSession &&
       std::string(failureMessage(f)) == kErrMissingSession);
    p = ok; p.signalingCapUrl = "";
    ck("missing cap escalates",
       eligibility(p, &f) == Eligibility::Escalate &&
       f == Failure::MissingSignalingCap &&
       std::string(failureMessage(f)) == kErrMissingCap);
    p = ok; p.remoteDescriptionSet = false;
    ck("remote desc not set",
       eligibility(p, &f) == Eligibility::RemoteDescriptionNotSet);
    p = ok; p.state = SessionState::Failed;
    ck("not connected", eligibility(p, &f) ==
                            Eligibility::NotConnected); }
  ck("offer constraints restart",
     offerConstraints(true).offerToReceiveAudio &&
     !offerConstraints(true).offerToReceiveVideo &&
     offerConstraints(true).iceRestart &&
     !offerConstraints(false).iceRestart);
  ck("renegotiation needed no offer",
     !onRenegotiationNeededMakesOffer());
  { auto r = reofferFields(" sess ", "v=0");
    ck("reoffer fields exact", r.valid && r.viewerSession == "sess" &&
                               r.voiceServerType == "webrtc" &&
                               r.jsepType == "offer" &&
                               r.jsepSdp == "v=0");
    ck("reoffer blank session invalid",
       !reofferFields("", "v=0").valid);
    ck("reoffer blank sdp invalid",
       !reofferFields("s", " ").valid); }
  ck("answer ok", validateAnswer("answer", "v=0") == Failure::None &&
                      validateAnswer("", "v=0") == Failure::None);
  ck("answer blank rejected",
     validateAnswer("answer", " ") == Failure::AnswerRejectedOrBlank &&
     std::string(failureMessage(Failure::AnswerRejectedOrBlank)) ==
         kErrAnswerRejected);
  ck("answer wrong type",
     validateAnswer("offer", "v=0") == Failure::AnswerWrongType);
  /* D7 trickle + escalation */
  ck("timeout fallback", effectiveGatheringTimeoutMs(0) == 15000 &&
                             effectiveGatheringTimeoutMs(-5) == 15000 &&
                             effectiveGatheringTimeoutMs(2000) == 2000);
  ck("trickle complete wins",
     trickleOutcome(true, 99000, 15000) ==
         TrickleOutcome::GatheringComplete);
  ck("trickle keep polling",
     trickleOutcome(false, 14999, 15000) ==
         TrickleOutcome::KeepPolling);
  ck("trickle timed out",
     trickleOutcome(false, 15000, 15000) ==
         TrickleOutcome::GatheringTimedOut &&
     trickleOutcome(false, 15000, 0) ==
         TrickleOutcome::GatheringTimedOut);
  ck("sentinel only on complete",
     sendCompletionSentinel(TrickleOutcome::GatheringComplete) &&
     !sendCompletionSentinel(TrickleOutcome::GatheringTimedOut) &&
     !sendCompletionSentinel(TrickleOutcome::KeepPolling));
  ck("escalation reprovision",
     escalation(Failure::GraceExpired, false) ==
         Escalation::ReprovisionPreserving);
  ck("escalation cancellation propagates",
     escalation(Failure::AnswerRejectedOrBlank, true) ==
         Escalation::PropagateCancellation);
  ck("escalation none", escalation(Failure::None, false) ==
                            Escalation::None);
  /* D8 shell */
  { auto idle = shellSurface(SessionState::Connected, false, true);
    auto busy = shellSurface(SessionState::Connected, true, true);
    auto other = shellSurface(SessionState::Connected, true, false);
    auto off = shellSurface(SessionState::Idle, false, true);
    ck("shell idle", idle.menuItemTitle == "Reconnect Voice" &&
                         idle.menuItemEnabled &&
                         idle.statusText == "Voice connected" &&
                         !idle.announceOncePerEpisode);
    ck("shell busy disabled + announce",
       !busy.menuItemEnabled &&
       busy.statusText == "Voice reconnecting…" &&
       busy.announceOncePerEpisode);
    ck("shell non-owner no announce", !other.announceOncePerEpisode);
    ck("shell off", !off.menuItemEnabled &&
                        off.statusText == "Voice off"); }
  /* ABI */
  { int64_t v = 0; const char* s = nullptr; int32_t d = 0;
    ck("abi constant", lp_c546_ice_constant(0, &v) == LP_OK &&
                           v == 371);
    ck("abi constant grace", lp_c546_ice_constant(7, &v) == LP_OK &&
                                 v == 5000);
    ck("abi constant oob", lp_c546_ice_constant(99, &v) != LP_OK);
    ck("abi string", lp_c546_ice_string(1, &s) == LP_OK &&
                         std::string(s) == "ice_restart_harness");
    ck("abi decision same-grid", lp_c546_ice_decision(0, &d) == LP_OK &&
                                     d == 1);
    ck("abi decision blank", lp_c546_ice_decision(1, &d) == LP_OK &&
                                 d == 1);
    ck("abi plan", lp_c546_ice_plan(1,1,1,1,1,1,1,1,1,1,&d) == LP_OK &&
                       d == 1 &&
                   lp_c546_ice_plan(1,1,1,1,1,1,1,1,1,0,&d) == LP_OK &&
                       d == 0); }
  printf("%s ice_restart_harness fails=%d\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
