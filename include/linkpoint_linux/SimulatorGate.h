#pragma once
/* Mirror cycle 542: Android PR #374 "Gate simulator
 * controls on connection state with safe UI action
 * boundary" (merge
 * 44013776dca9b1a356f6cefb5a27e1a70d76a6e4, head
 * 9a249e6449bea28603d737442094243cf760470e, base
 * 8707335db3a7b5bb7c63dc38e854e88017e84f53, 9 files
 * +980/-201, read exact via PAT gh.py GET pulls/374+files
 * GH_LIMIT=1000000/10000000 uppercase; brief head
 * aaf71c4159af414b2926d3260ed380963ca9763c verified as
 * current Android remote main, merge PR #387, not the
 * PR head). Qt-free exact contract, Linux desktop
 * (mouse+keyboard, resizable multi-window, XDG config,
 * Filament Vulkan over linkpoint-base linuxX64/linuxArm64
 * .so C ABI) -- translation, never copy. No prior Linux
 * connected-session safe-dispatch / reconnecting-banner
 * contract; credits c539 live regions (polite announcer),
 * c512 background notifications, c533 pause/handover for
 * adjacent state, extended not duplicated. This chunk is
 * ONLY the gating boundary; live Qt6/base wiring U-66.
 *
 * D-C542-1: isConnected is exactly state==CONNECTED.
 * ConnectionState has four values (DISCONNECTED,
 * CONNECTING, CONNECTED, LOGGING_OUT -- there is no
 * RECONNECTING value; a reconnect is CONNECTING after
 * having been CONNECTED). Every simulator-mutating
 * dispatch and control keys off this one predicate.
 * D-C542-2: safe-dispatch boundary. runConnected checks
 * the predicate BEFORE invoking the action (action body
 * never runs while not connected), catches ONLY the
 * typed NotConnectedError a requireConnected() race
 * raises between check and call, rethrows cancellation
 * untouched, and propagates every other exception --
 * a programming error is never relabelled "disconnected".
 * Returns an outcome; the disconnected callback fires
 * exactly once per rejected dispatch when a message is
 * supplied, and a throwing callback cannot turn a
 * rejection into a crash (counted, swallowed).
 * D-C542-3: no optimistic local mutation on failure.
 * Callers apply local UI state (script running toggle,
 * flag toggles, permission chips) only on Dispatched;
 * Skipped/RaceRejected leave local state untouched.
 * D-C542-4: control gating by kind. SimulatorMutating
 * controls enable iff connected && their own extra gate
 * (canLink, selectedObject, permission bit, canCommitPbr,
 * !copyingContents, canSave, broadcast non-blank,
 * buy-available, deed-group selected, confirm validation).
 * LocalInput, Inspection, Dismissal and CachedOpen stay
 * enabled in every state: typing a broadcast, editing
 * script code, inspecting an object, cancelling a dialog
 * and opening the cached balance dialog never gate.
 * D-C542-5: banner per simulator surface (Build Studio,
 * LSL editor, Estate tools) while not connected, with
 * text keyed by the actual state: reconnecting only
 * when CONNECTING after a prior CONNECTED, connecting
 * on first connect, disconnected / logging-out named
 * honestly. Balance and World surfaces get no banner
 * (cached dialog / inline status instead). Android
 * strings exact: notice "Reconnecting to simulator.
 * Simulator actions pause until connected.", action
 * "Reconnecting to simulator. Please wait until
 * connected." -- i18n keys shell_reconnecting_*.
 * D-C542-6: auto-refresh is edge-triggered and
 * coalesced. Balance refresh, estate covenant request,
 * task-inventory fetch and script-running query fire on
 * the transition INTO connected (task inventory also
 * needs selection + Contents tab), never while gated,
 * and a reconnect flap inside the coalesce window is
 * suppressed+counted instead of refetching per flap.
 * D-C542-7: epoch guard. Each transition into CONNECTED
 * bumps a session epoch; a dispatch token captured
 * before a disconnect is stale after reconnect even
 * though the predicate is true again, so a queued
 * pre-disconnect action never fires against a possibly
 * different simulator/session. Stale = rejected with
 * the same callback path, action body not run.
 * D-C542-8: Linux desktop translation. Gated controls
 * stay keyboard-focusable with aria-disabled + tooltip
 * reason (Qt6 setEnabled(false) alone drops focus and
 * explains nothing); mouse, keyboard shortcut and
 * AT-SPI activation all route through the same
 * runConnected boundary; one polite announcement per
 * state epoch across all windows (multi-window banner
 * dedupe, c539 announcer), never one per panel; no new
 * XDG state (gate is session-derived, nothing persisted).
 *
 * Defects in the Android original, NOT copied:
 *  1. Banner reads "Reconnecting" for every !CONNECTED
 *     state incl. initial CONNECTING, DISCONNECTED and
 *     LOGGING_OUT (no RECONNECTING state exists).
 *  2. runCatching + IllegalStateException catch relabels
 *     any programming-error ISE as a disconnect.
 *  3. A throwing onDisconnected callback propagates out
 *     of the boundary it was meant to make safe.
 *  4. Check-then-act race only handled for ISE; partial
 *     side effects before the throw are reported as
 *     "not done" with no exactly-once accounting.
 *  5. LaunchedEffect(isConnected) refetches balance /
 *     covenant on every reconnect flap, uncoalesced.
 *  6. Disabled Compose controls leave the focus order
 *     with no reason announced (keyboard/AT dead end).
 *  7. Banner polite live region duplicated per panel.
 *  8. Source-string contract tests + ephemeral-port
 *     LocalGridServer socket test (never on Linux leg).
 */
#include <cstdint>
#include <functional>
#include <string>

namespace linkpoint::simgate {

inline constexpr int kPrNumber = 374;
inline constexpr int kPrFiles = 9;
inline constexpr int kPrAdd = 980;
inline constexpr int kPrDel = 201;
inline constexpr int kDefectCount = 8;
inline constexpr const char* kMergeSha =
    "44013776dca9b1a356f6cefb5a27e1a70d76a6e4";
inline constexpr const char* kHeadSha =
    "9a249e6449bea28603d737442094243cf760470e";
inline constexpr const char* kBaseSha =
    "8707335db3a7b5bb7c63dc38e854e88017e84f53";
inline constexpr const char* kNoticeText =
    "Reconnecting to simulator. Simulator actions pause "
    "until connected.";
inline constexpr const char* kActionText =
    "Reconnecting to simulator. Please wait until "
    "connected.";
inline constexpr int64_t kAutoRefreshCoalesceMs = 1500;

enum class ConnectionState {
  Disconnected, Connecting, Connected, LoggingOut
};
enum class Surface {
  Balance, BuildStudio, LslEditor, Estate, WorldLink
};
enum class ControlKind {
  SimulatorMutating, LocalInput, Inspection, Dismissal,
  CachedOpen
};
enum class Outcome {
  Dispatched, SkippedNotConnected, RaceRejected,
  StaleEpoch
};
enum class BannerKey {
  None, Reconnecting, Connecting, Disconnected,
  LoggingOut
};

/* Typed race signal: the ONLY exception the boundary
 * converts to a rejection (defect 2 fix). */
struct NotConnectedError {};
struct CancellationError {};

inline bool isConnected(ConnectionState s) {
  return s == ConnectionState::Connected;
}

/* D-C542-4 */
inline bool controlEnabled(ConnectionState s,
                           ControlKind kind,
                           bool extraGate = true) {
  if (kind != ControlKind::SimulatorMutating) return true;
  return isConnected(s) && extraGate;
}
/* Named extra gates, Android vectors exact. */
inline bool linkEnabled(ConnectionState s, bool canLink) {
  return controlEnabled(s, ControlKind::SimulatorMutating,
                        canLink);
}
inline bool broadcastEnabled(ConnectionState s,
                             const std::string& msg) {
  bool nonBlank = false;
  for (char c : msg)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      nonBlank = true;
  return controlEnabled(s, ControlKind::SimulatorMutating,
                        nonBlank);
}
inline bool confirmEnabled(ConnectionState s, bool valid) {
  return controlEnabled(s, ControlKind::SimulatorMutating,
                        valid);
}
inline bool saveCompileEnabled(ConnectionState s,
                               bool canSave) {
  return controlEnabled(s, ControlKind::SimulatorMutating,
                        canSave);
}
inline bool pbrCommitEnabled(ConnectionState s,
                             bool canCommit) {
  return controlEnabled(s, ControlKind::SimulatorMutating,
                        canCommit);
}
inline bool contentsCopyEnabled(ConnectionState s,
                                bool copying) {
  return controlEnabled(s, ControlKind::SimulatorMutating,
                        !copying);
}
inline bool permissionEnabled(ConnectionState s,
                              uint64_t effectiveOwner,
                              uint64_t permBit) {
  return controlEnabled(s, ControlKind::SimulatorMutating,
                        (effectiveOwner & permBit) != 0);
}

/* D-C542-5 */
inline bool bannerSurface(Surface s) {
  return s == Surface::BuildStudio ||
         s == Surface::LslEditor || s == Surface::Estate;
}
inline BannerKey bannerKey(ConnectionState s, Surface surf,
                           bool wasConnected) {
  if (isConnected(s) || !bannerSurface(surf))
    return BannerKey::None;
  switch (s) {
    case ConnectionState::Connecting:
      return wasConnected ? BannerKey::Reconnecting
                          : BannerKey::Connecting;
    case ConnectionState::Disconnected:
      return BannerKey::Disconnected;
    case ConnectionState::LoggingOut:
      return BannerKey::LoggingOut;
    case ConnectionState::Connected:
      return BannerKey::None;
  }
  return BannerKey::None;
}
inline const char* bannerI18nKey(BannerKey k) {
  switch (k) {
    case BannerKey::Reconnecting:
      return "shell_reconnecting_simulator_notice";
    case BannerKey::Connecting:
      return "shell_connecting_simulator_notice";
    case BannerKey::Disconnected:
      return "shell_disconnected_simulator_notice";
    case BannerKey::LoggingOut:
      return "shell_logging_out_simulator_notice";
    case BannerKey::None: return "";
  }
  return "";
}

/* D-C542-2/3/7 boundary. */
struct Gate {
  ConnectionState state = ConnectionState::Disconnected;
  bool wasConnected = false;
  uint64_t epoch = 0;
  int callbackErrors = 0;
  int announcements = 0;
  uint64_t announcedEpoch = UINT64_MAX;

  void setState(ConnectionState s) {
    if (s == ConnectionState::Connected &&
        state != ConnectionState::Connected) {
      epoch++;
      wasConnected = true;
    }
    state = s;
  }
  bool connected() const { return isConnected(state); }
  uint64_t token() const { return epoch; }

  /* One polite announcement per epoch (D-C542-8). */
  bool announceOnce() {
    if (announcedEpoch == epoch) return false;
    announcedEpoch = epoch;
    announcements++;
    return true;
  }

  template <typename Action>
  Outcome runConnected(Action&& action,
                       const std::string* message = nullptr,
                       const std::function<void(
                           const std::string&)>* onDisc =
                           nullptr,
                       const uint64_t* tok = nullptr) {
    auto reject = [&](Outcome o) {
      if (message && onDisc && *onDisc) {
        try { (*onDisc)(*message); }
        catch (...) { callbackErrors++; }
      }
      return o;
    };
    if (!connected())
      return reject(Outcome::SkippedNotConnected);
    if (tok && *tok != epoch)
      return reject(Outcome::StaleEpoch);
    try {
      action();
    } catch (const NotConnectedError&) {
      return reject(Outcome::RaceRejected);
    }
    /* CancellationError and everything else propagate. */
    return Outcome::Dispatched;
  }
};

/* D-C542-3: optimistic mutation only on Dispatched. */
template <typename Apply>
inline bool applyOptimistic(Outcome o, Apply&& apply) {
  if (o != Outcome::Dispatched) return false;
  apply();
  return true;
}

/* D-C542-6 edge-triggered coalesced auto-refresh. */
struct AutoRefresh {
  int64_t lastFiredMs = -1;
  int fired = 0;
  int suppressed = 0;
  bool onTransition(ConnectionState prev,
                    ConnectionState cur, int64_t nowMs,
                    bool extraGate = true) {
    if (isConnected(prev) || !isConnected(cur) ||
        !extraGate)
      return false;
    if (lastFiredMs >= 0 &&
        nowMs - lastFiredMs < kAutoRefreshCoalesceMs) {
      suppressed++;
      return false;
    }
    lastFiredMs = nowMs;
    fired++;
    return true;
  }
};
/* Task-inventory fetch extra gate: selection + Contents. */
inline bool taskInventoryGate(bool hasSelection,
                              bool contentsTab) {
  return hasSelection && contentsTab;
}

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::simgate
