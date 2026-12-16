/* SessionRecoveryPolicy.h — mirror cycle 647 (Linux).
 *
 * Base PR #33 (landed in base f9daa792..4d4101fc,
 * identified cycle 645) added the session-recovery
 * coordination contract to commonMain: ConnectionState
 * gains RECOVERING, RecoveryPhase {IDLE, DETECTING,
 * RECONNECTING, RECOVERED, FAILED}, SessionRecoveryState
 * (phase, attempts, maxRetries, isOnline, message,
 * activeError, canRetry), bounded recovery
 * (MAX_EVENT_QUEUE_RECOVERIES=3,
 * CAPS_RECOVERY_MAX_RETRIES=3,
 * CIRCUIT_RECOVERY_MAX_RETRIES=2), offline pause that
 * does not burn attempts, backoff 1s doubling capped
 * 4s, and the session.* string keys. iOS and macOS
 * landed their consumers in c645; Linux landed the
 * base-artifact alignment instead and had NO recovery
 * consumer — a dropped circuit would surface as a
 * silent dead session or a modal the user never asked
 * for. This cycle is the Linux translation, in desktop
 * Qt parameters: typed owner state on SessionController
 * (per-property NOTIFY, c615), a non-modal status-bar
 * projection that never steals keyboard focus, and a
 * Session-menu retry action (mouse+keyboard) enabled
 * only when the base says a manual retry is honest.
 * The base .so recovery feed itself is still U-66
 * pending: nothing here fabricates a reconnect, and
 * the retry action emits a typed request the future
 * base verb will consume.
 *
 * Contract:
 *  D-C647-1  Phase/budget/backoff identity with base:
 *            Phase mirrors RecoveryPhase order; budgets
 *            3/3/2 exactly; backoffMs(attempt) is 1s
 *            doubling capped at 4s for attempt>=1 and
 *            0 for a non-attempt. Invalid phase ints
 *            from the C ABI boundary are refused, never
 *            cast blindly.
 *  D-C647-2  Snapshot sanitisation at the boundary:
 *            attempts/maxRetries clamp to >=0 and
 *            attempts never exceeds a positive
 *            maxRetries in anything the shell renders;
 *            canRetry survives only in Failed (a stale
 *            canRetry in Reconnecting must not enable
 *            the menu action mid-recovery); equality is
 *            on the sanitised snapshot so duplicate
 *            base emissions notify nothing.
 *  D-C647-3  Presentation is a pure plan: Idle hidden;
 *            Detecting/Reconnecting show
 *            session.reconnecting (attempt form only
 *            when attempts>0 and maxRetries>0); offline
 *            in either phase shows
 *            session.recovery.waiting_network instead
 *            and freezes attempts (offline pause burns
 *            no budget, retry hidden); Recovered shows
 *            session.recovered transiently
 *            (auto-dismiss); Failed shows
 *            session.recovery.failed with retry visible
 *            iff canRetry. Never modal, never focus
 *            steal — desktop status bar, polite.
 *  D-C647-4  Qt consumer: SessionController owns the
 *            sanitised snapshot as Q_PROPERTYs with
 *            per-property NOTIFY (only changed fields
 *            emit), applyRecoveryState refuses invalid
 *            phase and any non-Idle state while logged
 *            out (no recovery banner over the login
 *            dialog), logout resets to Idle, and
 *            retryRecovery is accepted only in
 *            Failed+canRetry, emitting
 *            recoveryRetryRequested for the pending
 *            base verb (U-66) — it does not fake a
 *            reconnect or mutate the snapshot. main.cpp
 *            projects the plan into the status bar and
 *            the Session-menu action, re-derived on
 *            NOTIFY and on language change. Qt6/moc +
 *            real base .so link remain U-66 pending;
 *            #776 untouched.
 */
#pragma once

#include <string_view>

namespace linkpoint::sessionrecovery {

inline constexpr int kCycle = 647;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxEventQueueRecoveries = 3;
inline constexpr int kCapsRecoveryMaxRetries = 3;
inline constexpr int kCircuitRecoveryMaxRetries = 2;
inline constexpr int kBackoffBaseMs = 1000;
inline constexpr int kBackoffCapMs = 4000;

/* Mirrors base RecoveryPhase order exactly. */
enum class Phase {
  Idle = 0,
  Detecting = 1,
  Reconnecting = 2,
  Recovered = 3,
  Failed = 4,
};

inline bool validPhase(int v) {
  return v >= 0 && v <= 4;
}
inline std::string_view phaseName(Phase p) {
  switch (p) {
    case Phase::Idle: return "idle";
    case Phase::Detecting: return "detecting";
    case Phase::Reconnecting: return "reconnecting";
    case Phase::Recovered: return "recovered";
    case Phase::Failed: return "failed";
  }
  return "unknown";
}

/* Base ErrorRecoveryManager backoff: 1s, doubling,
 * capped at 4s. Attempt numbering starts at 1. */
inline int backoffMs(int attempt) {
  if (attempt < 1) return 0;
  int ms = kBackoffBaseMs;
  for (int i = 1; i < attempt && ms < kBackoffCapMs; i++)
    ms *= 2;
  return ms < kBackoffCapMs ? ms : kBackoffCapMs;
}

struct Snapshot {
  Phase phase = Phase::Idle;
  int attempts = 0;
  int maxRetries = 0;
  bool isOnline = true;
  bool canRetry = false;
  bool operator==(const Snapshot& o) const {
    return phase == o.phase && attempts == o.attempts &&
           maxRetries == o.maxRetries &&
           isOnline == o.isOnline &&
           canRetry == o.canRetry;
  }
  bool operator!=(const Snapshot& o) const {
    return !(*this == o);
  }
};

/* D-C647-2: clamp at the boundary; canRetry is a
 * Failed-only affordance. */
inline Snapshot sanitize(Snapshot s) {
  if (s.attempts < 0) s.attempts = 0;
  if (s.maxRetries < 0) s.maxRetries = 0;
  if (s.maxRetries > 0 && s.attempts > s.maxRetries)
    s.attempts = s.maxRetries;
  if (s.phase != Phase::Failed) s.canRetry = false;
  if (s.phase == Phase::Idle) {
    s.attempts = 0;
    s.maxRetries = 0;
  }
  return s;
}

inline bool retryAllowed(const Snapshot& s) {
  return s.phase == Phase::Failed && s.canRetry;
}

/* D-C647-4 gate: no recovery surface while logged out
 * (Idle reset always allowed). */
inline bool applyAllowed(bool loggedIn, Phase p) {
  return loggedIn || p == Phase::Idle;
}

struct Presentation {
  bool visible = false;
  std::string_view sourceKey = "";
  bool showAttempt = false;
  bool attemptsFrozen = false;
  bool retryVisible = false;
  bool autoDismiss = false;
  bool modal = false;       /* never, desktop rule */
  bool focusSteal = false;  /* never, desktop rule */
};

/* D-C647-3: pure presentation plan from a sanitised
 * snapshot. Source keys are the base session.* keys. */
inline Presentation present(const Snapshot& raw) {
  const Snapshot s = sanitize(raw);
  Presentation p;
  switch (s.phase) {
    case Phase::Idle:
      return p;
    case Phase::Detecting:
    case Phase::Reconnecting:
      p.visible = true;
      if (!s.isOnline) {
        p.sourceKey = "session.recovery.waiting_network";
        p.attemptsFrozen = true;
      } else if (s.attempts > 0 && s.maxRetries > 0) {
        p.sourceKey = "session.reconnecting.attempt";
        p.showAttempt = true;
      } else {
        p.sourceKey = "session.reconnecting";
      }
      return p;
    case Phase::Recovered:
      p.visible = true;
      p.sourceKey = "session.recovered";
      p.autoDismiss = true;
      return p;
    case Phase::Failed:
      p.visible = true;
      p.sourceKey = "session.recovery.failed";
      p.retryVisible = s.canRetry;
      return p;
  }
  return p;
}

inline bool sessionRecoveryOk647() {
  const Snapshot idle{};
  const Snapshot recon{Phase::Reconnecting, 2, 3, true,
                       true};
  const Snapshot offline{Phase::Reconnecting, 2, 3,
                         false, false};
  const Snapshot failed{Phase::Failed, 3, 3, true,
                        true};
  return kCycle == 647 && kDecisions == 4 &&
         kMaxEventQueueRecoveries == 3 &&
         kCapsRecoveryMaxRetries == 3 &&
         kCircuitRecoveryMaxRetries == 2 &&
         backoffMs(0) == 0 && backoffMs(1) == 1000 &&
         backoffMs(2) == 2000 && backoffMs(3) == 4000 &&
         backoffMs(9) == 4000 && validPhase(4) &&
         !validPhase(5) && !validPhase(-1) &&
         !present(idle).visible &&
         present(recon).showAttempt &&
         !present(recon).retryVisible &&
         present(offline).attemptsFrozen &&
         present(offline).sourceKey ==
             "session.recovery.waiting_network" &&
         present(failed).retryVisible &&
         retryAllowed(failed) && !retryAllowed(recon) &&
         !present(failed).modal &&
         !present(failed).focusSteal &&
         sanitize(Snapshot{Phase::Reconnecting, 9, 3,
                           true, true})
                 .attempts == 3 &&
         !applyAllowed(false, Phase::Reconnecting) &&
         applyAllowed(false, Phase::Idle) &&
         applyAllowed(true, Phase::Failed);
}

}  // namespace linkpoint::sessionrecovery
