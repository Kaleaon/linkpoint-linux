# World HUD accessibility + input focus — Linux parameters

Mirror cycle 78 (Dec 2, 2026). SPDX-License-Identifier: MIT.

## 1. Source

World HUD accessibility + input focus, landed on Linkpoint-Android
remote main as Merge PR #17 `8c719052f149677711630e220100df564eb7bd59`
(2026-12-02T22:05:34Z), branch commit
`06b3d3e9032bb99af829a000a48a6d91159e1581`. **Seven files, not four**
— the merge also touches `WorldRenderer.kt` (+279/−10),
`WorldSurfaceView.kt` (NEW, +378), and `WorldInputTest.kt` (+118).
Merge-blob SHAs: WorldInput `1d19549a`, ControlsSettingsScreen
`94ebc2f4`, WorldScreen `e1eb176c`, HudRenderer `447d8905`,
WorldRenderer `a1ccf7cd`, WorldSurfaceView `b5bdfc4d`, WorldInputTest
`60db5de9`. All read at the merge, never at remote head `2a87598e`
(PR #10's merge left duplicate `names`/`requestedNames` in
`ViewerSession.kt` and the trunk core does not compile at head).

Full parity spec, vectors, and traps:
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/mirror78-android-spec.md`
(spec S1–S18, vectors V1–V18, traps T1–T13). This doc is the Linux
translation of that spec. The C ABI contract is
`include/linkpoint_base.h` § "World HUD accessibility + input focus";
the harness is `tools/world_hud_harness.cpp`.

## 2. Linux parameters

- **Window:** resizable desktop window, mouse + keyboard input,
  multi-window (the world view is one window among others, with a
  menu bar). Focus is explicit: the viewport gains keyboard focus
  when tapped / when window focus returns to it; it loses focus
  to any Qt widget that takes focus (HUD chip, drawer, text field).
- **Keyboard-first:** Tab / Shift+Tab is the focus-traversal
  mechanism (Qt focus chain). World keys are consumed ONLY while
  the viewport holds focus (S12/S13); Shift+Tab always escapes.
- **Config:** per-account `# linkpoint-input-config v1` text file
  under `~/.config/linkpoint/` (the `v=1` serialisation in the
  contract), alongside the other per-account v1 files.
- **AT-SPI / Qt accessibility (trap T12):** the Android
  `ExploreByTouchHelper` / `AccessibilityNodeProviderCompat` has
  no direct equivalent. The Qt shell exposes the world view as a
  `QAccessibleInterface` whose `childCount`/`child` are the HUD +
  scene virtual nodes, with the same label / role / bounds contract
  as the Android nodes (S1–S5): the viewport's accessible name is
  `"3D World Viewport"` (`LP_WORLD_VIEWPORT_NAME`); HUD nodes carry
  role `"HUD button"`; scene nodes carry `"Resident"`,
  `"Interactive object"`, or `"Object"`. AT-SPI (via Qt's
  accessibility bridge) then presents them to Orca / screen readers
  exactly as TalkBack presents the Android nodes. Specified, not
  built — Qt 6 is absent on this VM.
- **One minimum target (trap T1):** 48 dp for every virtual node
  and every on-screen control. The trunk's 36 raw px (HUD nodes) /
  48 raw px (scene nodes) / 48 dp (Compose controls) split is NOT
  copied: on a 3× density screen 36 px is ~12 dp. The shell converts
  48 dp to px at its device pixel ratio and passes the px value to
  `lp_world_hud_expand_bounds`.
- **No Filament / Qt implementation in this cycle:** the header is
  a documented target contract the base-side export must satisfy;
  the harness runs against the labelled stub.

## 3. Default key bindings (Standard SL desktop viewer)

24 actions in 4 categories (Movement 10, Camera 8, Interaction 3,
Interface 3); 14 hold, 10 one-shot. Full table in the contract
(`lp_world_input_config_defaults`); the load-bearing rows:

| Action | Primary | Secondary | Gamepad |
|---|---|---|---|
| Move Forward | W | Up | D-Pad Up |
| Move Backward | S | Down | D-Pad Down |
| Turn Left / Right | A / D | Left / Right | D-Pad Left / Right |
| Strafe Left / Right | Shift+A / Shift+D | Shift+Left / Shift+Right | — |
| Jump / Fly Up | E | PgUp | A |
| Crouch / Fly Down | C | PgDn | B |
| Toggle Fly | F | Home | Y |
| Toggle Always Run | Ctrl+R | — | L3 |
| Toggle Mouselook | M | — | R1 |
| Reset Camera | Esc | — | R3 |
| Zoom In / Out | Ctrl+= / Ctrl+− | — | RT / LT |
| Orbit Up/Down/Left/Right | Alt+Up/Down/Left/Right | — | — |
| Touch / Interact Target | Space | — | X |
| Sit / Stand | Ctrl+Shift+S | — | — |
| Toggle Voice Mic | Alt+V | — | L1 |
| Focus Local Chat | Enter | — | — |
| Hide / Show HUD | Ctrl+Alt+H | — | Select |
| Open Quick Menu | Ctrl+F | — | Start |

Key codes in the contract are Qt::Key values (`LP_WORLD_KEY_*`);
gamepad codes reuse the trunk's Android `KEYCODE_BUTTON_*`
numbering verbatim (`LP_WORLD_PAD_*`) so the default table
transcribes exactly — the Linux evdev/SDL layer (U-55 owns that
mapping) maps physical buttons onto those codes. Chord matching
is exact-modifier-first: Shift+A resolves to STRAFE_LEFT before
bare A resolves to TURN_LEFT. **Quick-menu default is Ctrl+F
(S15)** — bare Tab is reserved for focus traversal; the PR moved
it off Tab for exactly that reason.

Scalars: stick deadzone 0.15 (clamp 0.02–0.5), look sensitivity
1.0 (0.2–3.0), turn speed 2.1 rad/s (0.5–5.0), invert X/Y off,
keyboard + gamepad enabled. Analog sticks: radial deadzone +
quadratic smoothing (`lp_world_input_shape_axis`); axes clamp
fwd/strafe/up/turn/zoom to [−1, 1], look yaw/pitch to [−3, 3];
`hardwareActive` while input arrived <10 s ago or any gamepad
is connected.

CORRECTION (mirror cycle 123, Dec 3, 2026): the gamepad
column above is the SL_STANDARD preset as of trunk
`738b1860`, which replaced the old 11-entry default map
with the 16-entry preset — D-pad move and LT/RT zoom are
bound now, Sit/Stand lost DPAD-Down (unbound in
SL_STANDARD; L1 only in SL_CAMERA_ORBIT). The previous
table (Move/Turn/Zoom unbound, Sit/Stand DPAD-Down) is
struck. Serialization is v=2 with a `leftStickMode` line
(see `docs/GAMEPAD-VISUALIZER-PARAMETERS.md` §2.6);
defaults serialize to 1279 bytes.

## 4. Focus gates (S12/S13) — the state machine

Four gates, checked in order in `handleKeyEvent`:

1. Rebind capture (see §5) takes priority over everything.
2. `!worldActive || textInputFocused || overlayOpen` → key not
   consumed; falls through to Qt/the system.
3. `!isGamepad && !viewportFocused` → not consumed. **Gamepad
   keys bypass only the viewport-focus gate** (trap T8).
4. Disabled device class (`!keyboardEnabled` / `!gamepadEnabled`)
   → not consumed.

Losing any gate **clears held movement immediately** (no stuck-W
key): `worldActive` false (pause/dispose), `textInputFocused` true
(a text field took focus), `viewportFocused` false (a HUD chip,
drawer, or app control took focus), `overlayOpen` true (pick
sheet, tool drawer, HUD menu, dialog, capture in progress).
`overlayOpen` is the OR of: pick selected, tool drawer open, HUD
menu open, 360° capture running, teleport prompt / active
teleport / active error present.

Focus entry: tap the 3D surface (clears Qt focus, re-asserts
viewport focus), window focus returning to nothing/the surface,
or resume. Focus exit: focus a Qt control, open an overlay, or
lose window focus to another view. Consequence of leaving: held
keys release at once; Tab/Enter/Space/arrow keys reach the
focused Qt control instead (V13).

**Guaranteed focus exit (S13):** Shift+Tab always passes through,
even when bare Tab is bound to an action and even while the
viewport holds focus. **Trap T7 note:** the trunk defaults
`viewportFocused` to true, so world keys are live before the
first focus event. The Linux shell instead initialises
viewport focus to *unfocused until the viewport affirmatively
gains focus* — a deliberate divergence, so the first composition
cannot eat a stray keypress.

**What stays global:** Shift+Tab; Back (closes HUD menu → pick
sheet → tool drawer, in that order — it is not a world action);
all navigation keys while Qt holds focus or an overlay is open.

## 5. Rebind capture (S14)

While capture is armed (settings rebind dialog open), in order:
modifier-only keys (Shift/Ctrl/Alt/Meta) are never captured;
**Esc/Back (keyboard only)** cancels without overwriting the
binding; **Tab** always passes through so focus can move between
the dialog's buttons; **Enter/Space/Numpad-Enter/DPAD-Center
while a dialog button holds focus** activates that button instead
of capturing; otherwise key-down (repeat 0) captures the chord
(keyboard) or button code (gamepad). Key-up returns true.
**Gamepad capture has no Esc/Back cancel (trap T9)** — only the
dialog's Cancel button; the Qt dialog must keep that button
visible and reachable for controller-only users.

**Bind-Esc / Bind-Tab (S15):** Esc is the in-world camera reset
by default and must remain rebindable — the dialog offers an
explicit "Bind Esc" affordance (deliberate binding, not capture).
**Trap T13 divergence:** plain Tab (and Shift+Tab) can NEVER be
bound to a world action on Linux — `lp_world_input_with_key_binding`
refuses it with `LP_ILLEGAL_STATE`. The trunk offers a "Bind Tab"
button; Linux does not, because a bound Tab is a focus trap whose
only escape is Shift+Tab. Ctrl+Tab / Alt+Tab may be bound (they
are not traversal).

Conflict handling: rebinding to a chord/button already owned by
another action offers Overwrite / Cancel only (the trunk removed
Swap in this PR).

## 6. Accessible nodes (S1–S5, S7)

**Viewport identity (S1/V1):** the 3D view is a focusable
accessibility container named "3D World Viewport", never hidden
from assistive tech while interactive, exposing its interactive
children as virtual nodes.

**Two node kinds, disjoint IDs (S2/V6):** HUD-prim nodes and
world-object nodes live in separate ID namespaces — high-bit tag
plus the full 32-bit local id (`lp_world_hud_virtual_id` /
`lp_world_scene_virtual_id`). The trunk masks to 28 bits (trap
T2 — two objects sharing low 28 bits would collide); the Linux
contract uses the full id, so no two distinct local ids ever
collide within one namespace.

**HUD node labels (S3/V2/V3):** `name[: hoverText]` (hover text =
first non-empty line of `SimObject.text`, ≤64 chars) + suffix
`" (<HUD name>, Link N)"` when the linkset has >1 prim,
`" (Link 1)"` for a single unnamed prim, `" (HUD)"` otherwise.
Role `"HUD button"`; every node focusable, clickable, offering
accessibility-focus + click. Root label = known name of the root
object, else `"HUD <AttachmentPoint name>"`, else `"HUD"`.

**World node labels (S4/V5):** `"<name>, Resident, <d> meters"`
for avatars (fallback `"Resident #<localId>"`); `"<name>[: hoverText],
Interactive object|Object, <d> meters"` for objects (hover ≤48
chars; fallback `"Object #<id>, Object, <d> meters"`). Only root
objects + avatars (never self, never attachments); ≤20 nodes,
≤64 m, re-selected ≤1 Hz; unnamed unscripted prims are fallback
fill only. Roles match the labels.

**Bounds (S5):** projected object bounds (avatar half-extents
0.32 × 0.38 × height/2, height clamped 0.6–4.0 m; HUD prims from
the 8 rotated bounding-box corners through `HudLayout.fitMatrix`),
enlarged to the 48 dp minimum target, off-screen nodes omitted.
Overlapping hits resolve HUD-first, then hit priority, then the
smaller rect. HUD nodes sort by (top/24, left, −priority);
hit priority is `front_view_z` for the root prim (link 1) and
`front_view_z + 10` for any non-root prim, so child prims
outrank the root within a row and in hit resolution ([c79] —
the cycle-78 text had this backwards, "root prim first"). World nodes project through the live camera pose;
nodes behind the near plane (0.1) or with centre outside ±1.15 NDC
are dropped.

**Freshness (S7):** node bounds cache ≤750 ms; HUD select / scale /
reset invalidates (`lp_world_hud_invalidate_nodes`); scene targets
re-select ≤1 Hz. **Trap T11:** HUD drag-pan mutates offsets without
invalidating on Android — the Linux shell invalidates on ANY HUD
transform change, including drag-pan. Stale bounds older than the
cache window are a defect.

## 7. Activation (S6/V8) — never silently no-ops

- HUD activation: ray-pick at the node centre (face/UV/ST); if
  geometry is still streaming or the centre is hollow, fall back
  to face 0, UV (0.5, 0.5), ST from face 0's texture, and still
  send `touchObject`. A TalkBack click on a HUD prim always
  produces a touch.
- World activation: ray-pick at the node centre; if the pick misses
  or hits a different object, synthesise a `PickHit` at the object's
  world position (face 0, UV 0.5, 0.5) and open the action sheet
  anyway.
- TalkBack double-tap on the bare viewport taps the viewport
  centre and routes through `onSurfaceTap` (world pick at centre).
- **Trap T5:** Android's `performClick()` always returns true, even
  when the tap hits nothing. Do NOT copy that as "tap succeeded" —
  the tap-handled signal is `lp_world_hud_on_tap`'s `*handled`.

## 8. Single-pointer HUD/world controls (S8–S11)

**Completeness (S8):** every world/HUD function reachable by pinch
or drag has a single-pointer equivalent — zoom ± buttons, HUD scale
± buttons, HUD reset, D-pad step + hold, fly up/down. No function
may require two simultaneous pointers. (Two-finger pinch remains
as an *optional* alternative, never a requirement.)

**Disambiguation is by state, not region (S9):** when a HUD is
displayed, surface gestures address the HUD (tap = HUD touch,
drag = HUD pan, pinch = HUD scale); otherwise they address the
world (tap = pick, drag = orbit, pinch = camera distance). A
second pointer only feeds the pinch ratio; it never starts a
second action. A one-finger drag already in progress keeps its
orbit/pan meaning; the pinch takes over scale/zoom only while
≥2 pointers are down. Pointer-up re-anchors to the remaining
pointer (no jump). **Trap T4:** this is all-or-nothing — while
any HUD is displayed, the world surface cannot be picked or
orbited at all. The Linux shell must keep a visible HUD-hide
affordance (HUD chip / "None" menu item) or users are trapped
behind their HUD.

**Tap rule (S10/V10):** pointer-up counts as a tap iff Manhattan
travel ≤24 px AND (duration <500 ms OR assistive touch exploration
active). **Trap T6:** with exploration on, only the duration limit
is waived — the 24 px slop test still applies, and a long-press
drag still orbits/pans.

**D-pad (S11/V11):** four ≥48 dp buttons (Forward / Back /
Turn Left / Turn Right). Tap = 350 ms step nudge (turn step
0.28 rad, forward/back ±1 step); hold = continuous (60 Hz orbit
loop + ~10 Hz `setMovement` dispatch). Opposing buttons cancel.
Hardware axes win over touch; the D-pad dims to alpha 0.45 while
hardware input is active (stays tappable). Zoom buttons: tap =
±1.4 m, hold = continuous zoom. Fly Up/Down (only while flying):
tap = 350 ms vertical step, hold = continuous. HUD scale ± buttons
step 0.15, clamp [0.4, 1.9]; reset restores scale 1 / offsets 0.

**Drag/orbit numbers:** one-finger drag orbits the camera
(yaw −dx·0.006, pitch +dy·0.004, pitch clamped [−0.2, 1.45]) or
pans the HUD (`offset −= delta/(height/2)`, clamped ±1.5 view
units). Pinch scales the HUD (clamped [0.4, 1.9]) or changes
camera distance (clamped [1.5, 80] m).

**KNOWN GAP — touch strafe is gone (trap T3):** the old virtual
pad offered strafe; the new D-pad offers turn instead, and
`strafe = hwStrafe` only. Touch-only users cannot strafe. This is
recorded as a gap: either a touch strafe control is designed later
or the gap stays documented — the D-pad must never be presented
as a full replacement.

## 9. Settings a11y + live region (S16/S17)

- Toggles (keyboard, gamepad, invert X/Y) are row-level switches
  with spoken On/Off state; the inner switch does not own the
  toggle. All rows/buttons ≥48 dp.
- Sliders (deadzone, look sensitivity, turn speed) expose name +
  value (e.g. "Stick Deadzone", "42%"); the visible label text is
  hidden from the screen reader.
- Binding rows expose "Action, Slot: binding" with a "Rebind …"
  action label (Primary Key / Alternate Key / Controller Button).
- Capture-status text (snapshot progress/completion) is announced
  via a polite live region. During 360° capture a static opaque
  scrim covers the 6 rapid camera flips (WCAG 2.3.1), with a 32 ms
  settle delay before the first face.

## 10. HUD geometry (S18)

HUD scale clamped [0.4, 1.9], pan clamped ±1.5 view units, reset
restores scale 1 / offsets 0; changing the HUD selection resets
scale/pan. Ortho camera: x ∈ [−aspect, aspect], y ∈ [−1, 1],
near 0.1, far 10.0, translucent pass compositing over the world
pass without clearing it.

## 11. Traps — disposition

| Trap | Disposition on Linux |
|---|---|
| T1 36 px vs 48 px vs 48 dp | NOT copied: one 48 dp floor (§2) |
| T2 28-bit ID mask | NOT copied: full 32-bit local id (§6) |
| T3 touch strafe gone | Recorded gap (§8); no symbol |
| T4 HUD all-or-nothing | Visible HUD-hide affordance required (§8) |
| T5 `performClick()` always true | NOT copied: `*handled` is the signal (§7) |
| T6 exploration waiver one-sided | Slop test kept (§8) |
| T7 `viewportFocused` defaults true | Diverged: unfocused until affirmatively gained (§4) |
| T8 gamepad bypass is partial | Documented: only the viewport gate is skipped (§4) |
| T9 gamepad capture has no cancel key | Dialog Cancel button required (§5) |
| T10 `nudgeHudOffset()` dead code | NOT mirrored; drag + reset only |
| T11 node staleness bounded | Invalidate on any HUD transform change (§6) |
| T12 Android-only APIs | Qt `QAccessibleInterface` children (§2) |
| T13 bare Tab rebound is a focus trap | Plain Tab can never be bound (§5) |

## 12. Vectors (V1–V18) → harness sections

V1 host node ("3D World Viewport", focusable, children listed) —
contract constant `LP_WORLD_VIEWPORT_NAME`, Qt consumption §2.
V2/V3 HUD labels — harness W8. V4 off-screen / hidden HUD → no
nodes — contract (`lp_world_hud_virtual_nodes_count` returns 0),
live leg L4. V5 scene labels/cap/range — harness W14. V6 IDs
distinct — harness W13. V7 HUD-first overlap — contract
(hit priority + sort), harness W10. V8 activation fallbacks —
contract (`lp_world_hud_activate_virtual_prim`,
`lp_world_scene_activate_virtual_prim`), live leg L5. V9
drag/pinch routing — parameters §8, live leg L6. V10 tap rule —
harness W15. V11 D-pad step/hold/cancel — constants harness W11,
live leg L7. V12 zoom/HUD-scale steps — harness W11/W16, live
leg L7. V13 gates pass navigation keys through — contract §4,
live leg L2. V14 losing focus/overlay clears held axes — contract
§4, live leg L3. V15 capture exemptions — contract §5, harness
W6 (Tab refusal) + live leg L3. V16 Shift+Tab always passes —
contract §4 (no symbol; the dispatch gate), live leg L2. V17
keyboard/gamepad toggles gate dispatch — contract §4, live leg
L2. V18 slider name+value, invert flips look sign — parameters
§9, live leg L2 (invert is inside `recomputeAxes`, base-side).

## 13. Live legs (specified, not run)

- L1 AT-SPI/Orca pass: viewport name + HUD/scene nodes read in
  order, labels/roles/bounds correct, 48 dp floor at the shell's
  DPR — waits on Qt 6 + the base `.so` link.
- L2 key scope: V13/V16/V17 against a live session (gates,
  toggles, Shift+Tab escape) — waits on the `.so`.
- L3 focus loss / capture: V14/V15 (held axes clear on focus
  loss and overlay open; capture exemptions incl. Esc-cancel
  without overwriting) — waits on the `.so`.
- L4 HUD nodes live: V4 (off-screen prims dropped, hidden HUD →
  empty) + cache invalidation on select/scale/pan/reset — waits
  on the `.so` + Filament 3D view.
- L5 activation live: V8 (streaming-geometry fallback touch;
  missed world pick still opens the sheet) — waits on the `.so`.
- L6 pointer routing: V9/V10 (HUD pan vs orbit, pinch scale vs
  camera distance, second-pointer behaviour, tap vs drag) —
  waits on Qt 6 + the `.so`.
- L7 D-pad/zoom live: V11/V12 (350 ms pulses, 0.28 rad turn
  step, 1.4 m zoom step, HUD scale 0.15 steps + clamp) — waits
  on Qt 6 + the `.so`.

## 14. What is still pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM) — the D-pad, zoom/HUD-scale/fly
  controls, rebind dialog, live-region banner, and the
  `QAccessibleInterface` children are specified here, not built.
- Base `.so` link (no C ABI export yet — the header remains a
  documented target contract; the pure helpers run in the stub,
  the session verbs fail honestly, and the Tab refusal + tap rule
  + clamps are testable without a session).
- Touch strafe control (T3 gap) — design decision owed; until
  then touch-only users cannot strafe.
- Live legs L1–L7 wait on the `.so` (+ Qt 6, + a live session).
- Base-seed untouched (U-67 in flight there; read-only; no
  WORK-QUEUE claim — no base work for this target).
