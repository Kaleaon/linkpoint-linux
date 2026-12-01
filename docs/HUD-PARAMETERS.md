# HUD attachments — Linux parameters

HUD expansion cycle (Dec 1, 2026; Joe's directive: expand HUD
work on all setups, HUDs working the way Lumiya Viewer's do,
modernized per platform). Normative contract:
`HUD-CONTRACT.md` in the Linkpoint goal's `hidden_files/`
(Lumiya behaviour; where Lumiya and the desktop viewer
disagree, Lumiya wins — contract §8). C ABI contract:
`include/linkpoint_base.h`, "HUD attachments" section.
Harness: `tools/hud_harness.cpp`.

Base landing is OWED (contract §10): `core/scene/Hud.kt`
beside `Attachments.kt` is the natural home, not landed
while base-seed carries an in-flight U-67 claim. This shell
implements the §5/§6 math locally this round through the
header's pure helpers, pinned to the contract vectors, and
adopts the base implementation when it lands. There is NO
base .so yet: the HUD surface is contract-only until the
base C ABI export exists (the standing Linux blocker).

## 1. What the contract gives the shell (pinned)

- **Points 31–38** (joint `mScreen`, group 9), decoded from
  the ObjectUpdate State byte nibble-swapped
  (`lp_hud_decode_point`): 31 Center 2, 32 Top Right,
  33 Top, 34 Top Left, 35 Center, 36 Bottom Left, 37 Bottom,
  38 Bottom Right, with the §1 default positions via
  `lp_hud_point_default`. The point lives on the linkset
  root only. Shells consume the base 56-point table; this
  repo re-declares nothing beyond the 8 HUD defaults.
- **Own-avatar-only**: HUD joints exist only for the local
  agent. Other avatars' HUD attachments are never built,
  never rendered, never pickable. `lp_hud_worn_count` /
  `lp_hud_worn_at` list the own avatar's worn HUDs only.
- **HUD/world separation** at scene ingestion
  (`lp_hud_is_hud_point` on the decoded root point): HUD
  objects render only in the overlay pass, world
  attachments only in the world pass; an unselected worn
  HUD renders nowhere. HUD prims take no distance LOD
  downgrade and no occlusion culling against world
  geometry.
- **One displayed HUD** (`lp_hud_displayed_get` /
  `lp_hud_displayed_select` / `lp_hud_display_state_get` /
  `lp_hud_display_set_view`): '#'-prefixed names hidden
  from the selection list (`lp_hud_name_listed`); one
  candidate → auto-selected, several → a chooser, the HUD
  affordance shown only when at least one HUD is worn.
  Selecting resets pan offsets to 0 and scale to 1.0;
  zoom clamps to [0.4, 1.9] (`lp_hud_clamp_scale`).
  Detaching the displayed HUD clears the selection;
  detaching any HUD recomputes the displayed bounds.
- **§5 fit** (`lp_hud_fit` over the linkset's accumulated
  real prim bounds): `size = max(extentY, extentZ)`;
  `s = userScale / size` on **y/z only, x unscaled**;
  translate `(−minPos.x, −centreY + offsetX,
  −centreZ + offsetY)` after the scale — offsetX feeds
  local Y, offsetY feeds local Z (Lumiya's naming).
- **§4 placement** (`lp_hud_axis_map`, `lp_hud_aspect`):
  axis map (x, y, z) → (−y, z, −x); orthographic
  x ∈ [−aspect, aspect], y ∈ [−1, +1], depth ∈ [−1, +1].
  The attach point does NOT position the drawn HUD.
- **§6 touch** (`lp_hud_touch_convert`,
  `lp_hud_surface_info`, `lp_hud_touch_send`): per-face
  pick (FaceIndex, UV, ST) → ObjectGrab (Low 117) then
  ObjectDeGrab (Low 119) with one SurfaceInfo,
  Position = (0, hx, hy); **viewport WIDTH normalizes
  both axes** — deliberate, do not "fix" to height.
- **§7 toggle** (`lp_hud_show_get` / `lp_hud_show_set`):
  "Show HUD Attachments", default ON; OFF gates BOTH the
  overlay pass and HUD hit-testing.

## 2. Qt 6 consumption — overlay pass

- The world pass renders first (Filament world View/Scene).
  The HUD overlay pass runs **after** the world frame,
  composited over it, with **depth-clear-only semantics**:
  the modern equivalent of Lumiya's
  `glClear(GL_DEPTH_BUFFER_BIT)` — a separate Filament
  View/Scene with an orthographic camera
  (x ∈ [−aspect, aspect], y ∈ [−1, +1]), blended over the
  world view; colour is NEVER cleared by the HUD pass.
- Only the displayed HUD's linkset is submitted to the
  overlay scene, transformed by the §5 fit + the §4 axis
  map. Worn-but-undisplayed HUDs are submitted nowhere.
- When the toggle is OFF, the overlay pass does not run
  at all (no scene submission, no per-frame fit work).
- Portrait / narrow aspect: the visible x-range shrinks
  to ±aspect while y stays ±1. The shell must NOT rescale
  geometry to compensate (that would break §6 touch
  math); the user's pan is the remedy, and the shell
  clamps pan so some part of the HUD stays reachable.

## 3. HudSafeRect — render inset, never a geometry rescale

The design language's `HudSafeRect` insets (notch / rounded
corner / taskbar avoidance) apply at the shell layer as a
**render inset**: the overlay viewport is inset when
compositing, exactly like a letterbox. They never enter
`lp_hud_fit`, never change `size` / `s` / translate, and
never change the §6 conversion (which is defined on the
full viewport width). If a future design needs the touch
math to follow an inset viewport, that is a contract
change, not a shell improvisation.

## 4. Hit-testing and touch routing (Qt 6)

- Pointer events hit-test the HUD **before** any world
  interaction: a tap that hits a HUD prim is consumed —
  it must never also orbit the camera, drag, or fall
  through to the world behind it. When the toggle is
  OFF, no HUD hit-testing occurs and taps pass to the
  world untouched.
- Picking is per-face ray picking against the displayed
  HUD's linkset in HUD space; nearest hit wins; the hit
  fills `LpHudPick` (object local id, FaceIndex, UV, ST).
  A touch without face + ST is a contract violation.
- The shell then calls `lp_hud_touch_send` with the pick,
  the worn point, the viewport size, and the tap pixel;
  the core converts (§6) and sends ObjectGrab /
  ObjectDeGrab via the base builders. Drag, if a shell
  adds it, is ObjectGrabUpdate (Low 118) with the same
  SurfaceInfo — no drag is wired in this shell yet.
- After a successful touch the picked object is recorded
  in session state (this shell has no object inspector
  yet; Lumiya surfaces it in its UI — recorded here as
  the honest substitute, per contract §6).
- No hover tips on HUDs.

## 5. Persistence (XDG)

Shell-side, per the established XDG rule (settings live
under `~/.config/linkpoint/`, never beside the binary):

- The "Show HUD Attachments" toggle and the display state
  (displayed HUD root id is session-scoped — an object id
  does not survive relog; what persists is the VIEW state:
  offsets + scale are reset on select anyway, so the only
  durable items are the toggle and, optionally, the last
  displayed HUD's NAME for re-selection after relog when a
  worn HUD matches it).
- File: `~/.config/linkpoint/hud.ini` (QSettings IniFormat,
  group `hud`): `showAttachments` (bool, default true),
  `lastHudName` (string, optional). A corrupt / missing
  file fails safe to the defaults (toggle ON, no
  re-selection) — the same fail-safe posture as the macro
  settings file.
- The core owns the toggle's semantic default (ON); the
  shell file is the persistence of the user's choice, not
  a second default. Contract §7's owed core-side settings
  home supersedes this file when it lands.

## 6. Keyboard-first notes

This shell is keyboard-first where the platform allows:

- The HUD chooser is a list dialog reachable and operable
  by keyboard alone (arrow keys + Enter), not a
  pointer-only radial; it appears only when >1 HUD is
  worn and none is displayed.
- Pan is arrow keys (with Shift for larger steps) and
  zoom is +/− when the HUD overlay has focus; both route
  through `lp_hud_display_set_view` so the clamp and the
  local-unit offsets stay core-owned.
- The "Show HUD Attachments" toggle is a checkable menu
  item (World menu), with its state read back through
  `lp_hud_show_get` — the menu never caches its own copy.
- No HUD interaction requires a long-press or a gesture;
  a tap / click / Enter on a HUD prim is always script
  touch (contract §9: no HUD edit mode this round).

## 7. Live legs (waiting on the .so)

- **L1** — base C ABI export lands (`liblinkpoint-base.so`
  exports the 9 counted verbs); `hud_harness` re-run
  against the real .so stops returning LP_NOT_LINKED.
- **L2** — live login to the local OpenSim
  (http://127.0.0.1:9000/), wear a HUD, worn list separates
  HUD from world attachments; another avatar's HUD is
  never listed.
- **L3** — overlay pass draws the displayed HUD fitted and
  centred over the world frame (depth-clear-only), at
  portrait and landscape aspects; unselected HUDs draw
  nowhere; toggle OFF removes the pass entirely.
- **L4** — selection UX: chooser with '#'-hidden names,
  select resets offsets 0 / scale 1.0, pan/zoom clamp,
  detach clears.
- **L5** — scripted HUD touch end-to-end: tap a button on
  a scripted HUD in the local OpenSim, the script receives
  ObjectGrab with the §6 SurfaceInfo (hx/hy per the WIDTH
  rule); a tap beside the HUD orbits the camera instead.
- **L6** — persistence: toggle + view state survive a
  restart via `hud.ini`; corrupt file fails safe to ON.
- No live leg is claimed by this cycle (no .so, no Qt 6
  build, no Filament 3D view yet).

## 8. Lumiya divergences from the desktop viewer (preserved)

Per contract §8 — do not "fix" these toward the viewer:

- One displayed HUD, fitted and centred (Lumiya) vs the
  viewer's all-HUDs-at-natural-scale in one pass.
- Attach point does not place the HUD (Lumiya) vs viewer
  per-point placement; the point feeds §6 touch only.
- Fit range y ∈ [−1, +1] (Lumiya) vs viewer ortho
  y ∈ [−0.5, +0.5].
- Zoom is a single user scale factor (Lumiya), not the
  viewer's `HUDScaleFactor × mHUDTargetZoom` pair.
- Touch conversion normalizes BOTH axes by viewport WIDTH
  (Lumiya quirk, contract §6), not width/height per axis.

## 9. Not modelled (contract §9)

HUD particles, HUD hover text, media-on-HUD (MOAP)
interaction, HUD edit mode, RLVa HUD locks, HUD sounds at
the listener, HUD render-complexity accounting, and the
attach/detach flows themselves (base/U-30 territory) are
not part of this surface.
