/* InventoryVerbLifecyclePolicy.h — mirror cycle 650.
 *
 * Lifecycle audit of the c649 Qt consumer. Four
 * genuine defects: (1) a DispatchNow submit left a
 * stale held intent for the same verb+target in the
 * queue, so a later confirm could fire the give a
 * second time; a terminal/capability-absent resubmit
 * likewise left the old intent armed. (2) Confirm
 * re-gating to a non-queueable disposition
 * (capability lost, logged out, rejected) kept the
 * intent held forever, confirm looping on an intent
 * D-C649-1 says must never queue; and the Recovered
 * drain dispatched auto-retry reads without
 * re-proving logged-in + capability. (3) Held-state
 * NOTIFYs fired unconditionally (replace with the
 * same disposition, drain with nothing changed),
 * clobbering transient notices (c630 owner rule),
 * and confirm/discard were blind: no verb/target
 * identity crossed to the menu. (4) The typed
 * inventory notice was never cleared on dispatch,
 * discard or logout, so stale held text survived
 * the intent it described. Empty targetKey also
 * collided every anonymous intent into one slot.
 *
 * Contract:
 *  D-C650-1  Supersede: the latest submit for a
 *            (verb, target) owns its lifecycle —
 *            Dispatch or a non-queueable plan drops
 *            any stale held twin; queueable replaces
 *            (c649). Empty targetKey is refused
 *            NotQueued and touches nothing.
 *  D-C650-2  Confirm/drain honesty: confirmOutcome
 *            distinguishes Dispatched / KeptHeld
 *            (still queueable) / DroppedExpired
 *            (non-queueable regate) / NotAwaiting /
 *            NotFound. Drain fires only when the
 *            caller proves logged-in + capability;
 *            otherwise the queue is untouched.
 *  D-C650-3  Identity + equality NOTIFY: held
 *            state is (count, awaiting, oldest
 *            awaiting verb or -1, its target);
 *            notifyPlan emits exactly the fields
 *            that changed. The menu names the verb
 *            label + target it will confirm.
 *  D-C650-4  Notice lifecycle: dispatch, discard
 *            and session end clear the stale typed
 *            notice; a kept-held or dropped-expired
 *            confirm replaces it with the new
 *            reason. Qt6/moc + real base .so verbs
 *            remain U-66 pending; #776 untouched.
 */
#pragma once

#include <string>

#include "linkpoint_linux/InventoryVerbConsumer.h"

namespace linkpoint::inventoryverblifecycle {

inline constexpr int kCycle = 650;
inline constexpr int kDecisions = 4;

namespace ivc = linkpoint::inventoryverbconsumer;
namespace iv = linkpoint::inventoryverb;

struct HeldState {
  int count = 0;
  bool awaiting = false;
  int oldestAwaitingVerb = -1;
  std::string oldestAwaitingTarget;
  bool operator==(const HeldState& o) const {
    return count == o.count && awaiting == o.awaiting &&
           oldestAwaitingVerb == o.oldestAwaitingVerb &&
           oldestAwaitingTarget ==
               o.oldestAwaitingTarget;
  }
  bool operator!=(const HeldState& o) const {
    return !(*this == o);
  }
};

inline HeldState heldState(const ivc::HeldQueue& q) {
  HeldState s;
  s.count = static_cast<int>(q.size());
  s.awaiting = q.anyAwaitingUser();
  for (const auto& h : q.held()) {
    if (h.awaitingUser) {
      s.oldestAwaitingVerb = static_cast<int>(h.verb);
      s.oldestAwaitingTarget = h.targetKey;
      break;
    }
  }
  return s;
}

struct NotifyPlan {
  bool count = false;
  bool awaiting = false;
  bool verb = false;
  bool target = false;
  bool any() const {
    return count || awaiting || verb || target;
  }
};

inline NotifyPlan notifyPlan(const HeldState& prev,
                             const HeldState& next) {
  NotifyPlan p;
  p.count = prev.count != next.count;
  p.awaiting = prev.awaiting != next.awaiting;
  p.verb =
      prev.oldestAwaitingVerb != next.oldestAwaitingVerb;
  p.target = prev.oldestAwaitingTarget !=
             next.oldestAwaitingTarget;
  return p;
}

enum class NoticeEvent {
  Dispatch = 0,
  Discard = 1,
  SessionEnd = 2,
  KeptHeld = 3,
  DroppedExpired = 4,
  Queued = 5,
};

/* D-C650-4: only terminal-for-the-intent events
 * clear; kept/dropped/queued carry a fresh reason. */
inline bool clearsNotice(NoticeEvent e) {
  return e == NoticeEvent::Dispatch ||
         e == NoticeEvent::Discard ||
         e == NoticeEvent::SessionEnd;
}

inline bool inventoryVerbLifecycleOk650() {
  using linkpoint::sessionrecovery::Phase;
  iv::GateInput rec{iv::Verb::GiveItem, true, true,
                    true, true, Phase::Reconnecting,
                    true};
  iv::GateInput ok = rec;
  ok.phase = Phase::Idle;
  iv::GateInput nc = ok;
  nc.capabilityPresent = false;
  ivc::HeldQueue q;
  q.submit(iv::Verb::GiveItem, "a", iv::gate(rec));
  const bool superseded =
      q.submit(iv::Verb::GiveItem, "a", iv::gate(ok)) ==
          ivc::QueueAction::DispatchNow &&
      q.size() == 0;
  q.submit(iv::Verb::GiveItem, "a", iv::gate(rec));
  const bool dropped =
      q.confirmOutcome(iv::Verb::GiveItem, "a",
                       iv::gate(nc)) ==
          ivc::ConfirmOutcome::DroppedExpired &&
      q.size() == 0;
  const bool emptyRefused =
      q.submit(iv::Verb::GiveItem, "", iv::gate(rec)) ==
          ivc::QueueAction::NotQueued &&
      q.size() == 0;
  HeldState a{1, true, 4, "a"};
  HeldState b = a;
  const bool quiet = !notifyPlan(a, b).any();
  b.count = 0;
  b.awaiting = false;
  b.oldestAwaitingVerb = -1;
  b.oldestAwaitingTarget.clear();
  const NotifyPlan p = notifyPlan(a, b);
  return kCycle == 650 && kDecisions == 4 &&
         superseded && dropped && emptyRefused && quiet &&
         p.count && p.awaiting && p.verb && p.target &&
         clearsNotice(NoticeEvent::Dispatch) &&
         clearsNotice(NoticeEvent::SessionEnd) &&
         !clearsNotice(NoticeEvent::KeptHeld) &&
         !clearsNotice(NoticeEvent::Queued);
}

}  // namespace linkpoint::inventoryverblifecycle
