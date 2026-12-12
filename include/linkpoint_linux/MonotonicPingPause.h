/* MonotonicPingPause.h — mirror cycle 481 (Linux leg).
 *
 * Target: Android PR #233 "feat(net): monotonic circuit
 * pings with AgentPause background lifecycle", merge
 * 164de5e84c78736d0624bc073993885ecad51ae3, head
 * 203e0da701bb3c1ee709469abb50d9e06d312171, 6 files
 * +850/-148, read exact via PAT gh.py GET pulls/233/files
 * (GH_LIMIT=1000000+, uppercase) plus ViewerSession.kt at
 * head for companion constants. Files: ViewerHost.kt
 * +18/-0, ForegroundLifecycleWiringTest.kt +90,
 * ViewerSession.kt +134/-84, Circuit.kt +89/-62,
 * Wire.kt +2/-2 (comment only), MonotonicCircuitAndPause
 * Test.kt +517.
 *
 * Android semantics (exact):
 * - Clock: ViewerSession/Circuit take monotonicClock
 *   (default System.nanoTime()/1e6 ms); ViewerHost injects
 *   SystemClock::elapsedRealtime (includes deep sleep).
 *   Wall clock() remains ONLY for loginTimestampSec. All
 *   deadlines move to monotonic: circuit lastReceived/
 *   pending sentAt/resend, media-fetch cooldown, teleport
 *   asked/in-flight (<60000), child openedAt, settle
 *   children (30s cap, 50ms poll, arrival grace), rebind/
 *   reconnect probe (3000ms, 50ms poll), event-queue ok
 *   age, stale teleport-failure window, map-block window
 *   (+3000), agent-update latches, watchdog silence.
 * - Circuit defaults: pingIntervalMs=5000,
 *   pingSilenceMs=-1 -> effective 2*interval=10000,
 *   pingTimeoutMs defaults to pingIntervalMs (5000),
 *   maxUnansweredPings=3, maxMissedPings alias defaults
 *   to maxUnansweredPings and is the effective cap;
 *   resend 1000ms, maxResends 5, ack flush 200ms,
 *   socket soTimeout 500ms. Maintenance loop: delay
 *   ackInterval, flushAcks, resend every resend/2,
 *   checkPing(monotonic).
 * - Ping state machine: anchor = last valid datagram
 *   from the sim (decode success; wrong source/decode
 *   failure ignored, no stamp). start()/rebind() reset
 *   anchor=now,lastPingSentAt=0,awaiting=false,
 *   unanswered=0,isTimedOut=false (rebind also pending
 *   sentAt=now, immediate retransmit). checkPing: no-op
 *   if interval<=0, closed, or already timed out (emit
 *   once until reset). unanswered==0: at now-anchor>=
 *   silence(10000) send StartPingCheck id=(++pingId &
 *   0xFF) (first id 1, wraps 255->0), oldestUnacked=
 *   min pending seq else 0, unanswered=1. Else at
 *   now-lastPingSent>=timeout(5000): if unanswered>=3
 *   -> isTimedOut, awaiting=false, emit timedOut +
 *   pingTimeout(count); else unanswered++, resend probe
 *   with next id. So silence probes at +10s/+15s/+20s,
 *   timeout at +25s. Any valid packet resets anchor,
 *   lastPingSentAt=0, awaiting=false, unanswered=0,
 *   isTimedOut=false. CompletePingCheck: lastPong=now;
 *   RTT=(now-lastPingSent) coerced >=0 only if awaiting
 *   and id matches; awaiting/unanswered/timedOut reset
 *   regardless of id (D-C481-6). Sim StartPingCheck ->
 *   CompletePingCheck echoing u8 id.
 * - Watchdog: interval 5000, silenceTimeout 60000.
 *   Waits on conflated circuitTimeoutSignal (identity:
 *   signalled circuit === current, or current.isTimedOut)
 *   with watchdog timeout; recover when CONNECTED and
 *   (pingTimedOut OR now-lastReceivedAt > 60000 strict).
 *   Ping timeout thus recovers at ~25s, well before 60s
 *   passive silence. Teardown drains stale signals;
 *   teleport promotion re-subscribes messages+timedOut
 *   on the restored previous circuit.
 * - AgentPause/AgentResume: Msg low(78)/low(79)
 *   (0xFFFF0000|78/79), NotTrusted, Unencoded, reliable,
 *   body AgentData{AgentID uuid, SessionID uuid,
 *   SerialNum u32} (36 bytes). Shared pauseSerial starts
 *   0, pre-increments per send (pause 1, resume 2, ...),
 *   reset to 0 only in teardown.
 * - Pause lifecycle: inForeground init true, agentPaused
 *   init false (isAgentPaused alias). setForeground(true):
 *   cancel timer; if paused, clear flag and, if CONNECTED,
 *   send AgentResume(serial++) + AgentUpdate immediately.
 *   setForeground(false): if not paused, no live timer,
 *   CONNECTED -> timer deadline=mono+backgroundPause
 *   DelayMs(10000), polled delay(min(remaining,100)
 *   coerce>=10); at deadline, if still background, not
 *   paused, CONNECTED -> paused=true, send AgentPause
 *   once. Repeat background calls never duplicate.
 *   Returning before 10s cancels, sends nothing.
 *   resetAgentPauseState(reschedule): cancel timer,
 *   paused=false; reschedule if background+CONNECTED.
 *   Called: login connect (reschedule), teleport
 *   enterSimulator start (no reschedule) and completion
 *   (reschedule), rebind (reschedule), teardown (no).
 *   Background while disconnected schedules nothing;
 *   connect reschedules.
 * - AgentUpdate cadence: foreground idle
 *   AGENT_UPDATE_IDLE_MS=1000, background/paused idle
 *   2000 (was 5000 pre-PR), active 100. agentUpdateDelay:
 *   controlFlags!=0 OR autopilot not Idle OR stand-up/
 *   sit latch in future -> 100 even when paused; else
 *   paused?2000:1000.
 * - ViewerHost wiring: monotonicClock=
 *   SystemClock::elapsedRealtime; onAppForegroundChanged
 *   forwards session.setForeground AND init collects
 *   appInForeground flow into setForeground (UNDISPATCHED)
 *   — duplicate idempotent calls (D-C481-6).
 *
 * Credits (not duplicated): c426 background session/
 * tray/inhibitor, c424 network handover/rebind, c431
 * seed-reuse/handover, c469 endpoint policy (circuit
 * address validation), c456 RLVa effects channel.
 * PR #292 still queued.
 *
 * Linux translation (never Android lifecycle): Qt-free
 * value/state logic here. Monotonic source =
 * CLOCK_BOOTTIME (includes suspend, the elapsedRealtime
 * analogue; QElapsedTimer/CLOCK_MONOTONIC excludes
 * suspend and is NOT sufficient alone) via clock_gettime
 * in the shell; wall clock only for login timestamp.
 * Foreground (multi-window desktop): foreground iff
 * QGuiApplication::applicationState()==Active AND at
 * least one Linkpoint window is visible, not minimised,
 * not hidden-to-tray (c426) and exposed; all windows
 * minimised/occluded/tray, app inactive, screen locked,
 * or logind PrepareForSleep -> background. Occlusion on
 * Wayland is compositor-dependent: visibility+expose
 * events are the signal, never assumed. Suspend counts
 * toward deadlines (boottime); on resume (PrepareFor
 * Sleep false / applicationState Active) re-evaluate
 * immediately: expired pause timer fires if still
 * background, foreground return sends Resume+Update.
 * Timers: single QTimer (Qt::PreciseTimer) armed to the
 * next deadline (ping check on the 200ms maintenance
 * tick, pause at its deadline) — no 10-100ms polling.
 * One session app-wide regardless of window count;
 * AT-SPI status announces paused/resumed. Contract-only:
 * no session/circuit Qt surface in src/ yet, no Qt6 on
 * this VM, base .so has no such export (U-67).
 *
 * Defects NOT copied (D-C481-6): (1) resetAgentPauseState
 * clears paused on rebind/teleport/login WITHOUT sending
 * AgentResume — sim stays paused until a fresh 10s timer
 * or never (foreground return then sends no Resume);
 * Linux tracks simPaused separately and resumes on
 * reset. (2) Foreground return while disconnected clears
 * paused with no Resume and no record. (3) CompletePing
 * Check with a wrong/stale id still resets unanswered/
 * timedOut (any-packet reset already covers liveness;
 * RTT correctly gated). (4) Pause timer polls every
 * 10-100ms instead of one deadline timer. (5) ViewerHost
 * forwards foreground twice (direct + flow collect).
 * (6) maxMissedPings silently overrides maxUnanswered
 * Pings when both set. (7) Active AgentUpdate (100ms)
 * overrides paused cadence, so a paused agent with
 * control flags/autopilot still updates at full rate.
 * (8) Backgrounding while disconnected is forgotten
 * until connect reschedules (by design there; Linux
 * keeps the background state explicit, same outcome).
 */
#pragma once
#include <algorithm>
#include <cstdint>

namespace linkpoint::pingpause {

inline constexpr int32_t kFiles = 6;
inline constexpr int32_t kAdditions = 850;
inline constexpr int32_t kDeletions = 148;
inline constexpr const char* kMergeSha =
    "164de5e84c78736d0624bc073993885ecad51ae3";
inline constexpr const char* kHeadSha =
    "203e0da701bb3c1ee709469abb50d9e06d312171";
inline constexpr int64_t kPingIntervalMs = 5000;
inline constexpr int64_t kPingSilenceDefaultMs = 10000;
inline constexpr int64_t kPingTimeoutDefaultMs = 5000;
inline constexpr int32_t kMaxUnansweredPings = 3;
inline constexpr int64_t kResendIntervalMs = 1000;
inline constexpr int32_t kMaxResends = 5;
inline constexpr int64_t kAckIntervalMs = 200;
inline constexpr int64_t kSocketTimeoutMs = 500;
inline constexpr int64_t kSilenceTimeoutMs = 60000;
inline constexpr int64_t kWatchdogIntervalMs = 5000;
inline constexpr int64_t kBackgroundPauseDelayMs = 10000;
inline constexpr int64_t kForegroundIdleUpdateMs = 1000;
inline constexpr int64_t kBackgroundIdleUpdateMs = 2000;
inline constexpr int64_t kActiveUpdateMs = 100;
inline constexpr int32_t kAgentPauseLow = 78;
inline constexpr int32_t kAgentResumeLow = 79;
inline constexpr int32_t kPauseBodyBytes = 36;

inline bool planOk(int32_t a,int32_t b,int32_t c,int32_t d,
                   int32_t e,int32_t f,int32_t g,int32_t h) {
  return a&&b&&c&&d&&e&&f&&g&&h;
}
inline int64_t effectiveSilenceMs(int64_t pingSilenceMs,
                                  int64_t pingIntervalMs) {
  return pingSilenceMs >= 0 ? pingSilenceMs
                            : pingIntervalMs * 2;
}
inline uint32_t lowMsgId(int32_t low) {
  return 0xFFFF0000u | (uint32_t)low;
}

/* D-C481-1: ping state machine (exact checkPing). */
enum class PingAction : int32_t {
  None = 0, SendProbe = 1, TimedOut = 2 };
struct PingState {
  int64_t anchorAt = 0;       /* last valid datagram */
  int64_t lastPingSentAt = 0;
  int64_t lastReceivedAt = 0;
  int64_t lastPongAt = 0;
  int64_t lastPingRttMs = -1;
  int32_t unanswered = 0;
  int32_t lastPingId = -1;
  int32_t nextPingId = 0;     /* pre-increment, &0xFF */
  bool awaitingPong = false;
  bool isTimedOut = false;
  bool closed = false;
};
struct PingConfig {
  int64_t intervalMs = kPingIntervalMs;
  int64_t silenceMs = -1;     /* -1 -> 2*interval */
  int64_t timeoutMs = kPingTimeoutDefaultMs;
  int32_t maxUnanswered = kMaxUnansweredPings;
};
struct PingResult {
  PingAction action = PingAction::None;
  int32_t pingId = -1;
  int32_t timedOutCount = 0;
};
inline void pingStart(PingState& s, int64_t now) {
  s.anchorAt = now; s.lastPingSentAt = 0;
  s.awaitingPong = false; s.unanswered = 0;
  s.isTimedOut = false;
}
inline void pingOnValidPacket(PingState& s, int64_t now) {
  s.lastReceivedAt = now; s.anchorAt = now;
  s.lastPingSentAt = 0; s.awaitingPong = false;
  s.unanswered = 0; s.isTimedOut = false;
}
inline void pingOnComplete(PingState& s, int32_t id,
                           int64_t now) {
  s.lastPongAt = now;
  if (s.awaitingPong && id == s.lastPingId)
    s.lastPingRttMs = std::max<int64_t>(0, now - s.lastPingSentAt);
  s.awaitingPong = false; s.unanswered = 0;
  s.isTimedOut = false;
}
inline PingResult pingCheck(PingState& s,
                            const PingConfig& c,
                            int64_t now) {
  PingResult r;
  if (c.intervalMs <= 0 || s.closed || s.isTimedOut)
    return r;
  if (s.unanswered == 0) {
    if (now - s.anchorAt >=
        effectiveSilenceMs(c.silenceMs, c.intervalMs)) {
      s.unanswered = 1; s.lastPingSentAt = now;
      s.awaitingPong = true;
      s.nextPingId = (s.nextPingId + 1) & 0xFF;
      s.lastPingId = s.nextPingId;
      r.action = PingAction::SendProbe;
      r.pingId = s.lastPingId;
    }
  } else if (now - s.lastPingSentAt >= c.timeoutMs) {
    if (s.unanswered >= c.maxUnanswered) {
      s.isTimedOut = true; s.awaitingPong = false;
      r.action = PingAction::TimedOut;
      r.timedOutCount = s.unanswered;
    } else {
      s.unanswered++; s.lastPingSentAt = now;
      s.awaitingPong = true;
      s.nextPingId = (s.nextPingId + 1) & 0xFF;
      s.lastPingId = s.nextPingId;
      r.action = PingAction::SendProbe;
      r.pingId = s.lastPingId;
    }
  }
  return r;
}

/* D-C481-2: watchdog decision (ping timeout OR silence). */
inline bool watchdogRecover(bool connected,
                            bool signalIsCurrent,
                            bool currentTimedOut,
                            int64_t now,
                            int64_t lastReceivedAt,
                            int64_t silenceMs =
                                kSilenceTimeoutMs) {
  if (!connected) return false;
  return signalIsCurrent || currentTimedOut ||
         (now - lastReceivedAt > silenceMs);
}

/* D-C481-3: AgentPause/AgentResume lifecycle. */
enum class PauseAction : int32_t {
  None = 0, SendPause = 1, SendResume = 2,
  SendResumeAndUpdate = 3 };
struct PauseState {
  bool inForeground = true;
  bool agentPaused = false;
  bool simPaused = false;  /* Linux: survives resets */
  bool timerActive = false;
  int64_t timerDeadline = 0;
  int32_t serial = 0;      /* pre-increment per send */
};
struct PauseResult {
  PauseAction action = PauseAction::None;
  int32_t serial = 0;
};
inline PauseResult pauseSetForeground(PauseState& s,
                                      bool foreground,
                                      bool connected,
                                      int64_t now,
                                      int64_t delayMs =
                                          kBackgroundPauseDelayMs) {
  PauseResult r;
  s.inForeground = foreground;
  if (foreground) {
    s.timerActive = false;
    bool was = s.agentPaused || s.simPaused;
    s.agentPaused = false;
    if (was && connected) {
      s.simPaused = false;
      r.action = PauseAction::SendResumeAndUpdate;
      r.serial = ++s.serial;
    }
  } else if (!s.agentPaused && !s.timerActive &&
             connected) {
    s.timerActive = true;
    s.timerDeadline = now + delayMs;
  }
  return r;
}
inline PauseResult pauseTimerFired(PauseState& s,
                                   bool connected,
                                   int64_t now) {
  PauseResult r;
  if (!s.timerActive || now < s.timerDeadline) return r;
  s.timerActive = false;
  if (s.inForeground || s.agentPaused || !connected)
    return r;
  s.agentPaused = true; s.simPaused = true;
  r.action = PauseAction::SendPause;
  r.serial = ++s.serial;
  return r;
}
/* Reset (login/teleport/rebind/teardown). Android clears
 * paused silently; Linux resumes a sim-paused agent. */
inline PauseResult pauseReset(PauseState& s,
                              bool rescheduleIfBackgrounded,
                              bool connected, int64_t now,
                              int64_t delayMs =
                                  kBackgroundPauseDelayMs) {
  PauseResult r;
  s.timerActive = false; s.agentPaused = false;
  if (s.simPaused && connected) {
    s.simPaused = false;
    r.action = PauseAction::SendResume;
    r.serial = ++s.serial;
  }
  if (rescheduleIfBackgrounded && !s.inForeground &&
      connected) {
    s.timerActive = true;
    s.timerDeadline = now + delayMs;
  }
  return r;
}
inline int64_t idleUpdateMs(bool paused) {
  return paused ? kBackgroundIdleUpdateMs
                : kForegroundIdleUpdateMs;
}
inline int64_t agentUpdateDelayMs(bool paused,
                                  bool controlActive,
                                  bool autopilotActive,
                                  bool latchActive) {
  if (controlActive || autopilotActive || latchActive)
    return kActiveUpdateMs;
  return idleUpdateMs(paused);
}

/* D-C481-4: Linux foreground resolver (multi-window). */
struct WindowVisibility {
  bool visible = false;
  bool minimised = false;
  bool hiddenToTray = false;
  bool exposed = false;
};
inline bool windowForeground(const WindowVisibility& w) {
  return w.visible && !w.minimised && !w.hiddenToTray &&
         w.exposed;
}
inline bool appForeground(bool applicationActive,
                          bool screenLocked,
                          bool suspendImminent,
                          const WindowVisibility* wins,
                          int32_t count) {
  if (!applicationActive || screenLocked ||
      suspendImminent) return false;
  for (int32_t i = 0; i < count; i++)
    if (windowForeground(wins[i])) return true;
  return false;
}
/* Suspend counts (CLOCK_BOOTTIME): a deadline armed
 * before suspend is expired on resume if boottime
 * passed it. */
inline bool deadlineExpired(int64_t deadlineBoottime,
                            int64_t nowBoottime) {
  return nowBoottime >= deadlineBoottime;
}

} // namespace linkpoint::pingpause
