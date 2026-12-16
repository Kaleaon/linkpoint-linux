/* Mirror cycle 644: queued Qt/.so/arm64 parity;
 * surface-lifecycle follow-up to the c643
 * render-attempt consumer, Linux desktop
 * parameters (C++ Qt6, QSettings, Filament
 * Vulkan experimental opt-in over linkpoint-
 * base linux .so C ABI, mouse + keyboard).
 * No Vulkan surface or base .so exists yet
 * (U-66): nothing arms a marker here; this is
 * the typed contract the surface call site
 * will consume, probe-pending and labelled so.
 *
 * Gaps in the c643 Qt consumer:
 * (1) SurfaceReady/SurfaceReadyReduced never
 *     set surfaceAvailable -- a second caller
 *     step could be forgotten or desync, gate
 *     Ready with no surface (or vice versa);
 * (2) an accepted begin from Ready left
 *     surfaceAvailable true while Armed -- a
 *     phantom surface during re-creation, and
 *     the detail line cleared over any notice;
 * (3) reset paths (new session / opt-in
 *     re-toggle) mutated gate state with no
 *     state NOTIFY, and a Ready->Idle reset
 *     left surfaceAvailable true, breaking
 *     the c643 surface gate invariant;
 * (4) marker-clear sync failure was
 *     qWarning-only -- the kept marker would
 *     falsely revert the opt-in next launch
 *     with nothing visible to the user;
 * (5) ResetTrigger::ExplicitRetry had no Qt
 *     consumer: Unavailable could only be
 *     cleared by toggling the opt-in or
 *     relogging, never by an explicit retry.
 *
 * D-C644-1 atomic surface: surfaceAvailable
 *   is written only by the gate transitions
 *   themselves -- accepted begin clears it,
 *   resolve sets it exactly for SurfaceReady/
 *   SurfaceReadyReduced with a live session,
 *   reset/session-end/opt-in-toggle clear it.
 *   Invariant: surface implies session active
 *   AND gate Ready/FallbackReduced.
 * D-C644-2 notify plan: every gate mutation
 *   (begin/resolve/reset/retry/toggle) emits
 *   NOTIFY for exactly the properties whose
 *   value changed -- no silent state change,
 *   no redundant emission.
 * D-C644-3 marker-clear durability is a typed
 *   Notice (MarkerClearNotDurable) outranking
 *   the resolve notice when a requested clear
 *   did not sync; qWarning stays the log.
 * D-C644-4 explicit retry: retry is allowed
 *   only from Unavailable/Cancelled with a
 *   live session and nothing in flight; it
 *   resets the gate and clears surface/notice
 *   without touching the marker, returning
 *   Directive::RetryArmed (native start stays
 *   the surface call site's begin, U-66).
 */
#pragma once

#include "linkpoint_linux/RenderAttemptConsumerPolicy.h"

namespace linkpoint::renderattemptsurface {

inline constexpr int kCycle = 644;

using Directive = renderattemptconsumer::Directive;
using Notice = renderattemptconsumer::Notice;
using State = renderattemptgate::State;

/* D-C644-1: an accepted begin retires any
 * previous surface before native creation;
 * a refused begin changes nothing. */
inline bool surfaceAfterBegin(bool accepted,
                              bool wasSurface) {
  return accepted ? false : wasSurface;
}

/* D-C644-1: resolve owns the surface write.
 * A Ready verdict landing after session end
 * must not resurrect a surface. */
inline bool surfaceAfterResolve(Directive d,
                                bool sessionActive) {
  return sessionActive &&
         (d == Directive::SurfaceReady ||
          d == Directive::SurfaceReadyReduced);
}

/* D-C644-1: reset (new session / opt-in
 * re-toggle / explicit retry) retires the
 * surface of the engine being reset away. */
inline bool surfaceAfterReset(bool resetApplied,
                              bool wasSurface) {
  return resetApplied ? false : wasSurface;
}

inline bool surfaceInvariant(bool sessionActive,
                             State s, bool surface) {
  return !surface ||
         renderattemptconsumer::surfaceAllowed(
             sessionActive, s);
}

/* D-C644-4: explicit retry consumer for the
 * c643 ResetTrigger::ExplicitRetry. Ready/
 * FallbackReduced are not retryable (a live
 * surface is not discarded by retry), Idle
 * needs no reset, in-flight never resets. */
inline bool retryAllowed(State s, bool sessionActive,
                         bool inFlight) {
  return sessionActive && !inFlight &&
         (s == State::Unavailable ||
          s == State::Cancelled);
}

inline Directive directiveForRetry(bool allowed) {
  return allowed ? Directive::RetryArmed
                 : Directive::Refused;
}

/* D-C644-3: a requested marker clear that did
 * not sync outranks the resolve notice -- the
 * next-launch false revert is the actionable
 * fact. No clear requested, or a durable
 * clear, keeps the resolve notice as-is. */
inline Notice noticeAfterClear(bool clearRequested,
                               bool syncOk,
                               Notice base) {
  if (clearRequested && !syncOk)
    return Notice::MarkerClearNotDurable;
  return base;
}

struct Snapshot {
  State state = State::Idle;
  bool inFlight = false;
  bool surface = false;
  Notice notice = Notice::None;
};

struct NotifyPlan {
  bool state = false;
  bool inFlight = false;
  bool surface = false;
  bool notice = false;
};

/* D-C644-2: emit exactly what changed. */
inline NotifyPlan notifyPlan(const Snapshot& before,
                             const Snapshot& after) {
  NotifyPlan p;
  p.state = before.state != after.state;
  p.inFlight = before.inFlight != after.inFlight;
  p.surface = before.surface != after.surface;
  p.notice = before.notice != after.notice;
  return p;
}

inline bool renderAttemptSurfaceOk644() {
  using E = renderattempt::Engine;
  using G = renderattemptgate::Gate;
  using O = renderattemptgate::Outcome;
  namespace rc = renderattemptconsumer;
  /* Ready -> re-begin retires the surface. */
  G g;
  g.begin(E::Proven, true);
  auto ready = g.resolve(O::Ready);
  auto dReady = rc::directiveForResolve(ready, O::Ready);
  bool surface = surfaceAfterResolve(dReady, true);
  auto rebegin = g.begin(E::Proven, true);
  surface = surfaceAfterBegin(rebegin.accepted, surface);
  /* Both fail -> retry allowed only in session. */
  G g2;
  g2.begin(E::ExperimentalFilament, true);
  g2.confirmBegin(true);
  g2.resolve(O::Failed);
  auto both = g2.resolve(O::Failed);
  auto dBoth = rc::directiveForResolve(both, O::Failed);
  bool retry = retryAllowed(g2.state(), true,
                            g2.inFlight());
  bool reset = retry && g2.reset();
  /* Notify plan: reset Unavailable->Idle with
   * surface+notice clearing emits all four. */
  Snapshot before{State::Unavailable, false, true,
                  Notice::Unavailable};
  Snapshot after{State::Idle, false, false,
                 Notice::None};
  NotifyPlan p = notifyPlan(before, after);
  NotifyPlan none = notifyPlan(after, after);
  return dReady == Directive::SurfaceReady &&
         surfaceAfterResolve(dReady, true) &&
         !surfaceAfterResolve(dReady, false) &&
         rebegin.accepted && !surface &&
         surfaceInvariant(true, g.state(), surface) &&
         !surfaceInvariant(true, State::Idle, true) &&
         dBoth == Directive::Unavailable && retry &&
         !retryAllowed(State::Unavailable, false,
                       false) &&
         !retryAllowed(State::Ready, true, false) &&
         !retryAllowed(State::Unavailable, true,
                       true) &&
         directiveForRetry(retry) ==
             Directive::RetryArmed &&
         directiveForRetry(false) ==
             Directive::Refused &&
         reset && g2.state() == State::Idle &&
         !surfaceAfterReset(true, true) &&
         surfaceAfterReset(false, true) &&
         noticeAfterClear(true, false,
                          Notice::FallbackReduced) ==
             Notice::MarkerClearNotDurable &&
         noticeAfterClear(true, true,
                          Notice::FallbackReduced) ==
             Notice::FallbackReduced &&
         noticeAfterClear(false, false,
                          Notice::Unavailable) ==
             Notice::Unavailable &&
         p.state && p.surface && p.notice &&
         !p.inFlight && !none.state && !none.surface &&
         !none.notice && !none.inFlight;
}

}  // namespace linkpoint::renderattemptsurface
