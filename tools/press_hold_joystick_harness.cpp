/* Mirror cycle 511 harness: PR #372 press-hold/keyboard joystick. */
#include "linkpoint_linux/PressHoldJoystick.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace linkpoint::presshold;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }
static uint32_t mask(Direction d) { return 1u << (int)d; }
int main() {
  /* D-C511-1 hold keys */
  ck("min target 48", kMinTarget == 48);
  ck("fire 64", kFireDiameter == 64);
  ck("return activation", isActivationKey(Key::Return));
  ck("keypad enter activation", isActivationKey(Key::KeypadEnter));
  ck("space activation", isActivationKey(Key::Space));
  ck("direction centre activation", isActivationKey(Key::DirectionCenter));
  ck("tab not activation", !isActivationKey(Key::Tab));
  ck("escape not activation", !isActivationKey(Key::Escape));
  ck("arrow not activation", !isActivationKey(Key::Up));
  { auto r = handleHoldKey(Key::Space, EventType::Down, false);
    ck("down starts consumed", r.consumed && r.start && !r.end); }
  { auto r = handleHoldKey(Key::Space, EventType::Down, true);
    ck("repeat down no restart", r.consumed && !r.start); }
  { auto r = handleHoldKey(Key::Return, EventType::Up, true);
    ck("up ends consumed", r.consumed && r.end && !r.start); }
  { auto r = handleHoldKey(Key::Return, EventType::Up, false);
    ck("stray up consumed no end", r.consumed && !r.end); }
  { auto r = handleHoldKey(Key::Tab, EventType::Down, false);
    ck("tab passes through", !r.consumed && !r.start); }
  { auto r = handleHoldKey(Key::Space, EventType::Other, false);
    ck("other type passes", !r.consumed); }
  { auto r = handleHoldKey(Key::Space, EventType::Down, false, false);
    ck("disabled no start (defect a)", !r.consumed && !r.start); }
  /* D-C511-2 lifecycle refcount */
  { HoldMachine m;
    ck("acquire kb starts", m.acquire(kKeyboard) == 1 && m.active());
    ck("acquire pointer no restart", m.acquire(kPointer) == 0);
    ck("focus loss keeps pointer hold (defect h)",
       m.focusLost() == 0 && m.active());
    ck("pointer release ends", m.release(kPointer) == -1 && !m.active());
    ck("double release inert", m.release(kPointer) == 0); }
  { HoldMachine m; m.acquire(kPulse);
    ck("dispose ends once", m.dispose() == -1);
    ck("dispose again inert", m.dispose() == 0); }
  { Pulse p; uint64_t g1 = p.begin(); p.cancel();
    uint64_t g2 = p.begin();
    ck("stale pulse finally inert (defect b)", !p.finish(g1));
    ck("current pulse finishes", p.finish(g2));
    ck("finished pulse inert", !p.finish(g2)); }
  { auto s = holdSemantics("Hold to fire", "Ready", ActivateKind::Pulse);
    ck("semantics button+label default",
       s.isButton && s.clickLabel == "Hold to fire" &&
       s.state == "Ready" && s.kind == ActivateKind::Pulse); }
  { auto s = holdSemantics("PTT", "Idle", ActivateKind::Toggle, "Talk");
    ck("semantics toggle custom label",
       s.kind == ActivateKind::Toggle && s.clickLabel == "Talk"); }
  ck("fire states", std::strcmp(fireState(true), "Firing") == 0 &&
     std::strcmp(fireState(false), "Ready") == 0);
  ck("ptt states", std::strcmp(pttState(true), "Transmitting") == 0 &&
     std::strcmp(pttState(false), "Idle") == 0);
  /* D-C511-3 ring */
  ck("ring width floor 3", holdRingWidth(0) == 3 && holdRingWidth(1) == 3);
  ck("ring width border+2", holdRingWidth(2) == 4);
  { auto p = holdRing({0.2,0.4,1}, {0.1,0.1,0.12},
                      {0.15,0.15,0.18}, {0.05,0.05,0.08});
    ck("ring pair guarantees (c510)",
       linkpoint::focusring::pairGuarantees(
           p, {0.1,0.1,0.12}, {0.15,0.15,0.18}, {0.05,0.05,0.08})); }
  /* D-C511-4 resolve */
  ck("walk knob .65 run 1", kWalkKnob == 0.65 && kRunKnob == 1.0);
  ck("step pulse 350", kStepPulseMs == 350);
  { auto s = resolveKeys(0, HorizMode::Turn, false);
    ck("empty neutral inactive", s.neutral()); }
  { auto s = resolveKeys(mask(Direction::Forward) |
                             mask(Direction::Backward),
                         HorizMode::Turn, true);
    ck("opposites cancel neutral", s.neutral()); }
  { auto s = resolveKeys(mask(Direction::Left) |
                             mask(Direction::Right),
                         HorizMode::Strafe, true);
    ck("left+right cancel neutral", s.neutral()); }
  { auto s = resolveKeys(mask(Direction::Forward), HorizMode::Turn, false);
    ck("forward walk", s.forwardDir == 1 && s.active && !s.runDetent &&
       near(s.knobY, 0.65) && near(s.knobX, 0)); }
  { auto s = resolveKeys(mask(Direction::Forward), HorizMode::Turn, true);
    ck("forward shift run", s.runDetent && near(s.knobY, 1.0)); }
  { auto s = resolveKeys(mask(Direction::Backward), HorizMode::Turn, false);
    ck("backward", s.forwardDir == -1 && near(s.knobY, -0.65)); }
  { auto s = resolveKeys(mask(Direction::Left), HorizMode::Turn, true);
    ck("pure turn shift no run (trap)",
       near(s.turnRate, 1) && s.strafeDir == 0 && !s.runDetent &&
       near(s.knobX, -0.65)); }
  { auto s = resolveKeys(mask(Direction::Right), HorizMode::Turn, false);
    ck("turn right negative knob right",
       near(s.turnRate, -1) && near(s.knobX, 0.65)); }
  { auto s = resolveKeys(mask(Direction::Left), HorizMode::Strafe, true);
    ck("strafe left shift runs",
       s.strafeDir == 1 && near(s.turnRate, 0) && s.runDetent &&
       near(s.knobX, -1.0)); }
  { auto s = resolveKeys(mask(Direction::Right), HorizMode::Strafe, false);
    ck("strafe right -1", s.strafeDir == -1 && near(s.knobX, 0.65)); }
  { auto s = resolveKeys(mask(Direction::Forward) |
                             mask(Direction::Left),
                         HorizMode::Strafe, true);
    ck("diagonal run knob clamped (defect d)",
       s.runDetent && near(std::hypot(s.knobX, s.knobY), 1.0) &&
       s.knobX < 0 && s.knobY > 0); }
  { auto s = resolveKeys(mask(Direction::Forward) |
                             mask(Direction::Right),
                         HorizMode::Turn, false);
    ck("diagonal walk knob clamped",
       near(std::hypot(s.knobX, s.knobY), 0.65) &&
       s.forwardDir == 1 && near(s.turnRate, -1)); }
  /* D-C511-5 key handling */
  ck("key map arrows", directionForKey(Key::Up) == 0 &&
     directionForKey(Key::Down) == 1 &&
     directionForKey(Key::Left) == 2 &&
     directionForKey(Key::Right) == 3);
  ck("key map wasd", directionForKey(Key::W) == 0 &&
     directionForKey(Key::S) == 1 && directionForKey(Key::A) == 2 &&
     directionForKey(Key::D) == 3);
  ck("key map other -1", directionForKey(Key::Tab) == -1 &&
     directionForKey(Key::Space) == -1);
  ck("shift keys", isShiftKey(Key::ShiftLeft) &&
     isShiftKey(Key::ShiftRight) && !isShiftKey(Key::W));
  { JoyKeyboard j;
    auto r = j.handle(Key::W, EventType::Down, HorizMode::Turn);
    ck("W down emits forward", r.consumed && r.emit &&
       r.state.forwardDir == 1);
    r = j.handle(Key::W, EventType::Down, HorizMode::Turn);
    ck("repeat down no re-emit (defect e)", r.consumed && !r.emit);
    r = j.handle(Key::ShiftLeft, EventType::Down, HorizMode::Turn);
    ck("shift down runs", r.consumed && r.emit && r.state.runDetent);
    r = j.handle(Key::ShiftRight, EventType::Down, HorizMode::Turn);
    ck("second shift still run", r.state.runDetent);
    r = j.handle(Key::ShiftLeft, EventType::Up, HorizMode::Turn);
    ck("one shift up keeps run (defect f)", r.state.runDetent);
    r = j.handle(Key::ShiftRight, EventType::Up, HorizMode::Turn);
    ck("both shifts up walk", r.emit && !r.state.runDetent);
    r = j.handle(Key::W, EventType::Up, HorizMode::Turn);
    ck("W up neutral emits", r.emit && r.state.neutral());
    r = j.handle(Key::W, EventType::Up, HorizMode::Turn);
    ck("stray up no emit", r.consumed && !r.emit); }
  { JoyKeyboard j;
    auto r = j.handle(Key::ShiftLeft, EventType::Down, HorizMode::Turn);
    ck("shift alone not consumed", !r.consumed && !r.emit);
    r = j.handle(Key::Tab, EventType::Down, HorizMode::Turn);
    ck("tab not consumed", !r.consumed);
    r = j.handle(Key::Up, EventType::Other, HorizMode::Turn);
    ck("other type not consumed", !r.consumed); }
  { JoyKeyboard j;
    j.handle(Key::A, EventType::Down, HorizMode::Strafe);
    ck("reset reports driving", j.reset());
    ck("reset again inert", !j.reset()); }
  ck("joy state descs",
     std::strcmp(joyStateDesc(true, true), "Running") == 0 &&
     std::strcmp(joyStateDesc(false, true), "Moving") == 0 &&
     std::strcmp(joyStateDesc(false, false), "Neutral") == 0);
  /* D-C511-6 actions/steps/strings */
  { auto v = joyActions(HorizMode::Turn, true);
    ck("turn actions 5 switch last", v.size() == 5 &&
       v[2].label == "Turn left" && v[3].label == "Turn right" &&
       v[4].switchToDpad && v[4].label == "Switch to D-Pad"); }
  { auto v = joyActions(HorizMode::Strafe, false);
    ck("strafe actions 4 no switch", v.size() == 4 &&
       v[0].label == "Move forward" &&
       v[1].label == "Move backward" &&
       v[2].label == "Strafe left" && v[3].label == "Strafe right"); }
  { auto p = externalStep(Direction::Forward, HorizMode::Turn);
    ck("step forward +1", p.forward == 1 && p.turn == 0 && p.strafe == 0); }
  { auto p = externalStep(Direction::Backward, HorizMode::Strafe);
    ck("step backward -1", p.forward == -1); }
  { auto p = externalStep(Direction::Left, HorizMode::Turn);
    ck("step left turn +1", p.turn == 1 && p.strafe == 0); }
  { auto p = externalStep(Direction::Right, HorizMode::Turn);
    ck("step right turn -1", p.turn == -1); }
  { auto p = externalStep(Direction::Left, HorizMode::Strafe);
    ck("step left strafe +1", p.strafe == 1 && p.turn == 0); }
  { auto p = externalStep(Direction::Right, HorizMode::Strafe);
    ck("step right strafe -1", p.strafe == -1); }
  { int n = 0; auto* s = stringCatalogue(&n);
    ck("16 strings 14+2", n == 16 && kWorldStrings + kSocialStrings == 16);
    ck("string catalogue ends",
       std::strcmp(s[0], "world_fire_button_state_firing") == 0 &&
       std::strcmp(s[15], "social_voice_ptt_state_idle") == 0); }
  /* D-C511-7 guardrail + plan + ABI */
  ck("raw pointer line", isRawPointerLine("  .pointerInput(Unit) {"));
  ck("comment pointer skipped", !isRawPointerLine("// .pointerInput("));
  ck("qt mouse handler raw", isRawPointerLine("void mousePressEvent(QMouseEvent*)"));
  ck("guardrail needs focus+key",
     guardrailOk(true, true, true) && !guardrailOk(true, true, false) &&
     !guardrailOk(true, false, true) && guardrailOk(false, false, false));
  ck("planOk all", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("planOk missing qt", !planOk(1,1,1,1,1,1,1,0,1,1));
  { int64_t v = 0;
    ck("abi constant pr", lp_c511_press_constant(0, &v) == LP_OK && v == 372);
    ck("abi constant files", lp_c511_press_constant(1, &v) == LP_OK && v == 8);
    ck("abi constant bad", lp_c511_press_constant(99, &v) == LP_INVALID_ARGUMENT);
    ck("abi constant null", lp_c511_press_constant(0, nullptr) == LP_INVALID_ARGUMENT); }
  { const char* s = nullptr;
    ck("abi string header", lp_c511_press_string(0, &s) == LP_OK &&
       std::strcmp(s, "include/linkpoint_linux/PressHoldJoystick.h") == 0);
    ck("abi string bad", lp_c511_press_string(9, &s) == LP_INVALID_ARGUMENT); }
  { int32_t out = -1;
    /* decision: dirMask, mode, shift -> packed fwd+2/strafe/turn/run/active */
    ck("abi decision forward run",
       lp_c511_press_decision((int32_t)mask(Direction::Forward), 0, 1, 0, &out) == LP_OK &&
       out == (3 | (2 << 2) | (2 << 4) | (1 << 6) | (1 << 7)));
    ck("abi decision neutral",
       lp_c511_press_decision(0, 0, 0, 0, &out) == LP_OK && out == (2 | (2 << 2) | (2 << 4)));
    ck("abi decision null",
       lp_c511_press_decision(0, 0, 0, 0, nullptr) == LP_INVALID_ARGUMENT); }
  { int32_t out = 0;
    ck("abi plan ok", lp_c511_press_plan(1,1,1,1,1,1,1,1,1,1,&out) == LP_OK && out == 1);
    ck("abi plan missing", lp_c511_press_plan(1,1,1,1,1,1,1,0,1,1,&out) == LP_OK && out == 0); }
  printf("%s press_hold_joystick (%d failures)\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
