/* voice_incoming_call_harness — cycle 482 (PR #217;
 * PR #199 tooling-only, fell through). */
#include "linkpoint_base.h"
#include "linkpoint_linux/VoiceIncomingCall.h"
#include <cstdio>
#include <string>
using namespace linkpoint::voicecall;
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
static IncomingCall call(const char* id, const char* caller,
                         const char* session, bool group) {
  IncomingCall c; c.callId = id; c.sessionId = id;
  c.callerName = caller; c.sessionName = session;
  c.isGroupCall = group; return c;
}
int main() {
  ck("plan", planOk(1,1,1,1,1,1,1,1), 1);
  ck("plan gap", planOk(1,1,1,1,1,1,1,0), 0);
  ck("files", kFiles, 14); ck("additions", kAdditions, 1312);
  ck("deletions", kDeletions, 70);
  cks("merge sha", kMergeSha,
      "7cb87b7900366cfc500d4460e15c60d07f83038a");
  cks("head sha", kHeadSha,
      "cba70c3d62aae5b8b71a0df12037d8b67bd7e570");
  cks("pr199 merge", kPr199MergeSha,
      "42733e40ce77c8e8287b1cd02b85dd3b50ef9d50");
  ck("ring timeout", (long long)kRingTimeoutMs, 45000);
  ck("session invite", kSessionInviteDialog, 16);
  ck("notif id", kIncomingNotificationId, 4101);
  ck("req open", kReqOpenVoiceUi, 4100);
  ck("req accept", kReqAccept, 4102);
  ck("req reject", kReqReject, 4103);
  ck("req mute", kReqToggleMute, 4104);
  ck("req hangup", kReqHangUp, 4105);
  ck("strings", kNewStrings, 14);
  ck("core tests", kCoreTests, 5);
  ck("app tests", kAppTests, 6);
  cks("channel incoming", kChannelIncoming, "voice_incoming_call");
  cks("channel active", kChannelActive, "voice_active_call");

  /* Labels: one canonical precedence. */
  cks("group label session",
      callLabel(call("1","Ada","Builders",true)), "Builders");
  cks("direct label caller",
      callLabel(call("1","Ada","Builders",false)), "Ada");
  cks("direct no caller session",
      callLabel(call("1","","Builders",false)), "Builders");
  cks("group no session caller",
      callLabel(call("1","Ada","",true)), "Ada");
  cks("empty label", callLabel(call("1","","",false)),
      "Voice Call");
  cks("dash caller absent",
      callLabel(call("1","\xE2\x80\x94","",false)), "Voice Call");
  cks("label trimmed",
      callLabel(call("1","  Ada  ","",false)), "Ada");
  cks("subtitle direct",
      incomingSubtitle(call("1","Ada","",false)),
      "Incoming voice call");
  cks("subtitle group caller",
      incomingSubtitle(call("1","Ada","Builders",true)),
      "Incoming group voice call \xC2\xB7 Ada");
  cks("subtitle group no caller",
      incomingSubtitle(call("1","","Builders",true)),
      "Incoming group voice call");

  /* Inline channel needs both halves. */
  { auto c = call("1","Ada","",false);
    ck("no inline", hasInlineChannel(c), 0);
    c.channelUri = "sip:x"; ck("uri only", hasInlineChannel(c), 0);
    c.channelCredentials = "cred";
    ck("both inline", hasInlineChannel(c), 1);
    c.channelCredentials = "  ";
    ck("blank cred", hasInlineChannel(c), 0); }

  /* Invite detection. */
  { InviteSignals s; s.inviteContext = true;
    ck("unflagged no ring", shouldRing(s), 0);
    s.hasVoiceChannelInfo = true;
    ck("flagged rings", shouldRing(s), 1);
    s.senderIsSelf = true; ck("self no ring", shouldRing(s), 0);
    s.senderIsSelf = false; s.senderVoiceMuted = true;
    ck("muted sender", shouldRing(s), 0);
    s.senderIsLinden = true; ck("linden exempt", shouldRing(s), 1);
    s.groupVoiceMuted = true; ck("group muted", shouldRing(s), 0);
    s.groupVoiceMuted = false; s.inviteContext = false;
    ck("no invite context", shouldRing(s), 0); }
  { InviteSignals s; s.inviteContext = true;
    s.sessionVoiceEnabled = true;
    ck("session voice_enabled", voiceFlagged(s), 1);
    s = InviteSignals{}; s.bodyVoiceEnabled = true;
    ck("body voice_enabled", voiceFlagged(s), 1);
    s = InviteSignals{}; s.bodyVoiceCall = true;
    ck("body voice_call", voiceFlagged(s), 1);
    s = InviteSignals{}; s.channelUri = " sip:x ";
    ck("uri flagged", voiceFlagged(s), 1);
    s.channelUri = "  "; ck("blank uri unflagged",
                             voiceFlagged(s), 0); }

  /* Credential precedence. */
  { CredSources s; s.topUri = " top "; s.topCred = "tc";
    auto r = resolveCredentials(s);
    cks("top uri trimmed", r.first, "top");
    cks("top cred", r.second, "tc");
    s.sessionInfoUri = "si"; s.sessionInfoCred = "sic";
    r = resolveCredentials(s);
    cks("session_info beats top", r.first, "si");
    s.sessionCredsUri = "sc"; s.sessionCredsCred = "scc";
    r = resolveCredentials(s);
    cks("session creds beats info", r.first, "sc");
    s.bodyInfoUri = "bi"; s.bodyInfoCred = "bic";
    r = resolveCredentials(s);
    cks("body info beats session", r.first, "bi");
    s.bodyCredsUri = "bc"; s.bodyCredsCred = "bcc";
    r = resolveCredentials(s);
    cks("body creds beats info", r.first, "bc");
    s.infoUri = " info "; s.infoCred = "ic";
    r = resolveCredentials(s);
    cks("voice_channel_info wins", r.first, "info");
    cks("info cred", r.second, "ic"); }
  { CredSources s; s.bodyCredsCred = "only-cred";
    s.topUri = "top";
    auto r = resolveCredentials(s);
    cks("map gap filled by top uri", r.first, "top");
    cks("map cred kept", r.second, "only-cred"); }

  /* Ring lifecycle. */
  { RingState st; auto c = call("a","Ada","",false);
    ck("invite no displaced", onInvite(st,c,1000).has_value(), 0);
    ck("ringing", st.current.has_value(), 1);
    ck("deadline", (long long)st.deadlineMs, 46000);
    ck("remaining", (long long)ringRemainingMs(st,11000), 35000);
    ck("tick early", (int)tick(st,45999), 0);
    ck("tick expiry", (int)tick(st,46000), 2);
    ck("expired cleared", st.current.has_value(), 0);
    ck("tick again none", (int)tick(st,47000), 0); }
  { RingState st; st.timeoutMs = 0;
    onInvite(st, call("a","Ada","",false), 0);
    ck("timeout clamped", (long long)st.deadlineMs, 45000); }
  { RingState st;
    onInvite(st, call("a","Ada","",false), 0);
    auto d = onInvite(st, call("b","Bo","",false), 5000);
    ck("displaced returned", d.has_value(), 1);
    cks("displaced id", d->callId, "a");
    cks("new ringing", st.current->callId, "b");
    ck("new deadline", (long long)st.deadlineMs, 50000); }
  { RingState st;
    onInvite(st, call("a","Ada","",false), 0);
    ck("reject wrong id", (int)reject(st,"zzz"), 0);
    ck("still ringing", st.current.has_value(), 1);
    ck("reject right id", (int)reject(st,"a"), 3);
    ck("reject again none", (int)reject(st,"a"), 0); }
  { RingState st;
    ck("clear empty", (int)clearRinging(st), 0);
    onInvite(st, call("a","Ada","",false), 0);
    ck("clear ringing", (int)clearRinging(st), 5); }

  /* Two-phase accept: failure keeps the call. */
  { RingState st; auto c = call("a","Ada","",false);
    onInvite(st,c,0);
    ck("accept wrong id", (int)beginAccept(st,"zzz"), 0);
    ck("accept resolve first", (int)beginAccept(st,"a"), 2);
    ck("tick during accept", (int)tick(st,99999), 0);
    ck("commit empty fails", (int)commitAccept(st,"",""), 7);
    ck("call survives failure", st.current.has_value(), 1);
    ck("accept retry", (int)beginAccept(st,"a"), 2);
    ck("commit uri no cred fails",
       (int)commitAccept(st,"sip:x",""), 7);
    ck("accept retry 2", (int)beginAccept(st,""), 2);
    ck("commit ok", (int)commitAccept(st,"sip:x","cred"), 4);
    ck("accepted cleared", st.current.has_value(), 0);
    ck("begin after accept", (int)beginAccept(st,"a"), 0); }
  { RingState st; auto c = call("a","Ada","",false);
    c.channelUri = "sip:x"; c.channelCredentials = "cred";
    onInvite(st,c,0);
    ck("accept inline", (int)beginAccept(st,"a"), 1); }

  /* ChatSessionRequest plan. */
  ck("cap notify inline", (int)acceptCapPost(true,true), 1);
  ck("cap resolve missing", (int)acceptCapPost(false,true), 2);
  ck("cap absent inline", (int)acceptCapPost(true,false), 0);
  ck("cap absent missing", (int)acceptCapPost(false,false), 0);
  ck("cap decline", (int)rejectCapPost(true), 3);
  ck("cap decline absent", (int)rejectCapPost(false), 0);

  /* Active label + content. */
  cks("label local", activeLabel(ChannelKind::Local,""),
      "Spatial Voice");
  cks("label multi", activeLabel(ChannelKind::Multiagent,""),
      "Voice Call");
  cks("label explicit",
      activeLabel(ChannelKind::Multiagent," Builders "),
      "Builders");
  cks("label blank explicit",
      activeLabel(ChannelKind::Local,"  "), "Spatial Voice");
  cks("content connecting",
      activeContentText(true,true,false,"",false),
      "Connecting\xE2\x80\xA6");
  cks("content muted",
      activeContentText(false,true,true,"",false),
      "Connected \xC2\xB7 Muted");
  cks("content listen only",
      activeContentText(false,false,true,"",false),
      "Connected \xC2\xB7 Listen-only");
  cks("content music",
      activeContentText(false,true,false,"Song",true),
      "Connected \xC2\xB7 Song");
  cks("content music unnamed",
      activeContentText(false,true,false,"",true),
      "Connected \xC2\xB7 Music playing");

  /* Capture persistence. */
  { CaptureInputs in;
    ck("idle off", (int)captureMode(in), 0);
    in.phase = VoicePhase::Connecting;
    ck("no grant listen", (int)captureMode(in), 1);
    in.micGranted = true;
    ck("granted capture", (int)captureMode(in), 2);
    in.muted = true;
    ck("muted capture", (int)captureMode(in), 3);
    in.anyWindowVisible = false; in.screenLocked = true;
    ck("persists hidden", capturePersistsHidden(in), 1);
    ck("mute action shown", showMuteAction(in), 1);
    ck("hangup shown", showHangUpAction(in), 1);
    in.captureError = true;
    ck("error listen only", (int)captureMode(in), 1);
    ck("no mute listen only", showMuteAction(in), 0);
    ck("hangup still shown", showHangUpAction(in), 1);
    in.phase = VoicePhase::Idle;
    ck("ended off", (int)captureMode(in), 0);
    ck("no hangup idle", showHangUpAction(in), 0); }

  /* Notification plans. */
  { auto p = incomingNotifyPlan(30000,true,false,false);
    ck("incoming critical", (int)p.urgency, 2);
    ck("incoming timeout", (long long)p.timeoutMs, 30000);
    ck("incoming resident", p.resident, 1);
    ck("incoming identity", p.showCallerIdentity, 1);
    ck("incoming no fallback", p.fallbackToCard, 0);
    p = incomingNotifyPlan(0,false,true,true);
    ck("incoming timeout default", (long long)p.timeoutMs, 45000);
    ck("incoming fallback card", p.fallbackToCard, 1);
    ck("identity hidden locked", p.showCallerIdentity, 0);
    p = incomingNotifyPlan(1000,true,true,false);
    ck("identity shown unlocked", p.showCallerIdentity, 1);
    auto a = activeNotifyPlan(true);
    ck("active low", (int)a.urgency, 0);
    ck("active no expiry", (long long)a.timeoutMs, 0);
    ck("active resident", a.resident, 1); }

  /* Dispatch validates callId first. */
  ck("dispatch accept", (int)dispatchAction("accept","a","a"), 1);
  ck("dispatch accept stale",
     (int)dispatchAction("accept","old","a"), 0);
  ck("dispatch reject", (int)dispatchAction("reject","a","a"), 2);
  ck("dispatch reject stale",
     (int)dispatchAction("reject","old","a"), 0);
  ck("dispatch accept none ringing",
     (int)dispatchAction("accept","a",""), 0);
  ck("dispatch mute", (int)dispatchAction("toggle-mute","",""), 3);
  ck("dispatch hangup", (int)dispatchAction("hang-up","",""), 4);
  ck("dispatch default", (int)dispatchAction("default","",""), 5);
  ck("dispatch unknown", (int)dispatchAction("bogus","",""), 0);

  /* C ABI surface. */
  { int64_t v = 0;
    ck("abi constant rc", lp_c482_voicecall_constant(0,&v), 0);
    ck("abi constant files", (long long)v, 14);
    ck("abi constant timeout rc",
       lp_c482_voicecall_constant(4,&v), 0);
    ck("abi constant timeout", (long long)v, 45000);
    ck("abi constant bad", lp_c482_voicecall_constant(99,&v) != 0, 1);
    const char* s = nullptr;
    ck("abi string rc", lp_c482_voicecall_string(1,&s), 0);
    cks("abi string harness", s, "voice_incoming_call_harness");
    int32_t out = 0;
    ck("abi plan rc",
       lp_c482_voicecall_plan(1,1,1,1,1,1,1,1,&out), 0);
    ck("abi plan", out, 1);
    ck("abi ring rc", lp_c482_voicecall_ring(&out), 0);
    ck("abi ring", out, 1);
    ck("abi capture rc", lp_c482_voicecall_capture(&out), 0);
    ck("abi capture", out, 1);
    ck("abi dispatch rc",
       lp_c482_voicecall_dispatch(1,1,&out), 0);
    ck("abi dispatch accept", out, 1);
    ck("abi dispatch stale rc",
       lp_c482_voicecall_dispatch(1,0,&out), 0);
    ck("abi dispatch stale", out, 0); }

  std::printf("%d checks, %d failures\n", checks, failures);
  return failures ? 1 : 0;
}
