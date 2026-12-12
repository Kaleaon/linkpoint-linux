/* VoiceIncomingCall.h — mirror cycle 482 (Linux leg).
 *
 * Target selection: Android PR #199 "ci: centralize
 * Filament matc setup and align CI, publish, and hook
 * gates", merge 42733e40ce77c8e8287b1cd02b85dd3b50ef9d50
 * (the briefed Android head), head
 * 84ab5402789e5cb22c1ef69cd51f5ff7c8f9178b, 8 files
 * +787/-74, is TOOLING-ONLY (.github composite action,
 * ci/publish workflows, pre-commit hook, Gradle
 * verification metadata, check_pinned_actions.sh,
 * compile_materials.sh version checks; no app/core
 * semantics). Its material-freshness substance is
 * already mirrored on Linux by c466 (compile_materials
 * .sh desktop-Vulkan + freshness harness); Linux has no
 * .github workflows, Gradle, or Spotless to align.
 * Per brief, fall through to PR #217.
 *
 * Target: Android PR #217 "feat(voice): add microphone
 * FGS persistence and incoming call notifications",
 * merge 7cb87b7900366cfc500d4460e15c60d07f83038a, head
 * cba70c3d62aae5b8b71a0df12037d8b67bd7e570, base
 * c66e14bca8124766f32145eea7a31e1679e9507e, 14 files
 * +1312/-70, read exact via PAT gh.py GET
 * pulls/199+217 and pulls/217/files (GH_LIMIT=1000000,
 * uppercase). Files: AndroidManifest +4, MainActivity
 * +6, ViewerHost +85/-10, ViewerService +216/-4,
 * VoiceUi +2/-16, VoiceCallActionReceiver +27 (new),
 * VoiceCallNotifications +211 (new), strings +14,
 * VoiceForegroundServiceAndCallNotificationTest +219
 * (6 tests), ViewerSession +110/-26, Messages +1,
 * VoiceController +127/-4, VoiceTypes +65/-10,
 * IncomingVoiceCallTest +225 (5 tests).
 *
 * Android semantics (exact):
 * - IncomingVoiceCall(callId, sessionId, callerId?,
 *   callerName="", sessionName="", channelUri="",
 *   channelCredentials="", isGroupCall=false,
 *   receivedAtMs=wall now). Compat constructor:
 *   callId=sessionId string, sessionName=label,
 *   channelUri/Credentials from VoiceChannelInfo.
 *   label: group+sessionName -> sessionName; else
 *   sessionName; else callerName (not blank, not the
 *   em-dash placeholder); else "Voice Call".
 *   channelInfo present iff uri AND credentials both
 *   non-blank. VoiceEvent gains IncomingCallTimedOut
 *   and IncomingCallRejected, each carrying the call.
 *   ImDialog.SESSION_INVITE=16 added (unused in PR).
 * - VoiceController owns incomingCall + activeCallLabel
 *   StateFlows. onIncomingCallInvite replaces any
 *   ringing call, cancels its timeout, arms a new
 *   45000 ms ring timeout (DEFAULT_INCOMING_CALL_
 *   TIMEOUT_MS; <=0 disables). On expiry, only if the
 *   ringing callId still matches: clear + emit
 *   IncomingCallTimedOut. acceptIncomingCall(callId?,
 *   resolveCredentials?): no ringing / id mismatch ->
 *   false; clears ringing + cancels timeout FIRST;
 *   inline channelUri non-blank -> join with its
 *   credentials (possibly empty); else resolver must
 *   return a pair with non-blank uri, else false with
 *   the call already gone. Join label: group+
 *   sessionName, else callerName, else sessionName,
 *   else "Voice Call" (note: caller before session
 *   here, unlike label). rejectIncomingCall: same
 *   guard/clear, emit IncomingCallRejected, invoke
 *   onReject, true. clearIncomingCall: silent clear
 *   (teardown/logout; disconnect test pins it).
 * - join() sets activeCallLabel: explicit non-blank
 *   label, else Local -> "Spatial Voice", Multiagent
 *   -> "Voice Call". joinLocal pins "Spatial Voice".
 *   Label cleared on leave only when clearSpatialIntent.
 * - ViewerSession: incomingVoiceCall delegates to
 *   voice.incomingCall. ChatterBoxInvitation invite
 *   detection: voiceChannelInfo parsed from
 *   voice_channel_info; credentials searched in
 *   voice_credentials, voice_info,
 *   session_info.voice_credentials,
 *   session_info.voice_info (first present map), then
 *   top-level channel_uri/channel_credentials;
 *   channelUri trimmed, credentials not. voiceFlagged
 *   = voiceChannelInfo OR session_info.voice_enabled
 *   OR voice_enabled OR voice_call OR channelUri
 *   non-empty. Rings iff flagged AND sender != self
 *   AND sender not VOICE_CHAT-muted (Linden senders
 *   exempt) AND group not VOICE_CHAT-muted.
 *   isGroupCall = known group OR from_group;
 *   sessionName = session name, else group name, else
 *   sender name; callId = session UUID string.
 * - acceptIncomingVoiceCall(callId?): guard id; if
 *   inline uri and ChatSessionRequest advertised, post
 *   "accept invitation" async (notify); resolver posts
 *   "accept invitation" and extracts voice_channel_
 *   info, else voice_credentials/voice_info/top-level
 *   uri+credentials (uri trimmed, must be non-empty).
 *   On success set active label + ActiveVoiceCall.
 *   rejectIncomingVoiceCall: reject + post "decline
 *   invitation" if cap advertised. Legacy
 *   acceptVoiceCall/declineVoiceCall kept, rewired to
 *   the controller; legacy accept now requires a
 *   resolved channel (returns false without one).
 * - Microphone FGS: ViewerService promotes to
 *   FOREGROUND_SERVICE_TYPE_MICROPHONE only while
 *   voice connecting/connected AND RECORD_AUDIO
 *   granted (API R+ flag guard); listen-only stays
 *   dataSync. SecurityException on promotion strips
 *   the mic flag and retries once with the remainder;
 *   rethrows if no mic flag was requested. Demotes
 *   when voice ends. ViewerHost combine-syncs
 *   (voice state, mic muted, active label, parcel
 *   audio, audio settings) into the service while
 *   CONNECTED/RECONNECTING.
 * - Notifications: channels voice_incoming_call
 *   (IMPORTANCE_HIGH, vibration, public lockscreen)
 *   and voice_active_call (IMPORTANCE_LOW, silent,
 *   public). Incoming id 4101, category call, ongoing,
 *   not auto-cancel, tap opens Voice UI (WORLD ->
 *   VOICE_MIXER), Accept/Reject actions carrying
 *   callId; title = group session / caller / session /
 *   "Incoming voice call"; subtitle group variant
 *   with caller. Posted/dismissed by collecting
 *   incomingCall (null dismisses; logout dismisses).
 *   Active-call notification on the active channel:
 *   title = label or "Voice call active", text =
 *   Connecting.../Connected, plus Listen-only (no mic
 *   permission) or Muted, plus now-playing/music;
 *   Mute/Unmute + Hang Up actions, tap opens Voice
 *   UI, ongoing, only-alert-once. Action receiver is
 *   non-exported; dispatcher dismisses the ringing
 *   notification before Accept/Reject, routes Mute/
 *   Hang Up, unknown action -> false. Request codes
 *   4100 open, 4102 accept, 4103 reject, 4104 mute,
 *   4105 hang up. 14 new strings (2 channels, 4
 *   actions, 2 incoming titles, active title,
 *   connecting/connected/muted/listen-only).
 * - VoiceUi incoming card Accept (mic-permission
 *   gated) / Decline now route through ViewerHost
 *   accept/rejectIncomingVoiceCall(callId).
 *
 * Credits (not duplicated): c419 WebRTC voice parity,
 * c426 background session/tray/inhibitor, c434
 * notification center, c456 RLVa, c481 monotonic/
 * AgentPause lifecycle. PR #292 still queued.
 *
 * Linux translation (never Android FGS): Qt-free
 * value/state logic here. No foreground service: the
 * desktop process persists across minimise/tray
 * (c426); microphone capture is a PipeWire stream
 * (portal-granted where the compositor requires it)
 * that keeps running while every window is hidden,
 * with a StatusNotifier/tray + freedesktop
 * notification presence. Permission denial or a
 * PipeWire/portal error strips capture and retries
 * listen-only (the SecurityException fallback,
 * translated), surfaced in UI, never silent.
 * Notifications via org.freedesktop.Notifications:
 * stable replaces_id per call, urgency critical for
 * ringing (timeout = remaining ring), low+resident
 * for active, actions accept/reject/mute/hangup/
 * default-open-voice; daemons without actions fall
 * back to the in-app QDockWidget incoming card +
 * AT-SPI announcement. Multi-window: accept raises
 * the voice dock in the most recent window. Ring
 * deadline on CLOCK_BOOTTIME (c481), single precise
 * timer, suspend counts toward the 45 s.
 *
 * Defects not copied (D-C482-6): accept clearing the
 * ringing call before credential resolution (failure
 * loses the call silently — Linux keeps it ringing
 * until join commits or resolution fails with the
 * remaining ring intact); inline uri with empty
 * credentials joining anyway (Linux requires both,
 * else resolves); notification dispatcher dismissing
 * before callId validation (stale action kills a
 * newer call's notification — Linux validates first);
 * replaced invite vanishing without event/decline
 * (Linux returns the displaced call to decline);
 * label/title/accept-label precedence disagreeing
 * (one canonical precedence); Mute action offered
 * listen-only; caller identity public on lockscreen
 * unconditionally (Linux privacy-gated); broad
 * voiceFlagged ringing with SESSION_INVITE unused
 * (Linux pins the signal set and requires the invite
 * context the shell supplies); wall-clock
 * receivedAtMs (BOOTTIME); timeout <=0 ringing
 * forever (clamped to the default).
 */
#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::voicecall {

inline constexpr int kFiles = 14;
inline constexpr int kAdditions = 1312;
inline constexpr int kDeletions = 70;
inline constexpr const char* kMergeSha =
    "7cb87b7900366cfc500d4460e15c60d07f83038a";
inline constexpr const char* kHeadSha =
    "cba70c3d62aae5b8b71a0df12037d8b67bd7e570";
inline constexpr const char* kPr199MergeSha =
    "42733e40ce77c8e8287b1cd02b85dd3b50ef9d50";
inline constexpr int64_t kRingTimeoutMs = 45000;
inline constexpr int kSessionInviteDialog = 16;
inline constexpr int kIncomingNotificationId = 4101;
inline constexpr int kReqOpenVoiceUi = 4100;
inline constexpr int kReqAccept = 4102;
inline constexpr int kReqReject = 4103;
inline constexpr int kReqToggleMute = 4104;
inline constexpr int kReqHangUp = 4105;
inline constexpr int kNewStrings = 14;
inline constexpr int kCoreTests = 5;
inline constexpr int kAppTests = 6;
inline constexpr const char* kChannelIncoming =
    "voice_incoming_call";
inline constexpr const char* kChannelActive =
    "voice_active_call";
inline constexpr const char* kSpatialLabel =
    "Spatial Voice";
inline constexpr const char* kVoiceCallLabel =
    "Voice Call";

inline bool planOk(int a, int b, int c, int d, int e,
                   int f, int g, int h) {
  return a && b && c && d && e && f && g && h;
}

inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n";
  size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}
inline bool blank(const std::string& s) {
  return trim(s).empty();
}
/* Caller names: blank or the em-dash placeholder
 * (UTF-8 E2 80 94) count as absent. */
inline bool callerAbsent(const std::string& s) {
  std::string t = trim(s);
  return t.empty() || t == "\xE2\x80\x94";
}

struct IncomingCall {
  std::string callId;
  std::string sessionId;
  std::string callerId;
  std::string callerName;
  std::string sessionName;
  std::string channelUri;
  std::string channelCredentials;
  bool isGroupCall = false;
  int64_t receivedAtMs = 0; /* CLOCK_BOOTTIME, D-C482-6 */
};

/* D-C482-1: one canonical label precedence for card,
 * notification title, and joined-call label (Android
 * had three). Group: session first. Direct: caller
 * first. Then the other, then "Voice Call". */
inline std::string callLabel(const IncomingCall& c) {
  if (c.isGroupCall && !blank(c.sessionName))
    return trim(c.sessionName);
  if (!callerAbsent(c.callerName))
    return trim(c.callerName);
  if (!blank(c.sessionName)) return trim(c.sessionName);
  return kVoiceCallLabel;
}
inline std::string incomingSubtitle(const IncomingCall& c) {
  if (!c.isGroupCall) return "Incoming voice call";
  if (!callerAbsent(c.callerName))
    return std::string("Incoming group voice call \xC2\xB7 ") +
           trim(c.callerName);
  return "Incoming group voice call";
}
inline bool hasInlineChannel(const IncomingCall& c) {
  return !blank(c.channelUri) &&
         !blank(c.channelCredentials);
}

/* D-C482-2: invite detection + credential extraction.
 * Signal set pinned exactly; shell supplies invite
 * context (ChatterBoxInvitation / SESSION_INVITE). */
struct InviteSignals {
  bool inviteContext = false;
  bool hasVoiceChannelInfo = false;
  bool sessionVoiceEnabled = false;
  bool bodyVoiceEnabled = false;
  bool bodyVoiceCall = false;
  std::string channelUri;
  bool senderIsSelf = false;
  bool senderIsLinden = false;
  bool senderVoiceMuted = false;
  bool groupVoiceMuted = false;
};
inline bool voiceFlagged(const InviteSignals& s) {
  return s.hasVoiceChannelInfo || s.sessionVoiceEnabled ||
         s.bodyVoiceEnabled || s.bodyVoiceCall ||
         !blank(s.channelUri);
}
inline bool shouldRing(const InviteSignals& s) {
  if (!s.inviteContext || !voiceFlagged(s)) return false;
  if (s.senderIsSelf) return false;
  if (!s.senderIsLinden && s.senderVoiceMuted)
    return false;
  if (s.groupVoiceMuted) return false;
  return true;
}
/* Credential sources in Android precedence order;
 * empty string = absent. First present map wins for
 * the pair, top-level fields fill gaps, uri trimmed. */
struct CredSources {
  std::string infoUri, infoCred;
  std::string bodyCredsUri, bodyCredsCred;
  std::string bodyInfoUri, bodyInfoCred;
  std::string sessionCredsUri, sessionCredsCred;
  std::string sessionInfoUri, sessionInfoCred;
  std::string topUri, topCred;
};
inline std::pair<std::string, std::string>
resolveCredentials(const CredSources& s) {
  if (!blank(s.infoUri) || !blank(s.infoCred))
    return {trim(s.infoUri), s.infoCred};
  const std::pair<std::string, std::string> maps[] = {
      {s.bodyCredsUri, s.bodyCredsCred},
      {s.bodyInfoUri, s.bodyInfoCred},
      {s.sessionCredsUri, s.sessionCredsCred},
      {s.sessionInfoUri, s.sessionInfoCred}};
  for (auto& m : maps) {
    if (!blank(m.first) || !blank(m.second)) {
      std::string uri =
          blank(m.first) ? trim(s.topUri) : trim(m.first);
      std::string cred =
          blank(m.second) ? s.topCred : m.second;
      return {uri, cred};
    }
  }
  return {trim(s.topUri), s.topCred};
}

/* D-C482-3: ring state machine. Accept is two-phase
 * (begin/commit/fail) so a credential failure never
 * loses the call; displaced invites are returned. */
enum class RingEvent : int {
  None = 0, Ringing = 1, TimedOut = 2, Rejected = 3,
  Accepted = 4, Cleared = 5, Displaced = 6,
  AcceptFailed = 7
};
struct RingState {
  std::optional<IncomingCall> current;
  int64_t deadlineMs = 0;
  int64_t timeoutMs = kRingTimeoutMs;
  bool acceptInFlight = false;
};
inline int64_t effectiveTimeoutMs(int64_t configured) {
  return configured > 0 ? configured : kRingTimeoutMs;
}
/* Returns the displaced call, if any, for the shell
 * to decline; the new call rings from now. */
inline std::optional<IncomingCall> onInvite(
    RingState& st, const IncomingCall& call, int64_t now) {
  auto displaced = st.current;
  st.current = call;
  st.acceptInFlight = false;
  st.deadlineMs = now + effectiveTimeoutMs(st.timeoutMs);
  return displaced;
}
inline RingEvent tick(RingState& st, int64_t now) {
  if (!st.current || st.acceptInFlight) return RingEvent::None;
  if (now < st.deadlineMs) return RingEvent::None;
  st.current.reset();
  return RingEvent::TimedOut;
}
inline int64_t ringRemainingMs(const RingState& st,
                               int64_t now) {
  if (!st.current) return 0;
  int64_t r = st.deadlineMs - now;
  return r > 0 ? r : 0;
}
enum class AcceptStep : int {
  Refused = 0, JoinInline = 1, ResolveFirst = 2
};
inline AcceptStep beginAccept(RingState& st,
                              const std::string& callId) {
  if (!st.current) return AcceptStep::Refused;
  if (!callId.empty() && st.current->callId != callId)
    return AcceptStep::Refused;
  st.acceptInFlight = true;
  return hasInlineChannel(*st.current)
             ? AcceptStep::JoinInline
             : AcceptStep::ResolveFirst;
}
/* Commit only with a complete channel; on failure the
 * call keeps ringing with its deadline intact. */
inline RingEvent commitAccept(RingState& st,
                              const std::string& uri,
                              const std::string& cred) {
  if (!st.current || !st.acceptInFlight)
    return RingEvent::None;
  if (blank(uri) || blank(cred)) {
    st.acceptInFlight = false;
    return RingEvent::AcceptFailed;
  }
  st.current.reset();
  st.acceptInFlight = false;
  return RingEvent::Accepted;
}
inline RingEvent reject(RingState& st,
                        const std::string& callId) {
  if (!st.current) return RingEvent::None;
  if (!callId.empty() && st.current->callId != callId)
    return RingEvent::None;
  st.current.reset();
  st.acceptInFlight = false;
  return RingEvent::Rejected;
}
inline RingEvent clearRinging(RingState& st) {
  if (!st.current) return RingEvent::None;
  st.current.reset();
  st.acceptInFlight = false;
  return RingEvent::Cleared;
}

/* ChatSessionRequest posting plan (accept/decline). */
enum class CapPost : int {
  None = 0, NotifyAccept = 1, ResolveAccept = 2,
  Decline = 3
};
inline CapPost acceptCapPost(bool hasInline, bool capKnown) {
  if (!capKnown) return CapPost::None;
  return hasInline ? CapPost::NotifyAccept
                   : CapPost::ResolveAccept;
}
inline CapPost rejectCapPost(bool capKnown) {
  return capKnown ? CapPost::Decline : CapPost::None;
}

/* D-C482-4: active-call label + content. */
enum class ChannelKind : int { Local = 0, Multiagent = 1 };
inline std::string activeLabel(ChannelKind kind,
                               const std::string& explicitLabel) {
  if (!blank(explicitLabel)) return trim(explicitLabel);
  return kind == ChannelKind::Local ? kSpatialLabel
                                    : kVoiceCallLabel;
}
inline std::string activeContentText(bool connecting,
                                     bool hasMic,
                                     bool muted,
                                     const std::string& nowPlaying,
                                     bool mediaActive) {
  std::string out = connecting ? "Connecting\xE2\x80\xA6"
                               : "Connected";
  if (!hasMic) out += " \xC2\xB7 Listen-only";
  else if (muted) out += " \xC2\xB7 Muted";
  if (mediaActive)
    out += " \xC2\xB7 " +
           (blank(nowPlaying) ? std::string("Music playing")
                              : trim(nowPlaying));
  return out;
}

/* D-C482-5: microphone capture persistence (desktop
 * translation of mic FGS) + notification/action plan. */
enum class VoicePhase : int {
  Idle = 0, Connecting = 1, Connected = 2
};
enum class CaptureMode : int {
  Off = 0, ListenOnly = 1, Capture = 2, CaptureMuted = 3
};
struct CaptureInputs {
  VoicePhase phase = VoicePhase::Idle;
  bool micGranted = false;   /* portal/PipeWire grant */
  bool captureError = false; /* promotion analogue failed */
  bool muted = false;
  bool anyWindowVisible = true;
  bool screenLocked = false;
};
inline CaptureMode captureMode(const CaptureInputs& in) {
  if (in.phase == VoicePhase::Idle) return CaptureMode::Off;
  if (!in.micGranted || in.captureError)
    return CaptureMode::ListenOnly;
  return in.muted ? CaptureMode::CaptureMuted
                  : CaptureMode::Capture;
}
/* Capture persists hidden/tray/locked while the call
 * lives; only hang-up/logout/teardown stops it. */
inline bool capturePersistsHidden(const CaptureInputs& in) {
  CaptureMode m = captureMode(in);
  return m == CaptureMode::Capture ||
         m == CaptureMode::CaptureMuted;
}
inline bool showMuteAction(const CaptureInputs& in) {
  return capturePersistsHidden(in);
}
inline bool showHangUpAction(const CaptureInputs& in) {
  return in.phase != VoicePhase::Idle;
}

enum class NotifyUrgency : int { Low = 0, Normal = 1, Critical = 2 };
struct NotifyPlan {
  NotifyUrgency urgency = NotifyUrgency::Low;
  int64_t timeoutMs = -1; /* -1 = daemon default */
  bool resident = false;
  bool actionsSupported = true;
  bool showCallerIdentity = true;
  bool fallbackToCard = false;
};
inline NotifyPlan incomingNotifyPlan(int64_t remainingMs,
                                     bool daemonActions,
                                     bool privacyHideCaller,
                                     bool screenLocked) {
  NotifyPlan p;
  p.urgency = NotifyUrgency::Critical;
  p.timeoutMs = remainingMs > 0 ? remainingMs
                                : kRingTimeoutMs;
  p.resident = true;
  p.actionsSupported = daemonActions;
  p.fallbackToCard = !daemonActions;
  p.showCallerIdentity = !(privacyHideCaller && screenLocked);
  return p;
}
inline NotifyPlan activeNotifyPlan(bool daemonActions) {
  NotifyPlan p;
  p.urgency = NotifyUrgency::Low;
  p.timeoutMs = 0; /* never expires while call lives */
  p.resident = true;
  p.actionsSupported = daemonActions;
  p.fallbackToCard = !daemonActions;
  return p;
}
/* Action dispatch: validate callId BEFORE dismissing
 * anything (D-C482-6). Mute/hang-up carry no callId. */
enum class CallAction : int {
  Unknown = 0, Accept = 1, Reject = 2, ToggleMute = 3,
  HangUp = 4, OpenVoiceUi = 5
};
inline CallAction dispatchAction(
    const std::string& action, const std::string& callId,
    const std::string& ringingCallId) {
  if (action == "accept")
    return (!ringingCallId.empty() &&
            (callId.empty() || callId == ringingCallId))
               ? CallAction::Accept
               : CallAction::Unknown;
  if (action == "reject")
    return (!ringingCallId.empty() &&
            (callId.empty() || callId == ringingCallId))
               ? CallAction::Reject
               : CallAction::Unknown;
  if (action == "toggle-mute") return CallAction::ToggleMute;
  if (action == "hang-up") return CallAction::HangUp;
  if (action == "default") return CallAction::OpenVoiceUi;
  return CallAction::Unknown;
}

}  // namespace linkpoint::voicecall
