/* Mirror cycle 521 harness: PR #346 rebind dialog. */
#include "linkpoint_linux/RebindDialogInput.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::rebindinput;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static InputEvent keyEv(Key k, bool pressed = true,
                        bool repeat = false) {
  InputEvent e; e.kind = EventKind::Key; e.key = k;
  e.pressed = pressed; e.repeat = repeat; return e;
}
static InputEvent axisEv(int id, float v) {
  InputEvent e; e.kind = EventKind::GenericMotion;
  e.axisId = id; e.axisValue = v; return e;
}
static InputEvent btnEv(int id, bool pressed = true) {
  InputEvent e; e.kind = EventKind::GenericMotion;
  e.buttonId = id; e.pressed = pressed; return e;
}
int main() {
  ck("pr 346", kPr == 346);
  ck("merge sha", std::strcmp(kMergeSha,
     "df87b300202b885ca9e08582f07ba0193891f95e") == 0);
  ck("head sha len", std::strlen(kHeadSha) == 40);
  ck("base sha", std::strcmp(kBaseSha,
     "4d6b9f65d89ce55e1e03776508bd6e72abe76e0c") == 0);
  ck("constants", kFiles == 4 && kAdditions == 124 &&
     kDeletions == 11 && kAxisCaptureThreshold == 0.5f);
  /* discovery D-6 */
  ck("find none", findDialogWindow({}) == -1);
  ck("find no dialog", findDialogWindow(
     {{false, 1}, {false, 2}}) == -1);
  ck("find first dialog", findDialogWindow(
     {{false, 1}, {true, 7}, {true, 9}}) == 7);
  ck("find immediate", findDialogWindow({{true, 3}}) == 3);
  /* nav classification */
  for (Key k : {Key::Escape, Key::Tab, Key::BackTab,
                Key::Enter, Key::Space, Key::Back})
    ck("nav key", isNavKey(k));
  ck("other not nav", !isNavKey(Key::Other));
  /* acceptance D-7 */
  ck("key press ok", acceptableForCapture(keyEv(Key::Other)));
  ck("key release no", !acceptableForCapture(
     keyEv(Key::Other, false)));
  ck("key repeat no", !acceptableForCapture(
     keyEv(Key::Other, true, true)));
  ck("axis at threshold", acceptableForCapture(axisEv(0, 0.5f)));
  ck("axis neg threshold", acceptableForCapture(axisEv(0, -0.5f)));
  ck("axis below no", !acceptableForCapture(axisEv(0, 0.49f)));
  ck("axis zero no", !acceptableForCapture(axisEv(0, 0.0f)));
  ck("button press ok", acceptableForCapture(btnEv(2)));
  ck("button release no", !acceptableForCapture(btnEv(2, false)));
  { InputEvent e; e.kind = EventKind::GenericMotion;
    ck("empty motion no", !acceptableForCapture(e)); }
  /* install guards D-4 */
  { DialogInputForwarder f; Route r;
    ck("no dialog skip", f.install(-1, true,
       [](const InputEvent&) { return true; }, false, &r) == 0 &&
       r == Route::SkippedNoDialog && !f.installed()); }
  { DialogInputForwarder f; Route r;
    ck("no base skip", f.install(5, false,
       [](const InputEvent&) { return true; }, false, &r) == 0 &&
       r == Route::SkippedNoBase); }
  { DialogInputForwarder f; Route r;
    ck("null sink skip", f.install(5, true, nullptr,
       false, &r) == 0 && r == Route::SkippedNoBase); }
  /* forwarding D-1/2 */
  { DialogInputForwarder f; int seen = 0;
    int tok = f.install(5, true,
        [&](const InputEvent&) { seen++; return true; },
        false, nullptr);
    ck("install token", tok > 0 && f.installed() &&
       f.dialogId() == 5);
    ck("key consumed", f.dispatch(keyEv(Key::Other)) ==
       Route::ForwardedConsumed && seen == 1);
    ck("motion consumed (gamepad fix)",
       f.dispatch(btnEv(1)) == Route::ForwardedConsumed);
    ck("axis consumed", f.dispatch(axisEv(0, -0.9f)) ==
       Route::ForwardedConsumed);
    /* nav bypass D-3: sink never consulted */
    int before = seen;
    for (Key k : {Key::Escape, Key::Tab, Key::BackTab,
                  Key::Enter, Key::Space, Key::Back})
      ck("nav delegates", f.dispatch(keyEv(k)) ==
         Route::DelegatedBase);
    ck("nav sink untouched", seen == before);
    /* declined acceptance delegates */
    ck("repeat delegates", f.dispatch(
       keyEv(Key::Other, true, true)) == Route::DelegatedBase);
    ck("release delegates", f.dispatch(
       keyEv(Key::Other, false)) == Route::DelegatedBase);
    ck("sub-threshold delegates", f.dispatch(axisEv(0, 0.2f)) ==
       Route::DelegatedBase);
    /* double install refused */
    Route r;
    ck("double install refused", f.install(5, true,
       [](const InputEvent&) { return true; }, false, &r) == 0 &&
       r == Route::RefusedDoubleInstall);
    /* identity restore D-5 */
    ck("stale token no-op", f.uninstall(tok + 99) ==
       Route::StaleToken && f.installed());
    ck("restore base", f.uninstall(tok) == Route::RestoredBase &&
       !f.installed());
    ck("uninstall idempotent", f.uninstall(tok) ==
       Route::StaleToken);
    ck("uninstalled delegates", f.dispatch(keyEv(Key::Other)) ==
       Route::DelegatedBase);
  }
  /* sink declines -> base */
  { DialogInputForwarder f;
    f.install(6, true, [](const InputEvent&) { return false; },
              false, nullptr);
    ck("declined delegates", f.dispatch(keyEv(Key::Other)) ==
       Route::DelegatedBase);
    ck("declined motion delegates", f.dispatch(btnEv(0)) ==
       Route::DelegatedBase); }
  /* captureNavKeys opt-in */
  { DialogInputForwarder f;
    f.install(6, true, [](const InputEvent&) { return true; },
              true, nullptr);
    ck("nav bindable opt-in", f.dispatch(keyEv(Key::Escape)) ==
       Route::ForwardedConsumed); }
  /* successor not clobbered */
  { DialogInputForwarder f;
    int tok = f.install(6, true,
        [](const InputEvent&) { return true; }, false, nullptr);
    f.noteSuccessorWrapped();
    ck("successor preserved", f.uninstall(tok) ==
       Route::RestoreSkippedSuccessor && f.installed()); }
  /* reinstall after restore: new generation */
  { DialogInputForwarder f;
    int t1 = f.install(6, true,
        [](const InputEvent&) { return true; }, false, nullptr);
    f.uninstall(t1);
    int t2 = f.install(8, true,
        [](const InputEvent&) { return true; }, false, nullptr);
    ck("reinstall new token", t2 > t1 && f.dialogId() == 8);
    ck("old token stale", f.uninstall(t1) == Route::StaleToken); }
  ck("plan ok", planOk(true,true,true,true,true,
                       true,true,true,true,true));
  for (int i = 0; i < 10; i++) {
    bool v[10] = {true,true,true,true,true,
                  true,true,true,true,true};
    v[i] = false;
    ck("plan each required", !planOk(v[0],v[1],v[2],v[3],v[4],
                                     v[5],v[6],v[7],v[8],v[9]));
  }
  /* C ABI */
  { int64_t v = 0;
    ck("abi const pr", lp_c521_rebindinput_constant(0, &v) ==
       LP_OK && v == 346);
    ck("abi const files", lp_c521_rebindinput_constant(2, &v) ==
       LP_OK && v == 4);
    ck("abi const bad", lp_c521_rebindinput_constant(99, &v) !=
       LP_OK);
    ck("abi const null", lp_c521_rebindinput_constant(0,
       nullptr) != LP_OK);
    const char* s = nullptr;
    ck("abi string", lp_c521_rebindinput_string(1, &s) == LP_OK &&
       std::strcmp(s, "rebind_dialog_input_harness") == 0);
    ck("abi string bad", lp_c521_rebindinput_string(9, &s) !=
       LP_OK);
    int32_t out = -1;
    /* installed, key, other, pressed -> consumed route 0 */
    ck("abi decision key", lp_c521_rebindinput_decision(
       1, 0, 0, 1, &out) == LP_OK && out == 0);
    /* installed, key, escape, pressed -> delegate 1 */
    ck("abi decision esc", lp_c521_rebindinput_decision(
       1, 0, 1, 1, &out) == LP_OK && out == 1);
    /* not installed -> delegate */
    ck("abi decision unwrapped", lp_c521_rebindinput_decision(
       0, 0, 0, 1, &out) == LP_OK && out == 1);
    /* motion button -> consumed */
    ck("abi decision motion", lp_c521_rebindinput_decision(
       1, 1, 0, 1, &out) == LP_OK && out == 0);
    ck("abi decision bad", lp_c521_rebindinput_decision(
       2, 0, 0, 1, &out) != LP_OK);
    ck("abi plan", lp_c521_rebindinput_plan(
       1,1,1,1,1,1,1,1,1,1,&out) == LP_OK && out == 1);
    ck("abi plan false", lp_c521_rebindinput_plan(
       1,1,1,1,1,1,1,1,1,0,&out) == LP_OK && out == 0);
  }
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
