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
}  // namespace linkpoint::themedguard
