/* InventoryVerbPolicy.h — mirror cycle 648 (Linux).
 *
 * Base 4fa5741c (s1352) landed the task-inventory /
 * notecard / give verbs in commonMain ViewerSession;
 * their shell surface arrives through the future base
 * C ABI (U-66). Cycle 647 landed the Linux
 * session-recovery consumer, but nothing gated these
 * verbs against it: a give issued while the circuit is
 * Detecting/Reconnecting (or offline, waiting_network)
 * would either be dispatched into a dead circuit —
 * outcome ambiguous, a blind resend duplicates the
 * give — or surfaced as "rejected", a false terminal
 * verdict on an item the grid never saw. This cycle is
 * the Linux gate, in desktop Qt parameters: a pure,
 * Qt-free plan the future inventory surface consumes,
 * distinguishing Rejected (understood and refused,
 * terminal, reason shown) from Unavailable (never
 * reached the grid, intent preserved, retry rules by
 * idempotency class). No verb is fabricated here: with
 * no base .so verb exported (U-66) the gate answers
 * Unavailable/CapabilityAbsent, never Dispatch.
 *
 * Contract:
 *  D-C648-1  Verb identity + idempotency class:
 *            TaskInventoryRequest and NotecardFetch are
 *            read-only/idempotent; NotecardSave is an
 *            overwrite (idempotent in effect, but held
 *            for reconfirm after recovery so a stale
 *            editor cannot clobber a newer save);
 *            NotecardCreate and GiveItem are
 *            non-idempotent. Invalid verb ints from the
 *            C ABI boundary are refused, never cast.
 *  D-C648-2  Pre-dispatch gate order: invalid verb or
 *            invalid arguments -> Rejected (terminal,
 *            independent of session state); logged out,
 *            capability absent (U-66), Detecting /
 *            Reconnecting, offline, or recovery Failed
 *            -> Unavailable with a named reason, never
 *            Rejected and never dispatched. Only
 *            logged-in + online + Idle/Recovered +
 *            capability present dispatches.
 *  D-C648-3  Retry disposition by class: idempotent
 *            reads auto-retry on Recovered; save /
 *            create / give held during recovery need
 *            user reconfirm (intent may be stale);
 *            Failed is manual-retry only; capability
 *            absence never auto-retries; logged-out
 *            intent expires (a give must not fire
 *            silently after a later login).
 *  D-C648-4  In-flight classification: grid refusal ->
 *            Rejected, terminal, reason verbatim, no
 *            auto-retry; transport lost before send ->
 *            Unavailable, safe to retry any verb;
 *            transport lost after send / timeout ->
 *            idempotent reads Unavailable auto-retry,
 *            non-idempotent verbs Unavailable with
 *            VerifyBeforeRetry — the give may have
 *            landed, so it is never auto-resent and
 *            the user is told to verify first.
 *            Presentation is non-modal status text
 *            (inventory.verb.* keys); Rejected shows
 *            its reason, Unavailable preserves the
 *            draft/intent. Qt6/moc + real base .so
 *            verbs remain U-66 pending; #776 untouched.
 */
#pragma once

#include <string_view>

#include "linkpoint_linux/SessionRecoveryPolicy.h"

namespace linkpoint::inventoryverb {

inline constexpr int kCycle = 648;
inline constexpr int kDecisions = 4;
inline constexpr int kVerbCount = 5;

enum class Verb {
  TaskInventoryRequest = 0,
  NotecardFetch = 1,
  NotecardSave = 2,
  NotecardCreate = 3,
  GiveItem = 4,
};

inline bool validVerb(int v) {
  return v >= 0 && v < kVerbCount;
}
inline std::string_view verbName(Verb v) {
  switch (v) {
    case Verb::TaskInventoryRequest:
      return "task_inventory_request";
    case Verb::NotecardFetch: return "notecard_fetch";
    case Verb::NotecardSave: return "notecard_save";
    case Verb::NotecardCreate: return "notecard_create";
    case Verb::GiveItem: return "give_item";
  }
  return "unknown";
}

/* D-C648-1: reads + overwrite-save are idempotent in
 * effect; create + give are not. */
inline bool idempotent(Verb v) {
  return v == Verb::TaskInventoryRequest ||
         v == Verb::NotecardFetch ||
         v == Verb::NotecardSave;
}
/* Only the read-only verbs may auto-retry unattended;
 * save is held for reconfirm (stale-editor clobber). */
inline bool autoRetryable(Verb v) {
  return v == Verb::TaskInventoryRequest ||
         v == Verb::NotecardFetch;
}

enum class Outcome {
  Dispatch = 0,
  Rejected = 1,
  Unavailable = 2,
};

enum class Reason {
  None = 0,
  InvalidVerb = 1,
  InvalidArguments = 2,
  LoggedOut = 3,
  CapabilityAbsent = 4,
  Recovering = 5,
  Offline = 6,
  RecoveryFailed = 7,
  RefusedByGrid = 8,
  TransportLostBeforeSend = 9,
  OutcomeUnknown = 10,
};

enum class Disposition {
  DispatchNow = 0,
  Terminal = 1,
  AutoRetryOnRecovered = 2,
  HoldForReconfirm = 3,
  ManualRetry = 4,
  VerifyBeforeRetry = 5,
  NoAutoRetry = 6,
  ExpireIntent = 7,
};

struct Plan {
  Outcome outcome = Outcome::Unavailable;
  Reason reason = Reason::None;
  Disposition disposition = Disposition::NoAutoRetry;
  std::string_view sourceKey = "";
  bool preserveIntent = false;
  bool autoRetry = false;
  bool userReconfirm = false;
  bool terminal = false;
  bool modal = false;       /* never, desktop rule */
  bool focusSteal = false;  /* never, desktop rule */
};

inline std::string_view outcomeName(Outcome o) {
  switch (o) {
    case Outcome::Dispatch: return "dispatch";
    case Outcome::Rejected: return "rejected";
    case Outcome::Unavailable: return "unavailable";
  }
  return "unknown";
}

/* Held-verb disposition while the session recovers. */
inline Disposition heldDisposition(Verb v) {
  return autoRetryable(v)
             ? Disposition::AutoRetryOnRecovered
             : Disposition::HoldForReconfirm;
}

struct GateInput {
  Verb verb = Verb::TaskInventoryRequest;
  bool verbValid = true;
  bool argumentsValid = true;
  bool loggedIn = false;
  bool capabilityPresent = false;
  sessionrecovery::Phase phase =
      sessionrecovery::Phase::Idle;
  bool isOnline = true;
};

/* D-C648-2/3: pre-dispatch gate. */
inline Plan gate(const GateInput& in) {
  Plan p;
  if (!in.verbValid) {
    p.outcome = Outcome::Rejected;
    p.reason = Reason::InvalidVerb;
    p.disposition = Disposition::Terminal;
    p.sourceKey = "inventory.verb.rejected";
    p.terminal = true;
    return p;
  }
  if (!in.argumentsValid) {
    p.outcome = Outcome::Rejected;
    p.reason = Reason::InvalidArguments;
    p.disposition = Disposition::Terminal;
    p.sourceKey = "inventory.verb.rejected";
    p.preserveIntent = true;  /* draft survives to fix */
    p.terminal = true;
    return p;
  }
  if (!in.loggedIn) {
    p.outcome = Outcome::Unavailable;
    p.reason = Reason::LoggedOut;
    p.disposition = Disposition::ExpireIntent;
    p.sourceKey = "inventory.verb.unavailable.logged_out";
    return p;
  }
  if (!in.capabilityPresent) {
    p.outcome = Outcome::Unavailable;
    p.reason = Reason::CapabilityAbsent;
    p.disposition = Disposition::NoAutoRetry;
    p.sourceKey = "inventory.verb.unavailable.capability";
    p.preserveIntent = true;
    return p;
  }
  using sessionrecovery::Phase;
  if (in.phase == Phase::Failed) {
    p.outcome = Outcome::Unavailable;
    p.reason = Reason::RecoveryFailed;
    p.disposition = Disposition::ManualRetry;
    p.sourceKey =
        "inventory.verb.unavailable.recovery_failed";
    p.preserveIntent = true;
    p.userReconfirm = !autoRetryable(in.verb);
    return p;
  }
  if (in.phase == Phase::Detecting ||
      in.phase == Phase::Reconnecting) {
    p.outcome = Outcome::Unavailable;
    p.reason = in.isOnline ? Reason::Recovering
                           : Reason::Offline;
    p.disposition = heldDisposition(in.verb);
    p.sourceKey = in.isOnline
                      ? "inventory.verb.unavailable.recovering"
                      : "inventory.verb.unavailable.offline";
    p.preserveIntent = true;
    p.autoRetry = autoRetryable(in.verb);
    p.userReconfirm = !autoRetryable(in.verb);
    return p;
  }
  if (!in.isOnline) {
    p.outcome = Outcome::Unavailable;
    p.reason = Reason::Offline;
    p.disposition = heldDisposition(in.verb);
    p.sourceKey = "inventory.verb.unavailable.offline";
    p.preserveIntent = true;
    p.autoRetry = autoRetryable(in.verb);
    p.userReconfirm = !autoRetryable(in.verb);
    return p;
  }
  p.outcome = Outcome::Dispatch;
  p.reason = Reason::None;
  p.disposition = Disposition::DispatchNow;
  p.sourceKey = "";
  return p;
}

enum class FlightResult {
  Acked = 0,
  RefusedByGrid = 1,
  TransportLostBeforeSend = 2,
  TransportLostAfterSend = 3,
  TimedOut = 4,
};

inline bool validFlightResult(int v) {
  return v >= 0 && v <= 4;
}

/* D-C648-4: classify an in-flight verb's result. An
 * Acked verb is Dispatch/None (completed); everything
 * else is Rejected or Unavailable as above. */
inline Plan classify(Verb verb, FlightResult r) {
  Plan p;
  switch (r) {
    case FlightResult::Acked:
      p.outcome = Outcome::Dispatch;
      p.disposition = Disposition::DispatchNow;
      return p;
    case FlightResult::RefusedByGrid:
      p.outcome = Outcome::Rejected;
      p.reason = Reason::RefusedByGrid;
      p.disposition = Disposition::Terminal;
      p.sourceKey = "inventory.verb.rejected";
      p.preserveIntent = true;
      p.terminal = true;
      return p;
    case FlightResult::TransportLostBeforeSend:
      p.outcome = Outcome::Unavailable;
      p.reason = Reason::TransportLostBeforeSend;
      p.disposition = heldDisposition(verb);
      p.sourceKey = "inventory.verb.unavailable.recovering";
      p.preserveIntent = true;
      p.autoRetry = autoRetryable(verb);
      p.userReconfirm = !autoRetryable(verb);
      return p;
    case FlightResult::TransportLostAfterSend:
    case FlightResult::TimedOut:
      p.outcome = Outcome::Unavailable;
      p.reason = Reason::OutcomeUnknown;
      p.preserveIntent = true;
      if (autoRetryable(verb)) {
        p.disposition = Disposition::AutoRetryOnRecovered;
        p.sourceKey =
            "inventory.verb.unavailable.recovering";
        p.autoRetry = true;
      } else {
        /* May have landed: never auto-resend a give /
         * create / save; verify first. */
        p.disposition = Disposition::VerifyBeforeRetry;
        p.sourceKey = "inventory.verb.unknown_outcome";
        p.userReconfirm = true;
      }
      return p;
  }
  return p;
}

inline bool inventoryVerbOk648() {
  using sessionrecovery::Phase;
  GateInput ok{Verb::GiveItem, true, true, true, true,
               Phase::Idle, true};
  GateInput recovering = ok;
  recovering.phase = Phase::Reconnecting;
  GateInput offline = ok;
  offline.phase = Phase::Reconnecting;
  offline.isOnline = false;
  GateInput noCap = ok;
  noCap.capabilityPresent = false;
  GateInput badArgs = recovering;
  badArgs.argumentsValid = false;
  GateInput read = recovering;
  read.verb = Verb::TaskInventoryRequest;
  const Plan giveHeld = gate(recovering);
  const Plan readHeld = gate(read);
  const Plan unknown =
      classify(Verb::GiveItem,
               FlightResult::TransportLostAfterSend);
  return kCycle == 648 && kDecisions == 4 &&
         validVerb(4) && !validVerb(5) && !validVerb(-1) &&
         idempotent(Verb::NotecardSave) &&
         !idempotent(Verb::GiveItem) &&
         !autoRetryable(Verb::NotecardSave) &&
         gate(ok).outcome == Outcome::Dispatch &&
         giveHeld.outcome == Outcome::Unavailable &&
         giveHeld.reason == Reason::Recovering &&
         giveHeld.disposition ==
             Disposition::HoldForReconfirm &&
         !giveHeld.autoRetry && giveHeld.preserveIntent &&
         readHeld.autoRetry &&
         readHeld.disposition ==
             Disposition::AutoRetryOnRecovered &&
         gate(offline).reason == Reason::Offline &&
         gate(noCap).reason == Reason::CapabilityAbsent &&
         gate(noCap).outcome == Outcome::Unavailable &&
         gate(badArgs).outcome == Outcome::Rejected &&
         gate(badArgs).terminal &&
         unknown.outcome == Outcome::Unavailable &&
         unknown.disposition ==
             Disposition::VerifyBeforeRetry &&
         !unknown.autoRetry &&
         classify(Verb::GiveItem,
                  FlightResult::RefusedByGrid)
                 .outcome == Outcome::Rejected &&
         classify(Verb::NotecardFetch,
                  FlightResult::TimedOut)
             .autoRetry &&
         !giveHeld.modal && !giveHeld.focusSteal;
}

}  // namespace linkpoint::inventoryverb
