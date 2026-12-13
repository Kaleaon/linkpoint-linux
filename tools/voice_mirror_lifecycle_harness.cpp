/* Mirror cycle 526 harness: PR #346 VoiceController
 * mirror-job lifecycle residual. */
#include "linkpoint_linux/VoiceMirrorLifecycle.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::voicemirror;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static Snapshot snap() {
  Snapshot s;
  s.state = SessionState::Connected;
  s.failure = "";
  s.participants = {"alice", "bob"};
  s.hasMicCapture = true;
  s.hasParcelVoice = true;
  s.parcelChannelUri = "sip:parcel";
  return s;
}
static Event ev(Channel c) { Event e; e.channel = c; return e; }
int main() {
  ck("pr 346", kPr == 346);
  ck("merge sha", std::strcmp(kMergeSha,
     "df87b300202b885ca9e08582f07ba0193891f95e") == 0);
  ck("head sha", std::strcmp(kHeadSha,
     "012447e65502e30abc82ca4f8c548ef01aa49f10") == 0);
  ck("base sha", std::strcmp(kBaseSha,
     "4d6b9f65d89ce55e1e03776508bd6e72abe76e0c") == 0);
  ck("files/add/del", kFiles == 4 && kAdditions == 124 &&
     kDeletions == 11);
  ck("vc slice 39/9", kVoiceControllerAdditions == 39 &&
     kVoiceControllerDeletions == 9);
  ck("8 channels", kChannelCount == 8);
  ck("join budget", kJoinBudgetMs == 250);
  ck("channel names", std::strcmp(channelName(
       Channel::MicCapture), "hasMicrophoneCapture") == 0 &&
     std::strcmp(channelName(Channel::Events),
       "events") == 0 &&
     std::strcmp(channelName(Channel::ParcelVoice),
       "parcelVoice") == 0);
  ck("config keys", MirrorController::configKeys().size() == 2 &&
     MirrorController::configKeys()[0] ==
       "voice/ptt_enabled");

  MirrorController c;
  ck("zero session refused",
     c.attach(0, snap()) ==
       AttachResult::RefusedZeroSession && !c.attached());
  ck("attach ok", c.attach(42, snap()) ==
     AttachResult::Attached && c.attached());
  ck("generation 1", c.generation() == 1);
  ck("8 jobs", c.jobCount() == 8);
  ck("replay order 8", c.replayOrder().size() == 8 &&
     c.replayOrder()[0] == Channel::State &&
     c.replayOrder()[7] == Channel::Events);
  ck("replay state", c.state() == SessionState::Connected);
  ck("replay participants", c.participantCount() == 2);
  ck("replay capture", c.hasMicCapture());
  ck("replay parcel uri", c.hasActiveChannelUri() &&
     c.activeChannelUri() == "sip:parcel");
  ck("peer volume queued not inline",
     c.queuedSideEffects() == 2);
  ck("drain current gen",
     c.drainSideEffects(1).size() == 2 &&
     c.queuedSideEffects() == 0);
  ck("attach clobber refused",
     c.attach(43, snap()) == AttachResult::NeedDetach &&
     c.sessionId() == 42);

  /* stale guards */
  Event e = ev(Channel::State);
  e.state = SessionState::Failed;
  ck("foreign session dropped",
     c.deliver(99, 1, e) == DeliverResult::DroppedStale &&
     c.state() == SessionState::Connected);
  ck("foreign generation dropped",
     c.deliver(42, 7, e) == DeliverResult::DroppedStale);
  ck("dropped counted", c.dropped() == 2);
  ck("current applied",
     c.deliver(42, 1, e) == DeliverResult::Applied &&
     c.state() == SessionState::Failed);
  e = ev(Channel::State); e.state = SessionState::Connected;
  c.deliver(42, 1, e);

  /* channel side effects */
  e = ev(Channel::MicCapture); e.flag = false;
  c.deliver(42, 1, e);
  ck("capture lost connected mutes", c.muted() &&
     !c.hasMicCapture());
  e = ev(Channel::Participants);
  e.participants = {"alice", "carol"};
  size_t q0 = c.queuedSideEffects();
  c.deliver(42, 1, e);
  ck("newly joined only queued",
     c.queuedSideEffects() == q0 + 1 &&
     c.participantCount() == 2);
  e = ev(Channel::ListenOnly); e.flag = true;
  c.deliver(42, 1, e);
  ck("listen only mutes", c.listenOnly() && c.muted());
  e = ev(Channel::ParcelVoice); e.hasParcelVoice = true;
  e.parcelChannelUri = "";
  c.deliver(42, 1, e);
  ck("empty uri nulls channel", !c.hasActiveChannelUri());
  e = ev(Channel::ParcelVoice); e.hasParcelVoice = false;
  e.parcelChannelUri = "sip:stale";
  c.deliver(42, 1, e);
  ck("null parcel info ignored", !c.hasActiveChannelUri());
  c.setPttActive(true);
  e = ev(Channel::Events); e.flag = true;
  c.deliver(42, 1, e);
  ck("self mod mute ptt off", !c.pttActive() &&
     c.moderatorMuted() && c.muted());
  ck("mic disable + forward queued",
     c.queuedSideEffects() >= 2);
  e = ev(Channel::Failure); e.failure = "ice failed";
  c.deliver(42, 1, e);
  ck("failure mirrored", c.failure() == "ice failed");

  /* detach exact order + reset */
  c.setActiveCallLabel("Spatial Voice");
  c.setSpatial(true);
  c.noteRetryJob(777);
  auto ids = c.jobIds();
  std::vector<Job> states;
  Job stuck; stuck.id = ids[2];
  stuck.channel = Channel::Participants;
  stuck.finishesInBudget = false;
  states.push_back(stuck);
  DetachReport r = c.detach(true, ids[7], states);
  ck("detach had session", r.hadSession);
  ck("retry cancelled", r.retryCancelled);
  ck("8 cancelled", r.jobsCancelled == 8);
  ck("6 joined", r.jobsJoined == 6);
  ck("caller+stuck quarantined", r.jobsQuarantined == 2 &&
     c.quarantined() == 2);
  ck("trace order", c.trace().size() == 10 &&
     c.trace()[0] == "clear-intent" &&
     c.trace()[1] == "cancel-retry" &&
     c.trace()[2] == "null-session" &&
     c.trace()[3] == "snapshot-jobs" &&
     c.trace()[4] == "clear-jobs" &&
     c.trace()[5] == "cancel-jobs" &&
     c.trace()[6] == "join-jobs" &&
     c.trace()[7] == "reset-fields" &&
     c.trace()[8] == "clear-known" &&
     c.trace()[9] == "idle-if-had-session");
  ck("detached", !c.attached() && c.jobCount() == 0);
  ck("state idle participants empty",
     c.state() == SessionState::Idle &&
     c.participantCount() == 0);
  ck("failure retained exact", c.failure() == "ice failed");
  ck("capture/listen/mod reset", !c.hasMicCapture() &&
     !c.listenOnly() && !c.moderatorMuted());
  ck("spatial+label cleared", !c.spatial() &&
     c.label().empty());
  ck("open mic mute survives self-mod", c.muted());
  e = ev(Channel::State); e.state = SessionState::Connected;
  ck("post-detach delivery dropped",
     c.deliver(42, 1, e) ==
       DeliverResult::DroppedNoSession &&
     c.state() == SessionState::Idle);
  ck("stale queue drain empty",
     c.drainSideEffects(1).empty() &&
     c.queuedSideEffects() == 0);

  /* ABA: same session id, new generation */
  ck("reattach same id", c.attach(42, snap()) ==
     AttachResult::Attached && c.generation() == 2);
  e = ev(Channel::State); e.state = SessionState::Failed;
  ck("aba old generation dropped",
     c.deliver(42, 1, e) == DeliverResult::DroppedStale &&
     c.state() == SessionState::Connected);
  ck("new generation applied",
     c.deliver(42, 2, e) == DeliverResult::Applied);

  /* detach without clearing intent keeps label;
   * pttEnabled forces muted */
  c.setActiveCallLabel("Voice Call");
  c.setPttEnabled(true);
  c.setOpenMicMuted(false);
  c.setPttActive(true);
  r = c.detach(false, 0, {});
  ck("no clear-intent trace", c.trace()[0] == "null-session");
  ck("label kept", c.label() == "Voice Call");
  ck("ptt reset muted forced", !c.pttActive() && c.muted());
  ck("all joined no caller", r.jobsJoined == 8 &&
     r.jobsQuarantined == 0);

  /* idempotent detach, no session */
  r = c.detach(true, 0, {});
  ck("detach no session", !r.hadSession &&
     r.jobsCancelled == 0);
  ck("no-session state untouched",
     c.state() == SessionState::Idle);
  ck("no-session label cleared", c.label().empty());

  /* retry job is caller: exempt */
  c.attach(55, snap());
  c.noteRetryJob(999);
  r = c.detach(true, 999, {});
  ck("retry caller exempt", !r.retryCancelled);

  ck("plan ok", planOk(true,true,true,true,true,true,
     true,true,true,true));
  ck("plan rejects", !planOk(false,true,true,true,true,
     true,true,true,true,true) &&
     !planOk(true,true,true,true,true,false,true,true,
       true,true));

  /* C ABI */
  int64_t v = 0; const char* s = nullptr; int32_t out = 0;
  ck("abi constant pr",
     lp_c526_voicemirror_constant(0, &v) == LP_OK &&
     v == 346);
  ck("abi constant channels",
     lp_c526_voicemirror_constant(1, &v) == LP_OK && v == 8);
  ck("abi constant budget",
     lp_c526_voicemirror_constant(2, &v) == LP_OK &&
     v == 250);
  ck("abi constant bad",
     lp_c526_voicemirror_constant(99, &v) != LP_OK &&
     lp_c526_voicemirror_constant(0, nullptr) != LP_OK);
  ck("abi string header",
     lp_c526_voicemirror_string(0, &s) == LP_OK &&
     std::strcmp(s,
       "include/linkpoint_linux/VoiceMirrorLifecycle.h")
       == 0);
  ck("abi string harness",
     lp_c526_voicemirror_string(1, &s) == LP_OK &&
     std::strcmp(s, "voice_mirror_lifecycle_harness") == 0);
  ck("abi string bad",
     lp_c526_voicemirror_string(9, &s) != LP_OK);
  ck("abi decision applied",
     lp_c526_voicemirror_decision(1, 1, &out) == LP_OK &&
     out == 0);
  ck("abi decision stale",
     lp_c526_voicemirror_decision(1, 0, &out) == LP_OK &&
     out == 1);
  ck("abi decision bad",
     lp_c526_voicemirror_decision(2, 1, &out) != LP_OK);
  ck("abi plan",
     lp_c526_voicemirror_plan(1,1,1,1,1,1,1,1,1,1,&out)
       == LP_OK && out == 1);
  ck("abi plan reject",
     lp_c526_voicemirror_plan(1,1,1,1,1,0,1,1,1,1,&out)
       == LP_OK && out == 0);

  printf("%s\n", fails ? "FAILURES" : "ALL OK");
  return fails ? 1 : 0;
}
