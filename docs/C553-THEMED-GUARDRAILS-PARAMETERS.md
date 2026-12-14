# C553 — Themed/a11y guardrails application layer (Qt 6 parameters)

Mirror cycle 553 (Dec 13, 2026). Two parts:

1. **#568 verify-already:** head-tracked spatial audio landed
   c552 (`b6ab2bea` + record `f8bb216d`):
   `HeadTrackedSpatialAudio.h`, `lp_c552_*` ABI + stub,
   `head_tracked_spatial_audio_harness` re-run 84/84
   ASan+UBSan this cycle, suite 49932 [ok]/271. No duplicate
   work. Qt6/PipeWire/base linux .so U-66 and camera-bookmark
   remain owed separately.
2. **PR #574 credit-check + gap:** Android PR #574
   "fix(ui): satisfy look token, semantics, and accessibility
   guardrails in PlanetScreen and LoginScreen", merge
   `1f95026fab887464e04ced47535b01ada0b7a48a`, head
   `2abdd4d0afca74ee2010f80c2c7e633a4634cfff`, base
   `7e1f12af3ca418abcd4ba89b8a0ac36a616b2f1d`, 5 files
   +98/-52, read exact via PAT gh.py pulls/574+files
   (GH_LIMIT=1000000, uppercase).

## Credit (already in Linux, not re-landed)

- c511 `PressHoldJoystick.h`: ThemedHoldActionButton core —
  activation keys, repeat-ignored start, focus-loss/dispose
  release, >=48 target, content/state description,
  generation-token accessible pulse, source refcount.
- c544 `LookPrimitives.h`: themed card/column/segmented
  dispatch and look tokens; c539/c497 live regions.
- Android-only, not mirrored: test-anchor renames
  `dockedToolActive` -> `dockedViewportHostActive`. The PR
  body's OutfitsAppearanceScreen claim is not in the diff.

## Gap landed (D-C553-1..8, ThemedGuardrails.h)

- Eight Planet HoldPads 64x56: tags `planet_turn_left/right`
  yaw ±0.03, `planet_look_up/down` pitch ±0.02,
  `planet_strafe_left/right` strafe ∓/±1,
  `planet_forward/back` forward ±1; spoken labels Turn
  left/right, Look up/down, Strafe left/right, Move
  forward/backward (catalogue-keyed); state Held/Released.
- 180 ms assistive tap pulse, generation-bound; sources
  refcounted (pointer/keyboard/pulse); dispose/focus-loss
  release exactly once.
- MoveInput resolves from the held set; opposing pads cancel.
- Leave/Fly ThemedButton OUTLINED, Jump filled (76x56);
  fly checked state is data; jump latched until consumed.
- Manifold login: ThemedTextField `world_display_name_input`
  + ThemedButton `world_enter_button`; blank name rejected
  with focus return; no password/MFA/splash/ToS.
- Eight group dialogs on ThemedAlertDialog (RoleEditor,
  DeleteRoleConfirm, BanConfirm, BanResident,
  AssignMemberRoles, EditGroupInfo, CreateGroup, fee
  confirm) with exact dismiss gating.
- Raw-widget guardrail as a kind registry (raw Button/
  OutlinedButton/OutlinedTextField/AlertDialog/pointer
  surface rejected).
- Qt6 translation: focusable buttons in owner window, Tab
  order = table order, AT-SPI name/state, QTimer pulse,
  themed QLineEdit/QPushButton/QDialog; no new XDG keys.
  C553 C ABI + stub (`lp_c553_themedguard_*`).

## Defects not copied

(a) pulse finally-cancel race releasing a newer hold;
(b) HoldPad with no dispose/focus-loss release;
(c) hardcoded English labels/state; (d) blank display name
entering the world; (e) opposing pads last-writer-wins;
(f) fly check glyph as sole state cue; (g) jump impulse
overwritable before the tick; (h) source-scan-only raw
widget guardrail.

## Verification

themed_guardrails_harness 103 checks, g++ strict
ASan+UBSan; build_manifest +7; cumulative 50658 [ok]/272
(50548+103+7). Qt6/AT-SPI/base .so/live wiring pending
U-66, contract-only labelled; camera-bookmark still owed.
