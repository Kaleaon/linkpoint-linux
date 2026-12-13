/* Mirror cycle 521: Android PR #346 "Forward rebind
 * dialog window input to WorldInputController".
 * Qt-free exact contract, Linux desktop (C++ Qt6,
 * keyboard-first, XDG, Filament Vulkan over
 * linkpoint-base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. Android origin: PR #346
 * merge df87b300202b885ca9e08582f07ba0193891f95e,
 * head 012447e65502e30abc82ca4f8c548ef01aa49f10,
 * base 4d6b9f65d89ce55e1e03776508bd6e72abe76e0c,
 * 4 files +124/-11 (exact via PAT gh.py
 * pulls/346+files GH_LIMIT=1000000). Root cause:
 * the live hardware-rebind modal is a separate
 * dialog Window with its own callback; the activity
 * window intercept never sees its key/generic-motion
 * events, so hardware keyboard + gamepad capture
 * starved while the dialog was focused. Fix wraps
 * the dialog callback forwarding dispatchKeyEvent +
 * dispatchGenericMotionEvent to the world-input
 * controller, consumed short-circuits, unconsumed
 * delegates to the base callback, dispose restores
 * base only if the wrapper is still installed, and
 * a missing dialog window/callback skips safely.
 * Remainder recorded, unmirrored: the same PR's
 * VoiceController mirror-job session-identity guards
 * + NonCancellable join-on-teardown (39/-9 in
 * core VoiceController.kt) -- a voice-session slice,
 * not rebind input; queued separately. Credits:
 * U55 game-control parameters, c510 focus ring;
 * no prior Linux rebind-dialog forwarding contract.
 * Camera-bookmark Linux leg still owed; noted, it
 * does not displace this target.
 *
 * D-C521-1: separate-window forwarding. A modal
 * rebind dialog is its own top-level window (Qt6:
 * QDialog is a separate QWidget window; Wayland
 * xdg-toplevel / X11 WM window) and receives input
 * independently of the main window. While capture
 * is armed, BOTH key events and generic-motion
 * events (gamepad axes/buttons, joystick hats --
 * evdev/SDL analogue) arriving at the dialog are
 * offered to the world-input capture sink FIRST.
 * Forwarding only keys (the pre-#346 state) is the
 * defect: gamepad rebind silently never fires.
 * D-C521-2: consumed short-circuits, unconsumed
 * delegates. If the sink consumes the event the
 * base dialog handler never sees it (result true);
 * if the sink declines, the base handler runs and
 * its result stands. Neither path double-delivers.
 * D-C521-3: navigation preserved. Escape/Back
 * cancels, Tab/Shift+Tab moves focus, Enter/Space
 * activates the focused button -- these reach the
 * base handler. Android achieves this by the sink
 * returning false for non-captured nav keys.
 * Hardened translation: nav keys bypass the sink
 * entirely by default, so a sink bug cannot trap
 * keyboard focus in the modal (keyboard-first
 * desktop); binding Escape/Tab themselves needs
 * the explicit captureNavKeys opt-in, recorded as
 * a deliberate divergence (Android cannot bind
 * Escape at all through this path -- defect noted,
 * not copied silently).
 * D-C521-4: install guards. No dialog window
 * (preview/non-dialog host) or no base handler:
 * skip install, events delegate as if unwrapped,
 * never crash. Double-install on the same dialog
 * is refused (Android re-wraps on recomposition
 * churn inside the dialog text slot; the identity
 * restore keeps it correct but layers wrappers --
 * not copied). Install returns a generation token.
 * D-C521-5: identity restore. Dispose restores the
 * base handler ONLY if this wrapper is still the
 * installed one (token match). If another wrapper
 * layered on top meanwhile, restore is a no-op --
 * never clobber a successor. Uninstall is
 * idempotent; a stale token uninstalls nothing.
 * D-C521-6: dialog discovery. The dialog window is
 * found by walking the ancestor chain from the
 * content widget to the first dialog-window
 * ancestor; no such ancestor = no dialog (D-4
 * skip). Hardened: discovery is re-run per install,
 * never cached across dialog instances (Android
 * remember(dialogView) can hold a stale window if
 * the view is reparented -- not copied).
 * D-C521-7: capture acceptance (Linux translation,
 * shell policy, no protocol invented). A forwarded
 * event is bindable only if: key press (not
 * release, not auto-repeat -- holding a key must
 * not rebind repeatedly), or generic-motion button
 * press, or axis deflection |v| >= 0.5 (past
 * deadzone, sign = direction). Releases/repeats/
 * sub-threshold axes are forwarded-and-declined so
 * the base handler still sees them. Sink identity
 * is pinned at install; swapping the world-input
 * controller mid-capture requires reinstall
 * (Android DisposableEffect keys on host.worldInput
 * -- same semantics, kept).
 * Qt6/XDG translation: QDialog::installEventFilter
 * on the dialog (or keyPressEvent override) +
 * evdev gamepad polling while armed; focus stays
 * in the dialog (Wayland keyboard grab is
 * compositor-owned -- never assume global capture);
 * bindings persist under XDG config
 * controls/rebind_capture_nav_keys (default false).
 * Filament Vulkan surface is untouched: capture is
 * input-only, rendering continues behind the modal.
 * Defects not copied: (1) wrapper installed from
 * composition content slot (recomposition churn);
 * (2) remember()-cached dialog window staleness;
 * (3) Escape/Tab unbindable with no opt-in;
 * (4) no double-wrap guard; (5) generic-motion
 * forwarded with no repeat/deadzone acceptance
 * policy at the dialog layer. Pending honestly:
 * Qt6 QDialog event filter + evdev gamepad + base
 * .so + live X11/Wayland capture leg. */
#pragma once
#include <cstdint>
#include <functional>
#include <vector>

namespace linkpoint::rebindinput {

inline constexpr int kPr = 346;
inline constexpr const char* kMergeSha =
    "df87b300202b885ca9e08582f07ba0193891f95e";
inline constexpr const char* kHeadSha =
    "012447e65502e30abc82ca4f8c548ef01aa49f10";
inline constexpr const char* kBaseSha =
    "4d6b9f65d89ce55e1e03776508bd6e72abe76e0c";
inline constexpr int kFiles = 4;
inline constexpr int kAdditions = 124;
inline constexpr int kDeletions = 11;
inline constexpr float kAxisCaptureThreshold = 0.5f;

enum class EventKind : int { Key = 0, GenericMotion = 1 };
enum class Key : int {
  Other = 0, Escape = 1, Tab = 2, BackTab = 3,
  Enter = 4, Space = 5, Back = 6
};
enum class Route : int {
  ForwardedConsumed = 0,  // sink took it, base skipped
  DelegatedBase = 1,      // sink declined/bypassed
  SkippedNoDialog = 2,    // install skipped, base path
  SkippedNoBase = 3,
  RefusedDoubleInstall = 4,
  RestoredBase = 5,
  RestoreSkippedSuccessor = 6,
  StaleToken = 7
};

struct InputEvent {
  EventKind kind = EventKind::Key;
  Key key = Key::Other;
  bool pressed = true;    // press vs release
  bool repeat = false;    // auto-repeat (keys)
  bool shift = false;
  int axisId = -1;        // generic motion
  float axisValue = 0.0f; // -1..1
  int buttonId = -1;      // generic motion button
};

inline bool isNavKey(Key k) {
  return k == Key::Escape || k == Key::Tab ||
         k == Key::BackTab || k == Key::Enter ||
         k == Key::Space || k == Key::Back;
}

/* D-C521-7 acceptance: bindable capture candidate. */
inline bool acceptableForCapture(const InputEvent& e) {
  if (!e.pressed || e.repeat) return false;
  if (e.kind == EventKind::Key) return true;
  if (e.buttonId >= 0) return true;
  if (e.axisId >= 0) {
    float v = e.axisValue < 0 ? -e.axisValue : e.axisValue;
    return v >= kAxisCaptureThreshold;
  }
  return false;
}

struct Ancestor {
  bool isDialogWindow = false;
  int windowId = -1;
};
/* D-C521-6: first dialog-window ancestor, else -1. */
inline int findDialogWindow(
    const std::vector<Ancestor>& chain) {
  for (const auto& a : chain)
    if (a.isDialogWindow) return a.windowId;
  return -1;
}

using Sink = std::function<bool(const InputEvent&)>;

class DialogInputForwarder {
 public:
  /* D-C521-4: returns token >0 on install, 0 on
   * skip/refusal; routeOut says which. */
  int install(int dialogWindowId, bool hasBaseHandler,
              Sink sink, bool captureNavKeys,
              Route* routeOut) {
    auto done = [&](Route r, int tok) {
      if (routeOut) *routeOut = r;
      return tok;
    };
    if (dialogWindowId < 0)
      return done(Route::SkippedNoDialog, 0);
    if (!hasBaseHandler || !sink)
      return done(Route::SkippedNoBase, 0);
    if (installed_ && dialogId_ == dialogWindowId)
      return done(Route::RefusedDoubleInstall, 0);
    installed_ = true;
    dialogId_ = dialogWindowId;
    sink_ = std::move(sink);
    captureNav_ = captureNavKeys;
    token_ = ++generation_;
    return done(Route::ForwardedConsumed, token_);
  }

  /* D-C521-1/2/3: offer to sink first (nav bypass
   * unless opted in); consumed short-circuits. */
  Route dispatch(const InputEvent& e) {
    if (!installed_) return Route::DelegatedBase;
    if (e.kind == EventKind::Key && isNavKey(e.key) &&
        !captureNav_)
      return Route::DelegatedBase;
    if (!acceptableForCapture(e))
      return Route::DelegatedBase;
    return sink_(e) ? Route::ForwardedConsumed
                    : Route::DelegatedBase;
  }

  /* D-C521-5: identity restore, idempotent. A
   * successor wrapper (newer token installed after
   * layering) is never clobbered: simulate layering
   * via noteSuccessorWrapped(). */
  Route uninstall(int token) {
    if (!installed_ || token != token_)
      return Route::StaleToken;
    if (successorWrapped_)
      return Route::RestoreSkippedSuccessor;
    installed_ = false;
    sink_ = nullptr;
    dialogId_ = -1;
    return Route::RestoredBase;
  }
  void noteSuccessorWrapped() { successorWrapped_ = true; }
  bool installed() const { return installed_; }
  int dialogId() const { return dialogId_; }

 private:
  bool installed_ = false;
  bool successorWrapped_ = false;
  bool captureNav_ = false;
  int dialogId_ = -1;
  int token_ = 0;
  int generation_ = 0;
  Sink sink_;
};

inline bool planOk(bool separateWindowForwarding,
                   bool keyAndMotionBoth,
                   bool consumedShortCircuits,
                   bool navPreserved,
                   bool installGuards,
                   bool identityRestore,
                   bool discoveryPerInstall,
                   bool acceptancePolicy,
                   bool sinkPinnedAtInstall,
                   bool shellCaptureNotAssumed) {
  return separateWindowForwarding && keyAndMotionBoth &&
         consumedShortCircuits && navPreserved &&
         installGuards && identityRestore &&
         discoveryPerInstall && acceptancePolicy &&
         sinkPinnedAtInstall && shellCaptureNotAssumed;
}

}  // namespace linkpoint::rebindinput
