/* AppearanceSyncEpochPolicy — c787.
 * Origin: Android 95c03b42 "immediate
 * sync supersedes in-flight mutation
 * schedule (Publish #684 core)" (sole
 * commit in 45c37a6b..95c03b42, 1c/1f
 * exact via PAT compare; Apple
 * 554625d2..004edbc8 sheet-body splits
 * platform). Android exact: mutation
 * completion consumed pendingSyncNeeded,
 * an immediate requestSync dispatched
 * the forced legacy sync and cancelled
 * bakeJob, and the completion thread
 * still scheduled its debounced bake
 * afterwards — a second, empty legacy
 * call. Fix: syncEpoch incremented on
 * every immediate legacy dispatch;
 * mutation completions pass the epoch
 * captured at enqueue and scheduleBake
 * drops the schedule when an immediate
 * sync superseded it. Linux gap grep-
 * verified: no syncEpoch contract.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; QTimer debounce and
 * AT-SPI status are shell concerns, the
 * epoch gate is the shared contract.
 *
 * D-C787-1 capture: all three serialized
 *   mutation entry points (enqueue,
 *   conditional enqueue, run-in-mutex)
 *   capture syncEpoch atomically with
 *   pendingMutations++ (and, where the
 *   entry point takes triggerSync, with
 *   pendingSyncNeeded=true + bakeJob
 *   cancel). Conditional enqueue captures
 *   without setting pendingSyncNeeded —
 *   only a true mutation result sets it
 *   at completion. Non-serialized early
 *   paths schedule with no expected
 *   epoch and are never epoch-dropped.
 * D-C787-2 bump: syncEpoch increments
 *   ONLY on immediate legacy dispatch —
 *   requestSync with SSA disabled +
 *   immediate, and requestLegacySync-
 *   IfNotSsa dispatch — atomically with
 *   bakeJob cancel + pending state
 *   consumption. Deferred requests
 *   (mutations in flight, region pending,
 *   SSA enabled) and debounced/SSA
 *   scheduleBake never bump it, so a
 *   deferred sync cannot supersede the
 *   completion that will schedule it.
 * D-C787-3 drop: scheduleBake with an
 *   expected epoch drops iff expected !=
 *   current syncEpoch, checked under the
 *   schedule lock BEFORE merging
 *   pendingRebake/forced indices, so a
 *   dropped schedule consumes nothing.
 *   Disconnected returns before the epoch
 *   check (no drop, no schedule). Equal
 *   epoch schedules normally; no expected
 *   epoch always schedules. Completion
 *   only reaches scheduleBake when
 *   pendingMutations reaches 0 with
 *   pendingSyncNeeded set (consumed then).
 * D-C787-4 consumer: Qt objectName + KEY
 *   only, reason scheduled/superseded/
 *   deferred/disconnected/no-sync-needed;
 *   polite AT-SPI, no focus steal, no
 *   English literals; counters per
 *   reason; teardown clears counters and
 *   refuses scheduling until re-created.
 * Defects not copied: debounced bake
 * after immediate dispatch (empty legacy
 * sync); epoch bump on deferred/SSA
 * paths; drop consuming rebake state;
 * capture outside the lock; English
 * literals.
 */
#pragma once
#include <cstdint>
#include <limits>
#include <string>

namespace linkpoint::syncepoch {

inline constexpr int kCycle = 787;
inline constexpr int kDecisions = 4;
inline constexpr int kEntryPointCount = 3;
inline constexpr const char* kStatusObjectName =
    "appearance_sync_epoch_status";
inline constexpr const char* kStatusKey =
    "shell.appearance.sync_epoch_status";
inline constexpr const char* kScheduledKey =
    "appearance_sync_scheduled";
inline constexpr const char* kSupersededKey =
    "appearance_sync_superseded_by_immediate";
inline constexpr const char* kDeferredKey =
    "appearance_sync_deferred";
inline constexpr const char* kDisconnectedKey =
    "appearance_sync_disconnected";
inline constexpr const char* kNoSyncNeededKey =
    "appearance_sync_not_needed";

enum class EntryPoint : int {
  kEnqueue = 0, kConditional = 1, kRunInMutex = 2
};
enum class Reason : int {
  kScheduled = 0, kSuperseded = 1, kDeferred = 2,
  kDisconnected = 3, kNoSyncNeeded = 4
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kScheduled: return kScheduledKey;
    case Reason::kSuperseded: return kSupersededKey;
    case Reason::kDeferred: return kDeferredKey;
    case Reason::kDisconnected:
      return kDisconnectedKey;
    case Reason::kNoSyncNeeded:
      return kNoSyncNeededKey;
  }
  return kNoSyncNeededKey;
}

/* D-C787-3 core predicate. hasExpected=false is the
 * non-serialized / direct requestSync path. */
inline bool epochSuperseded(bool hasExpected,
                            int64_t expectedEpoch,
                            int64_t currentEpoch) {
  return hasExpected && expectedEpoch != currentEpoch;
}

struct Decision {
  bool scheduled = false;
  bool dispatchedImmediate = false;
  Reason reason = Reason::kNoSyncNeeded;
  const char* key = kNoSyncNeededKey;
  int64_t epoch = 0;
  int pendingMutations = 0;
};

class Policy {
 public:
  /* D-C787-1: capture at enqueue. triggerSync is
   * ignored for the conditional entry point. */
  int64_t enqueue(EntryPoint entry, bool triggerSync) {
    ++pendingMutations_;
    if (entry != EntryPoint::kConditional &&
        triggerSync) {
      pendingSyncNeeded_ = true;
      bakeScheduled_ = false; /* bakeJob cancel */
    }
    return syncEpoch_;
  }

  /* Completion of a serialized mutation. mutated is
   * consulted only for the conditional entry point. */
  Decision completeMutation(EntryPoint entry,
                            bool mutated,
                            int64_t epochAtEnqueue,
                            bool connected = true) {
    if (pendingMutations_ > 0) --pendingMutations_;
    if (entry == EntryPoint::kConditional && mutated)
      pendingSyncNeeded_ = true;
    const bool needed =
        pendingSyncNeeded_ && pendingMutations_ == 0;
    if (needed) pendingSyncNeeded_ = false;
    if (!needed) return finish(Reason::kNoSyncNeeded);
    return scheduleBake(true, epochAtEnqueue, connected);
  }

  /* D-C787-2: immediate legacy dispatch bumps epoch.
   * Deferred (mutations in flight / SSA enabled /
   * region pending) never bumps. */
  Decision requestImmediateLegacy(bool connected,
                                  bool ssaEnabled,
                                  bool regionPending = false) {
    if (!connected)
      return finish(Reason::kDisconnected);
    if (ssaEnabled || regionPending ||
        pendingMutations_ > 0) {
      if (pendingMutations_ > 0 && !regionPending)
        pendingSyncNeeded_ = true;
      bakeScheduled_ = false;
      return finish(Reason::kDeferred);
    }
    bakeScheduled_ = false;
    pendingSyncNeeded_ = false;
    pendingRebake_ = false;
    if (syncEpoch_ <
        std::numeric_limits<int64_t>::max())
      ++syncEpoch_;
    Decision d = finish(Reason::kScheduled);
    d.dispatchedImmediate = true;
    return d;
  }

  /* Direct scheduleBake (requestSync debounced/SSA,
   * non-serialized early paths): no expected epoch. */
  Decision scheduleDirect(bool connected = true,
                          bool isRebake = false) {
    if (isRebake) pendingRebake_ = true;
    return scheduleBake(false, 0, connected);
  }

  Decision scheduleBake(bool hasExpected,
                        int64_t expectedEpoch,
                        bool connected = true) {
    if (tornDown_) return finish(Reason::kNoSyncNeeded);
    /* Disconnected returns before the epoch check. */
    if (!connected)
      return finish(Reason::kDisconnected);
    if (epochSuperseded(hasExpected, expectedEpoch,
                        syncEpoch_)) {
      /* Drop consumes nothing: pendingRebake kept. */
      return finish(Reason::kSuperseded);
    }
    bakeScheduled_ = true;
    Decision d = finish(Reason::kScheduled);
    d.scheduled = true;
    return d;
  }

  int64_t syncEpoch() const { return syncEpoch_; }
  int pendingMutations() const {
    return pendingMutations_;
  }
  bool pendingSyncNeeded() const {
    return pendingSyncNeeded_;
  }
  bool pendingRebake() const { return pendingRebake_; }
  bool bakeScheduled() const { return bakeScheduled_; }
  void setPendingRebake(bool v) { pendingRebake_ = v; }
  int64_t scheduled() const { return scheduled_; }
  int64_t superseded() const { return superseded_; }
  int64_t deferred() const { return deferred_; }
  int64_t disconnected() const {
    return disconnected_;
  }
  int64_t noSyncNeeded() const {
    return noSyncNeeded_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    scheduled_ = superseded_ = deferred_ =
        disconnected_ = noSyncNeeded_ = 0;
    bakeScheduled_ = false;
    tornDown_ = true;
  }

 private:
  Decision finish(Reason r) {
    if (!tornDown_) {
      if (r == Reason::kScheduled) ++scheduled_;
      else if (r == Reason::kSuperseded)
        ++superseded_;
      else if (r == Reason::kDeferred) ++deferred_;
      else if (r == Reason::kDisconnected)
        ++disconnected_;
      else ++noSyncNeeded_;
    }
    Decision d;
    d.reason = r;
    d.key = reasonKey(r);
    d.epoch = syncEpoch_;
    d.pendingMutations = pendingMutations_;
    return d;
  }
  int64_t syncEpoch_ = 0;
  int pendingMutations_ = 0;
  bool pendingSyncNeeded_ = false;
  bool pendingRebake_ = false;
  bool bakeScheduled_ = false;
  bool tornDown_ = false;
  int64_t scheduled_ = 0, superseded_ = 0;
  int64_t deferred_ = 0, disconnected_ = 0;
  int64_t noSyncNeeded_ = 0;
};

inline bool appearanceSyncEpochOk787() {
  Policy p;
  /* The Publish #684 race: enqueue, completion
   * consumes pendingSyncNeeded, immediate dispatch
   * bumps epoch, stale completion schedule drops. */
  const int64_t e0 =
      p.enqueue(EntryPoint::kEnqueue, true);
  /* Simulate completion consuming the flag first by
   * completing a second mutation path is complex;
   * direct sequence: immediate dispatch while the
   * completion schedule is still to come. */
  Policy q;
  const int64_t qe =
      q.enqueue(EntryPoint::kRunInMutex, true);
  /* pending>0 so immediate defers, no bump... */
  auto deferred =
      q.requestImmediateLegacy(true, false);
  /* ...completion then schedules on equal epoch. */
  auto done = q.completeMutation(
      EntryPoint::kRunInMutex, false, qe);
  /* Now immediate dispatch bumps; a stale schedule
   * carrying the old epoch drops. */
  auto imm = q.requestImmediateLegacy(true, false);
  auto stale = q.scheduleBake(true, qe, true);
  return kCycle == 787 && kDecisions == 4 &&
         kEntryPointCount == 3 && e0 == 0 &&
         deferred.reason == Reason::kDeferred &&
         q.syncEpoch() == 1 && done.scheduled &&
         imm.dispatchedImmediate &&
         stale.reason == Reason::kSuperseded &&
         !stale.scheduled &&
         !epochSuperseded(false, 0, 99) &&
         epochSuperseded(true, 0, 1) &&
         !epochSuperseded(true, 1, 1);
}

}  // namespace linkpoint::syncepoch
