/* Mirror cycle 642: Apple 46409616..829cad70
 * is one Swift type-checker-timeout split
 * (Docked toolbar + AssetBlacklist body,
 * behaviour preserved) -- trivial, nothing to
 * mirror. Queued Qt consumer follow-up for
 * c640/c641 render-attempt recovery/durability,
 * Linux desktop parameters (C++ Qt6, QSettings,
 * Filament Vulkan experimental opt-in over
 * linkpoint-base linux .so C ABI, mouse +
 * keyboard multi-window) -- translation, never
 * copy. Qt/.so proof pending U-66.
 *
 * Gaps found in the c640/c641 consumer:
 * (1) c640 planInitResult clears the marker on
 *     proven-engine failure even when proven is
 *     the fallback from a failed experimental
 *     attempt -- if both fail, the marker must
 *     stay armed so the next launch reverts the
 *     opt-in (iOS c641 viewport wiring rule);
 * (2) no single-flight owner: a duplicate begin
 *     or a stray complete from another window /
 *     surface recreate could clear the marker
 *     while native creation is still in flight;
 * (3) main's opt-in-off handler clears the
 *     marker immediately, unmarking an attempt
 *     already in flight.
 *
 * D-C642-1 single flight: begin is accepted
 * only from Idle/Ready/FallbackReduced/
 * Cancelled with an active session; a second
 * begin while Arming/Armed is refused with no
 * marker write. Resolve outside an armed
 * attempt is refused with no marker clear.
 * D-C642-2 two-phase begin: experimental begin
 * writes + syncs the marker (D-C641-3) and
 * native creation proceeds only on confirm
 * with a durable sync; sync failure blocks the
 * attempt, removes the in-memory marker (so a
 * later unrelated sync cannot persist it), and
 * falls back to proven with a banner. Proven
 * begin never writes a marker.
 * D-C642-3 fallback keeps marker: experimental
 * handled failure moves to ArmedFallback with
 * the marker still armed; fallback success
 * clears + syncs (FallbackReduced, banner);
 * fallback failure is Unavailable with the
 * marker KEPT armed (next launch reverts).
 * Proven-only failure is Unavailable with no
 * marker. Cancellation keeps an experimental
 * marker (attempt unresolved, D-C640-3).
 * D-C642-4 mid-flight switches defer: opt-in
 * off or session end during an attempt never
 * clears the marker; the opt-in value still
 * persists + syncs in main, and at resolve a
 * pending opt-in-off clears the marker in the
 * terminal action (attempt over, opt-in off,
 * nothing left to protect). Begin from
 * Unavailable is refused until reset (new
 * session / explicit retry after opt-in
 * toggle), so a both-failed launch cannot
 * retry-loop the experimental engine.
 */
#pragma once
#include <string>

#include "linkpoint_linux/RenderAttemptDurabilityPolicy.h"
#include "linkpoint_linux/RenderAttemptRecoveryPolicy.h"

namespace linkpoint::renderattemptgate {

inline constexpr int kCycle = 642;
inline constexpr const char* kOriginSha =
    "829cad7050db";

enum class State : int {
  Idle = 0,
  Arming = 1, /* marker write/sync in progress */
  ArmedExperimental = 2,
  ArmedFallback = 3,
  ArmedProven = 4,
  Ready = 5,
  FallbackReduced = 6,
  Unavailable = 7,
  Cancelled = 8 /* marker kept if experimental */
};

enum class Outcome : int {
  Ready = 0,
  Failed = 1,
  Cancelled = 2
};

struct Action {
  bool accepted = false;
  bool writeMarker = false;
  bool clearMarker = false;
  bool sync = false;
  bool proceedNative = false;
  bool proceedFallback = false;
  bool useProven = false;
  bool banner = false;
  bool keepMarker = false;
  bool surfaceFailure = false;
  State state = State::Idle;
};

class Gate {
 public:
  State state() const { return state_; }
  bool inFlight() const {
    return state_ == State::Arming ||
           state_ == State::ArmedExperimental ||
           state_ == State::ArmedFallback ||
           state_ == State::ArmedProven;
  }
  bool markerArmed() const { return markerArmed_; }
  bool pendingOptInOff() const {
    return pendingOptInOff_;
  }

  /* D-C642-1/2: phase one of begin. For the
   * experimental engine the caller writes +
   * syncs the marker, then confirmBegin(). */
  Action begin(renderattempt::Engine selected,
               bool sessionActive) {
    Action a;
    a.state = state_;
    if (!sessionActive || inFlight() ||
        state_ == State::Unavailable ||
        selected == renderattempt::Engine::
                        Unavailable)
      return a; /* refused: no marker action */
    a.accepted = true;
    pendingOptInOff_ = false;
    if (selected == renderattempt::Engine::
                        ExperimentalFilament) {
      const auto plan =
          renderdurability::planBeginDurable(
              selected);
      a.writeMarker = plan.writeMarker;
      a.sync = plan.sync;
      state_ = State::Arming;
    } else {
      a.proceedNative = true;
      a.useProven = true;
      state_ = State::ArmedProven;
    }
    a.state = state_;
    return a;
  }

  /* D-C642-2: phase two, experimental only. */
  Action confirmBegin(bool syncOk) {
    Action a;
    a.state = state_;
    if (state_ != State::Arming) return a;
    a.accepted = true;
    const auto verdict = renderdurability::
        syncVerdict(renderdurability::Op::Begin,
                    syncOk);
    if (verdict.proceedNative) {
      markerArmed_ = true;
      a.proceedNative = true;
      state_ = State::ArmedExperimental;
    } else {
      /* Remove the in-memory marker + sync so a
       * later unrelated QSettings sync cannot
       * persist a marker for an attempt that
       * never ran. */
      markerArmed_ = false;
      a.clearMarker = true;
      a.sync = true;
      a.useProven = true;
      a.banner = true;
      a.surfaceFailure = true;
      state_ = State::Idle;
    }
    a.state = state_;
    return a;
  }

  /* D-C642-1/3/4: resolve an armed attempt. */
  Action resolve(Outcome outcome) {
    Action a;
    a.state = state_;
    if (state_ != State::ArmedExperimental &&
        state_ != State::ArmedFallback &&
        state_ != State::ArmedProven)
      return a; /* stray resolve clears nothing */
    a.accepted = true;
    const bool wasFallback =
        state_ == State::ArmedFallback;
    const bool wasProven =
        state_ == State::ArmedProven;
    if (outcome == Outcome::Cancelled) {
      state_ = State::Cancelled;
      a.keepMarker = markerArmed_ &&
                     !pendingOptInOff_;
      if (markerArmed_ && pendingOptInOff_) {
        a.clearMarker = true;
        a.sync = true;
        markerArmed_ = false;
      }
      a.state = state_;
      return a;
    }
    if (outcome == Outcome::Ready) {
      state_ = wasFallback
                   ? State::FallbackReduced
                   : State::Ready;
      a.banner = wasFallback;
      a.useProven = wasFallback || wasProven;
      if (markerArmed_) {
        a.clearMarker = true;
        a.sync = true;
        markerArmed_ = false;
      }
      a.state = state_;
      return a;
    }
    /* Failed. */
    a.banner = true;
    if (state_ == State::ArmedExperimental) {
      /* Marker stays armed through the fallback
       * attempt (both-fail rule). */
      state_ = State::ArmedFallback;
      a.proceedFallback = true;
      a.useProven = true;
      a.keepMarker = markerArmed_;
    } else {
      state_ = State::Unavailable;
      a.useProven = wasProven;
      if (wasFallback && markerArmed_ &&
          !pendingOptInOff_) {
        a.keepMarker = true; /* next launch reverts */
      } else if (markerArmed_) {
        a.clearMarker = true;
        a.sync = true;
        markerArmed_ = false;
      }
    }
    a.state = state_;
    return a;
  }

  /* D-C642-4: opt-in switch. Returns whether
   * the caller may clear the marker now; mid-
   * flight it must not. */
  bool optInSwitched(bool enabled) {
    if (enabled) {
      pendingOptInOff_ = false;
      return false;
    }
    if (inFlight()) {
      pendingOptInOff_ = true;
      return false; /* defer to resolve */
    }
    markerArmed_ = false; /* caller clears now */
    return true; /* idle: clear as c640/c641 */
  }

  /* Session end never clears the marker; the
   * surface is the widget's to drop. */
  void sessionEnded() {}

  /* D-C642-4: explicit reset (new session /
   * opt-in re-toggle) re-arms the gate from a
   * terminal state. A kept marker stays kept
   * in QSettings; reset touches no marker. */
  bool reset() {
    if (inFlight()) return false;
    state_ = State::Idle;
    pendingOptInOff_ = false;
    return true;
  }

 private:
  State state_ = State::Idle;
  bool markerArmed_ = false;
  bool pendingOptInOff_ = false;
};

inline bool renderAttemptGateOk642() {
  using E = renderattempt::Engine;
  Gate g;
  auto b = g.begin(E::ExperimentalFilament, true);
  auto dup = g.begin(E::ExperimentalFilament, true);
  auto c = g.confirmBegin(true);
  auto f = g.resolve(Outcome::Failed);
  auto both = g.resolve(Outcome::Failed);
  auto retry = g.begin(E::ExperimentalFilament,
                       true);
  Gate g2;
  g2.begin(E::ExperimentalFilament, true);
  auto blocked = g2.confirmBegin(false);
  Gate g3;
  auto stray = g3.resolve(Outcome::Ready);
  auto noSession =
      g3.begin(E::ExperimentalFilament, false);
  return b.accepted && b.writeMarker && b.sync &&
         !b.proceedNative && !dup.accepted &&
         !dup.writeMarker && c.proceedNative &&
         g.markerArmed() && f.proceedFallback &&
         f.keepMarker && !f.clearMarker &&
         both.state == State::Unavailable &&
         both.keepMarker && !both.clearMarker &&
         !retry.accepted && blocked.clearMarker &&
         blocked.sync && !blocked.proceedNative &&
         blocked.useProven && blocked.banner &&
         !stray.accepted && !stray.clearMarker &&
         !noSession.accepted &&
         !noSession.writeMarker;
}

}  // namespace linkpoint::renderattemptgate
