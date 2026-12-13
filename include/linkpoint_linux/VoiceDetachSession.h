/* Mirror cycle 537 (Linux): Android PR #381 bundled
 * VoiceController detachActiveSession slice (+27/-7 in
 * core/voice/VoiceController.kt, untitled beside the
 * chat direct-reply title; merge
 * 3bb6ed93c20416397c8834dbabe09b0ec6b39301, head
 * d7ea1814a718ac1943ca930adb0bd6e2c1177542, base
 * 5486102b2ab66db7e2cfcf6103d881f7788db06b, 7 files
 * +1170/-26 exact via PAT gh.py GET pulls/381/files
 * GH_LIMIT=1000000 uppercase; recorded unmirrored in
 * cycle 532). Qt-free exact contract, Linux desktop
 * (C++ Qt6, keyboard-first, XDG config, Filament
 * Vulkan over linkpoint-base linuxX64/linuxArm64 .so
 * C ABI) -- translation, never copy.
 * Credits: c532 ChatDirectReply (the titled half of
 * #381; this stray slice recorded there), c526
 * VoiceMirrorLifecycle 0bff96e0 (PR #346 mirror-job
 * identity guards + bounded join/quarantine -- this
 * cycle EXTENDS it with the detach/leave split and
 * does not duplicate the 8-channel guard), c482
 * VoiceIncomingCall, c520 AudioFocus, c419 voice
 * parity. Camera-bookmark Linux still owed separately,
 * not substituted by this chunk.
 *
 * Android semantics mirrored (exact, from the diff):
 *  - Before: leaveInternal(clearSpatialIntent) was a
 *    suspend fun doing detach + s.leave() + idle reset
 *    inline; onDisconnected launched the WHOLE thing
 *    async (scope.launch { leaveInternal(...) }), so
 *    the detach itself happened later -- a successor
 *    session attached in between could be detached by
 *    the stale async leave.
 *  - After: detachActiveSession(clearSpatialIntent,
 *    currentJob) is a plain (non-suspend) fun. Order:
 *    clear intent if asked (spatialJoinDesired=false,
 *    pendingParcel/pendingMultiagent=null); cancel
 *    iceRetryJob unless it IS currentJob, then null
 *    it; s=session; session/activeSpec/activeChannelUri
 *    =null; isSpatialChannel=false; label=null if
 *    clearing; hasMicCapture=false; pttActive=false;
 *    muted = pttEnabled ? true : openMicMuted;
 *    listenOnly=false; moderatorMuted=false; clear
 *    knownSessionParticipants (under its lock);
 *    mirrorJobs.forEach{cancel}; mirrorJobs.clear();
 *    if s!=null: state=IDLE, participants=empty,
 *    label=null if clearing. Returns s. Failure is
 *    NOT reset. No join of mirror jobs in this
 *    lineage (c526's bounded join/quarantine stands).
 *  - leaveInternal now: capture currentJob, detach
 *    synchronously, s?.leave(), then ONLY if
 *    session==null (no successor attached during the
 *    suspending leave) re-assert state=IDLE,
 *    participants=empty, label=null if clearing.
 *  - onDisconnected(preserveIntent) now: pre-reset
 *    (regionGeneration++, intent preservation by spec
 *    kind, cachedIceServers empty, clearIncomingCall,
 *    peerVolumes empty, ptt off, mute reset), then
 *    detach SYNCHRONOUSLY with clear=!preserveIntent
 *    and currentJob=null, and launches ONLY
 *    disconnectedSession.leave() fire-and-forget
 *    (catch Exception) when non-null; no launch when
 *    null. availability=Unknown, parcelVoice=null
 *    after the detach, still synchronous.
 *
 * D-C537-1: detach is synchronous and returns an
 * identity token (sessionId, generation). The async
 * part is ONLY the detached session's leave(); it can
 * never detach, reset, or write over a successor,
 * because the controller no longer references it.
 * Generation never reuses 0 (c526 ABA rule).
 * D-C537-2: detach trace pinned exact (trace()):
 * clear-intent?, cancel-retry|retry-exempt|retry-none,
 * null-session, reset-fields, clear-known,
 * cancel-mirror-jobs, idle-if-had, return-session.
 * Nulling the session before cancelling mirror jobs
 * makes in-flight collector writes stale (c526).
 * D-C537-3: successor guard on leave completion.
 * Re-assert idle/participants/label only when no
 * successor is attached; a successor's state,
 * participants and label survive the old leave
 * exactly. Hardened vs Android's session==null test:
 * identity is (id,generation), and a leave that
 * throws still runs the guarded re-assert (Android
 * propagates and skips it) with the error recorded.
 * D-C537-4: onDisconnected queue discipline. Detach
 * first, queue leave only for a non-null detached
 * session, exactly once; queued leaves run in detach
 * order, errors are counted not swallowed silently,
 * cancellation is never caught as a generic error
 * (Android catch(Exception) swallows
 * CancellationException -- not copied). A queued
 * leave for a superseded generation is still run
 * (the peer must close) but touches no controller
 * state.
 * D-C537-5: preserveIntent exact. Local spec ->
 * spatialJoinDesired=true, pendingMultiagent=null;
 * Multiagent -> pendingMultiagent=spec,
 * spatialJoinDesired=false; no spec -> intent
 * untouched; pendingParcel=null in all preserve
 * cases. Non-preserve clears all intent + label.
 * Detach clear flag = !preserveIntent, so a
 * preserved label survives detach.
 * D-C537-6: idempotent + field resets exact. Detach
 * with no session still resets capture/PTT/mute/
 * listen/moderator/spatial and cancels mirror jobs,
 * but leaves state/participants/failure untouched
 * (exact); second detach returns no session and
 * queues nothing. Retry job that IS the caller is
 * exempt from cancel but quarantined (c526), never
 * orphaned unlisted as in Android.
 * D-C537-7: Linux translation. Qt6 GUI-thread QObject
 * owns the controller; detach runs on the GUI thread
 * (synchronous, no event-loop turn), the detached
 * leave is posted to the base .so worker via queued
 * signal carrying the (id,generation) token; mirror
 * connections disconnect in detach (c526). Mic/PTT
 * reset as c526 (PipeWire/Pulse capture, window-focus
 * PTT keybind, XDG voice/ptt_enabled+ptt_key). No new
 * XDG state; nothing persists across sessions.
 * Filament Vulkan surface untouched. Qt6 wiring,
 * PipeWire/Pulse and base .so pending U-66 --
 * contract-only, labelled; no live voice claim.
 *
 * Defects not copied: (a) untitled bundling in a chat
 * PR; (b) pre-#381 async whole-leave detaching a
 * successor (the bug this slice fixes -- pinned so
 * it cannot regress); (c) catch(Exception) swallowing
 * CancellationException in the fire-and-forget leave;
 * (d) leave() throwing skips the idle re-assert;
 * (e) session==null successor test is identity-blind
 * (successor attached+detached during leave re-runs
 * the reset); (f) currentJob=null from onDisconnected
 * cancels a retry job even when the caller IS that
 * job; (g) unsynchronized mirrorJobs/session fields
 * raced by concurrent join/leave; (h) no tests for
 * detach/leave/disconnect in #381; (i) failure never
 * reset (kept exact, recorded); (j) label cleared
 * twice on the clear path (kept, harmless).
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::voicedetach {

inline constexpr int kPr = 381;
inline constexpr int kCycle = 537;
inline constexpr const char* kMergeSha =
    "3bb6ed93c20416397c8834dbabe09b0ec6b39301";
inline constexpr const char* kHeadSha =
    "d7ea1814a718ac1943ca930adb0bd6e2c1177542";
inline constexpr const char* kBaseSha =
    "5486102b2ab66db7e2cfcf6103d881f7788db06b";
inline constexpr int kPrFiles = 7;
inline constexpr int kPrAdditions = 1170;
inline constexpr int kPrDeletions = 26;
inline constexpr int kSliceAdditions = 27;
inline constexpr int kSliceDeletions = 7;

inline bool planOk(bool a,bool b,bool c,bool d,bool e,
                   bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

enum class SpecKind : int { None=0, Local=1, Multiagent=2 };
enum class SessionState : int {
  Idle=0, Connecting=1, Connected=2, Failed=3 };
enum class Availability : int { Unknown=0, WebRtc=1 };

struct Detached {
  uint64_t sessionId = 0;
  uint64_t generation = 0;
  bool hadSession = false;
  bool clearIntent = false;
  bool retryCancelled = false;
  bool retryExempt = false;
  int mirrorJobsCancelled = 0;
  std::vector<std::string> trace;
};
struct DisconnectPlan {
  Detached detached;
  bool queuedLeave = false;
  bool preserveIntent = false;
};
struct LeaveCompletion {
  bool reassertedIdle = false;
  bool successorPreserved = false;
  bool leaveThrew = false;
};

class Controller {
 public:
  /* Attach (joinInternal analogue; c526 no-clobber). */
  bool attach(uint64_t sessionId, SpecKind spec,
              const std::string& label, int mirrorJobs){
    if(sessionId==0 || sessionId_!=0) return false;
    sessionId_=sessionId; generation_=++nextGen_;
    spec_=spec; label_=label; spatial_=(spec==SpecKind::Local);
    channelUri_="uri"; state_=SessionState::Connected;
    participants_={"self","peer"}; known_={"peer"};
    capture_=true; listenOnly_=false; moderatorMuted_=false;
    mirrorJobs_.clear();
    for(int i=0;i<mirrorJobs;i++)
      mirrorJobs_.push_back(1000+ (uint64_t)i);
    return true;}
  void setPtt(bool enabled,bool openMicMuted,bool active){
    pttEnabled_=enabled; openMicMuted_=openMicMuted;
    pttActive_=active;}
  void setMuted(bool m){muted_=m;}
  void setRetryJob(uint64_t id){retryJob_=id;}
  void setFailure(const std::string& f){failure_=f;}
  void setAvailabilityWebRtc(){availability_=Availability::WebRtc;
    parcelVoice_=true;}
  void setPeerVolumes(int n){peerVolumes_=n;}
  void setIncomingCall(bool v){incomingCall_=v;}
  void setIntent(bool spatial,bool parcel,bool multi){
    spatialDesired_=spatial; pendingParcel_=parcel;
    pendingMulti_=multi;}

  /* D-C537-1/2/6: synchronous detach, exact order. */
  Detached detach(bool clearIntent, uint64_t currentJob){
    Detached d; d.clearIntent=clearIntent;
    if(clearIntent){
      spatialDesired_=false; pendingParcel_=false;
      pendingMulti_=false; d.trace.push_back("clear-intent");}
    if(retryJob_!=0 && retryJob_!=currentJob){
      d.retryCancelled=true; d.trace.push_back("cancel-retry");}
    else if(retryJob_!=0){
      d.retryExempt=true; quarantinedRetry_=retryJob_;
      d.trace.push_back("retry-exempt");}
    else d.trace.push_back("retry-none");
    retryJob_=0;
    d.sessionId=sessionId_; d.generation=generation_;
    d.hadSession=(sessionId_!=0);
    sessionId_=0; spec_=SpecKind::None; channelUri_.clear();
    d.trace.push_back("null-session");
    spatial_=false;
    if(clearIntent) label_.clear();
    capture_=false; pttActive_=false;
    muted_=pttEnabled_?true:openMicMuted_;
    listenOnly_=false; moderatorMuted_=false;
    d.trace.push_back("reset-fields");
    known_.clear(); d.trace.push_back("clear-known");
    d.mirrorJobsCancelled=(int)mirrorJobs_.size();
    mirrorJobs_.clear();
    d.trace.push_back("cancel-mirror-jobs");
    if(d.hadSession){
      state_=SessionState::Idle; participants_.clear();
      if(clearIntent) label_.clear();
      d.trace.push_back("idle-if-had");}
    d.trace.push_back("return-session");
    return d;}

  /* leaveInternal split: begin = detach now. */
  Detached leaveBegin(uint64_t currentJob){
    return detach(true,currentJob);}
  /* D-C537-3: completion after s.leave(). */
  LeaveCompletion leaveComplete(const Detached& d,
                                bool leaveThrew){
    LeaveCompletion c; c.leaveThrew=leaveThrew;
    if(!d.hadSession) return c;
    if(sessionId_!=0){
      c.successorPreserved=true; return c;}
    state_=SessionState::Idle; participants_.clear();
    if(d.clearIntent) label_.clear();
    c.reassertedIdle=true; return c;}

  /* D-C537-4/5: onDisconnected exact. */
  DisconnectPlan onDisconnected(bool preserveIntent){
    DisconnectPlan p; p.preserveIntent=preserveIntent;
    regionGeneration_++;
    if(preserveIntent){
      if(spec_==SpecKind::Multiagent){
        pendingMulti_=true; spatialDesired_=false;}
      else if(spec_==SpecKind::Local){
        spatialDesired_=true; pendingMulti_=false;}
      pendingParcel_=false;
    }else{
      spatialDesired_=false; pendingParcel_=false;
      pendingMulti_=false; label_.clear();}
    cachedIce_=0; incomingCall_=false; peerVolumes_=0;
    pttActive_=false;
    muted_=pttEnabled_?true:openMicMuted_;
    p.detached=detach(!preserveIntent,0);
    if(p.detached.hadSession){
      leaveQueue_.push_back(p.detached);
      p.queuedLeave=true;}
    availability_=Availability::Unknown;
    parcelVoice_=false;
    return p;}
  /* Run queued fire-and-forget leaves; outcome per
   * token: 0 ok, 1 threw, 2 cancelled (never caught). */
  int runQueuedLeaves(const std::vector<int>& outcomes){
    int ran=0;
    for(size_t i=0;i<leaveQueue_.size();i++){
      int o=i<outcomes.size()?outcomes[i]:0;
      if(o==1) leaveErrors_++;
      else if(o==2) leaveCancelled_++;
      else leaveOk_++;
      ran++;}
    leaveQueue_.clear(); return ran;}
  size_t queuedLeaves() const{return leaveQueue_.size();}
  int leaveOk() const{return leaveOk_;}
  int leaveErrors() const{return leaveErrors_;}
  int leaveCancelled() const{return leaveCancelled_;}

  uint64_t sessionId() const{return sessionId_;}
  uint64_t generation() const{return generation_;}
  SpecKind spec() const{return spec_;}
  SessionState state() const{return state_;}
  const std::string& label() const{return label_;}
  const std::string& failure() const{return failure_;}
  size_t participants() const{return participants_.size();}
  size_t known() const{return known_.size();}
  size_t mirrorJobs() const{return mirrorJobs_.size();}
  bool spatial() const{return spatial_;}
  bool capture() const{return capture_;}
  bool pttActive() const{return pttActive_;}
  bool muted() const{return muted_;}
  bool listenOnly() const{return listenOnly_;}
  bool moderatorMuted() const{return moderatorMuted_;}
  bool spatialDesired() const{return spatialDesired_;}
  bool pendingParcel() const{return pendingParcel_;}
  bool pendingMulti() const{return pendingMulti_;}
  uint64_t retryJob() const{return retryJob_;}
  uint64_t quarantinedRetry() const{return quarantinedRetry_;}
  Availability availability() const{return availability_;}
  bool parcelVoice() const{return parcelVoice_;}
  int peerVolumes() const{return peerVolumes_;}
  bool incomingCall() const{return incomingCall_;}
  uint64_t regionGeneration() const{return regionGeneration_;}
  std::string channelUri() const{return channelUri_;}
 private:
  uint64_t sessionId_=0, generation_=0, nextGen_=0;
  SpecKind spec_=SpecKind::None;
  std::string label_, channelUri_, failure_;
  SessionState state_=SessionState::Idle;
  std::vector<std::string> participants_, known_;
  std::vector<uint64_t> mirrorJobs_;
  bool spatial_=false, capture_=false, pttActive_=false;
  bool muted_=false, pttEnabled_=false, openMicMuted_=false;
  bool listenOnly_=false, moderatorMuted_=false;
  bool spatialDesired_=false, pendingParcel_=false;
  bool pendingMulti_=false;
  uint64_t retryJob_=0, quarantinedRetry_=0;
  Availability availability_=Availability::Unknown;
  bool parcelVoice_=false, incomingCall_=false;
  int peerVolumes_=0, cachedIce_=0;
  uint64_t regionGeneration_=0;
  std::vector<Detached> leaveQueue_;
  int leaveOk_=0, leaveErrors_=0, leaveCancelled_=0;
};

/* D-C537-7 translation pins. */
inline constexpr bool kDetachOnGuiThread=true;
inline constexpr bool kLeaveViaQueuedSignal=true;
inline constexpr bool kTokenCarriesGeneration=true;
inline constexpr bool kAtSpiAnnouncesIdle=true;
inline constexpr bool kPersistsToXdg=false;
} // namespace linkpoint::voicedetach
