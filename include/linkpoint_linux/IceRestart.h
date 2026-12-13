/* IceRestart.h — mirror cycle 546 (Linux leg).
 * Target: Android PR #371 "Fix WebRTC voice ICE restart
 * renegotiation and grid-aware reconnect", merge
 * 28352ca33f9d7920df752dbf8eb8920a63d156ed, head
 * 5d5a773b7350e5f1ff6b767bcac6b76aa3eaeafb, base
 * bfc2a50d3709cd1995047a3cbf16829ca5e51e1e, 1 commit, 10 files
 * +745/-69, read exact via PAT gh.py pulls/371+files
 * (GH_LIMIT=100000/10000000, uppercase). macOS e617dd9b c545
 * used as behaviour reference only; no Swift copied.
 *
 * Android semantics (exact): VoicePeerConnection.createOffer
 * gains iceRestart=false default; the Android engine adds
 * mandatory OfferToReceiveAudio=true, OfferToReceiveVideo=false
 * and, only when requested, IceRestart=true (fresh
 * ice-ufrag/ice-pwd), onRenegotiationNeeded staying a no-op so
 * no duplicate unsolicited offer is made. VoiceSignaling.reoffer
 * POSTs {viewer_session, voice_server_type="webrtc",
 * jsep={type:"offer",sdp}} to the VoiceSignalingRequest cap and
 * returns jsep.sdp when non-blank, else null.
 * VoiceChannelSession serializes onNetworkHandover /
 * onIceConnectionDisconnected (CONNECTED only) through a
 * renegotiation mutex + pending flag, then: grace timer,
 * cancel trickle flush, restartIce best-effort, createOffer
 * (iceRestart=true), Opus-munge, clear pending candidates,
 * gathering incomplete, setLocalDescription, reoffer, blank
 * answer -> handleIceFailure("ICE restart re-offer rejected by
 * server"), same-peer/still-CONNECTED check, setRemote, restart
 * trickle flush, restart grace timer. Missing viewer session /
 * cap escalate with exact strings; CancellationException is
 * rethrown, other exceptions escalate to re-provision
 * preserving mic mute, PTT, listen-only and per-peer volumes.
 * Trickle flush polls every 150 ms, bounded by
 * iceGatheringTimeoutMs default 15000 (grace 5000).
 * VoiceController.resetForGridSwitch only calls
 * onDisconnected(preserveIntent=false) when the previous
 * non-blank grid key differs (trim+lowercase) from the next;
 * ViewerSession clears pending outgoing + channel label +
 * multiagent call on cross-grid switch and on logout (even
 * already-disconnected), teardown(preserveVoiceIntent=true)
 * (EventQueue GONE_404 exhaustion) retains label + multiagent
 * call while pending outgoing is always cleared, and
 * onDisconnected(preserveIntent=false) clears the active call
 * label.
 *
 * Credits: c526 VoiceMirrorLifecycle, c537 VoiceDetachSession
 * (preserveIntent), c507 DisconnectOrdering (auto-reconnect),
 * c424 network handover, c482 incoming-call policy. Not
 * duplicated: no prior Linux ICE-restart/grid-aware contract.
 * Linux translation: Qt-free value structs; Qt6 shell wires
 * QNetworkInformation reachability + systemd-logind/UPower
 * resume (no mobile handover, no foreground service), one
 * session owned by the main window, Voice menu "Reconnect
 * Voice" present-but-disabled in flight, status-bar text, one
 * AT-SPI announcement per episode. Contract only: Qt6, base
 * linux .so and live voice are U-66 pending, labelled.
 */
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace linkpoint::icerestart {

inline constexpr int32_t kPrNumber = 371;
inline constexpr int32_t kPrFiles = 10;
inline constexpr int32_t kPrAdd = 745;
inline constexpr int32_t kPrDel = 69;
inline constexpr int32_t kPrCommits = 1;
inline constexpr int32_t kDefectCount = 8;
inline constexpr const char* kMergeSha =
    "28352ca33f9d7920df752dbf8eb8920a63d156ed";
inline constexpr const char* kHeadSha =
    "5d5a773b7350e5f1ff6b767bcac6b76aa3eaeafb";
inline constexpr const char* kBaseSha =
    "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e";

/* D-C546-1 exact constants. preservedIntentWindowMs is a Linux
 * hardening bound (Android preserves without a window). */
inline constexpr int64_t kTrickleFlushIntervalMs = 150;
inline constexpr int64_t kIceDisconnectGraceMs = 5000;
inline constexpr int64_t kIceGatheringTimeoutMs = 15000;
inline constexpr int64_t kPreservedIntentWindowMs = 10 * 60 * 1000;
inline constexpr const char* kVoiceServerType = "webrtc";
inline constexpr const char* kSignalingCap = "VoiceSignalingRequest";
inline constexpr const char* kErrMissingSession =
    "ICE restart failed: missing viewer session";
inline constexpr const char* kErrMissingCap =
    "ICE restart failed: VoiceSignalingRequest cap unavailable";
inline constexpr const char* kErrAnswerRejected =
    "ICE restart re-offer rejected by server";

inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}
inline std::string normalizeGridKey(const std::string& s) {
  std::string t = trim(s);
  for (char& c : t)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return t;
}

/* D-C546-2 grid transition. Blank target is rejected and the
 * previous key retained (Android would clear intent). */
enum class GridTransition { InitialAdopt, SameGridPreserve,
                            CrossGridReset, RejectedBlankTarget };
struct GridOutcome { GridTransition kind; std::string previous;
                     std::string next; bool clearIntent; };
inline GridOutcome gridTransition(const std::string& prevRaw,
                                  const std::string& nextRaw) {
  std::string prev = normalizeGridKey(prevRaw);
  std::string next = normalizeGridKey(nextRaw);
  if (next.empty())
    return {GridTransition::RejectedBlankTarget, prev, prev, false};
  if (prev.empty())
    return {GridTransition::InitialAdopt, prev, next, false};
  if (prev == next)
    return {GridTransition::SameGridPreserve, prev, next, false};
  return {GridTransition::CrossGridReset, prev, next, true};
}

/* D-C546-3 intent outcome per teardown kind. Pending outgoing
 * is cleared in every case (exact Android ordering). */
enum class TeardownKind { EventQueueGoneExhausted, SameGridReconnect,
                          ExplicitLogout, ManualLeaveVoice,
                          CrossGridSwitch };
struct IntentOutcome { bool preserveRejoinIntent;
                       bool preserveChannelLabel;
                       bool preserveMultiagentCall;
                       bool clearPendingOutgoing; };
inline IntentOutcome intentOutcome(TeardownKind k) {
  bool keep = k == TeardownKind::EventQueueGoneExhausted ||
              k == TeardownKind::SameGridReconnect;
  return {keep, keep, keep, true};
}
inline bool preservedIntentUsable(int64_t preservedAtMs, int64_t nowMs,
                                  const std::string& preservedGrid,
                                  const std::string& reconnectGrid) {
  if (nowMs < preservedAtMs) return false;
  if (nowMs - preservedAtMs > kPreservedIntentWindowMs) return false;
  std::string a = normalizeGridKey(preservedGrid);
  std::string b = normalizeGridKey(reconnectGrid);
  return !a.empty() && a == b;
}

/* D-C546-4 serialized, coalescing scheduler. A request during
 * an attempt coalesces into exactly one follow-up, run only if
 * ICE is still down; it never queues a duplicate attempt. */
enum class SessionState { Idle, Connecting, Connected, Failed, Closed };
enum class Trigger { NetworkPathChanged, SystemResumed,
                     IceDisconnected, MenuReconnectVoice };
enum class ScheduleDecision { StartAttempt, CoalescedIntoInFlight,
                              IgnoredNotConnected,
                              IgnoredNotSessionOwner };
struct Scheduler {
  int64_t nextEpoch = 1;
  int64_t inFlightEpoch = 0;   /* 0 = none */
  bool followUpWanted = false;
  ScheduleDecision request(SessionState state, bool isSessionOwner,
                           int64_t* epochOut) {
    if (epochOut) *epochOut = 0;
    if (state != SessionState::Connected)
      return ScheduleDecision::IgnoredNotConnected;
    if (!isSessionOwner)
      return ScheduleDecision::IgnoredNotSessionOwner;
    if (inFlightEpoch != 0) {
      followUpWanted = true;
      if (epochOut) *epochOut = inFlightEpoch;
      return ScheduleDecision::CoalescedIntoInFlight;
    }
    inFlightEpoch = nextEpoch++;
    if (epochOut) *epochOut = inFlightEpoch;
    return ScheduleDecision::StartAttempt;
  }
  bool isCurrent(int64_t epoch, bool peerMatches) const {
    return epoch != 0 && epoch == inFlightEpoch && peerMatches;
  }
  /* Returns true + new epoch when one follow-up must start. */
  bool finish(int64_t epoch, bool iceReconnected, SessionState state,
              bool isSessionOwner, int64_t* epochOut) {
    if (epochOut) *epochOut = 0;
    if (epoch == 0 || epoch != inFlightEpoch) return false;
    inFlightEpoch = 0;
    bool want = followUpWanted && !iceReconnected;
    followUpWanted = false;
    if (!want) return false;
    return request(state, isSessionOwner, epochOut) ==
           ScheduleDecision::StartAttempt;
  }
};

/* D-C546-5 ordered restart sequence (14 steps). Stale pending
 * candidates clear BEFORE createOffer (Android clears after,
 * leaking pre-restart candidates into the new gathering). The
 * grace timer arms after the answer lands, so a slow reoffer
 * cannot be failed by its own grace timer. */
enum class Step { CancelTrickleFlush, ClearStalePendingCandidates,
                  RestartIceBestEffort, CreateOfferIceRestart,
                  MungeOpusSdp, MarkGatheringIncomplete,
                  SetLocalDescription, ReofferToSignalingCap,
                  ValidateAnswer, VerifySamePeerStillConnected,
                  SetRemoteDescription, RestartTrickleFlush,
                  StartGraceTimer, AnnounceReconnecting };
inline std::vector<Step> restartSequence() {
  return {Step::CancelTrickleFlush, Step::ClearStalePendingCandidates,
          Step::RestartIceBestEffort, Step::CreateOfferIceRestart,
          Step::MungeOpusSdp, Step::MarkGatheringIncomplete,
          Step::SetLocalDescription, Step::ReofferToSignalingCap,
          Step::ValidateAnswer, Step::VerifySamePeerStillConnected,
          Step::SetRemoteDescription, Step::RestartTrickleFlush,
          Step::StartGraceTimer, Step::AnnounceReconnecting};
}

/* D-C546-6 eligibility, offer constraints, reoffer fields and
 * answer validation (type checked; Android checks sdp only). */
enum class Failure { None, MissingViewerSession, MissingSignalingCap,
                     AnswerRejectedOrBlank, AnswerWrongType,
                     RenegotiationThrew, GraceExpired };
enum class Eligibility { Eligible, NotConnected,
                         RemoteDescriptionNotSet, Escalate };
struct Preconditions { SessionState state; bool remoteDescriptionSet;
                       std::string viewerSession;
                       std::string signalingCapUrl; };
inline Eligibility eligibility(const Preconditions& p, Failure* f) {
  if (f) *f = Failure::None;
  if (p.state != SessionState::Connected)
    return Eligibility::NotConnected;
  if (!p.remoteDescriptionSet)
    return Eligibility::RemoteDescriptionNotSet;
  if (trim(p.viewerSession).empty()) {
    if (f) *f = Failure::MissingViewerSession;
    return Eligibility::Escalate;
  }
  if (trim(p.signalingCapUrl).empty()) {
    if (f) *f = Failure::MissingSignalingCap;
    return Eligibility::Escalate;
  }
  return Eligibility::Eligible;
}
struct OfferConstraints { bool offerToReceiveAudio;
                          bool offerToReceiveVideo; bool iceRestart; };
inline OfferConstraints offerConstraints(bool iceRestart) {
  return {true, false, iceRestart};
}
inline bool onRenegotiationNeededMakesOffer() { return false; }
struct ReofferFields { bool valid; std::string viewerSession;
                       std::string voiceServerType;
                       std::string jsepType; std::string jsepSdp; };
inline ReofferFields reofferFields(const std::string& viewerSession,
                                   const std::string& mungedOfferSdp) {
  std::string sess = trim(viewerSession);
  if (sess.empty() || trim(mungedOfferSdp).empty())
    return {false, "", "", "", ""};
  return {true, sess, kVoiceServerType, "offer", mungedOfferSdp};
}
inline Failure validateAnswer(const std::string& type,
                              const std::string& sdp) {
  if (trim(sdp).empty()) return Failure::AnswerRejectedOrBlank;
  if (!type.empty() && type != "answer")
    return Failure::AnswerWrongType;
  return Failure::None;
}
inline const char* failureMessage(Failure f) {
  switch (f) {
    case Failure::MissingViewerSession: return kErrMissingSession;
    case Failure::MissingSignalingCap: return kErrMissingCap;
    case Failure::AnswerRejectedOrBlank:
    case Failure::AnswerWrongType: return kErrAnswerRejected;
    default: return "";
  }
}

/* D-C546-7 bounded trickle + escalation. A non-positive
 * requested timeout falls back to the 15000 bound (Android
 * leaves the loop unbounded) and a gathering timeout never
 * sends the completion sentinel. Cancellation propagates. */
inline int64_t effectiveGatheringTimeoutMs(int64_t requested) {
  return requested > 0 ? requested : kIceGatheringTimeoutMs;
}
enum class TrickleOutcome { KeepPolling, GatheringComplete,
                            GatheringTimedOut };
inline TrickleOutcome trickleOutcome(bool gatheringComplete,
                                     int64_t elapsedMs,
                                     int64_t requestedTimeoutMs) {
  if (gatheringComplete) return TrickleOutcome::GatheringComplete;
  if (elapsedMs >= effectiveGatheringTimeoutMs(requestedTimeoutMs))
    return TrickleOutcome::GatheringTimedOut;
  return TrickleOutcome::KeepPolling;
}
inline bool sendCompletionSentinel(TrickleOutcome o) {
  return o == TrickleOutcome::GatheringComplete;
}
struct PreservedUserState { bool microphoneMuted;
                            bool pushToTalkEnabled; bool listenOnly;
                            std::map<std::string, double> perPeerVolumes; };
enum class Escalation { None, ReprovisionPreserving,
                        PropagateCancellation };
inline Escalation escalation(Failure f, bool cancelled) {
  if (cancelled) return Escalation::PropagateCancellation;
  if (f == Failure::None) return Escalation::None;
  return Escalation::ReprovisionPreserving;
}

/* D-C546-8 Linux shell surface: Voice menu item present but
 * disabled in flight / when voice is off, status-bar text, one
 * AT-SPI announcement per episode from the owner window only. */
struct ShellSurface { std::string menuItemTitle; bool menuItemEnabled;
                      std::string statusText;
                      bool announceOncePerEpisode; };
inline ShellSurface shellSurface(SessionState state,
                                 bool restartInFlight,
                                 bool isOwnerWindow) {
  ShellSurface s{"Reconnect Voice", false, "Voice off", false};
  if (state == SessionState::Connected) {
    s.menuItemEnabled = !restartInFlight;
    s.statusText = restartInFlight ? "Voice reconnecting…"
                                   : "Voice connected";
    s.announceOncePerEpisode = restartInFlight && isOwnerWindow;
  } else if (state == SessionState::Connecting) {
    s.statusText = "Voice connecting…";
  } else if (state == SessionState::Failed) {
    s.statusText = "Voice failed";
  }
  return s;
}

/* Plan gate + defects not copied (8): duplicate restart queued
 * during an attempt; grace timer armed before the reoffer so
 * it can fail its own renegotiation; gathering timeout <= 0
 * unbounding trickle; false completion sentinel on timeout;
 * pending candidates cleared after createOffer; answer jsep
 * type / session / cap unvalidated; blank grid key wiping
 * intent (raw untrimmed key stored); unbounded preserved
 * intent with no grid/window check. */
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::icerestart
