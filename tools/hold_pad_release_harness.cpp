/* Mirror cycle 555 harness: D625 planet hold pads --
 * total release, polite atomic Held/Released live region,
 * named pads + HELD sublabel, one label table. Extends
 * c553 ThemedGuardrails; behavioural, no sockets. */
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
  ck("cycle 555", kD625Cycle == 555);
  ck("pr 574 credited", kPr == 574);
  ck("pulse 180ms", kTapPulseMs == 180);
  ck("yaw step", near(kYawStep, 0.03));
  ck("pitch step", near(kPitchStep, 0.02));
  ck("strafe step", near(kStrafeStep, 1.0));
  ck("forward step", near(kForwardStep, 1.0));
  ck("values ok", valuesOk());
  ck("action row ok", actionRowOk());

  /* D-C555-1: one label table */
  ck("label count 17", kLabelCount == 17);
  ck("label table ok", labelTableOk());
  ck("label lookup held",
     labelByKey("planet.announce_held") != nullptr &&
     std::strcmp(labelByKey("planet.announce_held")->en,
                 "Held: %1") == 0);
  ck("label lookup released",
     std::strcmp(labelByKey("planet.announce_released")->en,
                 "Released: %1") == 0);
  ck("label lookup sublabel",
     std::strcmp(labelByKey("planet.pad_held_sublabel")->en,
                 "HELD") == 0);
  ck("label lookup null", labelByKey(nullptr) == nullptr);
  ck("label lookup unknown",
     labelByKey("planet.nope") == nullptr);
  for (int i = 0; i < 8; i++) {
    const LabelRow* r = labelByKey(kPads[i].labelKey);
    ck("pad label in table, non-blank, agrees",
       r && r->en[0] &&
       std::strcmp(r->en, kPads[i].labelEn) == 0);
  }

  /* D-C555-2: release classification */
  ck("reason count 13", kReleaseReasonCount == 13);
  ck("pointer up per-pad",
     !releaseIsGlobal(ReleaseReason::PointerUp));
  ck("pointer leave per-pad",
     !releaseIsGlobal(ReleaseReason::PointerLeave));
  ck("pointer cancel per-pad",
     !releaseIsGlobal(ReleaseReason::PointerCancel));
  ck("key up per-pad",
     !releaseIsGlobal(ReleaseReason::KeyUp));
  ck("pulse expiry per-pad",
     !releaseIsGlobal(ReleaseReason::PulseExpiry));
  ck("blur global", releaseIsGlobal(ReleaseReason::WindowBlur));
  ck("focus loss global",
     releaseIsGlobal(ReleaseReason::FocusLoss));
  ck("minimise global",
     releaseIsGlobal(ReleaseReason::Minimise));
  ck("panel close global",
     releaseIsGlobal(ReleaseReason::PanelClose));
  ck("leave global",
     releaseIsGlobal(ReleaseReason::LeaveAction));
  ck("fly global", releaseIsGlobal(ReleaseReason::FlyAction));
  ck("jump global",
     releaseIsGlobal(ReleaseReason::JumpAction));
  ck("dispose global",
     releaseIsGlobal(ReleaseReason::Dispose));
  ck("close silent",
     !releaseAnnounces(ReleaseReason::PanelClose));
  ck("dispose silent",
     !releaseAnnounces(ReleaseReason::Dispose));
  ck("blur announces",
     releaseAnnounces(ReleaseReason::WindowBlur));

  /* D-C555-3: announcement policy + composition */
  { Announcer a;
    ck("region pre-exists", a.regionPreExists);
    ck("polite never assertive",
       a.politeness == Politeness::Polite);
    ck("atomic", a.atomic);
    ck("announce transition",
       a.onTransition(0, true, true, true) &&
       a.announced == 1 && a.lastPad == 0 && a.lastHeld);
    ck("no announce non-transition",
       !a.onTransition(0, true, false, true) &&
       a.announced == 1);
    ck("no announce dead region",
       !a.onTransition(0, false, true, false) &&
       a.announced == 1);
    ck("no announce bad pad",
       !a.onTransition(9, true, true, true));
    ck("template held",
       std::strcmp(a.templateKey(),
                   "planet.announce_held") == 0); }
  { char buf[64];
    ck("compose held",
       composeAnnouncement(true, "Yaw left", buf, 64) &&
       std::strcmp(buf, "Held: Yaw left") == 0);
    ck("compose released",
       composeAnnouncement(false, "Move forward", buf, 64) &&
       std::strcmp(buf, "Released: Move forward") == 0);
    ck("compose blank pad rejected",
       !composeAnnouncement(true, "", buf, 64));
    ck("compose null rejected",
       !composeAnnouncement(true, nullptr, buf, 64));
    ck("compose tiny buffer rejected",
       !composeAnnouncement(true, "Turn left", buf, 4)); }

  /* D-C555-4: total release state machine */
  { HoldPanel p;
    ck("press transitions + announces",
       p.pointerDown(0) && p.pads[0].held() &&
       p.announcer.announced == 1 && p.announcer.lastHeld);
    ck("re-press no transition no announce",
       !p.pointerDown(0) && p.announcer.announced == 1);
    ck("pointer up releases + announces",
       p.release(ReleaseReason::PointerUp, 0) == 1 &&
       !p.pads[0].held() && p.announcer.announced == 2 &&
       !p.announcer.lastHeld);
    ck("redundant release no-op",
       p.release(ReleaseReason::PointerUp, 0) == 0 &&
       p.announcer.announced == 2); }
  { HoldPanel p;  /* pointer leave beats key hold: total */
    p.keyDown(6, false); p.pointerDown(6);
    ck("leave releases all sources",
       p.release(ReleaseReason::PointerLeave, 6) ==
           (1 << 6) && !p.anyHeld() &&
       p.move(false, false).forward == 0); }
  { HoldPanel p;
    p.pointerDown(2);
    ck("pointer cancel releases",
       p.release(ReleaseReason::PointerCancel, 2) ==
           (1 << 2) && !p.anyHeld()); }
  { HoldPanel p;  /* key repeat ignored both edges */
    ck("key down holds", p.keyDown(6, false));
    ck("key repeat ignored",
       !p.keyDown(6, true) && p.announcer.announced == 1);
    ck("key up releases", p.keyUp(6) == (1 << 6) &&
       !p.anyHeld() && p.announcer.announced == 2);
    ck("repeat after release does not re-hold",
       !p.keyDown(6, true) && !p.anyHeld()); }
  { HoldPanel p;  /* global triggers clear every pad */
    p.pointerDown(0); p.keyDown(6, false); p.pointerDown(4);
    int before = p.announcer.announced;
    ck("blur releases all + announces each",
       p.release(ReleaseReason::WindowBlur) ==
           ((1 << 0) | (1 << 4) | (1 << 6)) &&
       !p.anyHeld() &&
       p.announcer.announced == before + 3); }
  { HoldPanel p;
    p.pointerDown(1); p.pointerDown(3);
    ck("focus loss releases all",
       p.release(ReleaseReason::FocusLoss) ==
           ((1 << 1) | (1 << 3)) && !p.anyHeld()); }
  { HoldPanel p;
    p.pointerDown(5);
    ck("minimise releases all",
       p.release(ReleaseReason::Minimise) == (1 << 5) &&
       !p.anyHeld() && p.alive); }
  { HoldPanel p;  /* actions release; panel stays alive */
    p.pointerDown(0); p.pointerDown(6);
    ck("jump releases all",
       p.release(ReleaseReason::JumpAction) ==
           ((1 << 0) | (1 << 6)) && !p.anyHeld() && p.alive);
    p.pointerDown(2);
    ck("fly releases all",
       p.release(ReleaseReason::FlyAction) == (1 << 2) &&
       !p.anyHeld());
    p.pointerDown(7);
    ck("leave releases all",
       p.release(ReleaseReason::LeaveAction) == (1 << 7) &&
       !p.anyHeld()); }
  { HoldPanel p;  /* close: released, silent, dead */
    p.pointerDown(0); p.keyDown(6, false);
    int before = p.announcer.announced;
    ck("panel close releases silently",
       p.release(ReleaseReason::PanelClose) ==
           ((1 << 0) | (1 << 6)) && !p.anyHeld() &&
       p.announcer.announced == before && !p.alive);
    ck("press after close rejected",
       !p.pointerDown(0) && !p.anyHeld()); }
  { HoldPanel p;
    p.pointerDown(3);
    int before = p.announcer.announced;
    ck("dispose releases silently",
       p.release(ReleaseReason::Dispose) == (1 << 3) &&
       !p.anyHeld() && p.announcer.announced == before &&
       !p.alive); }
  { HoldPanel p;  /* assistive pulse + stale expiry */
    std::uint32_t g = p.assistiveActivate(6);
    ck("pulse holds + announces",
       g != 0 && p.pads[6].held() &&
       p.announcer.announced == 1);
    ck("pulse expiry releases + announces",
       p.release(ReleaseReason::PulseExpiry, 6, g) ==
           (1 << 6) && !p.anyHeld() &&
       p.announcer.announced == 2);
    ck("stale expiry no-op",
       p.release(ReleaseReason::PulseExpiry, 6, g) == 0); }
  { HoldPanel p;  /* finally-cancel race: blur during
                     pulse, expiry must not resurrect */
    std::uint32_t g = p.assistiveActivate(0);
    p.release(ReleaseReason::WindowBlur);
    ck("blur kills pulse, expiry no-op",
       !p.anyHeld() &&
       p.release(ReleaseReason::PulseExpiry, 0, g) == 0 &&
       !p.anyHeld()); }
  { HoldPanel p;  /* manual hold supersedes pulse */
    std::uint32_t g = p.assistiveActivate(4);
    p.pointerDown(4);
    p.release(ReleaseReason::PointerUp, 4);
    ck("total release clears pulse too, expiry no-op",
       !p.anyHeld() &&
       p.release(ReleaseReason::PulseExpiry, 4, g) == 0); }
  { HoldPanel p;
    ck("bad pad press rejected", !p.pointerDown(8) &&
       !p.pointerDown(-1) && !p.keyDown(8, false));
    ck("bad pad release no-op",
       p.release(ReleaseReason::PointerUp, 8) == 0 &&
       p.release(ReleaseReason::KeyUp, -1) == 0);
    ck("bad pad pulse rejected", p.assistiveActivate(8) == 0); }
  { HoldPanel p;  /* axes from held set, opposites cancel */
    p.pointerDown(0); p.pointerDown(6);
    MoveInput m = p.move(false, false);
    ck("held axes exact",
       near(m.yawDelta, 0.03) && near(m.forward, 1.0) &&
       m.pitchDelta == 0 && m.strafe == 0);
    p.pointerDown(1); p.pointerDown(7);
    m = p.move(true, true);
    ck("opposites cancel, jump/fly pass",
       m.yawDelta == 0 && m.forward == 0 && m.jump && m.fly); }

  /* D-C555-5: presentation */
  for (int i = 0; i < 8; i++) {
    PadPresentation on = presentPad(i, true);
    PadPresentation off = presentPad(i, false);
    ck("pad named + pressed + HELD sublabel iff held",
       on.accessibleNameKey &&
       std::strcmp(on.accessibleNameKey,
                   kPads[i].labelKey) == 0 &&
       on.pressed && on.heldSublabelVisible &&
       std::strcmp(on.heldSublabelKey,
                   "planet.pad_held_sublabel") == 0 &&
       !off.pressed && !off.heldSublabelVisible);
  }
  ck("bad pad presentation unnamed",
     presentPad(8, true).accessibleNameKey == nullptr);

  /* D-C555-6: variants */
  ck("leave outlined",
     kActions[0].variant == Variant::Outlined);
  ck("jump filled", kActions[1].variant == Variant::Filled);
  ck("fly outlined",
     kActions[2].variant == Variant::Outlined);
  ck("targets >= 48",
     kPadW >= kMinTarget && kPadH >= kMinTarget &&
     kActionW >= kMinTarget && kActionH >= kMinTarget);

  /* D-C555-8: plan gate */
  ck("plan ok", d625PlanOk(true, true, true, true, true,
                           true, true, true, true, true));
  ck("plan rejects missing total release",
     !d625PlanOk(false, true, true, true, true, true, true,
                 true, true, true));
  ck("plan rejects assertive",
     !d625PlanOk(true, false, true, true, true, true, true,
                 true, true, true));
  ck("c553 plan still ok",
     planOk(true, true, true, true, true, true, true, true,
            true, true));

  /* ABI */
  int64_t v = 0; const char* str = nullptr; int32_t d = 0;
  ck("abi constant cycle",
     lp_c555_holdpad_constant(1, &v) == LP_OK && v == 555);
  ck("abi constant pulse",
     lp_c555_holdpad_constant(2, &v) == LP_OK && v == 180);
  ck("abi constant rejects",
     lp_c555_holdpad_constant(99, &v) != LP_OK);
  ck("abi string",
     lp_c555_holdpad_string(1, &str) == LP_OK &&
     std::strcmp(str, "hold_pad_release_harness") == 0);
  ck("abi decision total release",
     lp_c555_holdpad_decision(0, &d) == LP_OK && d == 1);
  ck("abi decision announce",
     lp_c555_holdpad_decision(1, &d) == LP_OK && d == 1);
  ck("abi decision table",
     lp_c555_holdpad_decision(2, &d) == LP_OK && d == 1);
  ck("abi decision repeat",
     lp_c555_holdpad_decision(3, &d) == LP_OK && d == 1);
  ck("abi plan", lp_c555_holdpad_plan(1, 1, 1, 1, 1, 1, 1,
                                      1, 1, 1, &d) == LP_OK &&
                 d == 1);
  ck("abi plan rejects",
     lp_c555_holdpad_plan(1, 1, 0, 1, 1, 1, 1, 1, 1, 1,
                          &d) == LP_OK && d == 0);
  printf("%s hold_pad_release: %d [FAIL]\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
