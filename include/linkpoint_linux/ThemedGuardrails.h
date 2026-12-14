/* ThemedGuardrails.h -- mirror cycle 553 (Linux).
 * Verify-already: PR #568 head-tracked spatial audio is
 * already landed c552 (b6ab2bea + record f8bb216d,
 * HeadTrackedSpatialAudio.h, lp_c552_* ABI, harness 84/84
 * re-run this cycle, suite 49932 [ok]/271) -- no duplicate
 * work. Qt/PipeWire/base .so U-66 and camera-bookmark
 * remain owed separately.
 * Target: Android PR #574 "fix(ui): satisfy look token,
 * semantics, and accessibility guardrails in PlanetScreen
 * and LoginScreen", merge 1f95026fab887464e04ced47535b01ada0b7a48a,
 * head 2abdd4d0afca74ee2010f80c2c7e633a4634cfff, base
 * 7e1f12af3ca418abcd4ba89b8a0ac36a616b2f1d, 5 files +98/-52,
 * read exact via PAT gh.py pulls/574+files GH_LIMIT=1000000.
 * Credit-check vs c511: PressHoldJoystick.h already carries
 * the ThemedHoldActionButton core (activation keys, focus/
 * dispose release, generation-token pulse, content/state
 * description, >=48 target) and c544 LookPrimitives the
 * themed card/column/segmented dispatch. Missing was the
 * #574 APPLICATION layer, landed here: the eight Planet
 * HoldPads with spoken labels/tags/axis values, the 180 ms
 * assistive pulse binding, Held/Released state, Leave/Fly
 * outlined vs Jump filled, manifold-login themed field +
 * button, and the eight group dialogs on ThemedAlertDialog.
 * Android test-anchor renames (dockedToolActive ->
 * dockedViewportHostActive) are Android-source-only; the
 * PR body's OutfitsAppearanceScreen claim is not in the
 * 5-file diff. Camera-bookmark still owed, not substituted.
 *
 * Android semantics (exact):
 * Planet HoldPads (64x56dp, ThemedHoldActionButton, shape
 * medium, tonalElevation 4): turn-left glyph/planet_turn_left
 * yawDelta +0.03, turn-right -0.03, look-up planet_look_up
 * pitchDelta +0.02, look-down -0.02, strafe-left
 * planet_strafe_left strafe -1, strafe-right +1, forward
 * planet_forward forward +1, back planet_back -1; released
 * axis value 0. Spoken labels: Turn left/right, Look
 * up/down, Strafe left/right, Move forward/backward;
 * stateDescription Held/Released. Assistive activation =
 * 180 ms tap pulse (HOLD_PAD_TAP_PULSE_MS). Leave
 * (planet_leave) and Fly (planet_fly, 76x56, label Fly /
 * Fly check) are ThemedButton OUTLINED; Jump (planet_jump,
 * 76x56) is filled/default variant, jump impulse consumed
 * next renderer tick. Manifold login (LINKPOINT_WORLD):
 * ThemedTextField tag world_display_name_input label
 * "Display name", ThemedButton tag world_enter_button
 * (look buttonShape, >=48dp) enterWorld(grid, name); no
 * password/MFA/splash/ToS. Group dialogs migrated raw
 * AlertDialog -> ThemedAlertDialog (shape look.panelShape):
 * RoleEditor, DeleteRoleConfirm, BanConfirm, BanResident,
 * AssignMemberRoles, EditGroupInfo, CreateGroup, and
 * CreateGroup fee-confirm; dismiss semantics unchanged
 * (CreateGroup dismiss gated on !submitting, fee-confirm
 * dismiss only hides the confirm).
 *
 * Linux translation (Qt6 desktop parameters, never a
 * copy): pads are focusable QPushButton/QToolButton
 * subclasses in the owner window (Tab order = table order,
 * Return/Space hold via c511 source-refcount, AT-SPI name =
 * spoken label via i18n catalogue key, state Held/Released
 * announced on change only); assistive activation (AT-SPI
 * action / keyboard tap) runs one 180 ms QTimer pulse;
 * mouse hold and keyboard hold are independent sources.
 * Leave/Fly render outlined (flat + look border), Jump
 * filled (look accent); manifold login uses the themed
 * QLineEdit/QPushButton pair, Enter in the field activates
 * Enter-world; group dialogs are themed QDialogs (look
 * panel shape/radius, modal to owner window, Esc = dismiss
 * with the same gating). No new XDG keys. Qt6/base .so
 * wiring pending U-66 -- contract only, labelled as such.
 *
 * Defects not copied: (a) pulse finally-cancel race -- a
 * cancelled pulse's finally releases a newer hold (here:
 * generation token, stale expiry is a no-op); (b) no
 * dispose/focus-loss release in HoldPad (here: dispose and
 * focus loss release exactly once, c511); (c) hardcoded
 * English labels/state (here: catalogue keys, English is
 * the source string only); (d) blank display name still
 * enters world (here: blank/whitespace name rejected,
 * focus returns to the field); (e) opposing pads last-
 * writer-wins on one axis (here: axis resolves from the
 * held set, opposites cancel); (f) fly toggle label check
 * glyph as sole state cue (here: checked state exposed to
 * AT-SPI, glyph is decoration); (g) jump impulse can be
 * overwritten before the tick (here: latched until
 * consumed); (h) raw-widget guardrail is source-scan only
 * (here: widget-kind registry, raw kinds rejected). */
#pragma once
#include <cstdint>
#include <cstring>
namespace linkpoint::themedguard {
inline constexpr int kPr = 574;
inline constexpr int kCycle = 553;
inline constexpr int kTapPulseMs = 180;
inline constexpr int kPadW = 64, kPadH = 56;
inline constexpr int kActionW = 76, kActionH = 56;
inline constexpr int kMinTarget = 48;
inline constexpr double kYawStep = 0.03;
inline constexpr double kPitchStep = 0.02;
inline constexpr double kStrafeStep = 1.0;
inline constexpr double kForwardStep = 1.0;

enum class Axis : int { Yaw = 0, Pitch, Strafe, Forward };
struct Pad {
  const char* tag; const char* labelKey; const char* labelEn;
  Axis axis; double heldValue;
};
/* D-C553-1: the eight pads, Android order/tags/values. */
inline constexpr Pad kPads[8] = {
  {"planet_turn_left", "planet.turn_left", "Turn left",
   Axis::Yaw, kYawStep},
  {"planet_turn_right", "planet.turn_right", "Turn right",
   Axis::Yaw, -kYawStep},
  {"planet_look_up", "planet.look_up", "Look up",
   Axis::Pitch, kPitchStep},
  {"planet_look_down", "planet.look_down", "Look down",
   Axis::Pitch, -kPitchStep},
  {"planet_strafe_left", "planet.strafe_left", "Strafe left",
   Axis::Strafe, -kStrafeStep},
  {"planet_strafe_right", "planet.strafe_right",
   "Strafe right", Axis::Strafe, kStrafeStep},
  {"planet_forward", "planet.move_forward", "Move forward",
   Axis::Forward, kForwardStep},
  {"planet_back", "planet.move_backward", "Move backward",
   Axis::Forward, -kForwardStep},
};
inline const Pad* padByTag(const char* tag) {
  if (!tag) return nullptr;
  for (const auto& p : kPads)
    if (std::strcmp(p.tag, tag) == 0) return &p;
  return nullptr;
}
/* D-C553-2: MoveInput resolves from the held set; opposing
 * pads cancel (defect e), released axis is exactly 0. */
struct MoveInput {
  double yawDelta = 0, pitchDelta = 0, strafe = 0, forward = 0;
  bool jump = false, fly = false;
};
inline MoveInput resolveMove(const bool held[8], bool jump,
                             bool fly) {
  MoveInput m; m.jump = jump; m.fly = fly;
  if (!held) return m;
  for (int i = 0; i < 8; i++) {
    if (!held[i]) continue;
    switch (kPads[i].axis) {
      case Axis::Yaw: m.yawDelta += kPads[i].heldValue; break;
      case Axis::Pitch:
        m.pitchDelta += kPads[i].heldValue; break;
      case Axis::Strafe: m.strafe += kPads[i].heldValue; break;
      case Axis::Forward:
        m.forward += kPads[i].heldValue; break;
    }
  }
  return m;
}
/* D-C553-3: one pad's hold state. Sources refcounted
 * (pointer/keyboard/pulse); pulse expiry is generation-
 * bound so a cancelled pulse never releases a newer hold
 * (defect a); dispose/focus-loss release exactly once
 * (defect b). State string Held/Released, catalogue-keyed. */
struct PadHold {
  int sources = 0;          /* bit0 pointer, bit1 keyboard,
                               bit2 pulse */
  std::uint32_t generation = 0;
  bool disposed = false;
  bool held() const { return sources != 0 && !disposed; }
  const char* stateKey() const {
    return held() ? "planet.pad_held" : "planet.pad_released";
  }
  const char* stateEn() const {
    return held() ? "Held" : "Released";
  }
  bool press(int sourceBit) {
    if (disposed || sourceBit < 0 || sourceBit > 2)
      return false;
    bool was = held();
    sources |= (1 << sourceBit);
    return held() != was;
  }
  bool release(int sourceBit) {
    if (sourceBit < 0 || sourceBit > 2) return false;
    bool was = held();
    sources &= ~(1 << sourceBit);
    return held() != was;
  }
  /* Assistive activation: start a 180 ms pulse, returns
   * the generation the timer must present on expiry. */
  std::uint32_t accessibleActivate() {
    if (disposed) return 0;
    generation++;
    press(2);
    return generation;
  }
  bool pulseExpired(std::uint32_t gen) {
    if (gen == 0 || gen != generation) return false;
    generation++;
    return release(2);
  }
  bool cancelPulse() {  /* newer manual hold supersedes */
    generation++;
    return release(2);
  }
  bool focusLost() { return release(1); }
  bool dispose() {
    if (disposed) return false;
    bool was = held();
    disposed = true; sources = 0; generation++;
    return was;
  }
};
/* D-C553-4: Leave/Fly outlined, Jump filled; fly checked
 * state is data, not glyph-only (defect f); jump latched
 * until consumed by the tick (defect g). */
enum class Variant : int { Filled = 0, Outlined };
struct PlanetAction {
  const char* tag; const char* labelEn; Variant variant;
  int w, h;
};
inline constexpr PlanetAction kActions[3] = {
  {"planet_leave", "Leave", Variant::Outlined, 0, 0},
  {"planet_jump", "Jump", Variant::Filled, kActionW, kActionH},
  {"planet_fly", "Fly", Variant::Outlined, kActionW, kActionH},
};
struct JumpLatch {
  bool pending = false;
  void press() { pending = true; }
  bool consume() { bool p = pending; pending = false; return p; }
};
inline const char* flyLabelEn(bool fly) {
  return fly ? "Fly \xE2\x9C\x93" : "Fly";
}
/* D-C553-5: manifold login themed pair. Blank name
 * rejected with focus return (defect d); no SL-only
 * fields in this branch. */
inline constexpr const char* kWorldNameTag =
    "world_display_name_input";
inline constexpr const char* kWorldEnterTag =
    "world_enter_button";
inline bool nameBlank(const char* s) {
  if (!s) return true;
  for (; *s; s++)
    if (*s != ' ' && *s != '\t' && *s != '\n' && *s != '\r')
      return false;
  return true;
}
enum class EnterResult : int { Enter = 0, RejectBlankFocus };
inline EnterResult enterWorld(const char* name) {
  return nameBlank(name) ? EnterResult::RejectBlankFocus
                         : EnterResult::Enter;
}
/* D-C553-6: eight group dialogs on the themed dialog;
 * dismiss gating exact. */
enum class GroupDialog : int {
  RoleEditor = 0, DeleteRoleConfirm, BanConfirm, BanResident,
  AssignMemberRoles, EditGroupInfo, CreateGroup,
  CreateGroupFeeConfirm
};
inline constexpr const char* kGroupDialogNames[8] = {
  "RoleEditorDialog", "DeleteRoleConfirmDialog",
  "BanConfirmDialog", "BanResidentDialog",
  "AssignMemberRolesDialog", "EditGroupInfoDialog",
  "CreateGroupDialog", "CreateGroupFeeConfirmDialog",
};
enum class Dismiss : int { Close = 0, Blocked, HideConfirmOnly };
inline Dismiss dismissFor(GroupDialog d, bool submitting) {
  if (d == GroupDialog::CreateGroup && submitting)
    return Dismiss::Blocked;
  if (d == GroupDialog::CreateGroupFeeConfirm)
    return Dismiss::HideConfirmOnly;
  return Dismiss::Close;
}
/* D-C553-7: raw-widget guardrail as a registry: only
 * themed kinds may mount on these surfaces (defect h). */
enum class WidgetKind : int {
  ThemedButton = 0, ThemedTextField, ThemedAlertDialog,
  ThemedHoldActionButton, RawButton, RawOutlinedButton,
  RawOutlinedTextField, RawAlertDialog, RawPointerSurface
};
inline bool guardrailOk(WidgetKind k) {
  return static_cast<int>(k) <=
         static_cast<int>(WidgetKind::ThemedHoldActionButton);
}
/* D-C553-8: plan gate -- every surface themed, pads
 * labelled, pulse bound, dialogs themed, login gated. */
inline bool planOk(bool pads, bool labels, bool pulse,
                   bool variants, bool login, bool dialogs,
                   bool guardrail, bool i18n, bool dispose,
                   bool axisResolve) {
  return pads && labels && pulse && variants && login &&
         dialogs && guardrail && i18n && dispose &&
         axisResolve;
}

/* ===== Mirror cycle 555 (Linux): D625 planet hold pads,
 * design->app follow-up. Source: linkpoint-design commit
 * 95bfa0a3, DESIGN_LANGUAGE Appendix C.7, ledger D625 entry
 * (design-check state). The design panel improved over
 * Android PR #574 (c553 above): release is TOTAL, a polite
 * atomic live region announces Held/Released, every pad is
 * named with a visible HELD sublabel, labels live in ONE
 * table. Values unchanged: yaw +-0.03, pitch +-0.02,
 * strafe/forward +-1, 180 ms assistive pulse, Leave/Fly
 * outlined, Jump filled. This section EXTENDS the c553
 * hold-pad part (kPads/PadHold/resolveMove/kActions) with
 * the total-release state machine, the announcement
 * policy and the single label table -- no duplication.
 *
 * Linux translation (Qt 6, mouse+keyboard desktop): pads
 * are checkable QPushButton/QToolButton in the owner
 * window, accessible name = table label (AT-SPI), checked
 * state mirrors held (pressed semantics), HELD sublabel
 * is a second text line shown iff held. The status region
 * is a QLabel created WITH the panel (pre-existing, empty
 * at birth, never created on first change) plus a polite
 * Qt accessible announcement (QAccessibleAnnouncementEvent
 * where available, else the label's accessible
 * description update) -- routine state is never assertive.
 * Release triggers wire to: mouseReleaseEvent (up),
 * leaveEvent, grab loss / QEvent::UngrabMouse (cancel),
 * keyReleaseEvent (repeat ignored on both edges),
 * QApplication::applicationStateChanged + focusOutEvent
 * (blur/focus loss), QEvent::WindowStateChange minimised,
 * closeEvent / panel hide (close), and the LEAVE/FLY/JUMP
 * action handlers. No new XDG keys. Qt 6 / base .so
 * wiring pending U-66 -- contract only, labelled as such.
 * Camera-bookmark still owed separately, not substituted.
 *
 * Defects not copied (from #574, per D625): finally-cancel
 * race (generation token, stale expiry no-op -- c553);
 * no dispose release (dispose/close release all, below);
 * scattered hardcoded English (one table, keys + source
 * strings only); blank pad name / focus-loss stick (names
 * validated non-blank, blur releases everything). */

/* D-C555-1: ONE label table -- every user-facing string
 * on the panel resolves through this table by key; the
 * English column is the i18n source string only. Pad rows
 * must agree with kPads (checked, drift is a defect). */
inline constexpr int kD625Cycle = 555;
struct LabelRow { const char* key; const char* en; };
inline constexpr LabelRow kLabels[] = {
  {"planet.turn_left", "Turn left"},
  {"planet.turn_right", "Turn right"},
  {"planet.look_up", "Look up"},
  {"planet.look_down", "Look down"},
  {"planet.strafe_left", "Strafe left"},
  {"planet.strafe_right", "Strafe right"},
  {"planet.move_forward", "Move forward"},
  {"planet.move_backward", "Move backward"},
  {"planet.leave", "Leave"},
  {"planet.jump", "Jump"},
  {"planet.fly", "Fly"},
  {"planet.pad_held", "Held"},
  {"planet.pad_released", "Released"},
  {"planet.pad_held_sublabel", "HELD"},
  {"planet.announce_held", "Held: %1"},
  {"planet.announce_released", "Released: %1"},
  {"planet.panel_title", "Planet movement"},
};
inline constexpr int kLabelCount =
    static_cast<int>(sizeof(kLabels) / sizeof(kLabels[0]));
inline const LabelRow* labelByKey(const char* key) {
  if (!key) return nullptr;
  for (const auto& r : kLabels)
    if (std::strcmp(r.key, key) == 0) return &r;
  return nullptr;
}
/* Every row keyed + non-blank, keys unique, pad rows in
 * agreement with kPads -- the blank-name defect gate. */
inline bool labelTableOk() {
  for (int i = 0; i < kLabelCount; i++) {
    if (!kLabels[i].key || !kLabels[i].key[0] ||
        !kLabels[i].en || !kLabels[i].en[0])
      return false;
    for (int j = i + 1; j < kLabelCount; j++)
      if (std::strcmp(kLabels[i].key, kLabels[j].key) == 0)
        return false;
  }
  for (const auto& p : kPads) {
    const LabelRow* r = labelByKey(p.labelKey);
    if (!r || std::strcmp(r->en, p.labelEn) != 0)
      return false;
  }
  return true;
}

/* D-C555-2: total-release triggers. Per-pad triggers
 * release that pad completely (all sources -- a pointer
 * leave while a key is down must not leave a stuck axis;
 * the safe side wins over c553 source independence on the
 * release edge). Global triggers release every pad. */
enum class ReleaseReason : int {
  PointerUp = 0, PointerLeave, PointerCancel, KeyUp,
  WindowBlur, FocusLoss, Minimise, PanelClose,
  LeaveAction, FlyAction, JumpAction, Dispose,
  PulseExpiry
};
inline constexpr int kReleaseReasonCount = 13;
inline bool releaseIsGlobal(ReleaseReason r) {
  switch (r) {
    case ReleaseReason::WindowBlur:
    case ReleaseReason::FocusLoss:
    case ReleaseReason::Minimise:
    case ReleaseReason::PanelClose:
    case ReleaseReason::LeaveAction:
    case ReleaseReason::FlyAction:
    case ReleaseReason::JumpAction:
    case ReleaseReason::Dispose:
      return true;
    default:
      return false;
  }
}
/* Announcements fire on real transitions while the panel
 * (and its pre-existing region) is alive; close/dispose
 * release silently because the region is being torn down
 * -- state still released, never stuck. */
inline bool releaseAnnounces(ReleaseReason r) {
  return r != ReleaseReason::PanelClose &&
         r != ReleaseReason::Dispose;
}

/* D-C555-3: announcement policy -- polite, atomic, region
 * pre-exists. The region is created empty with the panel;
 * each transition replaces the WHOLE status string
 * (atomic) with "Held: <pad>" / "Released: <pad>" from
 * the one table. Routine state is never assertive, and
 * non-transitions (repeat key, redundant release) never
 * announce. */
enum class Politeness : int { Polite = 0, Assertive };
struct Announcer {
  bool regionPreExists = true;  /* created with panel */
  Politeness politeness = Politeness::Polite;
  bool atomic = true;
  int announced = 0;
  int lastPad = -1;
  bool lastHeld = false;
  /* Returns true iff an announcement was emitted. */
  bool onTransition(int pad, bool held, bool transitioned,
                    bool regionAlive) {
    if (!transitioned || !regionAlive || !regionPreExists)
      return false;
    if (pad < 0 || pad > 7) return false;
    announced++;
    lastPad = pad;
    lastHeld = held;
    return true;
  }
  const char* templateKey() const {
    return lastHeld ? "planet.announce_held"
                    : "planet.announce_released";
  }
};
/* Compose "Held: Turn left" from the table (English
 * source form; the shell substitutes the localised pad
 * label into the localised template). Bounded, no alloc. */
inline bool composeAnnouncement(bool held, const char* padEn,
                                char* out, int outCap) {
  if (!padEn || !padEn[0] || !out || outCap < 2)
    return false;
  const LabelRow* t = labelByKey(
      held ? "planet.announce_held"
           : "planet.announce_released");
  if (!t) return false;
  int o = 0;
  for (const char* s = t->en; *s; s++) {
    if (s[0] == '%' && s[1] == '1') {
      for (const char* p = padEn; *p; p++) {
        if (o >= outCap - 1) return false;
        out[o++] = *p;
      }
      s++;
    } else {
      if (o >= outCap - 1) return false;
      out[o++] = *s;
    }
  }
  out[o] = '\0';
  return true;
}

/* D-C555-4: the panel state machine. Owns the eight
 * PadHolds + the announcer; every press/release edge goes
 * through here so no path can stick a pad or skip/double
 * an announcement. */
struct HoldPanel {
  PadHold pads[8];
  Announcer announcer;
  bool alive = true;  /* false after close/dispose */
  bool anyHeld() const {
    for (const auto& p : pads)
      if (p.held()) return true;
    return false;
  }
  MoveInput move(bool jump, bool fly) const {
    bool h[8];
    for (int i = 0; i < 8; i++) h[i] = pads[i].held();
    return resolveMove(h, jump, fly);
  }
  /* Press edges. Key repeat is ignored (no re-press, no
   * re-announce). Returns true iff the pad transitioned. */
  bool pointerDown(int pad) { return press(pad, 0); }
  bool keyDown(int pad, bool repeat) {
    if (repeat) return false;
    return press(pad, 1);
  }
  std::uint32_t assistiveActivate(int pad) {
    if (!alive || pad < 0 || pad > 7) return 0;
    bool was = pads[pad].held();
    std::uint32_t g = pads[pad].accessibleActivate();
    announcer.onTransition(pad, true, !was && pads[pad].held(),
                           alive);
    return g;
  }
  /* Total release. Per-pad reasons release `pad` fully;
   * global reasons release all eight. Returns the bitmask
   * of pads that transitioned held->released. */
  int release(ReleaseReason reason, int pad = -1,
              std::uint32_t pulseGen = 0) {
    int mask = 0;
    if (reason == ReleaseReason::PulseExpiry) {
      if (pad < 0 || pad > 7) return 0;
      if (pads[pad].pulseExpired(pulseGen)) {
        mask |= (1 << pad);
        announcer.onTransition(pad, false, true, alive);
      }
      return mask;
    }
    if (releaseIsGlobal(reason)) {
      bool announce = releaseAnnounces(reason) && alive;
      for (int i = 0; i < 8; i++) {
        if (releasePadFully(i)) {
          mask |= (1 << i);
          announcer.onTransition(i, false, true, announce);
        }
      }
      if (reason == ReleaseReason::PanelClose ||
          reason == ReleaseReason::Dispose)
        alive = false;
      return mask;
    }
    if (pad < 0 || pad > 7) return 0;
    if (releasePadFully(pad)) {
      mask |= (1 << pad);
      announcer.onTransition(pad, false, true, alive);
    }
    return mask;
  }
  /* Key-up edge: repeat flag on release is meaningless
   * and ignored; releases the pad totally. */
  int keyUp(int pad) {
    return release(ReleaseReason::KeyUp, pad);
  }
 private:
  bool press(int pad, int sourceBit) {
    if (!alive || pad < 0 || pad > 7) return false;
    bool transitioned = pads[pad].press(sourceBit);
    announcer.onTransition(pad, true, transitioned, alive);
    return transitioned;
  }
  /* Clear every source + invalidate any pending pulse
   * generation, so a later timer expiry is a no-op and
   * can never resurrect or re-release (finally-cancel
   * race). Exactly-once: already-released pads report
   * no transition. */
  bool releasePadFully(int pad) {
    bool was = pads[pad].held();
    pads[pad].sources = 0;
    pads[pad].generation++;
    return was;
  }
};

/* D-C555-5: pad presentation -- named, pressed-state,
 * visible HELD sublabel iff held; sublabel text from the
 * one table, never colour/glyph alone. */
struct PadPresentation {
  const char* accessibleNameKey;
  bool pressed;
  bool heldSublabelVisible;
  const char* heldSublabelKey;
};
inline PadPresentation presentPad(int pad, bool held) {
  PadPresentation p{nullptr, held, held,
                    "planet.pad_held_sublabel"};
  if (pad >= 0 && pad <= 7)
    p.accessibleNameKey = kPads[pad].labelKey;
  return p;
}

/* D-C555-6: action row re-pin -- Leave/Fly outlined,
 * Jump filled, labels in the one table, sizes >= target. */
inline bool actionRowOk() {
  const char* keys[3] = {"planet.leave", "planet.jump",
                         "planet.fly"};
  for (int i = 0; i < 3; i++) {
    const LabelRow* r = labelByKey(keys[i]);
    if (!r || std::strcmp(r->en, kActions[i].labelEn) != 0)
      return false;
  }
  return kActions[0].variant == Variant::Outlined &&
         kActions[1].variant == Variant::Filled &&
         kActions[2].variant == Variant::Outlined &&
         kPadW >= kMinTarget && kPadH >= kMinTarget &&
         kActionW >= kMinTarget && kActionH >= kMinTarget;
}

/* D-C555-7: values re-pin -- the D625 numbers exactly,
 * released axes exactly zero, opposites cancel. */
inline bool valuesOk() {
  if (kYawStep != 0.03 || kPitchStep != 0.02 ||
      kStrafeStep != 1.0 || kForwardStep != 1.0 ||
      kTapPulseMs != 180)
    return false;
  bool none[8] = {};
  MoveInput m = resolveMove(none, false, false);
  if (m.yawDelta != 0 || m.pitchDelta != 0 || m.strafe != 0 ||
      m.forward != 0)
    return false;
  bool both[8] = {true, true, true, true,
                  true, true, true, true};
  m = resolveMove(both, false, false);
  return m.yawDelta == 0 && m.pitchDelta == 0 &&
         m.strafe == 0 && m.forward == 0;
}

/* D-C555-8: D625 plan gate -- total release, polite
 * atomic pre-existing region, named pads + HELD
 * sublabel, one label table, values, action variants. */
inline bool d625PlanOk(bool totalRelease, bool politeAtomic,
                       bool regionPreExists, bool namedPads,
                       bool heldSublabel, bool oneTable,
                       bool values, bool variants,
                       bool repeatIgnored, bool dispose) {
  return totalRelease && politeAtomic && regionPreExists &&
         namedPads && heldSublabel && oneTable && values &&
         variants && repeatIgnored && dispose;
}
}  // namespace linkpoint::themedguard
