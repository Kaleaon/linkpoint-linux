/* GroundSitTeleportQueuePolicy — cycle 777.
 * Origin: Android af0bbf05 "queue ground
 * sit requested during a teleport for
 * arrival" (Publish #646). Newest deltas
 * this cycle were trivial (Android build
 * verification metadata; Apple l10n lint
 * + test imports), so queued parity lands.
 * Android exact: sendTeleportRequest
 * clears a still-unconfirmed pending
 * GROUND sit (arrival is standing), so a
 * pending GROUND surviving to the arrival
 * reset can only be a sit requested
 * DURING the teleport;
 * resetNavigationAndSitState converts
 * that into pendingGroundSitAfterStand
 * instead of dropping it; followOwnAvatar
 * re-sits once no destination handoff is
 * in flight; session reset clears the
 * queue; while queued, manual teleport /
 * lure and stand / re-press sit treat it
 * as seated under @unsit=n. MockGrid
 * arrival-standing is a test fixture, not
 * mirrored. Linux gap grep-verified:
 * c724 arm + c591 locks + SitPause
 * latches existed, none of this queue.
 * Translated: Qt6 desktop mouse+keyboard
 * over base linuxX64/linuxArm64 C ABI
 * (lp_c777_groundsittp_*); no protocol
 * behaviour invented.
 * Queued: stale-swimming 11fbea72, PiP
 * l10n 6313d525, Apple bearing-badge
 * f6e63b02.
 *
 * D-C777-1 pre-teleport: a teleport
 *   request clears pending GROUND target
 *   + deadline + ground latch only;
 *   object pending is a distinct target,
 *   untouched by this rule. A cancelled
 *   teleport with no session sends
 *   nothing and clears nothing.
 * D-C777-2 arrival: reset with
 *   clearSeatedState queues iff pending
 *   is GROUND (assignment, never OR: a
 *   non-ground / no-clear reset unqueues);
 *   pending request + latches clear.
 *   Session reset then clears the queue:
 *   it is not an arrival, no leak into
 *   the next session.
 * D-C777-3 queued-as-seated: manual
 *   teleport/lure and stand/re-press sit
 *   block iff (seated || parented ||
 *   queued) && !canUnsit; scripted force
 *   teleport still executes; re-press
 *   while queued never stands/toggles.
 * D-C777-4 re-sit + consumer: fire iff
 *   queued && !simSeated && no handoff
 *   destination in flight; firing
 *   consumes the queue exactly once,
 *   handoff retains it, sim-seated
 *   consumes without re-sit. Qt KEY-only
 *   polite AT-SPI, counters, teardown
 *   clears queue and refuses.
 * Defects not copied: during-teleport
 * sit silently lost after true return;
 * pre-teleport sit carried across;
 * queue leaking across sessions; manual
 * teleport/lure escaping @unsit=n in
 * arrival window; re-press standing;
 * re-sit into in-flight handoff; force
 * teleport blocked; English literals.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::groundsittp {

inline constexpr int kCycle = 777;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "ground_sit_teleport_queue_status";
inline constexpr const char* kStatusKey =
    "shell.rlva.ground_sit_teleport_queue_status";
inline constexpr const char* kQueuedKey =
    "ground_sit_queued_for_arrival";
inline constexpr const char* kClearedPreKey =
    "ground_sit_cleared_pre_teleport";
inline constexpr const char* kBlockedKey =
    "ground_sit_queued_unsit_blocked";
inline constexpr const char* kResitKey =
    "ground_sit_resit_on_arrival";

enum class PendingTarget : int {
  kNone = 0, kGround = 1, kObject = 2
};
enum class Reason : int {
  kQueued = 0, kClearedPreTeleport = 1,
  kUnsitBlocked = 2, kResit = 3
};

struct State {
  PendingTarget pending = PendingTarget::kNone;
  int64_t pendingUntilMs = 0;
  int64_t groundLatchUntilMs = 0;
  int64_t standLatchUntilMs = 0;
  bool pendingRequest = false;
  bool queuedAfterStand = false;
  bool seated = false;
};

/* D-C777-1: returns true iff a request is sent. */
inline bool sendTeleportRequest(
    State& s, bool teleportCancelled,
    bool hasTeleportSession) {
  if (teleportCancelled && !hasTeleportSession)
    return false;
  if (s.pending == PendingTarget::kGround) {
    s.pending = PendingTarget::kNone;
    s.pendingUntilMs = 0;
    s.groundLatchUntilMs = 0;
  }
  return true;
}

/* Sit requested (possibly during teleport):
 * latch seated synchronously, Android exact. */
inline bool requestGroundSit(State& s,
                             int64_t untilMs) {
  s.pending = PendingTarget::kGround;
  s.pendingUntilMs = untilMs;
  s.groundLatchUntilMs = untilMs;
  s.pendingRequest = true;
  s.seated = true;
  return true;
}

/* D-C777-2: arrival / navigation reset. */
inline bool resetNavigationAndSitState(
    State& s, bool clearSeatedState) {
  s.pendingRequest = false;
  s.queuedAfterStand =
      clearSeatedState &&
      s.pending == PendingTarget::kGround;
  s.standLatchUntilMs = 0;
  s.groundLatchUntilMs = 0;
  if (clearSeatedState) {
    s.seated = false;
    s.pending = PendingTarget::kNone;
    s.pendingUntilMs = 0;
  }
  return s.queuedAfterStand;
}

/* D-C777-2: session reset is not arrival. */
inline void sessionReset(State& s) {
  resetNavigationAndSitState(s, true);
  s.queuedAfterStand = false;
}

/* D-C777-3: queued counts as seated. */
inline bool committedSeated(bool seated,
                            bool parented,
                            bool queued) {
  return seated || parented || queued;
}
inline bool manualTeleportAllowed(
    bool seated, bool parented, bool queued,
    bool canUnsit) {
  return !(committedSeated(seated, parented,
                           queued) &&
           !canUnsit);
}
inline bool lureAllowed(bool seated, bool parented,
                        bool queued, bool canUnsit) {
  return manualTeleportAllowed(seated, parented,
                               queued, canUnsit);
}
/* Scripted @tpto=force executes regardless. */
inline bool forceTeleportAllowed(bool seated,
                                 bool parented,
                                 bool queued,
                                 bool canUnsit) {
  (void)seated; (void)parented;
  (void)queued; (void)canUnsit;
  return true;
}
enum class PressVerdict : int {
  kStandAllowed = 0, kUnsitBlocked = 1,
  kQueuedNoToggle = 2
};
inline PressVerdict pressSitOrStand(
    bool seated, bool parented, bool queued,
    bool canUnsit) {
  if (queued && !canUnsit)
    return PressVerdict::kQueuedNoToggle;
  if (committedSeated(seated, parented, queued) &&
      !canUnsit)
    return PressVerdict::kUnsitBlocked;
  return PressVerdict::kStandAllowed;
}

/* D-C777-4: arrival re-sit gate, once only. */
inline bool followOwnAvatar(State& s, bool simSeated,
                            bool handoffInFlight) {
  if (!s.queuedAfterStand) return false;
  if (simSeated) {
    s.queuedAfterStand = false;
    return false;
  }
  if (handoffInFlight) return false;
  s.queuedAfterStand = false;
  return true; /* shouldStartGroundSit */
}

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kQueued: return kQueuedKey;
    case Reason::kClearedPreTeleport:
      return kClearedPreKey;
    case Reason::kUnsitBlocked: return kBlockedKey;
    case Reason::kResit: return kResitKey;
  }
  return kQueuedKey;
}

inline bool groundSitTeleportQueueOk777() {
  State pre; requestGroundSit(pre, 5000);
  bool sent = sendTeleportRequest(pre, false, true);
  bool preCleared = sent &&
      pre.pending == PendingTarget::kNone &&
      pre.pendingUntilMs == 0 &&
      pre.groundLatchUntilMs == 0;
  bool preNotQueued =
      !resetNavigationAndSitState(pre, true) &&
      !pre.queuedAfterStand;
  State during;
  sendTeleportRequest(during, false, true);
  requestGroundSit(during, 5000);
  bool queued =
      resetNavigationAndSitState(during, true) &&
      during.queuedAfterStand && !during.seated;
  bool blocked =
      !manualTeleportAllowed(false, false, true,
                             false) &&
      !lureAllowed(false, false, true, false) &&
      forceTeleportAllowed(false, false, true,
                           false) &&
      pressSitOrStand(false, false, true, false) ==
          PressVerdict::kQueuedNoToggle;
  bool held = !followOwnAvatar(during, false, true) &&
              during.queuedAfterStand;
  bool fired = followOwnAvatar(during, false, false) &&
               !during.queuedAfterStand &&
               !followOwnAvatar(during, false, false);
  State leak; requestGroundSit(leak, 1);
  sessionReset(leak);
  return kCycle == 777 && kDecisions == 4 &&
         preCleared && preNotQueued && queued &&
         blocked && held && fired &&
         !leak.queuedAfterStand;
}

class Policy {
 public:
  /* Full arrival scenario through counters. */
  bool arrive(State& s, bool clearSeatedState) {
    if (tornDown_) {
      s.queuedAfterStand = false;
      return false;
    }
    bool q = resetNavigationAndSitState(
        s, clearSeatedState);
    if (q) ++queued_;
    return q;
  }
  bool manualAllowed(bool seated, bool parented,
                     bool queued, bool canUnsit) {
    if (tornDown_) return false;
    bool ok = manualTeleportAllowed(
        seated, parented, queued, canUnsit);
    if (!ok) ++blocked_;
    return ok;
  }
  bool resit(State& s, bool simSeated,
             bool handoffInFlight) {
    if (tornDown_) {
      s.queuedAfterStand = false;
      return false;
    }
    bool f = followOwnAvatar(s, simSeated,
                             handoffInFlight);
    if (f) ++resit_;
    return f;
  }
  int64_t queued() const { return queued_; }
  int64_t blocked() const { return blocked_; }
  int64_t resits() const { return resit_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    queued_ = blocked_ = resit_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t queued_ = 0, blocked_ = 0, resit_ = 0;
};

}  // namespace linkpoint::groundsittp
