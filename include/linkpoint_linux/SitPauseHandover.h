#pragma once
/* Mirror cycle 533 (Linux): Android PR #373 "Fix ViewerSession
 * sit-latch clock, pause parity, and handover coalescing".
 * Contract only: Qt6 session wiring + base linux .so + live grid
 * U-66 pending. D-C533-1..7; defects in origin not copied
 * (see docs/C533). Credits c481 monotonic ping/pause (the
 * AgentPause lifecycle PR #373 repairs), c424 network handover.
 *
 * Origin semantics (ViewerSession.kt at merge ace173b6):
 * 1. Sit latches move from wall clock() to monotonicClock()
 *    (nanoTime/1e6): standUpLatchUntilMs, sitOnGroundLatch-
 *    UntilMs, pendingSitUntilMs, pendingSitRequest.deadlineMs,
 *    at requestSitInternal/onAvatarSitResponse/confirmSit/
 *    standUpInternal/sitOnGround/effectiveControlFlags/
 *    followOwnAvatar/stepAutoPilot -- matching agentUpdate-
 *    DelayMs, which already read monotonic. Constants:
 *    SIT_TRANSITION_GRACE_MS=3000, SIT_REQUEST_TIMEOUT_MS=5000,
 *    SIT_AUTOPILOT_TIMEOUT_MS=15000, STAND_UP_LATCH_MS=600,
 *    SIT_ON_GROUND_LATCH_MS=600 (monotonicLatchDeadline maps a
 *    0 result to 1 so 0 stays the "no latch" sentinel).
 *    effectiveControlFlags: STAND_UP (0x10000) while its latch
 *    is live, else SIT_ON_GROUND (0x20000) while its latch is
 *    live. agentUpdateDelayMs: 100 while controlFlags!=0,
 *    autopilot active, or either latch live; else idle
 *    1000 foreground / 2000 paused.
 *    followOwnAvatar: expired pending-sit request cancels
 *    (stopping walk-to-sit autopilot); pending state confirmed
 *    by sim (parented or ground-sit anim) clears pending, the
 *    stand latch if not seated, the ground latch if ground-
 *    sitting, sit camera if not parented; pending unconfirmed
 *    at grace expiry clears pending + BOTH latches (the PR's
 *    ground-latch cleanup) and adopts sim posture; no pending:
 *    stand latch cleared if not seated, ground latch cleared
 *    unconditionally (invariant: a live ground latch implies
 *    pending, so pending==null means it already resolved).
 * 2. Pause parity: rebindActiveTransport no longer calls
 *    resetAgentPauseState(reschedule=true). Background rebind
 *    preserves _agentPaused on the same circuit (arms the
 *    10 s timer only if unpaused, no live timer, CONNECTED);
 *    foreground rebind cancels the timer and, if paused,
 *    sends AgentResume (serial pre-incremented, shared with
 *    AgentPause) between UseCircuitCode and AgentUpdate,
 *    clearing _agentPaused only if still foreground.
 *    setForeground(true) outside CONNECTED (e.g. RECONNECTING)
 *    cancels the timer but KEEPS _agentPaused, so the resume
 *    is owed on reconnect. New syncAgentPauseOnConnected()
 *    runs on every RECONNECTING->CONNECTED transition
 *    (handover probe, unresponsive-circuit recovery, incoming
 *    collector): foreground -> cancel timer, if paused clear
 *    + AgentResume + AgentUpdate; background -> arm timer if
 *    unpaused and none live. connectToRegion keeps
 *    resetAgentPauseState(reschedule=true) for NEW circuits.
 *    backgroundPauseDelayMs=10000, paused idle 2000.
 * 3. Handover coalescing: handoverPending AtomicBoolean beside
 *    handoverInProgress. probeOrReconnectAfterHandover now
 *    accepts CONNECTED or RECONNECTING, sets pending, and the
 *    owner loops while pending (getAndSet false per cycle):
 *    rebind, probe reconnectProbeMs=3000 polling 50 ms, but
 *    break the wait early if pending re-set (newer handover)
 *    and rebind to the newest interface instead of dropping
 *    it. Answered on current socket -> CONNECTED (from
 *    RECONNECTING) + clear error + syncAgentPauseOnConnected.
 *    Unanswered -> RECONNECTING, one follow-up rebind+probe;
 *    answered -> CONNECTED + sync; still unanswered ->
 *    telemetry HANDOVER_RECONNECT_ESCALATED, teardown
 *    (preserveVoiceIntent), notice "The simulator stopped
 *    responding". teardown() resets handoverPending.
 *    Answer detection keys on the current-socket stamp reset
 *    by rebind (stale pre-handover datagrams never count).
 */
#include <algorithm>
#include <cstdint>
#include <optional>

namespace linkpoint::sitpausehandover {
inline constexpr int kPr = 373;
inline constexpr const char* kMergeShaShort = "ace173b6";
inline constexpr int64_t kSitTransitionGraceMs = 3000;
inline constexpr int64_t kSitRequestTimeoutMs = 5000;
inline constexpr int64_t kSitAutopilotTimeoutMs = 15000;
inline constexpr int64_t kStandUpLatchMs = 600;
inline constexpr int64_t kSitOnGroundLatchMs = 600;
inline constexpr int64_t kBackgroundPauseDelayMs = 10000;
inline constexpr int64_t kAgentUpdateActiveMs = 100;
inline constexpr int64_t kAgentUpdateIdleMs = 1000;
inline constexpr int64_t kAgentUpdatePausedMs = 2000;
inline constexpr int64_t kReconnectProbeMs = 3000;
inline constexpr int64_t kProbePollMs = 50;
inline constexpr int64_t kFlagStandUp = 0x10000;
inline constexpr int64_t kFlagSitOnGround = 0x20000;
/* Origin loops while handoverPending with no bound: a flapping
 * interface can starve escalation forever. Linux caps
 * consecutive coalesced follow-up cycles, then escalates. */
inline constexpr int kMaxHandoverFollowUps = 4;
inline constexpr const char* kHandoverEscalatedTelemetry =
    "HANDOVER_RECONNECT_ESCALATED";
inline constexpr const char* kHandoverNotice =
    "The simulator stopped responding";

inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,bool g,
                   bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j; }

/* D-C533-1: one monotonic domain for every sit deadline.
 * Saturating add: origin's now+duration wraps silently near
 * Long.MAX_VALUE and its 0-sentinel guard covers only the two
 * latches, not pending/request deadlines. Here deadlines are
 * optional (no sentinel ambiguity at monotonic 0 or negative
 * nanoTime values) and addition saturates. Wall clock is
 * never an input: an NTP step cannot extend or kill a latch. */
inline int64_t saturatingAdd(int64_t now, int64_t dur){
  if(dur>0 && now>INT64_MAX-dur) return INT64_MAX;
  if(dur<0 && now<INT64_MIN-dur) return INT64_MIN;
  return now+dur; }
inline std::optional<int64_t> deadlineFrom(int64_t now,int64_t dur){
  if(dur<0) dur=0;
  return saturatingAdd(now,dur); }
inline bool live(const std::optional<int64_t>& until,int64_t now){
  return until.has_value() && now<*until; }
inline bool expired(const std::optional<int64_t>& until,int64_t now){
  return until.has_value() && now>=*until; }

/* D-C533-2: sit latch / pending-transition state machine. */
struct SitLatchState {
  std::optional<bool> pendingSitState;   /* true=sit,false=stand */
  std::optional<int64_t> pendingSitUntilMs;
  std::optional<int64_t> standUpLatchUntilMs;
  std::optional<int64_t> sitOnGroundLatchUntilMs;
  std::optional<int64_t> pendingSitRequestDeadlineMs;
  bool awaitingAutoPilotArrival=false;
  bool isSeated=false;
  bool isGroundSitting=false;

  /* requestSitInternal: stand latch cleared, request deadline
   * monotonic + 5000. */
  void requestSit(int64_t now){
    standUpLatchUntilMs.reset();
    awaitingAutoPilotArrival=false;
    pendingSitRequestDeadlineMs=deadlineFrom(now,kSitRequestTimeoutMs); }
  /* onAvatarSitResponse autoPilot branch: deadline + 15000. */
  void autopilotSit(int64_t now){
    awaitingAutoPilotArrival=true;
    pendingSitRequestDeadlineMs=
        deadlineFrom(now,kSitAutopilotTimeoutMs); }
  /* NULL_UUID response: request+pending cleared, camera gone. */
  void sitRejected(){
    pendingSitRequestDeadlineMs.reset();
    awaitingAutoPilotArrival=false;
    pendingSitState.reset();
    pendingSitUntilMs.reset(); }
  /* confirmSit: both latches cleared, grace +3000, not ground. */
  void confirmSit(int64_t now){
    pendingSitRequestDeadlineMs.reset();
    awaitingAutoPilotArrival=false;
    standUpLatchUntilMs.reset();
    sitOnGroundLatchUntilMs.reset();
    pendingSitState=true;
    pendingSitUntilMs=deadlineFrom(now,kSitTransitionGraceMs);
    isGroundSitting=false; }
  /* standUpInternal: grace +3000, ground latch cleared, stand
   * latch +600, optimistic standing. */
  void standUp(int64_t now){
    pendingSitRequestDeadlineMs.reset();
    awaitingAutoPilotArrival=false;
    pendingSitState=false;
    pendingSitUntilMs=deadlineFrom(now,kSitTransitionGraceMs);
    sitOnGroundLatchUntilMs.reset();
    standUpLatchUntilMs=deadlineFrom(now,kStandUpLatchMs);
    isSeated=false; isGroundSitting=false; }
  /* sitOnGround: grace +3000, stand latch cleared, ground
   * latch +600, optimistic ground-sitting. */
  void sitOnGround(int64_t now){
    pendingSitRequestDeadlineMs.reset();
    awaitingAutoPilotArrival=false;
    pendingSitState=true;
    pendingSitUntilMs=deadlineFrom(now,kSitTransitionGraceMs);
    standUpLatchUntilMs.reset();
    sitOnGroundLatchUntilMs=deadlineFrom(now,kSitOnGroundLatchMs);
    isSeated=true; isGroundSitting=true; }

  /* effectiveControlFlags latch part: STAND_UP wins over
   * SIT_ON_GROUND (origin else-if), each only while live. */
  int64_t latchFlags(int64_t now) const {
    if(live(standUpLatchUntilMs,now)) return kFlagStandUp;
    if(live(sitOnGroundLatchUntilMs,now)) return kFlagSitOnGround;
    return 0; }
  bool anyLatchLive(int64_t now) const {
    return live(standUpLatchUntilMs,now)||
           live(sitOnGroundLatchUntilMs,now); }
  /* agentUpdateDelayMs: active 100 while controls/autopilot/
   * latch; else paused 2000 / idle 1000. */
  int64_t agentUpdateDelayMs(int64_t now,bool controlFlagsNonZero,
                             bool autoPilotActive,
                             bool agentPaused) const {
    if(controlFlagsNonZero||autoPilotActive||anyLatchLive(now))
      return kAgentUpdateActiveMs;
    return agentPaused?kAgentUpdatePausedMs:kAgentUpdateIdleMs; }
  /* stepAutoPilot/followOwnAvatar request expiry. */
  bool sitRequestExpired(int64_t now) const {
    return expired(pendingSitRequestDeadlineMs,now); }

  struct FollowResult {
    bool cancelledExpiredRequest=false;
    bool stopWalkToSitAutoPilot=false;
    bool clearSitCamera=false;
    bool adoptedSimPosture=false;
  };
  /* followOwnAvatar reconciliation. parented = own avatar has
   * a parent (seated on object); groundSitAnim = sim reports
   * ground-sit animation. simSeated = parented||groundSitAnim;
   * simGroundSitting = !parented && groundSitAnim. */
  FollowResult followOwnAvatar(int64_t now,bool parented,
                               bool groundSitAnim){
    FollowResult r;
    if(sitRequestExpired(now)){
      r.cancelledExpiredRequest=true;
      r.stopWalkToSitAutoPilot=awaitingAutoPilotArrival;
      pendingSitRequestDeadlineMs.reset();
      awaitingAutoPilotArrival=false; }
    const bool simSeated=parented||groundSitAnim;
    const bool simGroundSitting=!parented&&groundSitAnim;
    if(pendingSitState.has_value()){
      if(simSeated==*pendingSitState){
        pendingSitState.reset(); pendingSitUntilMs.reset();
        if(!simSeated) standUpLatchUntilMs.reset();
        if(simGroundSitting) sitOnGroundLatchUntilMs.reset();
        if(!parented) r.clearSitCamera=true;
        isSeated=simSeated; isGroundSitting=simGroundSitting;
        r.adoptedSimPosture=true;
      } else if(expired(pendingSitUntilMs,now)){
        /* Unconfirmed at grace expiry: BOTH latches cleared
         * (PR #373 ground-latch cleanup), sim posture adopted. */
        pendingSitState.reset(); pendingSitUntilMs.reset();
        standUpLatchUntilMs.reset();
        sitOnGroundLatchUntilMs.reset();
        if(!parented) r.clearSitCamera=true;
        isSeated=simSeated; isGroundSitting=simGroundSitting;
        r.adoptedSimPosture=true;
      }
      /* else: still in grace, optimistic posture stands. */
    } else {
      if(!simSeated) standUpLatchUntilMs.reset();
      /* Invariant: live ground latch => pending; pending null
       * means resolved, so the latch is stale and clears. */
      sitOnGroundLatchUntilMs.reset();
      if(!parented) r.clearSitCamera=true;
      isSeated=simSeated; isGroundSitting=simGroundSitting;
      r.adoptedSimPosture=true;
    }
    return r; }
};

/* D-C533-3: AgentPause/AgentResume parity state. Serial is
 * shared, starts 0, pre-increments per send, reset only on
 * teardown (c481). Actions are returned, never sent here:
 * the shell owns the circuit; a resume is only marked sent
 * by the caller actually writing it (origin clears
 * _agentPaused before/without confirming the send in
 * syncAgentPauseOnConnected, and circuit?.send silently
 * drops it when the circuit is gone -- not copied: callers
 * use confirmResumeSent/confirmPauseSent). */
enum class Conn { Disconnected, Connecting, Connected,
                  Reconnecting, LoggingOut };
struct PauseAction {
  bool sendPause=false;
  bool sendResume=false;
  bool sendAgentUpdate=false;
  int64_t serial=0;          /* valid when send* is true */
  bool timerArmed=false;
};
struct PauseState {
  bool inForeground=true;
  bool agentPaused=false;
  bool timerArmed=false;
  std::optional<int64_t> timerDeadlineMs;
  int64_t pauseSerial=0;
  bool resumeOwed=false;     /* paused, resume not yet sent */
  bool pauseOwed=false;

  int64_t idleIntervalMs() const {
    return agentPaused?kAgentUpdatePausedMs:kAgentUpdateIdleMs; }
  void cancelTimer(){ timerArmed=false; timerDeadlineMs.reset(); }
  void armTimer(int64_t now){
    timerArmed=true;
    timerDeadlineMs=deadlineFrom(now,kBackgroundPauseDelayMs); }

  /* setForeground. Foreground+CONNECTED+paused -> resume owed
   * (+AgentUpdate after it). Foreground outside CONNECTED
   * keeps agentPaused (PR #373): resume stays owed for the
   * RECONNECTING->CONNECTED sync. Background arms the 10 s
   * timer only if unpaused, none live, CONNECTED; repeat
   * background calls never duplicate or extend it. */
  PauseAction setForeground(bool fg,Conn conn,int64_t now){
    PauseAction a; inForeground=fg;
    if(fg){
      cancelTimer();
      if(conn==Conn::Connected&&agentPaused){
        resumeOwed=true; a.sendResume=true;
        a.sendAgentUpdate=true; a.serial=pauseSerial+1;
      }
    } else if(!agentPaused&&!timerArmed&&conn==Conn::Connected){
      armTimer(now);
    }
    a.timerArmed=timerArmed; return a; }

  /* Background timer firing (shell QTimer at the deadline;
   * origin polls 10-100 ms -- not copied, c481). Fires once:
   * still background, unpaused, CONNECTED, deadline reached. */
  PauseAction timerFired(Conn conn,int64_t now){
    PauseAction a;
    if(!timerArmed||inForeground||agentPaused||
       conn!=Conn::Connected||!expired(timerDeadlineMs,now)){
      a.timerArmed=timerArmed; return a; }
    cancelTimer(); pauseOwed=true;
    a.sendPause=true; a.serial=pauseSerial+1;
    a.timerArmed=false; return a; }

  /* resetAgentPauseState: NEW circuit only (login, teleport
   * completion, connectToRegion). Never on rebind (PR #373).
   * If the sim was left paused on the old circuit the caller
   * must still resume on the new one: resumeOwed survives. */
  PauseAction resetForNewCircuit(bool rescheduleIfBackgrounded,
                                 Conn conn,int64_t now){
    PauseAction a; cancelTimer();
    if(agentPaused) resumeOwed=true;
    agentPaused=false; pauseOwed=false;
    if(rescheduleIfBackgrounded&&!inForeground&&
       conn==Conn::Connected) armTimer(now);
    a.timerArmed=timerArmed; return a; }

  /* rebindActiveTransport pause part (same circuit, new
   * socket): background preserves agentPaused parity exactly
   * (timer armed only if unpaused/none/CONNECTED); foreground
   * cancels timer and owes AgentResume if paused, sent
   * between UseCircuitCode and AgentUpdate. */
  PauseAction onRebind(Conn conn,int64_t now){
    PauseAction a;
    if(inForeground){
      cancelTimer();
      if(agentPaused){ resumeOwed=true; a.sendResume=true;
                       a.serial=pauseSerial+1; }
    } else if(!agentPaused&&!timerArmed&&conn==Conn::Connected){
      armTimer(now);
    }
    a.timerArmed=timerArmed; return a; }

  /* syncAgentPauseOnConnected: every RECONNECTING->CONNECTED.
   * No-op unless actually CONNECTED. Foreground: cancel
   * timer, resume+update if paused. Background: arm timer if
   * unpaused and none live; paused stays paused (parity). */
  PauseAction syncOnConnected(Conn conn,int64_t now){
    PauseAction a;
    if(conn!=Conn::Connected){ a.timerArmed=timerArmed; return a; }
    if(inForeground){
      cancelTimer();
      if(agentPaused){ resumeOwed=true; a.sendResume=true;
                       a.sendAgentUpdate=true;
                       a.serial=pauseSerial+1; }
    } else if(!agentPaused&&!timerArmed){
      armTimer(now);
    }
    a.timerArmed=timerArmed; return a; }

  /* Caller confirmations: serial advances and flags clear
   * only once the reliable message is actually queued.
   * Resume clearing re-checks foreground (origin: clear only
   * if still foreground at send completion; if backgrounded
   * meanwhile the sim is resumed but agentPaused parity is
   * kept and the background timer re-arms via setForeground
   * once unpaused... here: keep paused=false only when
   * foreground, else keep paused=true and arm nothing --
   * the next background setForeground/sync re-arms). */
  void confirmPauseSent(){
    if(!pauseOwed) return;
    pauseOwed=false; agentPaused=true; ++pauseSerial; }
  void confirmResumeSent(int64_t now){
    if(!resumeOwed) return;
    resumeOwed=false; ++pauseSerial;
    if(inForeground){ agentPaused=false; }
    else { agentPaused=true; if(!timerArmed) armTimer(now); } }
  /* Send failed / circuit gone: owed flags persist so the
   * next rebind/sync retries instead of losing parity. */
  void sendFailed(){ /* intentionally no state change */ }

  void teardown(){
    cancelTimer(); agentPaused=false;
    resumeOwed=false; pauseOwed=false; pauseSerial=0; }
};

/* D-C533-4: handover coalescing. One owner runs probe cycles;
 * overlapping requests set pending and are coalesced into a
 * follow-up cycle on the newest interface, breaking the
 * active probe wait early. Bounded follow-ups (origin:
 * unbounded while-pending loop). */
enum class HandoverRequest { Rejected, StartOwner, Coalesced };
enum class ProbeWait { Continue, BreakForPending, Answered,
                       TimedOut, Aborted };
enum class HandoverStep { FollowUpRebind, ConnectedSyncPause,
                          EnterReconnectingRetry,
                          EscalateTeardown, Stop };
struct HandoverState {
  bool inProgress=false;
  bool pending=false;
  int followUpsUsed=0;

  /* probeOrReconnectAfterHandover entry: CONNECTED or
   * RECONNECTING only. Sets pending even when coalescing so
   * the owner picks it up; rejected states set nothing. */
  HandoverRequest request(Conn conn){
    if(conn!=Conn::Connected&&conn!=Conn::Reconnecting)
      return HandoverRequest::Rejected;
    pending=true;
    if(inProgress) return HandoverRequest::Coalesced;
    inProgress=true; return HandoverRequest::StartOwner; }
  /* Owner cycle start: consume pending (getAndSet false). */
  bool consumePending(){
    bool p=pending; pending=false; return p; }
  bool shouldBreakProbe() const { return pending; }
  void ownerDone(){ inProgress=false; }
  void teardown(){ pending=false; inProgress=false;
                   followUpsUsed=0; }

  /* Probe wait loop decision (50 ms poll in origin; shell
   * uses a QTimer + socket-answer signal, same outcomes).
   * answered = datagram on the CURRENT socket stamp only. */
  ProbeWait probeWait(int64_t now,int64_t deadlineMs,Conn conn,
                      bool answeredOnCurrentSocket) const {
    if(pending) return ProbeWait::BreakForPending;
    if(answeredOnCurrentSocket) return ProbeWait::Answered;
    if(conn!=Conn::Connected&&conn!=Conn::Reconnecting)
      return ProbeWait::Aborted;
    if(now>=deadlineMs) return ProbeWait::TimedOut;
    return ProbeWait::Continue; }
  int64_t probeDeadline(int64_t now) const {
    return saturatingAdd(now,kReconnectProbeMs); }

  /* After first probe: pending -> follow-up (bounded);
   * answered -> CONNECTED+sync; invalid state -> stop;
   * else RECONNECTING + one retry rebind/probe. */
  HandoverStep afterFirstProbe(Conn conn,bool answered){
    if(pending){
      if(followUpsUsed>=kMaxHandoverFollowUps){
        pending=false; return HandoverStep::EscalateTeardown; }
      ++followUpsUsed; return HandoverStep::FollowUpRebind; }
    if(answered){ followUpsUsed=0;
                  return HandoverStep::ConnectedSyncPause; }
    if(conn!=Conn::Connected&&conn!=Conn::Reconnecting)
      return HandoverStep::Stop;
    return HandoverStep::EnterReconnectingRetry; }
  /* After retry probe: pending -> follow-up (bounded);
   * answered -> CONNECTED+sync; disconnected/logging-out ->
   * stop quietly; else escalate (teardown preserve voice +
   * notice). Origin checks rebound&&answered; a failed
   * rebind with a stale answer stamp must not count. */
  HandoverStep afterRetryProbe(Conn conn,bool rebound,
                               bool answered){
    if(pending){
      if(followUpsUsed>=kMaxHandoverFollowUps){
        pending=false; return HandoverStep::EscalateTeardown; }
      ++followUpsUsed; return HandoverStep::FollowUpRebind; }
    if(rebound&&answered){ followUpsUsed=0;
                  return HandoverStep::ConnectedSyncPause; }
    if(conn==Conn::Disconnected||conn==Conn::LoggingOut)
      return HandoverStep::Stop;
    return HandoverStep::EscalateTeardown; }
};

/* D-C533-5: RECONNECTING->CONNECTED transition sites that
 * must run syncAgentPauseOnConnected (origin: handover probe
 * answered, retry answered, unresponsive-circuit recovery,
 * incoming-message collector). Any other transition does not
 * sync; a fresh login/connect uses resetForNewCircuit. */
enum class ConnectedVia { HandoverProbe, HandoverRetry,
                          UnresponsiveRecovery, IncomingCollector,
                          FreshLogin, Teleport };
inline bool syncPauseOnTransition(Conn from,Conn to,ConnectedVia via){
  if(from!=Conn::Reconnecting||to!=Conn::Connected) return false;
  return via==ConnectedVia::HandoverProbe||
         via==ConnectedVia::HandoverRetry||
         via==ConnectedVia::UnresponsiveRecovery||
         via==ConnectedVia::IncomingCollector; }

/* D-C533-6: rebind send order (origin): UseCircuitCode,
 * AgentResume (foreground+paused only), AgentUpdate with
 * effective flags, StartPingCheck, child AgentUpdate flags 0.
 * Resume never precedes UseCircuitCode on the new socket. */
enum class RebindSend { UseCircuitCode, AgentResume, AgentUpdate,
                        StartPingCheck, ChildAgentUpdate };
inline bool rebindOrderOk(const RebindSend* seq,int n,bool resume){
  const RebindSend withResume[]={RebindSend::UseCircuitCode,
    RebindSend::AgentResume,RebindSend::AgentUpdate,
    RebindSend::StartPingCheck,RebindSend::ChildAgentUpdate};
  const RebindSend without[]={RebindSend::UseCircuitCode,
    RebindSend::AgentUpdate,RebindSend::StartPingCheck,
    RebindSend::ChildAgentUpdate};
  const RebindSend* want=resume?withResume:without;
  int wantN=resume?5:4;
  if(!seq||n!=wantN) return false;
  for(int i=0;i<n;i++) if(seq[i]!=want[i]) return false;
  return true; }

/* D-C533-7: Linux translation. Monotonic source CLOCK_BOOTTIME
 * (includes suspend; QElapsedTimer/CLOCK_MONOTONIC excludes
 * it and would stretch latches/pause across suspend -- c481).
 * Foreground = applicationState Active AND >=1 visible,
 * non-minimised, non-tray-hidden window; logind
 * PrepareForSleep / screen lock = background. Handover
 * trigger = QNetworkInformation reachability/interface
 * change (NetworkManager), coalesced here, never one probe
 * per interface flap. Timers: single precise QTimer armed to
 * the next deadline (pause, probe, latch), no 50 ms polling.
 * Keyboard-first: sit/stand keybinds unchanged, focus loss
 * never stands the avatar up. AT-SPI announces paused/
 * resumed/reconnecting. No new XDG keys: pause/handover are
 * session state, never persisted (a persisted agentPaused
 * must never be trusted on next login). Contract-only until
 * Qt6 session + base .so land (U-66/U-67). */
inline constexpr const char* kClockSource = "CLOCK_BOOTTIME";
inline constexpr bool kPersistPauseState = false;
inline constexpr bool kPersistHandoverState = false;

}  // namespace linkpoint::sitpausehandover
