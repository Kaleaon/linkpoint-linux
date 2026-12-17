/* StagedSoundClearPolicy.h -- mirror cycle 694 (Linux).
 * Target: newest Android 3bbd333c..ed7937bb (8 commits,
 * 4 files), genuine slice PR #1354 "Await staged sound
 * deletion and remove duplicate clear calls"
 * (AndroidSoundBackend.resetForGridSwitch/clearStagedSounds,
 * ViewerHost cache-clear paths). Apple bba72220..17995ec6
 * is one SwiftFormat fix, no genuine delta. Linux had no
 * staged-sound clear policy: nothing pinned await-by-
 * default, IO-thread inline execution, or pending-clear
 * generation cleanup on interrupt/cancel/rejection.
 *
 * Linux translation (Qt6 desktop, mouse/keyboard,
 * multi-window): staged .ogg files live under the XDG
 * cache sound_stage dir; the IO worker is a QThreadPool
 * thread, cache overview is a docked panel. Clearing the
 * SOUNDS bucket / clear-all must report 0 bytes in the
 * overview immediately on return -- hence await. Qt6/moc
 * + base .so sound feed pending U-66 -- contract only.
 *
 * D-C694-1 defaults + single clear owner,
 * D-C694-2 execution mode (inline/submit/await),
 * D-C694-3 failure + pending-generation cleanup,
 * D-C694-4 consumer state/counters/teardown.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::stagedclear {

inline constexpr int kCycle = 694;
inline constexpr int kDecisions = 4;
inline constexpr const char* kDockObjectName = "staged_sound_clear_dock";
inline constexpr const char* kLabelKey = "sound.staged_clear.title";
inline constexpr const char* kStatusKey = "shell.sound.staged_clear_status";
inline constexpr const char* kFocusShortcut = "Alt+S";
inline constexpr const char* kStagedDirName = "sound_stage";
inline constexpr const char* kStagedSuffix = ".ogg";

/* D-C694-1: Android defaults verbatim.
 * clearStagedSounds(awaitCompletion = true): an explicit
 * staged clear BLOCKS until deletion finishes, so
 * stagedBytesUsed()/cache overview are 0 immediately on
 * return. resetForGridSwitch(awaitClear = false): a grid
 * switch does not await unless the caller asks.
 * preserveInUse = (newDir == null): clearing in place
 * preserves in-use files and arms the pending-clear
 * generation; switching dirs does neither.
 * Single clear owner: ViewerHost removed its duplicate
 * soundController.clearStagedSounds() calls from both
 * clear-all and SOUNDS-bucket paths -- sounds.clear()
 * (the cache layer) is the one owner; the host only
 * stops the inventory preview. Exactly one clear per
 * user action, never two racing clears. */
inline constexpr bool kClearStagedAwaitDefault = true;
inline constexpr bool kGridSwitchAwaitDefault = false;
inline bool preserveInUse(bool hasNewDir) { return !hasNewDir; }
struct HostClearPlan {
  bool stopPreview = true;
  bool hostCallsClear = false;   // duplicate removed
  bool cacheLayerClears = true;  // single owner
  int clearOwners() const {
    return (hostCallsClear ? 1 : 0) + (cacheLayerClears ? 1 : 0);
  }
};
inline HostClearPlan hostClearPlan() { return HostClearPlan{}; }

/* D-C694-2: execution mode. If awaited AND the caller is
 * already on the IO executor thread, run the clear
 * INLINE -- submitting and blocking on oneself would
 * self-deadlock. Otherwise submit to the IO executor;
 * awaited callers block on the future, non-awaited
 * callers return immediately (fire-and-forget, the old
 * behaviour, still available via awaitCompletion=false).
 * isCurrentThreadIoExecutor: thread-local flag OR identity
 * with the last recorded IO worker thread. runOnIoWorker
 * records the worker only when it differs from the caller
 * thread and restores the thread-local flag afterwards
 * (nested IO work keeps the flag). */
enum class Mode { Inline, SubmitAwait, SubmitNoWait };
inline bool isIoThread(bool threadLocalFlag, bool isLastWorker) {
  return threadLocalFlag || isLastWorker;
}
inline Mode executionMode(bool awaitClear, bool onIoThread) {
  if (awaitClear && onIoThread) return Mode::Inline;
  return awaitClear ? Mode::SubmitAwait : Mode::SubmitNoWait;
}
inline bool recordsWorker(bool workerIsCaller) { return !workerIsCaller; }
inline bool flagAfterRun(bool wasOnIo) { return wasOnIo; }

/* D-C694-3: failure + pending-generation cleanup.
 * The clear task body runs at most once (started-flag
 * CAS): a task cancelled/interrupted before starting
 * never deletes, and its pending generation is cleared
 * so reclaim is not blocked forever. Cleanup rule
 * (clearPendingGenerationIfMatches): only when
 * preserveInUse AND pending generation == this clear's
 * generation -- a newer clear's generation is never
 * clobbered, and dir-switch clears (preserveInUse=false)
 * never touch the pending generation.
 * - RejectedExecution (executor shut down): cleanup.
 * - Interrupted while awaiting: interrupt flag RESTORED,
 *   future cancel(false) (never interrupt a running
 *   delete); cleanup only if cancel succeeded / already
 *   cancelled AND the task had not started.
 * - CancellationException from get(): cleanup only if
 *   not started.
 * - ExecutionException (delete itself threw): cleanup
 *   unconditionally-on-match (task did start). */
enum class Failure { Rejected, Interrupted, Cancelled, Execution };
inline bool clearsPending(Failure f, bool preserve, bool genMatches,
                          bool started, bool cancelSucceeded) {
  if (!preserve || !genMatches) return false;
  switch (f) {
    case Failure::Rejected: return true;
    case Failure::Interrupted: return cancelSucceeded && !started;
    case Failure::Cancelled: return !started;
    case Failure::Execution: return true;
  }
  return false;
}
inline bool restoresInterruptFlag(Failure f) {
  return f == Failure::Interrupted;
}
inline bool cancelMayInterruptRunning() { return false; }  // cancel(false)

/* D-C694-4: consumer. Models staged bytes + pending
 * generation + overview. An awaited clear returns with
 * bytes already 0 and overview 0 -- no drain/poll needed;
 * a following grid switch leaves no orphaned .ogg. A
 * non-awaited clear leaves bytes until the IO task runs.
 * Counters/status/teardown for the dock. */
class Consumer {
 public:
  void stage(int64_t bytes) { stagedBytes_ += bytes; }
  int64_t stagedBytesUsed() const { return stagedBytes_; }
  int64_t overviewSoundsBytes() const { return stagedBytes_; }
  std::optional<int64_t> pendingGeneration() const { return pending_; }

  /* Begin a clear; returns the mode. Inline and awaited
   * clears complete before returning. */
  Mode clearStaged(bool awaitCompletion, bool onIoThread,
                   int64_t generation) {
    Mode m = executionMode(awaitCompletion, onIoThread);
    pending_ = generation;  // preserveInUse: in-place clear
    if (m == Mode::Inline || m == Mode::SubmitAwait) {
      runClearTask();
    }
    return m;
  }
  /* The queued IO task runs (non-awaited path). Runs at
   * most once per clear (started CAS). */
  bool runQueuedTask() {
    if (!pending_) return false;
    runClearTask();
    return true;
  }
  void onFailure(Failure f, int64_t generation, bool started,
                 bool cancelSucceeded) {
    bool match = pending_ && *pending_ == generation;
    if (clearsPending(f, /*preserve=*/true, match, started,
                      cancelSucceeded)) {
      pending_.reset();
      ++pendingCleared_;
    }
    ++failures_;
  }
  /* Grid switch after a completed clear: no orphans,
   * bytes stay 0; switch itself does not await. */
  void gridSwitch() { ++switches_; }
  std::string status() const {
    return std::string(kStatusKey) + ":" +
           std::to_string(stagedBytes_) + "/" +
           std::to_string(clears_);
  }
  int clears() const { return clears_; }
  int failures() const { return failures_; }
  int pendingCleared() const { return pendingCleared_; }
  int switches() const { return switches_; }
  void teardown() {
    stagedBytes_ = 0;
    pending_.reset();
  }

 private:
  void runClearTask() {
    stagedBytes_ = 0;
    pending_.reset();
    ++clears_;
  }
  int64_t stagedBytes_ = 0;
  std::optional<int64_t> pending_;
  int clears_ = 0, failures_ = 0, pendingCleared_ = 0, switches_ = 0;
};

inline bool stagedClearOk694() {
  Consumer c;
  c.stage(384);
  Mode m = c.clearStaged(kClearStagedAwaitDefault, false, 1);
  return m == Mode::SubmitAwait && c.stagedBytesUsed() == 0 &&
         c.overviewSoundsBytes() == 0 && !c.pendingGeneration() &&
         hostClearPlan().clearOwners() == 1;
}

}  // namespace linkpoint::stagedclear
