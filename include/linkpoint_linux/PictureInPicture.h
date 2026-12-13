/* Mirror cycle 513: Android PR #390 Picture-in-Picture
 * mode for the 3D World viewport. Qt-free exact contract,
 * Linux desktop (mouse+keyboard, resizable multi-window,
 * XDG config, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never
 * copy. Android origin: PR #390 merge
 * 671b9b4e3f4ee569fa9275c1f80d8d2ff0a301a4, head
 * 27a88e770295101de07296c255c52f8c361425a2, base
 * 2969e5701db536ae1266f8b21fc721f763bdce03, 21 files
 * +770/-71, read exact via PAT (gh.py GET pulls/390 +
 * pulls/390/files + pulls/390/commits, GH_LIMIT=1000000,
 * uppercase). Credits ThermalHeadroom.h (c509 tiers /
 * 30 FPS divisor), BackgroundNotifications.h (c512
 * owning-window focus), DisconnectOrdering.h (c507
 * AgentPause / foreground), PressHoldJoystick.h (c511
 * clear-held). No prior Linux PiP contract existed
 * (PipBoy chrome is an unrelated design pack).
 * Camera-bookmark Linux leg still owed; noted, not
 * claimed, no scope-creep this cycle.
 *
 * D-C513-1: eligibility + opt-in. Setting
 * picture_in_picture_enabled, default OFF. Eligible iff
 * setting on, compositor/window-system support present,
 * connection CONNECTED or RECONNECTING, and the active
 * tab is WORLD (case-insensitive). Hardened: the world
 * viewport must actually be visible and no modal dialog
 * may be open (Android checks neither), and support
 * defaults to FALSE here (Android's deviceSupported
 * defaults true -- defect b).
 * D-C513-2: Linux window translation. There is no
 * Android PiP service on Linux, and Wayland clients
 * cannot demand always-on-top or placement. The world
 * QMainWindow itself transforms in place: chrome (nav,
 * docks, toolbars, status bar) hides, the window resizes
 * to a 16:9 mini viewport (480x270 logical default,
 * clamped to the work area, 320x180 floor when it fits),
 * and keep-above is REQUESTED -- _NET_WM_STATE_ABOVE on
 * X11, a KWin keep-above rule on KDE Wayland, and an
 * honest unsupported/no-guarantee result on generic
 * Wayland. Same window = the Filament Vulkan surface /
 * swapchain is preserved across the resize, never
 * recreated or moved between windows. Other windows of
 * the multi-window shell are untouched. Source-rect
 * hint is the VIEWPORT rect (Android passes the whole
 * decor view -- defect e), validated inside the window.
 * D-C513-3: actions. Exactly two, in order: voice mute
 * toggle (label/icon follow muted state) and restore
 * full window. Hardened: mute is disabled when voice is
 * not connected (Android always offers it -- defect f);
 * keyboard shortcuts + context menu + AT-SPI labels in
 * Linux parameters. Restore returns the saved geometry
 * and maximized/fullscreen state exactly.
 * D-C513-4: lifecycle / AgentPause. While the mini
 * window is visible the session counts as foreground:
 * AgentPause throttling is suppressed until mini closes
 * AND no UI window remains visible (visibleCount>0 ||
 * miniVisible, single transition callback). Rendering
 * continues while the viewport is active and visible
 * and not minimized, focused or not (desktop: a visible
 * unfocused mini window is the whole point); Android's
 * resumed || (started && pip) rule is pinned as the
 * origin mapping. Hardened auto-exit: disconnect,
 * setting switched off, or leaving the World tab exits
 * mini and restores (Android stays in PiP showing the
 * login screen -- defect c). WM close in mini restores
 * the full window, it does not quit.
 * D-C513-5: chrome-free viewport. In mini, none of:
 * navigation, banners, toasts, crash dialog, MCP card,
 * update gate, notification drawer (Android forgets
 * this one -- defect d), appearance/balance/profile/
 * abuse/URI dialogs, snapshot sheet, RLVa vignette, or
 * worn-HUD pass renders; only the world viewport does.
 * D-C513-6: input. Entering mini clears held keys/
 * buttons and halts movement once; world input is
 * inactive in mini (no mouselook capture, no joystick);
 * exiting restores viewport focus. Idempotent enter/
 * exit: repeated calls change nothing and re-fire no
 * transition.
 * D-C513-7: render caps. Mini caps at 30 FPS and
 * 0.50-0.65 render scale (permille 500-650), lightweight
 * upscaling, optional post-FX capped, worn HUD paused.
 * Frame divisor is ceil(refresh/30) so the result never
 * exceeds 30 (60->2, 90->3, 120->4, 144->5=28.8,
 * 75->3=25); badge "PiP <n>Hz". Mini takes precedence
 * over battery-saver/thermal profiles but never raises
 * a stricter cap. Hardened: with dynamic resolution
 * OFF the scale is fixed at 650, not forced dynamic
 * (Android forces enabled=true -- defect g).
 *
 * Defects not copied: (a) settings summary says leaving
 * the World TAB shrinks the viewport -- Android enters
 * on leaving the APP (auto-enter API 31+ /
 * onUserLeaveHint API 26-30) and only from World;
 * (b) deviceSupported defaults true, no viewport-
 * visible/modal check; (c) no exit on disconnect /
 * setting-off / tab change, login screen renders inside
 * PiP; (d) notification drawer not suppressed in PiP,
 * Compose HUD overlays mostly still render despite the
 * PR claim; (e) sourceRectHint is the whole decor view,
 * fixed 16:9 regardless of viewport; (f) mute action
 * offered with no voice session; (g) PiP forces dynamic
 * resolution on, GLES path caps only max scale (65)
 * with no 0.50 floor and batterySaverActive ignores
 * PiP -- Filament/GLES divergence; (h) isPowerConstrained
 * treats PiP as power pressure for unrelated eco paths,
 * badge masks Eco; (i) DevicePowerDisplayMonitor
 * telemetry copy is an unsynchronised read-modify-write;
 * (j) unrelated nanoClock injection bundled in
 * NativeBufferPool/SharedTextureCacheCoordinator -- not
 * mirrored in this slice.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::pip {

inline constexpr int kPr = 390;
inline constexpr int kAspectNum = 16;
inline constexpr int kAspectDen = 9;
inline constexpr int kTargetFps = 30;
inline constexpr int kMinScalePermille = 500;
inline constexpr int kMaxScalePermille = 650;
inline constexpr int kDefaultWidth = 480;
inline constexpr int kDefaultHeight = 270;
inline constexpr int kMinWidth = 320;
inline constexpr int kMinHeight = 180;
inline constexpr int kActionCount = 2;
inline constexpr const char* kMergeSha =
    "671b9b4e3f4ee569fa9275c1f80d8d2ff0a301a4";
inline constexpr const char* kHeadSha =
    "27a88e770295101de07296c255c52f8c361425a2";
inline constexpr const char* kSettingKey =
    "picture_in_picture_enabled";
inline constexpr bool kSettingDefault = false;

enum class Conn { Disconnected, Connecting, Connected,
                  Reconnecting, LoggingOut };
enum class Ineligible { None, SettingOff, Unsupported,
                        NotConnected, NotWorldTab,
                        ViewportHidden, ModalOpen };
struct Eligibility {
  Conn conn = Conn::Disconnected;
  std::string activeTab;
  bool settingEnabled = false;
  bool compositorSupported = false; /* hardened: defect b */
  bool viewportVisible = false;
  bool modalOpen = false;
};
inline bool isWorldTab(const std::string& t) {
  std::string s;
  for (char c : t) s += (c >= 'A' && c <= 'Z') ? char(c + 32) : c;
  return s == "world";
}
inline Ineligible eligibility(const Eligibility& e) {
  if (!e.settingEnabled) return Ineligible::SettingOff;
  if (!e.compositorSupported) return Ineligible::Unsupported;
  if (e.conn != Conn::Connected && e.conn != Conn::Reconnecting)
    return Ineligible::NotConnected;
  if (!isWorldTab(e.activeTab)) return Ineligible::NotWorldTab;
  if (!e.viewportVisible) return Ineligible::ViewportHidden;
  if (e.modalOpen) return Ineligible::ModalOpen;
  return Ineligible::None;
}
inline bool isEligible(const Eligibility& e) {
  return eligibility(e) == Ineligible::None;
}
/* Android origin mapping, pinned exact. */
inline bool androidShouldRender(bool active, bool resumed,
                                bool started, bool inPip) {
  return active && (resumed || (started && inPip));
}
/* Linux: visible + not minimized renders, focus or not. */
inline bool shouldRender(bool active, bool visible,
                         bool minimized) {
  return active && visible && !minimized;
}
inline bool appInForeground(int visibleWindowCount,
                            bool miniVisible) {
  return visibleWindowCount > 0 || miniVisible;
}
inline bool agentPauseSuppressed(bool miniVisible) {
  return miniVisible;
}

/* D-C513-2 geometry. */
struct Rect { int x = 0, y = 0, w = 0, h = 0; };
inline bool rectEmpty(const Rect& r) { return r.w <= 0 || r.h <= 0; }
inline Rect miniSizeFor(int workW, int workH) {
  if (workW <= 0 || workH <= 0) return {};
  int w = std::min(kDefaultWidth, workW);
  int h = w * kAspectDen / kAspectNum;
  if (h > workH) { h = workH; w = h * kAspectNum / kAspectDen; }
  if (w >= kMinWidth && h < kMinHeight && workH >= kMinHeight) {
    h = kMinHeight; w = h * kAspectNum / kAspectDen;
  }
  return {0, 0, w, h};
}
inline bool aspectOk(const Rect& r) {
  if (rectEmpty(r)) return false;
  return std::abs(r.w * kAspectDen - r.h * kAspectNum) <= kAspectNum;
}
inline Rect clampToWorkArea(Rect r, const Rect& work) {
  if (rectEmpty(r) || rectEmpty(work)) return r;
  r.w = std::min(r.w, work.w); r.h = std::min(r.h, work.h);
  r.x = std::clamp(r.x, work.x, work.x + work.w - r.w);
  r.y = std::clamp(r.y, work.y, work.y + work.h - r.h);
  return r;
}
/* Viewport rect if valid inside window, else window. */
inline Rect sourceRectHint(const Rect& window,
                           const Rect& viewport) {
  if (rectEmpty(viewport)) return window;
  if (viewport.x < window.x || viewport.y < window.y ||
      viewport.x + viewport.w > window.x + window.w ||
      viewport.y + viewport.h > window.y + window.h)
    return window;
  return viewport;
}
enum class Platform { X11, WaylandKde, WaylandGeneric };
enum class KeepAbove { NetWmStateAbove, KWinRule,
                       UnsupportedNoGuarantee };
inline KeepAbove keepAbovePlan(Platform p) {
  switch (p) {
    case Platform::X11: return KeepAbove::NetWmStateAbove;
    case Platform::WaylandKde: return KeepAbove::KWinRule;
    case Platform::WaylandGeneric:
      return KeepAbove::UnsupportedNoGuarantee;
  }
  return KeepAbove::UnsupportedNoGuarantee;
}
inline bool keepAboveGuaranteed(Platform) {
  return false; /* a request, never a guarantee */
}

/* D-C513-3 actions. */
enum class Action { MuteToggle, Restore };
inline std::vector<Action> actions() {
  return {Action::MuteToggle, Action::Restore};
}
inline const char* actionLabelKey(Action a, bool voiceMuted) {
  if (a == Action::Restore) return "pip.action.fullscreen";
  return voiceMuted ? "pip.action.unmute" : "pip.action.mute";
}
inline bool actionEnabled(Action a, bool voiceConnected) {
  return a == Action::Restore || voiceConnected; /* defect f */
}

/* D-C513-5 chrome suppression. */
enum class Chrome { Viewport, Navigation, Banner, Toast,
  CrashDialog, McpCard, UpdateGate, NotificationDrawer,
  AppearanceSheet, BalanceDialog, ProfileDialog,
  AbuseDialog, UriDialog, SnapshotSheet, RlvaVignette,
  WornHud };
inline bool chromeVisible(Chrome c, bool mini) {
  return !mini || c == Chrome::Viewport;
}

/* D-C513-4/6 state machine. */
enum class ExitReason { RestoreAction, Disconnect,
                        SettingOff, TabAway, WmClose };
struct Transition {
  bool changed = false;
  bool hideChrome = false;
  bool requestKeepAbove = false;
  bool clearHeld = false;
  bool haltMovement = false;
  bool restoreGeometry = false;
  bool restoreFocus = false;
  bool quitApp = false;
};
struct Controller {
  bool mini = false;
  Rect savedGeometry{};
  bool savedMaximized = false;
  bool savedFullscreen = false;
  int transitions = 0;
  Transition enter(const Eligibility& e, const Rect& current,
                   bool maximized, bool fullscreen) {
    Transition t;
    if (mini || !isEligible(e)) return t;
    mini = true; transitions++;
    savedGeometry = current;
    savedMaximized = maximized;
    savedFullscreen = fullscreen;
    t.changed = t.hideChrome = t.requestKeepAbove = true;
    t.clearHeld = t.haltMovement = true;
    return t;
  }
  Transition exit(ExitReason) {
    Transition t;
    if (!mini) return t;
    mini = false; transitions++;
    t.changed = t.restoreGeometry = t.restoreFocus = true;
    t.quitApp = false; /* WM close in mini restores */
    return t;
  }
  /* Hardened auto-exit checks (defect c). */
  Transition onConn(Conn c) {
    if (mini && c != Conn::Connected && c != Conn::Reconnecting)
      return exit(ExitReason::Disconnect);
    return {};
  }
  Transition onSetting(bool enabled) {
    if (mini && !enabled) return exit(ExitReason::SettingOff);
    return {};
  }
  Transition onTab(const std::string& tab) {
    if (mini && !isWorldTab(tab)) return exit(ExitReason::TabAway);
    return {};
  }
  bool worldInputActive(bool viewportFocused) const {
    return !mini && viewportFocused;
  }
};

/* D-C513-7 render caps. */
struct RenderProfile {
  bool dynamicEnabled = false;
  int minPermille = 1000;
  int maxPermille = 1000;
  bool capPostFx = false;
  bool highQualityUpscaling = true;
  bool pauseWornHud = false;
  int targetFps = 0; /* 0 = uncapped */
};
inline RenderProfile resolveProfile(bool mini, bool batterySaver,
                                    int thermalTier /*0..2*/,
                                    bool dynamicResUser) {
  RenderProfile p;
  if (mini) {
    p.dynamicEnabled = dynamicResUser; /* defect g */
    p.minPermille = dynamicResUser ? kMinScalePermille
                                   : kMaxScalePermille;
    p.maxPermille = kMaxScalePermille;
    p.capPostFx = true;
    p.highQualityUpscaling = false;
    p.pauseWornHud = true;
    p.targetFps = kTargetFps;
    return p;
  }
  if (batterySaver || thermalTier >= 2) {
    p.dynamicEnabled = true;
    p.minPermille = 500; p.maxPermille = 720;
    p.capPostFx = true; p.highQualityUpscaling = false;
    p.targetFps = kTargetFps;
    return p;
  }
  if (thermalTier == 1) {
    p.dynamicEnabled = true;
    p.minPermille = 500; p.maxPermille = 900;
    p.capPostFx = true;
    return p;
  }
  p.dynamicEnabled = dynamicResUser;
  p.minPermille = dynamicResUser ? 500 : 1000;
  return p;
}
inline int frameDivisor(double refreshHz) {
  if (!(refreshHz > 0) || !std::isfinite(refreshHz)) return 1;
  int d = (int)std::ceil(refreshHz / kTargetFps);
  return std::max(1, d);
}
inline double cappedFps(double refreshHz) {
  if (!(refreshHz > 0) || !std::isfinite(refreshHz)) return 0;
  return refreshHz / frameDivisor(refreshHz);
}
inline std::string fpsBadge(double refreshHz) {
  long n = std::lround(cappedFps(refreshHz));
  return "PiP " + std::to_string(n) + "Hz";
}

inline bool planOk(bool sameWindowSurfacePreserved,
                   bool keepAboveIsRequestOnly,
                   bool chromeFree, bool agentPauseSuppressedInMini,
                   bool inputHaltedOnEnter, bool autoExitHardened,
                   bool caps30And650, bool muteGatedOnVoice,
                   bool restoreExact, bool otherWindowsUntouched) {
  return sameWindowSurfacePreserved && keepAboveIsRequestOnly &&
         chromeFree && agentPauseSuppressedInMini &&
         inputHaltedOnEnter && autoExitHardened &&
         caps30And650 && muteGatedOnVoice && restoreExact &&
         otherWindowsUntouched;
}
inline std::vector<std::string> stringKeys() {
  return {"pip.action.mute", "pip.action.unmute",
          "pip.action.fullscreen", "pip.action.fullscreen_desc",
          "settings.pip.title", "settings.pip.summary_on",
          "settings.pip.summary_off"};
}
}  // namespace linkpoint::pip
