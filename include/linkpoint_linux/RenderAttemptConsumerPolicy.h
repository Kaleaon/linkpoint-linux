/* Mirror cycle 643: queued Qt consumer wiring
 * for the c640 recovery / c641 durability /
 * c642 gate policies, Linux desktop parameters
 * (C++ Qt6, QSettings, Filament Vulkan
 * experimental opt-in over linkpoint-base linux
 * .so C ABI, mouse + keyboard multi-window).
 * No Vulkan surface or base .so exists yet
 * (U-66): nothing arms a marker here; this is
 * the typed contract the surface call site will
 * consume, probe-pending and labelled so.
 *
 * Gaps in the c642 Qt consumer:
 * (1) resolveRenderAttempt returned void, so
 *     Action.proceedFallback was swallowed --
 *     the caller could never start the proven
 *     fallback attempt the gate had armed;
 * (2) beginRenderAttempt returned bool,
 *     conflating refusal (duplicate / no
 *     session / Unavailable) with the sync-
 *     failure fallback to proven;
 * (3) Gate::reset() was never called, so
 *     Unavailable refused every later begin
 *     forever, despite D-C642-4 naming new
 *     session / opt-in re-toggle as resets;
 * (4) banner was qWarning-only and the detail
 *     line still named the experimental engine
 *     after a fallback/unavailable verdict;
 * (5) setSurfaceAvailable(true) bypassed the
 *     gate entirely (phantom surface);
 * (6) the outcome int was cast unchecked.
 *
 * D-C643-1 typed directive: every begin /
 * confirm / resolve returns one Directive --
 * Refused, StartExperimental, StartProven,
 * StartProvenFallback, StartProvenAfter-
 * MarkerFailure, SurfaceReady, SurfaceReady-
 * Reduced, Unavailable, Cancelled. Refusal
 * and fallback are never the same value.
 * D-C643-2 visible notice: fallback-reduced,
 * unavailable, marker-not-durable and
 * cancelled-kept-marker are typed Notice
 * values with canonical source strings; the
 * widget detail line renders the notice
 * (retranslated) instead of naming an engine
 * that is not in use. qWarning stays as the
 * log, never the only surface.
 * D-C643-3 reset triggers: new session and
 * opt-in re-toggle reset a terminal gate
 * (never mid-flight, never touching the
 * marker); session end alone does not reset
 * (the kept marker must survive to next
 * launch / explicit retry).
 * D-C643-4 surface gate: surfaceAvailable may
 * be true only with an active session AND a
 * Ready/FallbackReduced gate; invalid outcome
 * ints are refused before the gate is touched.
 */
#pragma once
#include <string>

#include "linkpoint_linux/RenderAttemptGatePolicy.h"

namespace linkpoint::renderattemptconsumer {

inline constexpr int kCycle = 643;

enum class Directive : int {
  Refused = 0,
  StartExperimental = 1,
  StartProven = 2,
  StartProvenFallback = 3,
  StartProvenAfterMarkerFailure = 4,
  SurfaceReady = 5,
  SurfaceReadyReduced = 6,
  Unavailable = 7,
  Cancelled = 8,
  /* c644 D-C644-4: explicit retry reset the
   * gate; native start is the caller's begin. */
  RetryArmed = 9
};

enum class Notice : int {
  None = 0,
  FallbackReduced = 1,
  Unavailable = 2,
  MarkerNotDurable = 3,
  CancelledMarkerKept = 4,
  /* c644 D-C644-3: marker clear did not sync. */
  MarkerClearNotDurable = 5
};

enum class ResetTrigger : int {
  NewSession = 0,
  OptInToggle = 1,
  SessionEnd = 2,
  ExplicitRetry = 3
};

inline bool validOutcome(int outcome) {
  return outcome >= 0 && outcome <= 2;
}

/* Begin phase one: experimental accepted means
 * the marker write is next (no native yet);
 * proven accepted starts native now. */
inline Directive directiveForBegin(
    const renderattemptgate::Action& a,
    renderattempt::Engine selected) {
  if (!a.accepted) return Directive::Refused;
  if (selected ==
      renderattempt::Engine::ExperimentalFilament)
    return Directive::StartExperimental;
  return a.proceedNative ? Directive::StartProven
                         : Directive::Refused;
}

/* Confirm phase two (experimental only). */
inline Directive directiveForConfirm(
    const renderattemptgate::Action& a) {
  if (!a.accepted) return Directive::Refused;
  if (a.proceedNative)
    return Directive::StartExperimental;
  if (a.useProven && a.banner)
    return Directive::StartProvenAfterMarkerFailure;
  return Directive::Refused;
}

inline Directive directiveForResolve(
    const renderattemptgate::Action& a,
    renderattemptgate::Outcome outcome) {
  if (!a.accepted) return Directive::Refused;
  if (a.proceedFallback)
    return Directive::StartProvenFallback;
  switch (a.state) {
    case renderattemptgate::State::Ready:
      return Directive::SurfaceReady;
    case renderattemptgate::State::FallbackReduced:
      return Directive::SurfaceReadyReduced;
    case renderattemptgate::State::Unavailable:
      return Directive::Unavailable;
    case renderattemptgate::State::Cancelled:
      return Directive::Cancelled;
    default:
      (void)outcome;
      return Directive::Refused;
  }
}

inline Notice noticeForDirective(Directive d,
                                 bool keepMarker) {
  switch (d) {
    case Directive::SurfaceReadyReduced:
      return Notice::FallbackReduced;
    case Directive::Unavailable:
      return Notice::Unavailable;
    case Directive::StartProvenAfterMarkerFailure:
      return Notice::MarkerNotDurable;
    case Directive::Cancelled:
      return keepMarker ? Notice::CancelledMarkerKept
                        : Notice::None;
    default:
      return Notice::None;
  }
}

/* Canonical English source strings; the widget
 * retranslates via lpTr, never freezes text. */
inline const char* noticeSource(Notice n) {
  switch (n) {
    case Notice::FallbackReduced:
      return "Experimental Filament engine "
             "unavailable; proven engine in use.";
    case Notice::Unavailable:
      return "No graphics engine could start.";
    case Notice::MarkerNotDurable:
      return "Experimental engine not started: "
             "its crash marker could not be saved; "
             "proven engine in use.";
    case Notice::CancelledMarkerKept:
      return "Experimental engine start was "
             "cancelled; it will be re-checked "
             "next launch.";
    case Notice::MarkerClearNotDurable:
      return "Graphics engine started, but its "
             "crash marker could not be cleared; "
             "the experimental engine may be "
             "re-checked next launch.";
    case Notice::None:
      return "";
  }
  return "";
}

inline bool shouldReset(ResetTrigger t, bool inFlight,
                        renderattemptgate::State s) {
  if (inFlight) return false;
  if (t == ResetTrigger::SessionEnd) return false;
  return s == renderattemptgate::State::Unavailable ||
         s == renderattemptgate::State::Cancelled ||
         s == renderattemptgate::State::Ready ||
         s == renderattemptgate::State::FallbackReduced;
}

/* D-C643-4: no session or no ready gate, no
 * surface -- a feed cannot invent one. */
inline bool surfaceAllowed(
    bool sessionActive, renderattemptgate::State s) {
  return sessionActive &&
         (s == renderattemptgate::State::Ready ||
          s == renderattemptgate::State::
                   FallbackReduced);
}

inline bool renderAttemptConsumerOk643() {
  using E = renderattempt::Engine;
  using G = renderattemptgate::Gate;
  using O = renderattemptgate::Outcome;
  G g;
  auto b = g.begin(E::ExperimentalFilament, true);
  auto c = g.confirmBegin(true);
  auto f = g.resolve(O::Failed);
  auto dFallback = directiveForResolve(f, O::Failed);
  auto both = g.resolve(O::Failed);
  auto dBoth = directiveForResolve(both, O::Failed);
  G g2;
  g2.begin(E::ExperimentalFilament, true);
  auto blocked = g2.confirmBegin(false);
  G g3;
  auto stray = g3.resolve(O::Ready);
  return directiveForBegin(b, E::ExperimentalFilament) ==
             Directive::StartExperimental &&
         directiveForConfirm(c) ==
             Directive::StartExperimental &&
         dFallback == Directive::StartProvenFallback &&
         dBoth == Directive::Unavailable &&
         noticeForDirective(dBoth, both.keepMarker) ==
             Notice::Unavailable &&
         directiveForConfirm(blocked) ==
             Directive::StartProvenAfterMarkerFailure &&
         directiveForResolve(stray, O::Ready) ==
             Directive::Refused &&
         !validOutcome(3) && !validOutcome(-1) &&
         validOutcome(0) && validOutcome(2) &&
         !surfaceAllowed(true,
                         renderattemptgate::State::Idle) &&
         surfaceAllowed(true,
                        renderattemptgate::State::Ready) &&
         !surfaceAllowed(false,
                         renderattemptgate::State::Ready) &&
         shouldReset(ResetTrigger::NewSession, false,
                     renderattemptgate::State::Unavailable) &&
         !shouldReset(ResetTrigger::SessionEnd, false,
                      renderattemptgate::State::Unavailable) &&
         !shouldReset(ResetTrigger::OptInToggle, true,
                      renderattemptgate::State::ArmedFallback);
}

}  // namespace linkpoint::renderattemptconsumer
