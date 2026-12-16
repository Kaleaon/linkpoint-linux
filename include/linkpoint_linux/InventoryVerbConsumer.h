/* InventoryVerbConsumer.h — mirror cycle 649 (Linux).
 *
 * Qt consumer of the c648 InventoryVerbPolicy gate.
 * Cycle 648 decided Rejected vs Unavailable and the
 * retry disposition per verb, but nothing consumed
 * it: SessionController had no inventory-verb slot,
 * no capability state, no held-intent store, and the
 * inventory.verb.* keys had no catalogue source text,
 * so a future inventory surface would have re-derived
 * (and likely flattened) the gate at the call site.
 * This cycle is the consumer, in desktop Qt
 * parameters (mouse+keyboard, multi-window, non-modal
 * status projection, inline confirm/discard actions —
 * never a QMessageBox stealing focus from an editor
 * window): a pure, Qt-free held-intent queue +
 * presentation plan SessionController/main.cpp bind
 * to. The base .so still exports no inventory verb
 * (U-66), so capability is honestly absent and the
 * consumer can only answer Unavailable/CapabilityAbsent
 * in production today; Dispatch exists only as the
 * typed request the future .so verb will consume.
 *
 * Contract:
 *  D-C649-1  Held-intent queue: a gated verb is held
 *            only when its disposition can still fire
 *            (AutoRetryOnRecovered, HoldForReconfirm,
 *            ManualRetry, VerifyBeforeRetry). Terminal
 *            (Rejected), ExpireIntent (logged out) and
 *            NoAutoRetry (capability absent, U-66) are
 *            never queued — queuing them would fire a
 *            give the user no longer expects, or spin
 *            against a verb that does not exist. One
 *            held intent per (verb, target): a repeat
 *            submit replaces, never duplicates (a
 *            duplicated held give is a duplicated give).
 *  D-C649-2  Recovery drain: on Recovered, held
 *            auto-retry reads drain exactly once for
 *            dispatch; save/create/give stay held and
 *            become awaiting-reconfirm (intent may be
 *            stale); ManualRetry/VerifyBeforeRetry
 *            never drain unattended. Confirm re-gates
 *            through c648: only a Dispatch plan
 *            releases the intent; a still-unavailable
 *            plan keeps it held with the new reason.
 *            Discard drops it. Logout / account switch
 *            (epoch change) expires every held intent.
 *  D-C649-3  Catalogue: every inventory.verb.* source
 *            key the c648 gate can emit has exactly
 *            one English source literal here (the
 *            lpTr source main.cpp projects; unknown
 *            keys yield empty, never the raw key), and
 *            every verb has a user label. Presentation
 *            is non-modal status text; confirm/discard
 *            are inline actions enabled only while an
 *            intent awaits reconfirm/verify/manual.
 *  D-C649-4  Qt binding parameters: capability is a
 *            typed property, false until the base .so
 *            probe proves the verb export (U-66) —
 *            submit actions enable only logged-in +
 *            capability + not-Failed (a recovering
 *            submit is allowed: it queues, D-C649-1);
 *            the notice crossing to main is typed
 *            (outcome/reason/disposition/sourceKey),
 *            never preformatted text, so a language
 *            change re-derives it (c630 owner rule).
 *            Qt6/moc + real base .so verbs remain
 *            U-66 pending; #776 untouched.
 */
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "linkpoint_linux/InventoryVerbPolicy.h"

namespace linkpoint::inventoryverbconsumer {

inline constexpr int kCycle = 649;
inline constexpr int kDecisions = 4;
inline constexpr int kCatalogueKeys = 7;

namespace iv = linkpoint::inventoryverb;

/* D-C649-3: catalogue source text per gate key. */
inline std::string_view sourceText(std::string_view key) {
  if (key == "inventory.verb.rejected")
    return "Inventory action was refused.";
  if (key == "inventory.verb.unavailable.logged_out")
    return "Log in to use inventory actions.";
  if (key == "inventory.verb.unavailable.capability")
    return "Inventory actions are not available yet.";
  if (key == "inventory.verb.unavailable.recovery_failed")
    return "Inventory action held: reconnection failed.";
  if (key == "inventory.verb.unavailable.recovering")
    return "Inventory action held while reconnecting...";
  if (key == "inventory.verb.unavailable.offline")
    return "Inventory action held: waiting for network...";
  if (key == "inventory.verb.unknown_outcome")
    return "Inventory action may have completed; "
           "verify before retrying.";
  return "";
}

inline std::string_view verbLabel(iv::Verb v) {
  switch (v) {
    case iv::Verb::TaskInventoryRequest:
      return "Load task inventory";
    case iv::Verb::NotecardFetch: return "Open notecard";
    case iv::Verb::NotecardSave: return "Save notecard";
    case iv::Verb::NotecardCreate:
      return "Create notecard";
    case iv::Verb::GiveItem: return "Give item";
  }
  return "";
}

/* D-C649-1: which dispositions may sit in the queue. */
inline bool queueable(iv::Disposition d) {
  return d == iv::Disposition::AutoRetryOnRecovered ||
         d == iv::Disposition::HoldForReconfirm ||
         d == iv::Disposition::ManualRetry ||
         d == iv::Disposition::VerifyBeforeRetry;
}

enum class QueueAction {
  DispatchNow = 0,
  QueuedAutoRetry = 1,
  QueuedAwaitingUser = 2,
  ReplacedHeld = 3,
  NotQueued = 4,
};

struct HeldIntent {
  iv::Verb verb = iv::Verb::TaskInventoryRequest;
  std::string targetKey;
  iv::Disposition disposition =
      iv::Disposition::HoldForReconfirm;
  bool awaitingUser = false;  /* reconfirm/verify/manual */
};

enum class ConfirmOutcome {
  Dispatched = 0,
  KeptHeld = 1,
  DroppedExpired = 2,
  NotAwaiting = 3,
  NotFound = 4,
};

class HeldQueue {
 public:
  /* Submit one gated plan. Dispatch releases at once;
   * queueable dispositions hold (replace on duplicate
   * verb+target); everything else is not queued. */
  QueueAction submit(iv::Verb verb,
                     std::string targetKey,
                     const iv::Plan& plan) {
    // c650 D-C650-1: empty identity refused, touches
    // nothing; latest submit owns the lifecycle --
    // Dispatch / non-queueable drops any stale held
    // twin (a surviving twin would double-fire).
    if (targetKey.empty()) return QueueAction::NotQueued;
    if (plan.outcome == iv::Outcome::Dispatch ||
        !queueable(plan.disposition)) {
      discard(verb, targetKey);
      return plan.outcome == iv::Outcome::Dispatch
                 ? QueueAction::DispatchNow
                 : QueueAction::NotQueued;
    }
    for (auto& h : m_held) {
      if (h.verb == verb && h.targetKey == targetKey) {
        h.disposition = plan.disposition;
        h.awaitingUser =
            plan.disposition !=
            iv::Disposition::AutoRetryOnRecovered;
        return QueueAction::ReplacedHeld;
      }
    }
    HeldIntent h;
    h.verb = verb;
    h.targetKey = std::move(targetKey);
    h.disposition = plan.disposition;
    h.awaitingUser =
        plan.disposition !=
        iv::Disposition::AutoRetryOnRecovered;
    m_held.push_back(std::move(h));
    return plan.disposition ==
                   iv::Disposition::AutoRetryOnRecovered
               ? QueueAction::QueuedAutoRetry
               : QueueAction::QueuedAwaitingUser;
  }

  /* D-C649-2: Recovered drain — auto-retry reads out
   * exactly once; the rest stay, now awaiting user. */
  std::vector<HeldIntent> drainOnRecovered() {
    std::vector<HeldIntent> out;
    std::vector<HeldIntent> keep;
    for (auto& h : m_held) {
      if (h.disposition ==
          iv::Disposition::AutoRetryOnRecovered)
        out.push_back(h);
      else {
        h.awaitingUser = true;
        keep.push_back(h);
      }
    }
    m_held = std::move(keep);
    return out;
  }

  /* c650 D-C650-2: drain only on proven logged-in
   * + capability; otherwise queue untouched. */
  std::vector<HeldIntent> drainOnRecoveredGated(
      bool loggedIn, bool capabilityPresent) {
    if (!loggedIn || !capabilityPresent) return {};
    return drainOnRecovered();
  }

  /* Confirm one awaiting intent through a fresh gate
   * plan: only Dispatch releases it. */
  bool confirm(iv::Verb verb,
               const std::string& targetKey,
               const iv::Plan& regate) {
    for (auto it = m_held.begin(); it != m_held.end();
         ++it) {
      if (it->verb == verb &&
          it->targetKey == targetKey) {
        if (!it->awaitingUser) return false;
        if (regate.outcome != iv::Outcome::Dispatch) {
          if (queueable(regate.disposition)) {
            it->disposition = regate.disposition;
            return false;  /* still held, new reason */
          }
          // c650 D-C650-2: capability lost / logged
          // out / rejected -- intent expires, never
          // loops awaiting a verb that cannot fire.
          m_held.erase(it);
          return false;
        }
        m_held.erase(it);
        return true;
      }
    }
    return false;
  }

  /* c650 D-C650-2: typed confirm outcome. */
  ConfirmOutcome confirmOutcome(
      iv::Verb verb, const std::string& targetKey,
      const iv::Plan& regate) {
    bool found = false;
    bool awaiting = false;
    for (const auto& h : m_held)
      if (h.verb == verb && h.targetKey == targetKey) {
        found = true;
        awaiting = h.awaitingUser;
      }
    if (!found) return ConfirmOutcome::NotFound;
    if (!awaiting) return ConfirmOutcome::NotAwaiting;
    if (confirm(verb, targetKey, regate))
      return ConfirmOutcome::Dispatched;
    for (const auto& h : m_held)
      if (h.verb == verb && h.targetKey == targetKey)
        return ConfirmOutcome::KeptHeld;
    return ConfirmOutcome::DroppedExpired;
  }

  bool discard(iv::Verb verb,
               const std::string& targetKey) {
    for (auto it = m_held.begin(); it != m_held.end();
         ++it) {
      if (it->verb == verb &&
          it->targetKey == targetKey) {
        m_held.erase(it);
        return true;
      }
    }
    return false;
  }

  /* Logout / epoch change: every intent expires. */
  std::size_t expireAll() {
    const std::size_t n = m_held.size();
    m_held.clear();
    return n;
  }

  std::size_t size() const { return m_held.size(); }
  bool anyAwaitingUser() const {
    for (const auto& h : m_held)
      if (h.awaitingUser) return true;
    return false;
  }
  const std::vector<HeldIntent>& held() const {
    return m_held;
  }

 private:
  std::vector<HeldIntent> m_held;
};

/* D-C649-4: submit-action enablement. Recovering is
 * enabled (submit queues); Failed, logged-out and
 * capability-absent are not. */
inline bool submitEnabled(bool loggedIn,
                          bool capabilityPresent,
                          linkpoint::sessionrecovery::Phase phase) {
  return loggedIn && capabilityPresent &&
         phase != linkpoint::sessionrecovery::Phase::Failed;
}

inline bool inventoryVerbConsumerOk649() {
  using linkpoint::sessionrecovery::Phase;
  iv::GateInput recovering{iv::Verb::GiveItem, true,
                           true, true, true,
                           Phase::Reconnecting, true};
  iv::GateInput read = recovering;
  read.verb = iv::Verb::TaskInventoryRequest;
  iv::GateInput noCap = recovering;
  noCap.capabilityPresent = false;
  noCap.phase = Phase::Idle;
  HeldQueue q;
  const auto a1 = q.submit(iv::Verb::GiveItem, "item-1",
                           iv::gate(recovering));
  const auto a2 = q.submit(
      iv::Verb::TaskInventoryRequest, "task-1",
      iv::gate(read));
  const auto dup = q.submit(iv::Verb::GiveItem, "item-1",
                            iv::gate(recovering));
  const auto nc = q.submit(iv::Verb::GiveItem, "item-2",
                           iv::gate(noCap));
  const auto drained = q.drainOnRecovered();
  iv::GateInput ok = recovering;
  ok.phase = Phase::Recovered;
  const bool confirmed =
      q.confirm(iv::Verb::GiveItem, "item-1", iv::gate(ok));
  return kCycle == 649 && kDecisions == 4 &&
         a1 == QueueAction::QueuedAwaitingUser &&
         a2 == QueueAction::QueuedAutoRetry &&
         dup == QueueAction::ReplacedHeld &&
         nc == QueueAction::NotQueued &&
         drained.size() == 1 &&
         drained[0].verb ==
             iv::Verb::TaskInventoryRequest &&
         confirmed && q.size() == 0 &&
         !sourceText("inventory.verb.unknown_outcome")
              .empty() &&
         sourceText("inventory.verb.bogus").empty() &&
         !verbLabel(iv::Verb::GiveItem).empty() &&
         submitEnabled(true, true, Phase::Reconnecting) &&
         !submitEnabled(true, false, Phase::Idle) &&
         !submitEnabled(true, true, Phase::Failed) &&
         !submitEnabled(false, true, Phase::Idle);
}

}  // namespace linkpoint::inventoryverbconsumer
