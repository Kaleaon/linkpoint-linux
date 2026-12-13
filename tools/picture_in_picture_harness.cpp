/* Mirror cycle 513 harness: PR #390 picture-in-picture. */
#include "linkpoint_linux/PictureInPicture.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::pip;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static Eligibility good() {
  Eligibility e;
  e.conn = Conn::Connected; e.activeTab = "WORLD";
  e.settingEnabled = true; e.compositorSupported = true;
  e.viewportVisible = true; e.modalOpen = false;
  return e;
}
int main() {
  ck("pr 390", kPr == 390);
  ck("aspect 16/9", kAspectNum == 16 && kAspectDen == 9);
  ck("fps 30 scale 500-650", kTargetFps == 30 &&
     kMinScalePermille == 500 && kMaxScalePermille == 650);
  ck("merge sha len", std::strlen(kMergeSha) == 40);
  ck("head sha len", std::strlen(kHeadSha) == 40);
  ck("setting key default off",
     std::strcmp(kSettingKey, "picture_in_picture_enabled") == 0 &&
     !kSettingDefault);
  /* D-C513-1 eligibility */
  ck("eligible connected world", isEligible(good()));
  { auto e = good(); e.conn = Conn::Reconnecting;
    ck("eligible reconnecting", isEligible(e)); }
  { auto e = good(); e.activeTab = "world";
    ck("tab case-insensitive", isEligible(e)); }
  { auto e = good(); e.settingEnabled = false;
    ck("setting off ineligible",
       eligibility(e) == Ineligible::SettingOff); }
  { auto e = good(); e.compositorSupported = false;
    ck("unsupported ineligible",
       eligibility(e) == Ineligible::Unsupported); }
  { Eligibility e; ck("defaults ineligible (defect b)",
       !isEligible(e)); }
  for (Conn c : {Conn::Disconnected, Conn::Connecting,
                 Conn::LoggingOut}) {
    auto e = good(); e.conn = c;
    ck("not connected ineligible",
       eligibility(e) == Ineligible::NotConnected);
  }
  { auto e = good(); e.activeTab = "CHAT";
    ck("chat tab ineligible",
       eligibility(e) == Ineligible::NotWorldTab); }
  { auto e = good(); e.viewportVisible = false;
    ck("hidden viewport ineligible",
       eligibility(e) == Ineligible::ViewportHidden); }
  { auto e = good(); e.modalOpen = true;
    ck("modal ineligible", eligibility(e) == Ineligible::ModalOpen); }
  /* D-C513-4 render/foreground */
  ck("android resumed renders", androidShouldRender(1,1,1,0));
  ck("android started pip renders", androidShouldRender(1,0,1,1));
  ck("android started no pip stops", !androidShouldRender(1,0,1,0));
  ck("android inactive stops", !androidShouldRender(0,1,1,1));
  ck("linux visible unfocused renders", shouldRender(1,1,0));
  ck("linux minimized stops", !shouldRender(1,1,1));
  ck("linux hidden stops", !shouldRender(1,0,0));
  ck("foreground mini only", appInForeground(0, true));
  ck("foreground window only", appInForeground(1, false));
  ck("background neither", !appInForeground(0, false));
  ck("agentpause suppressed mini", agentPauseSuppressed(true) &&
     !agentPauseSuppressed(false));
  /* D-C513-2 geometry */
  { auto r = miniSizeFor(1920, 1040);
    ck("default 480x270", r.w == 480 && r.h == 270 && aspectOk(r)); }
  { auto r = miniSizeFor(400, 800);
    ck("narrow work clamps width", r.w == 400 && r.h == 225); }
  { auto r = miniSizeFor(1920, 200);
    ck("short work clamps height", r.h == 200 && r.w == 355); }
  ck("empty work empty", rectEmpty(miniSizeFor(0, 0)));
  ck("aspect rejects square", !aspectOk({0,0,400,400}));
  { auto r = clampToWorkArea({1800, 900, 480, 270},
                             {0, 0, 1920, 1040});
    ck("clamp into work", r.x == 1440 && r.y == 770); }
  { auto r = clampToWorkArea({-50, -50, 480, 270},
                             {0, 0, 1920, 1040});
    ck("clamp negative", r.x == 0 && r.y == 0); }
  { Rect win{0,0,1280,800}, vp{200,100,880,600};
    auto r = sourceRectHint(win, vp);
    ck("source hint viewport (defect e)", r.x == 200 && r.w == 880); }
  { Rect win{0,0,1280,800}, vp{1200,100,880,600};
    ck("source hint invalid falls back",
       sourceRectHint(win, vp).w == 1280); }
  ck("keepabove x11", keepAbovePlan(Platform::X11) ==
     KeepAbove::NetWmStateAbove);
  ck("keepabove kde", keepAbovePlan(Platform::WaylandKde) ==
     KeepAbove::KWinRule);
  ck("keepabove generic wayland honest",
     keepAbovePlan(Platform::WaylandGeneric) ==
     KeepAbove::UnsupportedNoGuarantee);
  ck("keepabove never guaranteed",
     !keepAboveGuaranteed(Platform::X11));
  /* D-C513-3 actions */
  auto acts = actions();
  ck("two actions order", acts.size() == 2 &&
     acts[0] == Action::MuteToggle && acts[1] == Action::Restore);
  ck("mute label", std::strcmp(actionLabelKey(acts[0], false),
     "pip.action.mute") == 0);
  ck("unmute label", std::strcmp(actionLabelKey(acts[0], true),
     "pip.action.unmute") == 0);
  ck("restore label", std::strcmp(actionLabelKey(acts[1], false),
     "pip.action.fullscreen") == 0);
  ck("mute gated voice (defect f)",
     !actionEnabled(Action::MuteToggle, false) &&
     actionEnabled(Action::MuteToggle, true));
  ck("restore always enabled", actionEnabled(Action::Restore, false));
  /* D-C513-5 chrome */
  ck("viewport visible mini", chromeVisible(Chrome::Viewport, true));
  const Chrome hidden[] = {Chrome::Navigation, Chrome::Banner,
    Chrome::Toast, Chrome::CrashDialog, Chrome::McpCard,
    Chrome::UpdateGate, Chrome::NotificationDrawer,
    Chrome::AppearanceSheet, Chrome::BalanceDialog,
    Chrome::ProfileDialog, Chrome::AbuseDialog, Chrome::UriDialog,
    Chrome::SnapshotSheet, Chrome::RlvaVignette, Chrome::WornHud};
  for (Chrome c : hidden) ck("chrome hidden mini",
                             !chromeVisible(c, true));
  ck("chrome visible normal",
     chromeVisible(Chrome::NotificationDrawer, false));
  /* D-C513-4/6 controller */
  { Controller ctl;
    auto t = ctl.enter(good(), {10,20,1280,800}, true, false);
    ck("enter changed", t.changed && ctl.mini);
    ck("enter hides chrome keepabove", t.hideChrome &&
       t.requestKeepAbove);
    ck("enter clears held halts", t.clearHeld && t.haltMovement);
    ck("saved geometry", ctl.savedGeometry.w == 1280 &&
       ctl.savedMaximized && !ctl.savedFullscreen);
    ck("input inactive mini", !ctl.worldInputActive(true));
    auto t2 = ctl.enter(good(), {0,0,800,600}, false, false);
    ck("enter idempotent", !t2.changed && ctl.transitions == 1 &&
       ctl.savedGeometry.w == 1280);
    auto x = ctl.exit(ExitReason::WmClose);
    ck("wm close restores not quit", x.changed &&
       x.restoreGeometry && x.restoreFocus && !x.quitApp);
    ck("exit idempotent", !ctl.exit(ExitReason::RestoreAction).changed);
    ck("input active normal focused", ctl.worldInputActive(true));
    ck("input inactive unfocused", !ctl.worldInputActive(false)); }
  { Controller ctl; auto e = good(); e.settingEnabled = false;
    ck("enter ineligible no-op",
       !ctl.enter(e, {0,0,800,600}, false, false).changed &&
       !ctl.mini); }
  { Controller ctl; ctl.enter(good(), {0,0,800,600}, false, false);
    ck("reconnecting stays mini", !ctl.onConn(Conn::Reconnecting).changed);
    ck("disconnect auto-exit (defect c)",
       ctl.onConn(Conn::Disconnected).changed && !ctl.mini); }
  { Controller ctl; ctl.enter(good(), {0,0,800,600}, false, false);
    ck("setting off auto-exit", ctl.onSetting(false).changed); }
  { Controller ctl; ctl.enter(good(), {0,0,800,600}, false, false);
    ck("tab away auto-exit", ctl.onTab("CHAT").changed); }
  { Controller ctl; ctl.enter(good(), {0,0,800,600}, false, false);
    ck("world tab stays", !ctl.onTab("world").changed && ctl.mini); }
  /* D-C513-7 render caps */
  { auto p = resolveProfile(true, false, 0, true);
    ck("mini profile caps", p.dynamicEnabled &&
       p.minPermille == 500 && p.maxPermille == 650 &&
       p.capPostFx && !p.highQualityUpscaling &&
       p.pauseWornHud && p.targetFps == 30); }
  { auto p = resolveProfile(true, true, 2, true);
    ck("mini precedence over battery thermal",
       p.maxPermille == 650 && p.targetFps == 30); }
  { auto p = resolveProfile(true, false, 0, false);
    ck("dynamic off fixed 650 (defect g)", !p.dynamicEnabled &&
       p.minPermille == 650 && p.maxPermille == 650); }
  { auto p = resolveProfile(false, true, 0, true);
    ck("battery profile", p.maxPermille == 720 &&
       p.targetFps == 30 && !p.pauseWornHud); }
  { auto p = resolveProfile(false, false, 1, true);
    ck("thermal pre profile", p.maxPermille == 900 &&
       p.targetFps == 0); }
  { auto p = resolveProfile(false, false, 0, false);
    ck("normal profile", !p.dynamicEnabled &&
       p.maxPermille == 1000 && p.targetFps == 0); }
  ck("divisor 60", frameDivisor(60) == 2 && cappedFps(60) == 30);
  ck("divisor 90", frameDivisor(90) == 3 && cappedFps(90) == 30);
  ck("divisor 120", frameDivisor(120) == 4);
  ck("divisor 144 under 30", frameDivisor(144) == 5 &&
     cappedFps(144) < 30);
  ck("divisor 75 under 30", frameDivisor(75) == 3 &&
     cappedFps(75) == 25);
  ck("divisor invalid", frameDivisor(0) == 1 && cappedFps(0) == 0);
  ck("badge pip 30hz", fpsBadge(60) == "PiP 30Hz");
  ck("badge pip 29hz", fpsBadge(144) == "PiP 29Hz");
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan surface move rejected", !planOk(0,1,1,1,1,1,1,1,1,1));
  ck("plan guarantee claim rejected", !planOk(1,0,1,1,1,1,1,1,1,1));
  ck("string keys 7", stringKeys().size() == 7);
  /* C ABI */
  { int64_t v = 0;
    ck("abi constant pr", lp_c513_pip_constant(0, &v) == LP_OK &&
       v == 390);
    ck("abi constant fps", lp_c513_pip_constant(1, &v) == LP_OK &&
       v == 30);
    ck("abi constant oob", lp_c513_pip_constant(99, &v) != LP_OK);
    ck("abi constant null", lp_c513_pip_constant(0, nullptr) != LP_OK); }
  { const char* s = nullptr;
    ck("abi string header", lp_c513_pip_string(0, &s) == LP_OK &&
       std::strstr(s, "PictureInPicture.h") != nullptr);
    ck("abi string key", lp_c513_pip_string(3, &s) == LP_OK &&
       std::strcmp(s, "picture_in_picture_enabled") == 0); }
  { int32_t out = -1;
    /* conn=connected(2), tabWorld=1, setting=1, supported=1,
       visible=1 -> eligible(0) */
    ck("abi decision eligible",
       lp_c513_pip_decision(2, 1, 1, 1, 1, &out) == LP_OK && out == 0);
    ck("abi decision setting off",
       lp_c513_pip_decision(2, 1, 0, 1, 1, &out) == LP_OK && out == 1); }
  { int32_t out = 0;
    ck("abi plan", lp_c513_pip_plan(1,1,1,1,1,1,1,1,1,1,&out) ==
       LP_OK && out == 1); }
  printf("%s picture_in_picture\n", fails ? "FAIL" : "PASS");
  return fails ? 1 : 0;
}
