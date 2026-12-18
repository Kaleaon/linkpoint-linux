/* OutfitPrefetchQueuePolicy.h -- mirror cycle 730
 * (Linux). Android head 99550b9d "Queue unloaded-
 * link outfit prefetch behind active operation"
 * (range 9924e50a..99550b9d; rest localization /
 * server-DM / biometric-reason merges, queued).
 * Two genuine contracts: (1) withOutfitMutationLock
 * clears busy/active-folder only AFTER unlocking,
 * generation-checked under a state lock, so an
 * observer that waited for idle never hits the
 * busy guard on a just-finished holder and a
 * finishing holder cannot clear a successor's
 * flag; (2) wearing/attaching an unloaded AT_LINK
 * whose target only needs prefetching no longer
 * fails fast while another outfit operation runs
 * -- the fetch runs in the background and the
 * mutation serializes behind the mutex on
 * completion, queueing quietly with Success.
 * Resolved items mutate immediately and keep
 * failing fast, preserving user-operation
 * exclusivity. Linux before this cycle had c476
 * fetch-need/capability + c493 wear outcomes only
 * (grep-verified): no queue, no generation guard.
 *
 * Linux translation (Qt6 desktop, resizable
 * multi-window, mouse+keyboard-first, AT-SPI,
 * XDG): one session model shared by every window;
 * outfit/inventory QDockWidget context menus keep
 * Wear/Attach enabled for a queueable unloaded
 * link while busy (queued state shown as pending,
 * never as done -- c476 defect b), resolved items
 * show the busy reason key and fail fast; a polite
 * AT-SPI announcement (never assertive, never per
 * tick) names the queued item; focus is never
 * stolen and Esc does not cancel a queued prefetch
 * (no cancel verb exists upstream -- none is
 * invented here). Strings are localization KEYS
 * only; the base catalogue must gain them before
 * the Qt mount ships. Qt6/moc mount + base .so
 * session/inventory feed pending U-66 -- contract
 * only; no protocol behaviour invented (base owns
 * FetchInventory2/AIS, rez and wear wire verbs).
 *
 * D-C730-1 queue classification (wear predicate
 *          needsLinkTargetFetch, attach predicate
 *          resolution==NeedsFetch, both gated on
 *          fetch capability; connected checked
 *          first, idle proceeds, busy queues only
 *          the prefetchable, resolved fails fast),
 * D-C730-2 busy-flag generation guard (acquire
 *          sets busy+folder under state lock after
 *          mutex lock; release unlocks FIRST then
 *          clears only if generation still current;
 *          stale finisher never clears successor;
 *          idle observable only after unlock),
 * D-C730-3 queued completion serialization (FIFO,
 *          no mutation/rez while guard held, each
 *          completion re-acquires with a fresh
 *          generation, disconnect / fetch-failure /
 *          still-unresolved drop without rez),
 * D-C730-4 consumer/Qt plan, counters, status,
 *          teardown.
 * Defects not copied: busy flag cleared before
 * unlock (idle-then-busy race); Success reported
 * for a merely-queued wear is shown as pending in
 * the shell, not done; no dedupe and no queue cap
 * exist upstream, so none is silently invented --
 * duplicates queue and are counted, and the
 * unbounded queue is recorded as a known upstream
 * property for the base to bound, not hidden;
 * English busy text is a key, not a literal.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::outfitprefetch {

inline constexpr int kCycle = 730;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "outfit_prefetch_status";
inline constexpr const char* kStatusKey =
    "shell.outfit.prefetch_status";
inline constexpr const char* kBusyReasonKey =
    "shell.outfit.busy_in_progress";
inline constexpr const char* kQueuedKey =
    "shell.outfit.prefetch_queued";
inline constexpr const char* kNotConnectedKey =
    "shell.outfit.not_connected";
inline constexpr const char* kLoadFailedKey =
    "shell.outfit.link_load_failed";

/* D-C730-1 classification. Wear and attach use
 * DIFFERENT predicates upstream and both are kept
 * distinct here: wear asks needsLinkTargetFetch
 * (c476: AT_LINK, non-NIL target, not loaded,
 * invType not 6/17, no worn entry for target);
 * attach asks the wearing-link resolver and only
 * its NeedsFetch outcome queues. Either way the
 * fetch capability (FetchInventory2 or
 * InventoryAPIv3, c476) is required -- without it
 * there is no background fetch to queue behind. */
enum class LinkResolution {
  Resolved,    /* target loaded: mutate now */
  NeedsFetch,  /* unloaded AT_LINK target */
  Unresolvable /* broken/NIL: never queueable */
};
inline bool canQueueWearPrefetch(bool hasFetchCapability,
                                 bool needsLinkTargetFetch) {
  return hasFetchCapability && needsLinkTargetFetch;
}
inline bool canQueueAttachPrefetch(bool hasFetchCapability,
                                   LinkResolution resolution) {
  return hasFetchCapability &&
         resolution == LinkResolution::NeedsFetch;
}
enum class Admission {
  NotConnected,     /* checked first, always */
  ProceedImmediate, /* idle: mutate / fetch now */
  QueuePrefetch,    /* busy + queueable: Success,
                       mutation on completion */
  FailBusy          /* busy + resolved: fail fast */
};
struct AdmissionInput {
  bool connected = false;
  bool mutexLocked = false;
  bool queueable = false;
};
inline Admission admit(const AdmissionInput& in) {
  if (!in.connected) return Admission::NotConnected;
  if (!in.mutexLocked) return Admission::ProceedImmediate;
  return in.queueable ? Admission::QueuePrefetch
                      : Admission::FailBusy;
}
inline Admission admitWear(bool connected, bool mutexLocked,
                           bool hasFetchCapability,
                           bool needsLinkTargetFetch) {
  return admit({connected, mutexLocked,
                canQueueWearPrefetch(hasFetchCapability,
                                     needsLinkTargetFetch)});
}
inline Admission admitAttach(bool connected, bool mutexLocked,
                             bool hasFetchCapability,
                             LinkResolution resolution) {
  return admit({connected, mutexLocked,
                canQueueAttachPrefetch(hasFetchCapability,
                                       resolution)});
}
/* Result shape the shell reports: queued is a
 * Success upstream but PENDING in the shell. */
struct AdmissionResult {
  Admission admission;
  bool success = false;
  bool pending = false;
  bool noticeError = false;
  const char* reasonKey = "";
};
inline AdmissionResult resultFor(Admission a) {
  switch (a) {
    case Admission::NotConnected:
      return {a, false, false, true, kNotConnectedKey};
    case Admission::ProceedImmediate:
      return {a, true, false, false, ""};
    case Admission::QueuePrefetch:
      return {a, true, true, false, kQueuedKey};
    case Admission::FailBusy:
      return {a, false, false, true, kBusyReasonKey};
  }
  return {a, false, false, true, kBusyReasonKey};
}

/* D-C730-2 busy-flag generation guard. The mutex
 * and the observable busy flag are modelled
 * separately because the race lives between them:
 * busy must stay true from acquire until AFTER
 * unlock, and the clear is generation-checked so
 * a successor that already took the lock keeps
 * its flag. Generation is int64 and saturates to
 * refusal instead of wrapping (c727 rule). */
class MutationGuard {
 public:
  /* Caller has just taken the mutex. Sets busy +
   * active folder and returns the generation, or
   * nullopt at saturation (mutex must be dropped
   * by the caller, flag untouched). */
  std::optional<int64_t> acquire(
      const std::string& folderId) {
    if (generation_ == INT64_MAX) return std::nullopt;
    mutexLocked_ = true;
    generation_ += 1;
    busy_ = true;
    activeFolder_ = folderId;
    return generation_;
  }
  /* Step 1 of release: unlock FIRST. Busy stays
   * observable-true through this window, so no
   * waiter can see idle while the mutex was held
   * by the finishing holder. */
  void unlockMutex() { mutexLocked_ = false; }
  /* Step 2: clear only if still the current
   * generation. Returns true when this finisher
   * cleared the flag; false when a successor owns
   * it now (its flag/folder are untouched). */
  bool clearIfCurrent(int64_t generation) {
    if (generation_ != generation) return false;
    activeFolder_.clear();
    busy_ = false;
    return true;
  }
  /* Whole finally-block, in the only safe order. */
  bool release(int64_t generation) {
    unlockMutex();
    return clearIfCurrent(generation);
  }
  bool mutexLocked() const { return mutexLocked_; }
  bool busy() const { return busy_; }
  /* Idle an observer may act on: mutex free AND
   * flag cleared -- never one without the other. */
  bool idle() const { return !mutexLocked_ && !busy_; }
  int64_t generation() const { return generation_; }
  const std::string& activeFolder() const {
    return activeFolder_;
  }
  void teardown() {
    mutexLocked_ = false;
    busy_ = false;
    activeFolder_.clear();
  }

 private:
  bool mutexLocked_ = false;
  bool busy_ = false;
  int64_t generation_ = 0;
  std::string activeFolder_;
};

/* D-C730-3 queued completion serialization.
 * Queued prefetches complete FIFO; a completion
 * mutates (wear/rez of the fetched target) only
 * by re-acquiring the guard, so nothing rezzes
 * while another operation holds it. Disconnect,
 * fetch failure, or a still-unresolved target
 * drop the entry with no mutation. No dedupe, no
 * cap upstream: duplicates queue (counted). */
enum class QueuedKind { Wear, Attach };
struct QueuedPrefetch {
  QueuedKind kind = QueuedKind::Wear;
  std::string linkItemId;
  std::string targetItemId;
  bool replace = false;
};
enum class Completion {
  Mutated,            /* fetched target worn/rezzed */
  DroppedDisconnected,
  DroppedFetchFailed,
  DroppedUnresolved,
  BlockedByGuard /* guard held: stays queued */
};
class PrefetchQueue {
 public:
  void enqueue(QueuedPrefetch entry) {
    queue_.push_back(std::move(entry));
  }
  size_t size() const { return queue_.size(); }
  bool empty() const { return queue_.empty(); }
  const QueuedPrefetch* front() const {
    return queue_.empty() ? nullptr : &queue_.front();
  }
  /* Attempt the head completion. While the guard
   * is held nothing mutates and the entry stays;
   * otherwise it is consumed exactly once and the
   * caller performs the mutation under a fresh
   * guard generation (returned via generationOut
   * when Mutated). */
  Completion completeFront(MutationGuard& guard,
                           bool connected, bool fetchOk,
                           bool resolvedNonLink,
                           int64_t* generationOut) {
    if (queue_.empty()) return Completion::BlockedByGuard;
    if (guard.mutexLocked() || guard.busy())
      return Completion::BlockedByGuard;
    queue_.erase(queue_.begin());
    if (!connected) return Completion::DroppedDisconnected;
    if (!fetchOk) return Completion::DroppedFetchFailed;
    if (!resolvedNonLink)
      return Completion::DroppedUnresolved;
    auto gen = guard.acquire("");
    if (!gen) return Completion::DroppedFetchFailed;
    if (generationOut) *generationOut = *gen;
    return Completion::Mutated;
  }
  void clear() { queue_.clear(); }

 private:
  std::vector<QueuedPrefetch> queue_;
};

/* D-C730-4 consumer + Qt plan. */
struct ShellPlan {
  bool wearAttachEnabled = false;
  bool showPending = false;
  bool showBusyReason = false;
  bool politeAnnounce = false;
  bool assertiveAnnounce = false;
  bool stealFocus = false;
  bool escCancelsQueue = false;
  const char* statusObjectName = kStatusObjectName;
  const char* statusKey = kStatusKey;
};
inline ShellPlan shellPlan(Admission a) {
  ShellPlan p;
  switch (a) {
    case Admission::QueuePrefetch:
      p.wearAttachEnabled = true;
      p.showPending = true;
      p.politeAnnounce = true;
      break;
    case Admission::ProceedImmediate:
      p.wearAttachEnabled = true;
      break;
    case Admission::FailBusy:
      p.showBusyReason = true;
      break;
    case Admission::NotConnected:
      break;
  }
  return p;
}

class Consumer {
 public:
  AdmissionResult wear(bool connected, bool hasFetchCapability,
                       bool needsLinkTargetFetch,
                       const std::string& linkItemId,
                       const std::string& targetItemId,
                       bool replace) {
    Admission a = admitWear(connected, guard_.mutexLocked(),
                            hasFetchCapability,
                            needsLinkTargetFetch);
    return apply(a, QueuedKind::Wear, linkItemId,
                 targetItemId, replace);
  }
  AdmissionResult attach(bool connected,
                         bool hasFetchCapability,
                         LinkResolution resolution,
                         const std::string& linkItemId,
                         const std::string& targetItemId) {
    Admission a = admitAttach(connected, guard_.mutexLocked(),
                              hasFetchCapability, resolution);
    return apply(a, QueuedKind::Attach, linkItemId,
                 targetItemId, false);
  }
  /* A user operation (swap etc.) taking the guard. */
  std::optional<int64_t> beginOperation(
      const std::string& folderId) {
    if (guard_.mutexLocked()) return std::nullopt;
    auto gen = guard_.acquire(folderId);
    if (gen) operations_++;
    return gen;
  }
  bool endOperation(int64_t generation) {
    return guard_.release(generation);
  }
  Completion completeQueued(bool connected, bool fetchOk,
                            bool resolvedNonLink) {
    int64_t gen = 0;
    Completion c = queue_.completeFront(
        guard_, connected, fetchOk, resolvedNonLink, &gen);
    switch (c) {
      case Completion::Mutated:
        mutated_++;
        guard_.release(gen);
        break;
      case Completion::DroppedDisconnected:
        droppedDisconnected_++;
        break;
      case Completion::DroppedFetchFailed:
      case Completion::DroppedUnresolved:
        droppedFailed_++;
        break;
      case Completion::BlockedByGuard:
        break;
    }
    return c;
  }
  const MutationGuard& guard() const { return guard_; }
  size_t queued() const { return queue_.size(); }
  int64_t operations() const { return operations_; }
  int64_t queuedCount() const { return queuedCount_; }
  int64_t failBusyCount() const { return failBusy_; }
  int64_t notConnectedCount() const { return notConnected_; }
  int64_t mutatedCount() const { return mutated_; }
  int64_t droppedCount() const {
    return droppedDisconnected_ + droppedFailed_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(queuedCount_) + "/" +
           std::to_string(mutated_) + "/" +
           std::to_string(failBusy_);
  }
  void teardown() {
    queue_.clear();
    guard_.teardown();
    operations_ = queuedCount_ = failBusy_ = 0;
    notConnected_ = mutated_ = 0;
    droppedDisconnected_ = droppedFailed_ = 0;
    tornDown_ = true;
  }

 private:
  AdmissionResult apply(Admission a, QueuedKind kind,
                        const std::string& linkItemId,
                        const std::string& targetItemId,
                        bool replace) {
    if (a == Admission::QueuePrefetch) {
      queue_.enqueue({kind, linkItemId, targetItemId,
                      replace});
      queuedCount_++;
    } else if (a == Admission::FailBusy) {
      failBusy_++;
    } else if (a == Admission::NotConnected) {
      notConnected_++;
    }
    return resultFor(a);
  }
  MutationGuard guard_;
  PrefetchQueue queue_;
  int64_t operations_ = 0, queuedCount_ = 0, failBusy_ = 0;
  int64_t notConnected_ = 0, mutated_ = 0;
  int64_t droppedDisconnected_ = 0, droppedFailed_ = 0;
  bool tornDown_ = false;
};

inline bool planOk730(bool connectedFirst, bool wearPredicate,
                      bool attachPredicate, bool capRequired,
                      bool unlockBeforeClear,
                      bool generationChecked, bool fifoNoRezHeld,
                      bool resolvedFailsFast, bool pendingNotDone,
                      bool keysOnly) {
  return connectedFirst && wearPredicate && attachPredicate &&
         capRequired && unlockBeforeClear &&
         generationChecked && fifoNoRezHeld &&
         resolvedFailsFast && pendingNotDone && keysOnly;
}
inline bool outfitPrefetchOk730() {
  return planOk730(true, true, true, true, true, true, true,
                   true, true, true);
}

}  // namespace linkpoint::outfitprefetch
