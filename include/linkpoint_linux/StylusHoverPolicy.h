/* StylusHoverPolicy.h -- mirror cycle 702.
 * Target: newest Android 084bb47d..879a2f03 is 15
 * commits (PR #1554 UI localization sweep with
 * ratchets tightened to zero, a CI sync-branch split,
 * and wall-clock polling removed from unit tests).
 * Linux already carries a localization ratchet, so
 * no genuine new feature lands from that delta; this
 * leg advances the #1252 remainder queued at c701:
 * stylus hover reticle targeting with a primary
 * side-button context menu (Android
 * StylusHoverTracker.kt @879a2f03). Linux had no
 * stylus/tablet policy (grep-verified). Cockpit
 * cross-pane drag-and-drop (#1252 other half) stays
 * queued.
 *
 * Linux translation (Qt6 desktop, mouse+keyboard+
 * tablet, resizable multi-window, AT-SPI): QTabletEvent
 * proximity enter/leave and hover moves for pen and
 * eraser pointer types only; mouse hover keeps its
 * existing path and never feeds the reticle. Screen-
 * reader / AT-SPI exploration runs first and wins:
 * while it is active the tracker stays silent, exactly
 * as TalkBack touch exploration precedes the tracker
 * on Android. The primary side button opens the
 * viewport context menu at the reticle pick and the
 * gesture is swallowed -- no camera orbit, no
 * tap-to-click. Qt6/moc tablet mount + base .so pick
 * feed pending U-66 -- contract only, not claimed.
 *
 * D-C702-1 tool gating + accessibility precedence
 *          (pen/eraser only; AT exploration first;
 *          non-finite coordinates refused),
 * D-C702-2 hover throttle (34 ms + 3 px, enter/exit
 *          immediate, exit only when hovering, first
 *          move dispatches, button edge bypasses),
 * D-C702-3 primary side-button rising edge (hover
 *          button state and generic press/release,
 *          no repeat while held, press swallows the
 *          gesture into a context-menu plan),
 * D-C702-4 consumer counters/status/teardown (reset
 *          on detach/proximity loss, counters zeroed
 *          only by teardown).
 * Defects not copied: Android compared event times
 * with a Long.MIN_VALUE sentinel, so a backwards
 * clock could overflow the elapsed subtraction --
 * Linux treats non-monotonic time as not-yet-due
 * unless it is the first dispatch; Android forwarded
 * NaN coordinates into the pick -- Linux refuses
 * non-finite positions without disturbing state.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <string>

namespace linkpoint::stylushover {

inline constexpr int kCycle = 702;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kMinIntervalMs = 34;
inline constexpr double kMinMoveDeltaPx = 3.0;
inline constexpr int kMaxHoverHz = 30;
inline constexpr const char* kStatusObjectName =
    "stylus_hover_status";
inline constexpr const char* kStatusKey =
    "shell.viewport.stylus_hover_status";
inline constexpr const char* kReticleKey =
    "viewport.stylus.reticle";
inline constexpr const char* kContextMenuKey =
    "viewport.stylus.context_menu";

enum class Tool { Mouse, Touch, Pen, Eraser, Unknown };
enum class HoverAction { Enter, Move, Exit, Other };

inline bool isStylusTool(Tool t) {
  return t == Tool::Pen || t == Tool::Eraser;
}
inline const char* toolKey(Tool t) {
  switch (t) {
    case Tool::Pen: return "viewport.stylus.tool.pen";
    case Tool::Eraser: return "viewport.stylus.tool.eraser";
    case Tool::Mouse: return "viewport.stylus.tool.mouse";
    case Tool::Touch: return "viewport.stylus.tool.touch";
    case Tool::Unknown: return "viewport.stylus.tool.unknown";
  }
  return "viewport.stylus.tool.unknown";
}

struct Dispatch {
  bool dispatched = false;
  HoverAction action = HoverAction::Other;
  double x = 0;
  double y = 0;
  bool primaryButtonDown = false;
  bool primaryButtonPressedEdge = false;
  std::string reason;
};

struct GesturePlan {
  bool openContextMenu = false;
  bool swallowGesture = false;
  bool cameraOrbit = false;
  bool tapToClick = false;
  std::string reason;
};

// D-C702-3: a primary side-button press (hover edge,
// generic press, or button-down contact) maps to the
// context menu and swallows the gesture whole.
inline GesturePlan planPrimaryButtonPress(bool stylusTool,
                                          bool risingEdge) {
  GesturePlan p;
  if (!stylusTool) { p.reason = "not-stylus-tool"; return p; }
  if (!risingEdge) { p.reason = "not-rising-edge"; return p; }
  p.openContextMenu = true;
  p.swallowGesture = true;
  p.cameraOrbit = false;
  p.tapToClick = false;
  p.reason = "stylus-primary-context-menu";
  return p;
}

class Tracker {
 public:
  // D-C702-1/2: accessibility exploration wins first;
  // only pen/eraser hover feeds the reticle.
  Dispatch onHover(HoverAction action, Tool tool, double x,
                   double y, bool primaryButtonDown,
                   int64_t eventTimeMs,
                   bool accessibilityExploring = false) {
    Dispatch d;
    d.action = action;
    d.x = x;
    d.y = y;
    d.primaryButtonDown = primaryButtonDown;
    if (accessibilityExploring) {
      ++suppressedAccessibility_;
      d.reason = "accessibility-exploration-first";
      return d;
    }
    if (!isStylusTool(tool)) {
      ++refusedTool_;
      d.reason = "not-stylus-tool";
      return d;
    }
    if (!std::isfinite(x) || !std::isfinite(y)) {
      ++refusedNonFinite_;
      d.reason = "non-finite-coordinate";
      return d;
    }
    const bool edge = primaryButtonDown && !lastPrimaryDown_;
    d.primaryButtonPressedEdge = edge;
    switch (action) {
      case HoverAction::Enter: {
        hovering_ = true;
        lastPrimaryDown_ = primaryButtonDown;
        lastTimeMs_ = eventTimeMs;
        lastX_ = x;
        lastY_ = y;
        hasLast_ = true;
        d.dispatched = true;
        d.reason = "hover-enter";
        ++dispatched_;
        if (edge) ++edges_;
        return d;
      }
      case HoverAction::Move: {
        hovering_ = true;
        lastPrimaryDown_ = primaryButtonDown;
        const bool due = !hasLast_ ||
            (eventTimeMs >= lastTimeMs_ &&
             eventTimeMs - lastTimeMs_ >= kMinIntervalMs);
        const double delta = hasLast_
            ? std::hypot(x - lastX_, y - lastY_)
            : kMinMoveDeltaPx;
        if (!edge && !(due && delta >= kMinMoveDeltaPx)) {
          ++throttled_;
          d.primaryButtonPressedEdge = false;
          d.reason = !due ? "throttled-interval"
                          : "throttled-delta";
          return d;
        }
        lastTimeMs_ = eventTimeMs;
        lastX_ = x;
        lastY_ = y;
        hasLast_ = true;
        d.dispatched = true;
        d.reason = edge ? "primary-button-edge" : "hover-move";
        ++dispatched_;
        if (edge) ++edges_;
        return d;
      }
      case HoverAction::Exit: {
        const bool was = hovering_;
        resetState();
        if (!was) {
          d.primaryButtonPressedEdge = false;
          d.reason = "exit-without-hover";
          return d;
        }
        d.dispatched = true;
        d.primaryButtonPressedEdge = false;
        d.reason = "hover-exit";
        ++dispatched_;
        return d;
      }
      case HoverAction::Other:
        d.primaryButtonPressedEdge = false;
        d.reason = "unsupported-action";
        return d;
    }
    d.reason = "unsupported-action";
    return d;
  }

  // D-C702-3: generic-motion style press/release for
  // styli that report the side button separately.
  bool onGenericButtonPress(Tool tool, bool isPrimaryButton) {
    if (!isStylusTool(tool) || !isPrimaryButton) return false;
    if (lastPrimaryDown_) return false;
    lastPrimaryDown_ = true;
    ++edges_;
    return true;
  }
  void onGenericButtonRelease(Tool tool, bool isPrimaryButton) {
    if (!isStylusTool(tool)) return;
    if (isPrimaryButton) lastPrimaryDown_ = false;
  }

  // D-C702-4: detach / proximity loss resets tracking
  // state; counters survive until teardown.
  void reset() { resetState(); }
  void teardown() {
    resetState();
    dispatched_ = throttled_ = edges_ = 0;
    refusedTool_ = refusedNonFinite_ = 0;
    suppressedAccessibility_ = 0;
  }

  bool hovering() const { return hovering_; }
  bool primaryDown() const { return lastPrimaryDown_; }
  int dispatched() const { return dispatched_; }
  int throttled() const { return throttled_; }
  int edges() const { return edges_; }
  int refusedTool() const { return refusedTool_; }
  int refusedNonFinite() const { return refusedNonFinite_; }
  int suppressedAccessibility() const {
    return suppressedAccessibility_;
  }
  std::string status() const {
    return std::string(kStatusKey) + " hovering=" +
        (hovering_ ? "1" : "0") +
        " dispatched=" + std::to_string(dispatched_) +
        " throttled=" + std::to_string(throttled_) +
        " edges=" + std::to_string(edges_);
  }

 private:
  void resetState() {
    hovering_ = false;
    hasLast_ = false;
    lastTimeMs_ = 0;
    lastX_ = 0;
    lastY_ = 0;
    lastPrimaryDown_ = false;
  }
  bool hovering_ = false;
  bool hasLast_ = false;
  int64_t lastTimeMs_ = 0;
  double lastX_ = 0;
  double lastY_ = 0;
  bool lastPrimaryDown_ = false;
  int dispatched_ = 0;
  int throttled_ = 0;
  int edges_ = 0;
  int refusedTool_ = 0;
  int refusedNonFinite_ = 0;
  int suppressedAccessibility_ = 0;
};

inline bool stylusHoverOk702() {
  Tracker t;
  auto enter = t.onHover(HoverAction::Enter, Tool::Pen,
                         100, 100, false, 1000);
  auto jitter = t.onHover(HoverAction::Move, Tool::Pen,
                          101, 100, false, 1010);
  auto move = t.onHover(HoverAction::Move, Tool::Pen,
                        110, 100, false, 1040);
  auto edge = t.onHover(HoverAction::Move, Tool::Eraser,
                        110, 100, true, 1041);
  auto held = t.onHover(HoverAction::Move, Tool::Pen,
                        110, 100, true, 1042);
  auto mouse = t.onHover(HoverAction::Move, Tool::Mouse,
                         200, 200, false, 2000);
  auto exit = t.onHover(HoverAction::Exit, Tool::Pen,
                        110, 100, false, 2100);
  auto exit2 = t.onHover(HoverAction::Exit, Tool::Pen,
                         110, 100, false, 2200);
  auto plan = planPrimaryButtonPress(true, true);
  return enter.dispatched && !jitter.dispatched &&
      move.dispatched && edge.dispatched &&
      edge.primaryButtonPressedEdge && !held.dispatched &&
      !mouse.dispatched && exit.dispatched &&
      !exit2.dispatched && plan.openContextMenu &&
      plan.swallowGesture && !plan.cameraOrbit &&
      !plan.tapToClick && kMinIntervalMs == 34 &&
      kMinMoveDeltaPx == 3.0;
}

}  // namespace linkpoint::stylushover
