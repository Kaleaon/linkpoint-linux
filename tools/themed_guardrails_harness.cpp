/* Mirror cycle 553 harness: PR #574 themed/a11y guardrails
 * application layer (+ #568 verify-already in STATE/docs).
 * Behavioural, no sockets. */
#include "linkpoint_linux/ThemedGuardrails.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::themedguard;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b) {
  return std::fabs(a - b) < 1e-9;
}
int main() {
  ck("pr 574", kPr == 574);
  ck("cycle 553", kCycle == 553);
  ck("pulse 180ms", kTapPulseMs == 180);
  ck("pad 64x56", kPadW == 64 && kPadH == 56);
  ck("action 76x56", kActionW == 76 && kActionH == 56);
  ck("min target 48", kMinTarget == 48);
  ck("yaw step", near(kYawStep, 0.03));
  ck("pitch step", near(kPitchStep, 0.02));
  const char* tags[8] = {"planet_turn_left", "planet_turn_right",
    "planet_look_up", "planet_look_down", "planet_strafe_left",
    "planet_strafe_right", "planet_forward", "planet_back"};
  const char* labels[8] = {"Turn left", "Turn right", "Look up",
    "Look down", "Strafe left", "Strafe right", "Move forward",
    "Move backward"};
  for (int i = 0; i < 8; i++) {
    ck("pad tag order", std::strcmp(kPads[i].tag, tags[i]) == 0);
    ck("pad spoken label",
       std::strcmp(kPads[i].labelEn, labels[i]) == 0);
    ck("pad label keyed", kPads[i].labelKey[0] == 'p');
    ck("pad lookup", padByTag(tags[i]) == &kPads[i]);
  }
  ck("pad lookup null", padByTag(nullptr) == nullptr);
  ck("pad lookup unknown", padByTag("planet_nope") == nullptr);
  ck("yaw values", near(kPads[0].heldValue, 0.03) &&
     near(kPads[1].heldValue, -0.03));
  ck("pitch values", near(kPads[2].heldValue, 0.02) &&
     near(kPads[3].heldValue, -0.02));
  ck("strafe values", near(kPads[4].heldValue, -1.0) &&
     near(kPads[5].heldValue, 1.0));
  ck("forward values", near(kPads[6].heldValue, 1.0) &&
     near(kPads[7].heldValue, -1.0));
  bool none[8] = {};
  auto m0 = resolveMove(none, false, false);
  ck("released axes zero", m0.yawDelta == 0 && m0.pitchDelta == 0 &&
     m0.strafe == 0 && m0.forward == 0);
  bool left[8] = {true};
  ck("turn left yaw", near(resolveMove(left, false, false).yawDelta, 0.03));
  bool both[8] = {true, true};
  ck("opposing yaw cancels",
     resolveMove(both, false, false).yawDelta == 0);
  bool combo[8] = {false, false, true, false, false, true, true};
  auto mc = resolveMove(combo, true, true);
  ck("combo axes", near(mc.pitchDelta, 0.02) && near(mc.strafe, 1.0) &&
     near(mc.forward, 1.0) && mc.jump && mc.fly);
  ck("null held safe", resolveMove(nullptr, false, false).forward == 0);
  PadHold h;
  ck("initial released", !h.held() &&
     std::strcmp(h.stateEn(), "Released") == 0);
  ck("press pointer", h.press(0) && h.held());
  ck("state held", std::strcmp(h.stateEn(), "Held") == 0 &&
     std::strcmp(h.stateKey(), "planet.pad_held") == 0);
  ck("second source no edge", !h.press(1) && h.held());
  ck("release one source holds", !h.release(0) && h.held());
  ck("focus loss releases keyboard", h.focusLost() && !h.held());
  ck("bad source rejected", !h.press(3) && !h.release(-1));
  auto g1 = h.accessibleActivate();
  ck("pulse starts held", g1 != 0 && h.held());
  ck("pulse expiry releases", h.pulseExpired(g1) && !h.held());
  auto g2 = h.accessibleActivate();
  h.press(0);  /* manual hold supersedes pulse */
  h.cancelPulse();
  ck("cancelled pulse keeps manual hold", h.held());
  ck("stale expiry no-op", !h.pulseExpired(g2) && h.held());
  ck("dispose releases once", h.dispose() && !h.held());
  ck("dispose idempotent", !h.dispose());
  ck("press after dispose rejected", !h.press(0) && !h.held());
  ck("activate after dispose rejected",
     h.accessibleActivate() == 0);
  ck("leave outlined", kActions[0].variant == Variant::Outlined &&
     std::strcmp(kActions[0].tag, "planet_leave") == 0);
  ck("jump filled 76x56", kActions[1].variant == Variant::Filled &&
     kActions[1].w == 76 && kActions[1].h == 56);
  ck("fly outlined 76x56", kActions[2].variant == Variant::Outlined &&
     kActions[2].w == 76 && kActions[2].h == 56);
  ck("fly labels", std::strcmp(flyLabelEn(false), "Fly") == 0 &&
     std::strcmp(flyLabelEn(true), "Fly \xE2\x9C\x93") == 0);
  JumpLatch j;
  ck("jump initially clear", !j.consume());
  j.press(); j.press();
  ck("jump latched once", j.consume() && !j.consume());
  ck("world tags", std::strcmp(kWorldNameTag,
       "world_display_name_input") == 0 &&
     std::strcmp(kWorldEnterTag, "world_enter_button") == 0);
  ck("blank names rejected", nameBlank(nullptr) && nameBlank("") &&
     nameBlank("  \t\n"));
  ck("real name ok", !nameBlank(" Kal "));
  ck("enter blank gated",
     enterWorld(" ") == EnterResult::RejectBlankFocus);
  ck("enter named ok", enterWorld("Kal") == EnterResult::Enter);
  for (int i = 0; i < 8; i++)
    ck("group dialog named", kGroupDialogNames[i][0] != '\0');
  ck("create dismiss blocked submitting",
     dismissFor(GroupDialog::CreateGroup, true) == Dismiss::Blocked);
  ck("create dismiss closes idle",
     dismissFor(GroupDialog::CreateGroup, false) == Dismiss::Close);
  ck("fee confirm hides only",
     dismissFor(GroupDialog::CreateGroupFeeConfirm, false) ==
     Dismiss::HideConfirmOnly);
  ck("role editor closes",
     dismissFor(GroupDialog::RoleEditor, true) == Dismiss::Close);
  ck("themed kinds ok", guardrailOk(WidgetKind::ThemedButton) &&
     guardrailOk(WidgetKind::ThemedTextField) &&
     guardrailOk(WidgetKind::ThemedAlertDialog) &&
     guardrailOk(WidgetKind::ThemedHoldActionButton));
  ck("raw kinds rejected", !guardrailOk(WidgetKind::RawButton) &&
     !guardrailOk(WidgetKind::RawOutlinedButton) &&
     !guardrailOk(WidgetKind::RawOutlinedTextField) &&
     !guardrailOk(WidgetKind::RawAlertDialog) &&
     !guardrailOk(WidgetKind::RawPointerSurface));
  ck("plan ok", planOk(true, true, true, true, true, true, true,
                        true, true, true));
  ck("plan rejects gap", !planOk(true, true, false, true, true,
                                 true, true, true, true, true));
  int64_t v = 0; const char* s = nullptr; int32_t d = 0;
  ck("abi constant", lp_c553_themedguard_constant(0, &v) == LP_OK &&
     v == 574);
  ck("abi constant pulse",
     lp_c553_themedguard_constant(2, &v) == LP_OK && v == 180);
  ck("abi constant rejects",
     lp_c553_themedguard_constant(99, &v) != LP_OK);
  ck("abi string", lp_c553_themedguard_string(1, &s) == LP_OK &&
     std::strcmp(s, "themed_guardrails_harness") == 0);
  ck("abi decision pads",
     lp_c553_themedguard_decision(0, &d) == LP_OK && d == 1);
  ck("abi decision pulse race",
     lp_c553_themedguard_decision(1, &d) == LP_OK && d == 1);
  ck("abi decision login",
     lp_c553_themedguard_decision(2, &d) == LP_OK && d == 1);
  ck("abi decision dialogs",
     lp_c553_themedguard_decision(3, &d) == LP_OK && d == 1);
  ck("abi plan", lp_c553_themedguard_plan(1, 1, 1, 1, 1, 1, 1, 1,
                                          1, 1, &d) == LP_OK && d == 1);
  ck("abi plan rejects", lp_c553_themedguard_plan(
       1, 1, 0, 1, 1, 1, 1, 1, 1, 1, &d) == LP_OK && d == 0);
  printf("%s themed_guardrails: %d [FAIL]\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
