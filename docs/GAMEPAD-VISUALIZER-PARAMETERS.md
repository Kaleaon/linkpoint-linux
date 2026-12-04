# Gamepad controller mapping visualizer — Linux parameters

Mirror cycle 123 (Dec 3, 2026). Source: Linkpoint-Android
remote main `738b1860` ("feat: add gamepad controller mapping
visualizer", parent `c3c5a6e0`, tree `8755f001`; CI #55 +
Publish #76 success, v2.0.0.76 LIVE). Files:
`WorldInput.kt` +320/−40, `ControllerMappingDiagram.kt` NEW
+1063, `ControlsSettingsScreen.kt` +246/−149,
`MoreScreens.kt` +32/−4, `GamepadVisualMappingTest.kt` NEW
+120. All five blobs SHA-1-verified via the GitHub API PAT
route; saved in goal
`hidden_files/scratch-c123-linux/` (`commit.json`,
`diff.txt`, `trunk/`, `blobs.json`).

## 1. What this is

The trunk added an interactive visual controller mapper to
Controls settings: a Canvas-drawn gamepad diagram whose
buttons are clickable hotspots, preset chips for the two
built-in Second Life layouts, a rebind dialog, a clear-all
button, and live press/stick highlighting while the mapper
is open — plus a Controls summary in MoreScreens (preset
name + Jump/Fly pad labels). The Linux shell mirrors it as
the C ABI contract in `include/linkpoint_base.h` (gamepad
visualizer section) — the same presets, the same 16-button
catalog, the same rebind/unbind semantics, the same v=2
serialization — translated into Linux/Qt 6 parameters
below. The base has NO exported C ABI yet, so the contract
is a documented TARGET CONTRACT the base-side export must
satisfy; the stub computes the pure model FOR REAL, and
the harness vectors T1–T8 are the conformance suite the
real `.so` must reproduce number-for-number. The
live-state verbs fail honestly as `LP_NOT_LINKED` until
the export lands.

## 2. The model

### 2.1 Presets

Two built-in presets (`LpGamepadPreset`). A config matches
a preset only when its bindings AND its left-stick mode
match EXACTLY; anything else is "Custom" (`-1`).

SL_STANDARD — twin-stick movement & camera rotation:

| Action | Button | Action | Button |
|---|---|---|---|
| Jump / Fly Up | A (96) | Crouch / Fly Down | B (97) |
| Touch / Interact | X (99) | Toggle Fly | Y (100) |
| Toggle Voice Mic | L1 (102) | Toggle Mouselook | R1 (103) |
| Zoom Out | L2 (104) | Zoom In | R2 (105) |
| Always Run | L3 (106) | Reset Camera | R3 (107) |
| Move Forward | D-Pad Up (19) | Move Backward | D-Pad Down (20) |
| Turn Left | D-Pad Left (21) | Turn Right | D-Pad Right (22) |
| Quick Menu | Start (108) | Hide HUD | Select (109) |

Left-stick mode: SL_STRAFE. All other actions unbound
(Sit/Stand, Orbit_*, Strafe_*, Focus Chat).

SL_CAMERA_ORBIT — "SL Camera & Flycam": the same face /
shoulder / centre buttons, except L1 is Sit/Stand (Voice
Mic unbound); the D-pad becomes ORBIT_UP/DOWN/LEFT/RIGHT;
left-stick mode SL_TURN.

### 2.2 DEFAULTS CHANGE (correction carried by this cycle)

`738b1860` REPLACED the old 11-entry
`DEFAULT_GAMEPAD_BUTTONS` map with
`GamepadPreset.SL_STANDARD.bindings`. The cycle-78
transcription was correct against the OLD trunk; the trunk
itself moved. Net change to the defaults:

- ADDED: Move Forward → D-Pad Up, Move Backward →
  D-Pad Down, Turn Left → D-Pad Left, Turn Right →
  D-Pad Right, Zoom Out → L2, Zoom In → R2.
- REMOVED: Sit/Stand → D-Pad Down (unbound in
  SL_STANDARD; L1 only in SL_CAMERA_ORBIT).

The stub defaults, the `world_hud` harness checks, the
`WORLD-HUD-A11Y-PARAMETERS.md` §3 table, and this doc are
all corrected to the new table; the old checks are struck,
not carried forward.

### 2.3 Left-stick mode

`LpLeftStickMode`: SL_STRAFE ("Twin-Stick (Move &
Strafe)") vs SL_TURN ("SL Classic (Move & Turn)"). Stick
contribution to the per-frame axes (`recomputeAxes`,
stick part only): forward is always `-leftStickY`;
SL_STRAFE puts `-leftStickX` on strafe, SL_TURN puts
`-leftStickX` on turn. Held-key contributions (W/S,
D-pad) and the [−1, 1] / look clamps are session-side.
Axis shaping (radial deadzone + quadratic smoothing) is
the already-declared `lp_world_input_shape_axis`
(deadzone default 0.15, clamp 0.02–0.5).

Triggers are analog: right trigger adds zoom-in, left
trigger subtracts zoom-out — but ONLY when the trigger's
bound action is still the zoom action (or unbound); a
rebound trigger stops driving zoom. Right stick rotates
the camera (look yaw/pitch × sensitivity, invert X/Y
applied).

### 2.4 Catalog — the 16 physical controls

`GamepadButtonCatalog.ALL_BUTTONS`, trunk order (the
diagram's render order): LT, LB, RB, RT (SHOULDERS);
D-Pad Up/Down/Left/Right (DPAD); Y, X, B, A (FACE);
View, Menu (CENTER); L3, R3 (STICKS). Each entry carries
a short glyph (LT/LB/RB/RT/▲/▼/◀/▶/Y/X/B/A/View/Menu/L3/
R3), a full name ("Left Trigger (L2 / LT)", "D-Pad Up",
"Y / Triangle", "Left Stick Click (L3)", …), a zone, and
an SL hint ("SL Zoom Out", "SL Move Forward", "SL Toggle
Fly", …). The hints describe the SL_STANDARD defaults,
NOT the current binding — in SL_CAMERA_ORBIT the D-pad
orbits, but its hint still says "SL Move Forward".

BUTTON_C (98), BUTTON_Z (101) and BUTTON_MODE (110)
are dispatchable codes (the 96..110 predicate) but have
NO diagram hotspot. The D-pad codes (19–22) are NOT in
that predicate — they reach the gamepad path via the
device source, not the code (see §4).

### 2.5 Rebind / unbind / clear

`withGamepadButtonMapped(button, action)` (transcribed
verbatim): binding button B to action A clears B from
EVERY action first (the previous owner loses it), then
sets A to B. Binding null (action −1) unbinds B from
every action. Button 0 is a no-op returning the config
unchanged. `withGamepadPreset` applies a preset's
bindings + stick mode and keeps keyboard bindings and
axis tuning. "Clear Pad" zeroes every gamepad binding
and keeps the left-stick mode + keys — the result
matches no preset.

### 2.6 Serialization — v=2

The trunk bumped the version when it added the
`leftStickMode` line (`InputConfig.serialize` now writes
`v=2`, then deadzone / sensitivity / turnSpeed / invertY
/ invertX / kb / pad / `leftStickMode=<SL_STRAFE|SL_TURN>`,
then one `k.<ACTION>` / `g.<ACTION>` pair per action, in
`LpWorldAction` order). Parse accepts v=1 files (no
leftStickMode line → default SL_STRAFE) and v=2 files;
an unknown leftStickMode value keeps the current value
(the trunk's `getOrDefault`). The `v=` line itself
carries no semantics in parse. Defaults serialize to
1279 bytes; callers must allow at least 2048.

### 2.7 Labels

- Button labels (`gamepadButtonLabel`): 0 → "Unbound";
  "D-Pad Up/Down/Left/Right"; "Pad A/B/X/Y"; "L1 / LB",
  "R1 / RB", "L2 / LT", "R2 / RT"; "L3 (Left Stick)",
  "R3 (Right Stick)"; "Start / Menu", "Select / View";
  any other code falls back to `lp_world_key_label`.
- Short action labels (`ControllerMappingLabels`):
  "Move Fwd", "Move Back", "Turn Left", "Turn Right",
  "Strafe L/R", "Jump / Up", "Crouch / Dn", "Toggle Fly",
  "Always Run", "Mouselook", "Reset Cam", "Zoom In/Out",
  "Orbit Up/Down/Left/Right", "Interact", "Sit / Stand",
  "Voice Mic", "Local Chat", "Hide HUD", "Quick Menu";
  null → "Unbound".
- Stick summaries: left "Move & Strafe" / "Move & Turn";
  right "Camera Rotate" + " (Inv X)" / " (Inv Y)" /
  " (Inv X Y)" when inverted (X first, then Y).

### 2.8 Live telemetry

While the visual mapper is mounted
(`visualMapperActive`), physical presses update the live
state — pressed set + last button code, stick axes,
triggers — WITHOUT reaching the 3D world, and dispatch
through the mapper returns "not consumed" (a press in
the mapper never consumes UI navigation). Deactivating
the mapper CLEARS the live state. The mapper also
refreshes the connected-gamepad list on mount. The
Settings screen shows "Connected: <names> · Tap any
button to bind" when pads are connected, "Controller
disabled above · Tap any button to pre-configure SL
bindings" when gamepad input is off, else "Tap any
physical button below to assign jumping, camera, or
movement".

## 3. Qt 6 diagram UI spec (Linux translation)

The trunk's Compose panel (`VisualGameControllerPanel`)
becomes a Qt 6 `QWidget` panel in Controls settings; the
Canvas diagram becomes a `QPainter`-drawn gamepad
silhouette on a `QWidget` (or `QGraphicsScene`) with one
focusable hotspot `QToolButton` per catalog entry
positioned over its zone. No Qt 6 exists on this VM — this
section is a SPEC, not a build.

- Panel: titled "Visual Controller Mapping", subtitle per
  §2.8. Preset strip: two checkable chips ("SL Standard",
  "SL Camera & Flycam", selected = active preset, check
  mark on the selected one) + a "Clear Pad" outlined
  button. Under the strip, the active preset's summary —
  or "Custom mapping — tap any controller button on the
  diagram to edit or swap." when no preset matches.
- Diagram: five zones laid out as a gamepad silhouette —
  shoulders across the top, D-pad cluster left, face
  diamond right, centre View/Menu, sticks below. Wide
  layout at ≥ 520 dp; below that the panel stacks and
  scrolls horizontally (the trunk's `isWide` breakpoint).
  Each hotspot shows its short glyph + the bound action's
  short label ("Jump / Up", "Unbound"), is ≥ 48 dp, and
  carries the accessible name "<Full name>: <Action label
  or Unbound>" with state description Pressed / Bound /
  Unbound; live presses highlight the hotspot in the
  accent colour, selection in the secondary-container
  colour. No hard-coded hex colours anywhere — the
  diagram uses the theme palette (the trunk test asserts
  no `Color(0x…)` in the diagram source).
- Rebind dialog (`AssignGamepadButtonDialog` → `QDialog`):
  title "Bind <Full name>", subtitle "SL Default: <hint> ·
  Current: <action label or Unbound>". Category filter
  chips (All / Movement / Camera / Interaction /
  Interface) + a radio list of all 24 actions (filtered),
  each row noting its current binding ("Currently bound
  to <glyph>", "<Category> · Currently on <button label>
  (will reassign)", or "<Category> · Unbound"). Buttons:
  Unbind (applies null), Cancel, and a confirm that
  applies `withGamepadButtonMapped`. A second capture
  path exists in the trunk: while a GamepadSlot capture
  is open, the next physical button press is captured
  live and applied via `withGamepadBinding` (with a
  conflict dialog on collision). The gamepad capture has
  NO Esc/Back cancel (trap T9, carried from cycle 78) —
  only the dialog's Cancel button cancels.
- Keyboard-first (Linux parameters): Tab moves between
  hotspots/chips/dialog controls, Enter/Space activates,
  Esc cancels the dialog (edit-cancel) and closes the
  panel's capture; focus is always visible; the diagram
  is fully operable without a pointer. The panel honours
  the resizable desktop window and the XDG config
  (`~/.config/linkpoint/` per-account input file, v=2
  form).
- MoreScreens summary: a "Controls & Input" panel
  showing "<first connected pad> · <preset name> Gamepad"
  (or "Tactile haptics … · <preset name> SL Controls"
  when none is connected), with the Jump/Fly pad labels
  ("Pad A" / "Pad Y") read from the config. Haptics
  itself is Android-only and is NOT mirrored — the Linux
  panel shows the preset + pad labels only.
- What is NOT in this chunk: the 3D-world input path
  itself (dispatch, held axes, focus gates) is the
  already-landed world-input contract; this chunk adds
  only the mapper UI + preset/catalog/label model.

## 4. Native input path on Linux (contract only)

No live binding is claimed — this section states the
contract the Qt/evdev layer must satisfy when it is
built. The device path is owned by the U-55 game-control
work (see `docs/U55-GAME-CONTROL-PARAMETERS.md` §2):
the Linux shell reads the gamepad through the
platform's evdev / SDL-style gamepad layer (there is no
`QGamepad` in Qt 6 — it was removed after Qt 5; do NOT
invent a Qt gamepad API). That layer normalises device
buttons/axes to the canonical `LP_WORLD_PAD_*` codes and
feeds `lp_gamepad_dispatch_direct` + the live state; the
config model never sees a raw device value.

- The ABI numbering reuses the trunk's Android KeyEvent
  codes VERBATIM (the cycle-78 settled decision) — but
  that numbering is the SHARED LOGICAL numbering, never a
  Linux input value. The evdev/SDL adapter translates
  physical buttons onto `LP_WORLD_PAD_*` codes; no Linux
  device path may emit Android KeyEvent integers
  directly, and no new numbering may be invented.
- The D-pad arrives as a hat/axis on evdev/SDL; the
  adapter maps it to codes 19–22 and marks the event as
  gamepad-sourced (the code predicate alone does not
  recognise it — see §6).
- Triggers arrive as 0..1 axes and feed the zoom rule
  (§2.3); sticks arrive as −1..1 axes, shaped by
  `lp_world_input_shape_axis` with the configured
  deadzone, then split by `lp_world_input_left_stick_axes`.
- With no gamepad device present, the mapper still opens
  and pre-configures bindings (the trunk's "Tap any
  button to pre-configure" state); live highlights are
  simply empty, and triggers are no-ops.

## 5. Test vectors (harness T1–T8)

T1 SL_STANDARD defaults: all 16 preset bindings +
left-stick SL_STRAFE + Sit/Stand and Orbit_* unbound
(GamepadVisualMappingTest #1). T2 rebind/unbind: Y→Jump
clears Toggle Fly, matches no preset; unbind Y; button 0
no-op; out-of-range action rejected; re-apply restores
the preset (#2). T3 presets + round-trip: flycam applies
SL_TURN, D-pad orbits, L1 Sit/Stand; serialize→parse
round-trips both presets; v=1 file keeps SL_STRAFE;
unknown mode keeps the current mode (#3). T4 catalog:
16 entries, distinct codes, glyph/name/hint present,
by_code round-trips, out-of-range rejected, BUTTON_C
has no hotspot (#4). T5 live verbs fail honestly as
LP_NOT_LINKED; empty live state shape (#5). T6 labels:
all 24 short labels non-empty, null → "Unbound",
button/stick/preset labels verbatim (#6). T7 stick
axes: STRAFE vs TURN split, zero stick, invalid mode
rejected; predicate 96..110 incl. C/Z/MODE, excl. D-pad
(19), 0, 111. T8 serialize: v=2 header, leftStickMode
line, defaults length 1279, small buffer + NULL rejected.

## 6. Traps — do NOT copy

- The old 11-entry default map is DEAD: D-pad move and
  LT/RT zoom are bound in SL_STANDARD now; Sit/Stand is
  unbound. Any check still asserting the old table is
  stale (the `world_hud` harness + §3 table + stub were
  corrected this cycle).
- Never hard-code Android KeyEvent codes as Linux input
  values: the ABI numbering is shared/logical; the
  device layer translates (§4). Never invent a second
  numbering.
- The catalog's SL hints are SL_STANDARD defaults, not
  the current binding — do not relabel the D-pad "Orbit"
  when the flycam preset is active; the hint stays.
- D-pad codes are not in the 96..110 predicate: a
  dispatch check that only tests the code range will
  misclassify D-pad presses as keyboard. The source flag
  is part of the gamepad test.
- A single rebind/unbind makes the config "Custom" —
  never report a preset name after any edit, and never
  fudge a near-match into a preset.
- No hex colours in the diagram; no raw Material
  controls in the trunk test (the Qt side uses themed
  controls); the rebind dialog's gamepad capture has no
  Esc/Back cancel — Cancel button only.
- `withGamepadButtonMapped` clears the previous owner
  SILENTLY (no conflict dialog on the diagram path —
  the conflict dialog belongs to the slot-capture path
  in ControlsSettingsScreen, not the diagram dialog).

## 7. Live legs (wait on the base .so + Qt 6 + a real controller)

- L-GP-1: defaults table live — apply SL_STANDARD on a
  real pad, press A/B/X/Y/R1/L2/R2/R3/D-pad and confirm
  the world actions fire.
- L-GP-2: rebind live — rebind Y→Jump in the dialog,
  confirm Toggle Fly loses Y and the preset reads
  "Custom"; unbind Y, confirm Jump is 0.
- L-GP-3: flycam round-trip live — apply SL_CAMERA_ORBIT,
  restart the viewer, confirm SL_TURN + D-pad orbits +
  L1 Sit/Stand survive the v=2 file round-trip.
- L-GP-4: live highlights — with the mapper open, press
  buttons and confirm hotspots light without moving the
  avatar; close the mapper, confirm the live state
  clears.
- L-GP-5: Qt 6 diagram proof on a machine with Qt 6
  (panel renders, hotspots ≥ 48 dp, Tab/Enter/Esc work,
  theme palette only).
- L-GP-6: MoreScreens summary live — preset name +
  Jump/Fly pad labels track the config.

## 8. Base follow-ups (not this cycle)

- BF-GP-1: base C ABI export of the gamepad section
  (presets, catalog, labels, rebind, v=2 parse) so the
  stub stops being the implementation.
- BF-GP-2: the base `InputConfig` → `LpWorldInputConfig`
  mapping must carry `leftStickMode` (v=2) — a base that
  still serializes v=1 silently drops the flycam mode.
- BF-GP-3: live `gamepadLive` feed from the base session
  (pressed set + sticks + triggers) for the Qt mapper.

## 9. Deliberately NOT declared

No Qt widget / QPainter diagram symbol, no evdev/SDL
device symbol (U-55 owns the device path), no
rumble/haptic symbol (U-55 shell-local; the trunk's
haptic ticks are Android-only), no Filament/renderer
symbol, no live GameControl wire symbol (U-55 owns
GameControlData High 33), no `keyCodeToString`-style
fallback beyond `lp_world_key_label`, no diagram Canvas
geometry (zones + 48 dp floor + keyboard-first are
pinned in §3; pixel layout is shell-side), no
`lp_gamepad_preset_*` symbol for a third preset (only
the two the trunk ships).
