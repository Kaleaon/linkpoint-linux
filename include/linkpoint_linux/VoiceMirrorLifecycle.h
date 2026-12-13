/* Mirror cycle 526 (Linux): Android PR #346 bundled
 * VoiceController residual (+39/-9 in VoiceController.kt,
 * untitled beside the rebind-dialog title; merge
 * df87b300202b885ca9e08582f07ba0193891f95e, head
 * 012447e65502e30abc82ca4f8c548ef01aa49f10, base
 * 4d6b9f65d89ce55e1e03776508bd6e72abe76e0c, 4 files
 * +124/-11 exact via PAT gh.py pulls/346+files; shipped
 * v2.0.0.433 per cycle 521). Qt-free exact contract,
 * Linux desktop (C++ Qt6, keyboard-first, XDG config,
 * Filament Vulkan over linkpoint-base linuxX64/
 * linuxArm64 .so C ABI) -- translation, never copy.
 * Credits: c521 RebindDialogInput (the titled half of
 * #346; this residual recorded there, not duplicated),
 * c520 AudioFocus (detach/join noted not-audio-focus,
 * defect l), c482 VoiceIncomingCall (mic capture /
 * active label), c419 voice parity, c69 voice
 * signaling/moderation, cycle 6 voice gate. No prior
 * Linux mirror-job lifecycle contract existed.
 *
 * Android semantics mirrored:
 *  - joinInternal sets session=s, clears known
 *    participants, then launches EIGHT mirror collectors
 *    with CoroutineStart.UNDISPATCHED (state, failure,
 *    participants, hasMicrophoneCapture, listenOnly,
 *    moderatorMuted, parcelVoice, events -- events was
 *    already UNDISPATCHED; #346 made the other seven so
 *    and added the guard to all eight): each emission
 *    first checks `if (session !== s) return@collect`,
 *    so a superseded/detached session can never write
 *    controller state, re-mute the mic, resurrect a
 *    parcel channel URI, or re-emit events/ICE retries.
 *  - Channel side effects: participants -> newly-joined
 *    diff vs known set, saved peer volumes re-applied;
 *    mic capture lost while CONNECTED -> muted;
 *    listenOnly -> muted; parcelVoice non-null ->
 *    activeChannelUri = uri or null when empty (null
 *    info ignored); SelfModeratorMuted(true) -> PTT
 *    off, openMicMuted=true, muted, mic disabled;
 *    events re-emitted.
 *  - detachActiveSession order: clear spatial intent
 *    (if asked), cancel ICE-retry job (unless it IS the
 *    caller), session/activeSpec/activeChannelUri=null,
 *    snapshot mirrorJobs + clear list, cancel all,
 *    join all under NonCancellable except the caller's
 *    own job, THEN reset spatial/label(if clearing)/
 *    capture/PTT/muted(pttEnabled?true:openMicMuted)/
 *    listenOnly/moderatorMuted, clear known
 *    participants, and only if a session existed set
 *    state=IDLE + participants=empty. Failure is NOT
 *    reset. leaveInternal then leaves the session.
 *
 * D-C526-1: identity = (sessionId, generation), not
 * pointer identity alone. Generation increments on
 * every attach and never reuses 0, so a recycled
 * session object/id (ABA) from a previous attach is
 * dropped exactly like a foreign session. Deliveries
 * carry both; mismatch on either = stale, counted,
 * zero writes/side effects.
 * D-C526-2: UNDISPATCHED analogue = synchronous
 * initial replay. Attach applies the session's current
 * snapshot for all 8 channels, in channel order,
 * before attach returns (no window where the shell
 * shows the previous session's state), known
 * participants cleared first. Hardened: replay side
 * effects (peer-volume re-apply, mic disable, event
 * forward) are QUEUED, never executed inline during
 * attach (Android runs collector bodies inline until
 * first suspension, so setPeerVolume/tryEmit/ICE-retry
 * launch can re-enter mid-join); the queue drains only
 * for the still-current generation.
 * D-C526-3: attach never clobbers. Attaching while a
 * session is attached is refused (NeedDetach) --
 * caller detaches first, as joinInternal's
 * leaveInternal does; sessionId 0 refused. The mirror
 * job list is owned by this controller alone; snapshot
 * + clear is one step, so no job can be added to a
 * list already being torn down (Android's mirrorJobs
 * is an unsynchronized MutableList shared by
 * attach/detach -- not copied).
 * D-C526-4: detach order pinned exact (trace()):
 * clear-intent?, cancel-retry (caller-exempt),
 * null-session, snapshot-jobs, clear-jobs, cancel-jobs,
 * join-jobs, reset-fields, clear-known,
 * idle-if-had-session. Nulling the session BEFORE
 * cancel/join is what makes every in-flight collector
 * emission stale; resetting fields only AFTER the join
 * is what stops a finishing collector overwriting the
 * reset. Idempotent: detach with no session still
 * resets capture/PTT/mute/listen/moderator (exact) but
 * leaves state/participants/failure untouched (exact).
 * D-C526-5: bounded join, not unbounded
 * NonCancellable. Each mirror job gets a join budget
 * (kJoinBudgetMs); a job that cannot finish in budget
 * is quarantined, not awaited forever -- generation
 * invalidation already makes its writes stale, so
 * reset proceeds safely and its late deliveries are
 * dropped and counted. The caller's own job is exempt
 * from join (exact) but is cancelled + quarantined, and
 * its post-detach continuation re-checks generation
 * before any side effect (Android: the excluded job
 * keeps running after detach and can still tryEmit /
 * setMicrophoneEnabled for the dead session -- not
 * copied). Caller cancellation does not abort the
 * join phase (NonCancellable analogue), but the budget
 * bounds it.
 * D-C526-6: mute/PTT reset exact. Detach: PTT active
 * cleared (a held PTT key never resumes into the next
 * session; re-press required, cf. c520), muted =
 * pttEnabled ? true : openMicMuted, capture/listen/
 * moderator cleared, spatial cleared, label cleared
 * only when clearing intent. Self-moderator-mute sets
 * openMicMuted so the mute survives detach (exact).
 * D-C526-7: Linux translation. Qt6 GUI-thread QObject
 * owns the controller; the 8 channels are
 * QMetaObject::Connection handles from the base .so
 * session object (disconnect = cancel), worker-thread
 * collectors join via QThread::wait(budget) =
 * D-C526-5. Mic capture = PipeWire/PulseAudio capture
 * stream presence (c482/c520); PTT is a Qt keybind
 * (keyboard-first; Wayland has no global grab, so PTT
 * is window-focus scoped and detach clearing it is
 * load-bearing when focus moves). Config (XDG):
 * voice/ptt_enabled, voice/ptt_key. Filament Vulkan
 * surface untouched. Qt6 wiring, PipeWire/Pulse client
 * code and base .so are pending U-66 --
 * contract-only, labelled; no live voice claim.
 *
 * Defects not copied: (a) untitled bundling in a
 * rebind-dialog PR (this cycle exists because of it);
 * (b) pointer-identity guard is ABA-unsafe on session
 * reuse and check-then-act racy without the join;
 * (c) UNDISPATCHED inline side effects re-enter join;
 * (d) unbounded NonCancellable join -- a collector
 * stuck in non-cooperative code blocks leave forever
 * and caller cancellation is ignored; (e) caller-job
 * exclusion leaves that collector running unjoined and
 * unlisted after detach; (f) unsynchronized mirrorJobs
 * list raced by concurrent join/leave; (g) no tests
 * for the guard/join in #346; (h) failure state never
 * reset on detach (kept exact, recorded); (i)
 * parcelVoice null ignored, so a stale channel URI
 * survives until detach (kept exact, recorded).
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::voicemirror {

inline constexpr int kPr = 346;
inline constexpr const char* kMergeSha =
    "df87b300202b885ca9e08582f07ba0193891f95e";
inline constexpr const char* kHeadSha =
    "012447e65502e30abc82ca4f8c548ef01aa49f10";
inline constexpr const char* kBaseSha =
    "4d6b9f65d89ce55e1e03776508bd6e72abe76e0c";
inline constexpr int kFiles = 4;
inline constexpr int kAdditions = 124;
inline constexpr int kDeletions = 11;
inline constexpr int kVoiceControllerAdditions = 39;
inline constexpr int kVoiceControllerDeletions = 9;
inline constexpr int kChannelCount = 8;
inline constexpr int kJoinBudgetMs = 250;

enum class Channel : int {
  State = 0, Failure = 1, Participants = 2,
  MicCapture = 3, ListenOnly = 4, ModeratorMuted = 5,
  ParcelVoice = 6, Events = 7
};
inline const char* channelName(Channel c) {
  switch (c) {
    case Channel::State: return "state";
    case Channel::Failure: return "failure";
    case Channel::Participants: return "participants";
    case Channel::MicCapture: return "hasMicrophoneCapture";
    case Channel::ListenOnly: return "listenOnly";
    case Channel::ModeratorMuted: return "moderatorMuted";
    case Channel::ParcelVoice: return "parcelVoice";
    case Channel::Events: return "events";
  }
  return "unknown";
}

enum class SessionState : int {
  Idle = 0, Connecting = 1, Connected = 2, Failed = 3
};
enum class AttachResult : int {
  Attached = 0, RefusedZeroSession = 1, NeedDetach = 2
};
enum class DeliverResult : int {
  Applied = 0, DroppedStale = 1, DroppedNoSession = 2
};
enum class SideEffect : int {
  PeerVolumeReapply = 0, MicDisable = 1, EventForward = 2
};

struct Snapshot {
  SessionState state = SessionState::Idle;
  std::string failure;
  std::vector<std::string> participants;
  bool hasMicCapture = false;
  bool listenOnly = false;
  bool moderatorMuted = false;
  bool hasParcelVoice = false;
  std::string parcelChannelUri;
};
struct Event {
  Channel channel = Channel::State;
  SessionState state = SessionState::Idle;
  std::string failure;
  std::vector<std::string> participants;
  bool flag = false; /* capture/listen/mod/self-mod */
  bool hasParcelVoice = false;
  std::string parcelChannelUri;
};
struct Job {
  uint64_t id = 0;
  Channel channel = Channel::State;
  bool finishesInBudget = true;
};
struct DetachReport {
  bool hadSession = false;
  int jobsCancelled = 0;
  int jobsJoined = 0;
  int jobsQuarantined = 0;
  bool retryCancelled = false;
};

class MirrorController {
 public:
  void setPttEnabled(bool v) { pttEnabled_ = v; }
  void setOpenMicMuted(bool v) { openMicMuted_ = v; }
  void setPttActive(bool v) { pttActive_ = v; }
  void setActiveCallLabel(const std::string& v) { label_ = v; }
  void setSpatial(bool v) { spatial_ = v; }
  void noteRetryJob(uint64_t id) { retryJobId_ = id; }

  /* D-C526-2/3: synchronous replay, no clobber. */
  AttachResult attach(uint64_t sessionId,
                      const Snapshot& snap) {
    if (sessionId == 0)
      return AttachResult::RefusedZeroSession;
    if (attached_) return AttachResult::NeedDetach;
    generation_++;
    if (generation_ == 0) generation_++; /* never 0 */
    sessionId_ = sessionId;
    attached_ = true;
    known_.clear();
    jobs_.clear();
    for (int i = 0; i < kChannelCount; i++)
      jobs_.push_back(Job{generation_ * 100 + (uint64_t)i,
                          (Channel)i, true});
    replayOrder_.clear();
    applySnapshot(snap);
    return AttachResult::Attached;
  }

  /* D-C526-1: generation+id guard on every channel. */
  DeliverResult deliver(uint64_t sessionId,
                        uint64_t generation,
                        const Event& e) {
    if (!attached_) { dropped_++; return
        DeliverResult::DroppedNoSession; }
    if (sessionId != sessionId_ ||
        generation != generation_) {
      dropped_++;
      return DeliverResult::DroppedStale;
    }
    applyEvent(e);
    return DeliverResult::Applied;
  }

  /* D-C526-4/5/6: pinned detach order, bounded join. */
  DetachReport detach(bool clearSpatialIntent,
                      uint64_t callerJobId,
                      const std::vector<Job>& jobStates) {
    DetachReport rep;
    rep.hadSession = attached_;
    trace_.clear();
    if (clearSpatialIntent) {
      spatialJoinDesired_ = false;
      trace_.push_back("clear-intent");
    }
    if (retryJobId_ != 0 && retryJobId_ != callerJobId) {
      rep.retryCancelled = true;
      trace_.push_back("cancel-retry");
    }
    retryJobId_ = 0;
    /* Null session first: in-flight emissions go stale. */
    attached_ = false;
    sessionId_ = 0;
    activeChannelUri_.clear();
    hasActiveChannelUri_ = false;
    trace_.push_back("null-session");
    std::vector<Job> snapshot = jobs_;
    trace_.push_back("snapshot-jobs");
    jobs_.clear();
    trace_.push_back("clear-jobs");
    rep.jobsCancelled = (int)snapshot.size();
    trace_.push_back("cancel-jobs");
    for (const Job& j : snapshot) {
      bool finishes = j.finishesInBudget;
      for (const Job& s : jobStates)
        if (s.id == j.id) finishes = s.finishesInBudget;
      if (j.id == callerJobId || !finishes) {
        quarantined_.push_back(j.id);
        rep.jobsQuarantined++;
      } else {
        rep.jobsJoined++;
      }
    }
    trace_.push_back("join-jobs");
    spatial_ = false;
    if (clearSpatialIntent) label_.clear();
    hasMicCapture_ = false;
    pttActive_ = false;
    muted_ = pttEnabled_ ? true : openMicMuted_;
    listenOnly_ = false;
    moderatorMuted_ = false;
    trace_.push_back("reset-fields");
    known_.clear();
    trace_.push_back("clear-known");
    if (rep.hadSession) {
      state_ = SessionState::Idle;
      participants_.clear();
      trace_.push_back("idle-if-had-session");
    }
    /* failure_ intentionally not reset (exact, defect h) */
    return rep;
  }

  /* D-C526-2: queued side effects drain only while the
   * generation that queued them is still current. */
  std::vector<SideEffect> drainSideEffects(
      uint64_t generation) {
    std::vector<SideEffect> out;
    if (!attached_ || generation != generation_) {
      queue_.clear();
      return out;
    }
    out = queue_;
    queue_.clear();
    return out;
  }

  bool attached() const { return attached_; }
  uint64_t sessionId() const { return sessionId_; }
  uint64_t generation() const { return generation_; }
  SessionState state() const { return state_; }
  const std::string& failure() const { return failure_; }
  size_t participantCount() const {
    return participants_.size(); }
  bool hasMicCapture() const { return hasMicCapture_; }
  bool listenOnly() const { return listenOnly_; }
  bool moderatorMuted() const { return moderatorMuted_; }
  bool muted() const { return muted_; }
  bool pttActive() const { return pttActive_; }
  bool spatial() const { return spatial_; }
  const std::string& label() const { return label_; }
  bool hasActiveChannelUri() const {
    return hasActiveChannelUri_; }
  const std::string& activeChannelUri() const {
    return activeChannelUri_; }
  int dropped() const { return dropped_; }
  size_t queuedSideEffects() const { return queue_.size(); }
  size_t quarantined() const { return quarantined_.size(); }
  size_t jobCount() const { return jobs_.size(); }
  const std::vector<std::string>& trace() const {
    return trace_; }
  const std::vector<Channel>& replayOrder() const {
    return replayOrder_; }
  std::vector<uint64_t> jobIds() const {
    std::vector<uint64_t> ids;
    for (const Job& j : jobs_) ids.push_back(j.id);
    return ids;
  }
  static std::vector<std::string> configKeys() {
    return {"voice/ptt_enabled", "voice/ptt_key"};
  }

 private:
  void applySnapshot(const Snapshot& s) {
    Event e;
    e.channel = Channel::State; e.state = s.state;
    replay(Channel::State); applyEvent(e);
    e = Event{}; e.channel = Channel::Failure;
    e.failure = s.failure;
    replay(Channel::Failure); applyEvent(e);
    e = Event{}; e.channel = Channel::Participants;
    e.participants = s.participants;
    replay(Channel::Participants); applyEvent(e);
    e = Event{}; e.channel = Channel::MicCapture;
    e.flag = s.hasMicCapture;
    replay(Channel::MicCapture); applyEvent(e);
    e = Event{}; e.channel = Channel::ListenOnly;
    e.flag = s.listenOnly;
    replay(Channel::ListenOnly); applyEvent(e);
    e = Event{}; e.channel = Channel::ModeratorMuted;
    e.flag = s.moderatorMuted;
    replay(Channel::ModeratorMuted); applyEvent(e);
    e = Event{}; e.channel = Channel::ParcelVoice;
    e.hasParcelVoice = s.hasParcelVoice;
    e.parcelChannelUri = s.parcelChannelUri;
    replay(Channel::ParcelVoice); applyEvent(e);
    replay(Channel::Events); /* no initial event */
  }
  void replay(Channel c) { replayOrder_.push_back(c); }
  void applyEvent(const Event& e) {
    switch (e.channel) {
      case Channel::State: state_ = e.state; break;
      case Channel::Failure: failure_ = e.failure; break;
      case Channel::Participants: {
        for (const std::string& p : e.participants) {
          bool known = false;
          for (const std::string& k : known_)
            if (k == p) known = true;
          if (!known)
            queue_.push_back(SideEffect::PeerVolumeReapply);
        }
        known_ = e.participants;
        participants_ = e.participants;
        break;
      }
      case Channel::MicCapture:
        hasMicCapture_ = e.flag;
        if (!e.flag && state_ == SessionState::Connected)
          muted_ = true;
        break;
      case Channel::ListenOnly:
        listenOnly_ = e.flag;
        if (e.flag) muted_ = true;
        break;
      case Channel::ModeratorMuted:
        moderatorMuted_ = e.flag;
        break;
      case Channel::ParcelVoice:
        if (e.hasParcelVoice) {
          hasActiveChannelUri_ =
              !e.parcelChannelUri.empty();
          activeChannelUri_ = e.parcelChannelUri;
        } /* null info ignored (exact, defect i) */
        break;
      case Channel::Events:
        if (e.flag) { /* SelfModeratorMuted(true) */
          moderatorMuted_ = true;
          pttActive_ = false;
          openMicMuted_ = true;
          muted_ = true;
          queue_.push_back(SideEffect::MicDisable);
        }
        queue_.push_back(SideEffect::EventForward);
        break;
    }
  }

  bool attached_ = false;
  uint64_t sessionId_ = 0;
  uint64_t generation_ = 0;
  uint64_t retryJobId_ = 0;
  SessionState state_ = SessionState::Idle;
  std::string failure_;
  std::vector<std::string> participants_;
  std::vector<std::string> known_;
  bool hasMicCapture_ = false;
  bool listenOnly_ = false;
  bool moderatorMuted_ = false;
  bool muted_ = true;
  bool pttEnabled_ = false;
  bool pttActive_ = false;
  bool openMicMuted_ = false;
  bool spatial_ = false;
  bool spatialJoinDesired_ = false;
  std::string label_;
  bool hasActiveChannelUri_ = false;
  std::string activeChannelUri_;
  int dropped_ = 0;
  std::vector<Job> jobs_;
  std::vector<uint64_t> quarantined_;
  std::vector<SideEffect> queue_;
  std::vector<std::string> trace_;
  std::vector<Channel> replayOrder_;
};

inline bool planOk(bool generationGuard, bool syncReplay,
                   bool queuedSideEffects, bool noClobber,
                   bool detachOrder, bool boundedJoin,
                   bool callerExemptQuarantined,
                   bool mutePttReset, bool linuxTranslation,
                   bool contractOnlyLabelled) {
  return generationGuard && syncReplay &&
         queuedSideEffects && noClobber && detachOrder &&
         boundedJoin && callerExemptQuarantined &&
         mutePttReset && linuxTranslation &&
         contractOnlyLabelled;
}

}  // namespace linkpoint::voicemirror
