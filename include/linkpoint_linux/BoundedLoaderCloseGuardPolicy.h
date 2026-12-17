/* BoundedLoaderCloseGuardPolicy.h -- mirror
 * cycle 719 (Linux). Android 41a8f836..ffd685ee
 * (2 commits/3 files exact via PAT compare):
 * 86662729 test-compile/lint-heap internal;
 * ffd685ee "Bound Body Shape Studio loaders
 * and read live state in sheet close guard"
 * genuine. All three CrystalLoader sites in
 * BodyShapeStudio (sync button, hydrating
 * banner, sync progress banner) used the
 * default unbounded mode, whose Animatable
 * loops while(true) forever beside the slider
 * list; bounded=true gives a single <4.5 s
 * cycle settling in the converged frame
 * (WCAG 2.2 SC 2.2.2). The sheet requestClose
 * read captured composition snapshots; it now
 * reads the live flows at click time, so the
 * sync-active block and dirty-shape discard
 * guard reflect the draft as it stands.
 * Apple 6486d58c..7eac7e3f (EventReminder
 * saturating time math, Destination Guide
 * clamped conversions) queued -- distinct
 * from the c718 formatter, not duplicated.
 *
 * Linux translation (Qt6 desktop, mouse +
 * keyboard, resizable multi-window, AT-SPI):
 * the Body Shape dock/dialog's QProperty-
 * Animation loaders run one bounded cycle
 * and stop (window can go idle; no perpetual
 * repaint beside sliders), and close requests
 * (title-bar X, Esc, Ctrl+W) re-read the live
 * sync/draft state at request time, never a
 * snapshot taken when the dock was painted.
 * Qt6/moc mount + base .so appearance feed
 * pending U-66 -- contract only, not claimed;
 * no protocol invented.
 *
 * Defects not copied: D1 upstream bounded is
 * opt-in per call site over an unbounded
 * default, so the next banner reintroduces
 * the loop (Linux: beside-interactive or
 * persistent sites are bounded by plan, and
 * unbounded needs an explicit non-interactive
 * justification); D2 a sync-blocked close is
 * a silent no-op upstream (Linux: blocked is
 * a named, counted outcome the shell can
 * announce politely); D3 no guard against a
 * second close request while the discard
 * confirm is already up (Linux: pending
 * confirm dedupes, counted).
 *
 * D-C719-1 loader site plan (three Android
 *          sites bounded, single cycle
 *          <4500 ms, converged settle),
 * D-C719-2 bounded run lifecycle (elapsed,
 *          finish, restart only on a new
 *          generation, reduced motion),
 * D-C719-3 live close guard (live read,
 *          sync > dirty > close, confirm
 *          dedupe, stale snapshot counted),
 * D-C719-4 consumer (counters, status,
 *          teardown; torn-down refuses).
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::boundedloader {

inline constexpr int kCycle = 719;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "bounded_loader_close_guard_status";
inline constexpr const char* kStatusKey =
    "shell.appearance.bounded_loader_close_guard_status";
/* Android bounded mode: single cycle <4.5 s.
 * The Crystal convergence cycle itself is
 * 2600 ms (LP_CRYSTAL_LOADER_CYCLE_MS). */
inline constexpr int64_t kMaxBoundedMs = 4499;
inline constexpr int64_t kCrystalCycleMs = 2600;

/* D-C719-1. The three ffd685ee sites, plus the
 * only contexts an unbounded loop may serve. */
enum class Site {
  SyncButton,
  HydratingBanner,
  SyncProgressBanner,
  SplashNonInteractive,
  OtherBesideInteractive,
  OtherPersistentBanner,
};

struct SiteContext {
  bool besideInteractive = true;
  bool persistent = true;
  bool reducedMotion = false;
  int64_t requestedCycleMs = kCrystalCycleMs;
};

struct LoaderPlan {
  bool bounded = true;
  int iterations = 1;
  int64_t cycleMs = kCrystalCycleMs;
  bool settleConverged = true;
  bool animate = true;
  bool clampedCycle = false;
  const char* reason = "bounded_beside_interactive";
};

inline bool isBodyShapeSite(Site s) {
  return s == Site::SyncButton ||
         s == Site::HydratingBanner ||
         s == Site::SyncProgressBanner;
}

inline LoaderPlan planLoader(Site site, SiteContext ctx) {
  LoaderPlan p;
  const bool mustBound = isBodyShapeSite(site) ||
                         ctx.besideInteractive ||
                         ctx.persistent;
  if (!mustBound &&
      site == Site::SplashNonInteractive) {
    p.bounded = false;
    p.iterations = -1; /* loop until dismissed */
    p.settleConverged = false;
    p.reason = "unbounded_noninteractive_splash";
  }
  if (ctx.requestedCycleMs <= 0) {
    p.cycleMs = kCrystalCycleMs;
    p.clampedCycle = true;
  } else if (p.bounded &&
             ctx.requestedCycleMs > kMaxBoundedMs) {
    p.cycleMs = kMaxBoundedMs;
    p.clampedCycle = true;
  } else {
    p.cycleMs = ctx.requestedCycleMs;
  }
  if (ctx.reducedMotion) {
    /* No motion at all: show the converged
     * frame immediately, still bounded. */
    p.animate = false;
    p.iterations = 0;
    p.settleConverged = true;
    p.reason = "reduced_motion_converged";
  }
  return p;
}

/* D-C719-2. One bounded run. Time is supplied
 * by the shell (monotonic ms); the run never
 * loops, so the window can go idle. */
enum class RunPhase { Idle, Running, Settled };

struct BoundedRun {
  LoaderPlan plan;
  int64_t generation = 0;
  int64_t startedMs = 0;
  RunPhase phase = RunPhase::Idle;

  bool start(int64_t generationIn, int64_t nowMs) {
    if (phase == RunPhase::Running &&
        generationIn == generation)
      return false; /* same work, no restart */
    generation = generationIn;
    startedMs = nowMs;
    phase = plan.animate ? RunPhase::Running
                         : RunPhase::Settled;
    return true;
  }
  /* Returns true exactly once: on the tick
   * that settles the run. */
  bool tick(int64_t nowMs) {
    if (phase != RunPhase::Running) return false;
    const int64_t elapsed =
        nowMs >= startedMs ? nowMs - startedMs : 0;
    if (elapsed < plan.cycleMs) return false;
    phase = RunPhase::Settled;
    return true;
  }
  bool isIdle() const {
    return phase != RunPhase::Running;
  }
  void reset() {
    phase = RunPhase::Idle;
    generation = 0;
    startedMs = 0;
  }
};

/* D-C719-3. Live state is read by the caller
 * at close-request time (Android: the live
 * flows, not composition snapshots). The
 * snapshot fields exist only so a stale read
 * is detected and counted, never obeyed. */
struct LiveCloseState {
  bool syncActive = false;
  bool dirtyShape = false;
  int64_t liveGeneration = 0;
  int64_t snapshotGeneration = 0;
  bool snapshotSyncActive = false;
  bool snapshotDirtyShape = false;
};

enum class CloseOutcome {
  Close,
  BlockedSyncActive,
  ConfirmDiscard,
  ConfirmAlreadyPending,
};

inline const char* closeOutcomeName(CloseOutcome o) {
  switch (o) {
    case CloseOutcome::Close: return "close";
    case CloseOutcome::BlockedSyncActive:
      return "blocked_sync_active";
    case CloseOutcome::ConfirmDiscard:
      return "confirm_discard";
    case CloseOutcome::ConfirmAlreadyPending:
      return "confirm_already_pending";
  }
  return "close";
}

struct CloseDecision {
  CloseOutcome outcome = CloseOutcome::Close;
  bool staleSnapshotIgnored = false;
  bool announceBlocked = false;
};

class CloseGuard {
 public:
  CloseDecision requestClose(const LiveCloseState& live) {
    CloseDecision d;
    d.staleSnapshotIgnored =
        live.snapshotGeneration != live.liveGeneration &&
        (live.snapshotSyncActive != live.syncActive ||
         live.snapshotDirtyShape != live.dirtyShape);
    if (confirmPending_) {
      d.outcome = CloseOutcome::ConfirmAlreadyPending;
      return d;
    }
    if (live.syncActive) {
      d.outcome = CloseOutcome::BlockedSyncActive;
      d.announceBlocked = true;
      return d;
    }
    if (live.dirtyShape) {
      confirmPending_ = true;
      d.outcome = CloseOutcome::ConfirmDiscard;
      return d;
    }
    d.outcome = CloseOutcome::Close;
    return d;
  }
  /* Confirm dialog answers. Discard closes;
   * cancel keeps editing. Either clears the
   * pending flag exactly once. */
  bool answerDiscard() {
    if (!confirmPending_) return false;
    confirmPending_ = false;
    return true;
  }
  bool answerCancel() {
    if (!confirmPending_) return false;
    confirmPending_ = false;
    return true;
  }
  bool confirmPending() const { return confirmPending_; }
  void reset() { confirmPending_ = false; }

 private:
  bool confirmPending_ = false;
};

/* D-C719-4 consumer. */
class Consumer {
 public:
  LoaderPlan present(Site site, SiteContext ctx) {
    if (tornDown_) return LoaderPlan{};
    LoaderPlan p = planLoader(site, ctx);
    ++planned_;
    if (p.bounded) ++bounded_;
    if (p.clampedCycle) ++clamped_;
    if (!p.animate) ++reducedMotion_;
    return p;
  }
  CloseDecision requestClose(const LiveCloseState& live) {
    if (tornDown_) {
      CloseDecision d;
      d.outcome = CloseOutcome::BlockedSyncActive;
      return d;
    }
    CloseDecision d = guard_.requestClose(live);
    ++closeRequests_;
    if (d.staleSnapshotIgnored) ++staleIgnored_;
    switch (d.outcome) {
      case CloseOutcome::Close: ++closed_; break;
      case CloseOutcome::BlockedSyncActive:
        ++blockedSync_; break;
      case CloseOutcome::ConfirmDiscard:
        ++confirms_; break;
      case CloseOutcome::ConfirmAlreadyPending:
        ++confirmDupes_; break;
    }
    return d;
  }
  bool answerDiscard() { return guard_.answerDiscard(); }
  bool answerCancel() { return guard_.answerCancel(); }
  int planned() const { return planned_; }
  int bounded() const { return bounded_; }
  int clamped() const { return clamped_; }
  int reducedMotion() const { return reducedMotion_; }
  int closeRequests() const { return closeRequests_; }
  int closed() const { return closed_; }
  int blockedSync() const { return blockedSync_; }
  int confirms() const { return confirms_; }
  int confirmDupes() const { return confirmDupes_; }
  int staleIgnored() const { return staleIgnored_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " planned=" + std::to_string(planned_) +
           " bounded=" + std::to_string(bounded_) +
           " blocked_sync=" +
           std::to_string(blockedSync_) +
           " confirms=" + std::to_string(confirms_) +
           " stale_ignored=" +
           std::to_string(staleIgnored_);
  }
  void teardown() {
    tornDown_ = true;
    guard_.reset();
    planned_ = bounded_ = clamped_ = 0;
    reducedMotion_ = closeRequests_ = 0;
    closed_ = blockedSync_ = confirms_ = 0;
    confirmDupes_ = staleIgnored_ = 0;
  }
  bool tornDown() const { return tornDown_; }

 private:
  CloseGuard guard_;
  bool tornDown_ = false;
  int planned_ = 0, bounded_ = 0, clamped_ = 0;
  int reducedMotion_ = 0, closeRequests_ = 0;
  int closed_ = 0, blockedSync_ = 0, confirms_ = 0;
  int confirmDupes_ = 0, staleIgnored_ = 0;
};

inline bool boundedLoaderCloseGuardOk719() {
  SiteContext beside;
  const LoaderPlan sync =
      planLoader(Site::SyncButton, beside);
  LiveCloseState live;
  live.dirtyShape = true;
  live.liveGeneration = 2;
  live.snapshotGeneration = 1;
  CloseGuard guard;
  const CloseDecision d = guard.requestClose(live);
  return sync.bounded && sync.iterations == 1 &&
         sync.cycleMs == kCrystalCycleMs &&
         sync.cycleMs <= kMaxBoundedMs &&
         d.outcome == CloseOutcome::ConfirmDiscard &&
         d.staleSnapshotIgnored;
}

}  // namespace linkpoint::boundedloader
