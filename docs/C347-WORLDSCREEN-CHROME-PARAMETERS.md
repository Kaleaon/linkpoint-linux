# C347 — WorldScreen chrome, W5–W9 (mirror cycle 347, Dec 9, 2026)

Mirror target: the chrome half (W5–W9) of the WorldScreen rework in
Android `a60b1d1c` ("feat(viewer): add new UI layout packs and movement
preferences", v2.0.0.106, remote Android main `d7557524`). W1–W4
(dispatch half) landed on Linux in cycle 346 (remote `b12120f4`).

Source pins (fetched fresh this cycle via the GitHub API, SHA-verified):
`WorldScreen.kt` blob `005e11213901af53a959f0ea54829bea25f1cc4b`
(112,775 B, 2,179 lines, at `d7557524` — git blob sha recomputed
locally and matched). The Android parity spec for the chrome half
(`mirror-worldscreen-chrome-parity-spec.md`) does NOT exist — this
contract pins the blob text directly, as cycle 346 did for W1–W4.
Supporting: the cycle-346 scope survey (session 905) and the dispatch
parity spec (`mirror-worldscreen-dispatch-parity-spec.md`, §10.5
stale-stick edge).

## W5 — Compact Essentials Cockpit (WorldScreen.kt:1122–1229)

Top row, horizontal scroll, 6 dp spacing, all chips min height 48 dp:

| Chip | Label | Mounts / does | Shown when |
|---|---|---|---|
| Voice | `VoiceCockpitPill` | opens VOICE_MIXER | always |
| Quick | "Quick" | cycle-344 QuickPrefsDrawer | always |
| AO | "AO · \<slot shortLabel\>" if enabled, "AO" if not | cycle-339 WorldAoDrawer | always |
| Tools | "Tools" | TOOLS_MENU drawer | always |
| Recenter XR | "Recenter XR" | `xrManager.recenter()` | stereo enabled |
| Exit Stereo | "Exit Stereo" | `setStereoPreviewEnabled(false)` | stereo enabled |
| Stand | "Stand" | `session.standUp()` (reuses `lp_game_control_stand_up`) | seated |
| Beacon | "Beacon" | `setActiveBeacon(null)` | active beacon |

The Tools chip's active state is the `secondaryToolActive` rule: the
open tool is one of TOOLS_MENU / PHOTOTOOLS / AREA_SEARCH / GESTURES /
RLVA_AUDIT / DIAGNOSTICS, OR quick-touch is on, OR RLVa is enabled with
restrictions present, OR the render filter has active overrides.
The Zen toggle stands alone TopEnd (`world_zen_toggle`, 8 dp padding,
`onToggleZen()`).

Tools drawer ("World Tools", `ThemedToolPanel`, FlowRow 8 dp, TopStart,
top 112 dp, max 380 dp, testTag `world_tools_drawer`):

| Item | Label | Gate |
|---|---|---|
| Photo | "Photo" | always |
| Gestures | "Gestures" | always |
| Search | "Search" | always |
| Camera | "Camera: \<mode label\>" | always |
| Quick-Touch | "Quick-Touch" / "Sheet Tap" when off | always |
| RLVa | "RLVa" / "RLVa (N)" | RLVa enabled |
| Inspect 3D | "Inspect 3D" | developerMode AND NOT diagnostic pick mode |

## W6 — Movement pad (WorldScreen.kt:1287–1378)

BottomStart Box, padding 12 dp on start/end/top (was 16 dp before the
rework). JOYSTICK style mounts `VirtualTouchJoystick` (136 dp, cycle
338 `lp_joystick_resolve`); otherwise the DPad column (testTag
`world_dpad`). The corner toggle (`world_movement_style_toggle`,
18 dp Gamepad/ControlCamera icons) swaps styles AND resets the
joystick state to NEUTRAL — via `host.setMovementControlStyle(next)`.

**§10.5 fix (D-C347-3, contract rule):** the QuickPrefs style-change
path on Android does NOT reset the joystick state, so a stale stick
keeps driving `touchFwd` / `touchTurn` (which take priority over the
DPad) until the next joystick touch event. On Linux EVERY style-change
path resets: `lp_world_chrome_set_movement_style` resets as part of
the call, and the shell calls
`lp_world_chrome_joystick_reset_for_style_change` before any style
change it initiates itself.

The pad is hidden while the IME is visible, and dims to 0.45 alpha
while hardware input is active with keyboard or gamepad enabled.

## W7 — Bottom-end cluster (WorldScreen.kt:1381–1705)

Cam/Hover collapse behind a "Cam" toggle
(`world_cam_controls_toggle`, `AnimatedVisibility` expand; closing Cam
hides the hover popover). Zoom ± / hover chip live inside the expanded
area; Fly chip + Up/Down only while flying (turning Fly off cancels
the up step); HUD scale only when a HUD is worn.

- Zoom: `cameraRig.zoom(±1.4 m)` — +1.4 = zoom OUT, −1.4 = zoom IN
  (D-C347-6: positive moves the camera back).
- Hover chip: "\<Hover\> %+.2fm" when |hover| > 0.004 m, plain "\<Hover\>"
  otherwise. NOTE the chip format has NO space (`%+.2fm`), while the
  hover popover title reuses `lp_quickprefs_hover_format` "%+.2f m"
  (WITH space) — two formats, deliberately not merged (D-C347-5).
- Hover popover: 240–300 dp wide, steps ±0.01 m per tap, Reset sets 0
  (via the reused `lp_quickprefs_set_hover_height`).
- HUD scale: `adjustHudScale(±0.15)` + reset layout, only when a HUD
  is worn. The 0.15 step is `LP_WORLD_HUD_SCALE_STEP`, already pinned
  in the world-HUD section — reused, not redefined.

## W8 — Drawer mounts (WorldScreen.kt:1797–1968)

| Drawer | Alignment | Top | Max width |
|---|---|---|---|
| QUICK_PREFS → QuickPrefsDrawer | TopStart | 112 dp | 420 dp |
| AO → WorldAoDrawer | TopStart | 112 dp | 420 dp |
| TOOLS_MENU → ThemedToolPanel | TopStart | 112 dp | 380 dp |

The mounts specify against the cycle-344 (QuickPrefs) and cycle-339
(AO) contracts already landed on Linux — those contracts are NOT
re-landed here (D-C347-1). The other drawers (VOICE_MIXER, RLVA_AUDIT,
GESTURES at TopStart 112/400; AREA_SEARCH, PHOTOTOOLS, BUILD_STUDIO,
DIAGNOSTICS at TopEnd 60/400–440) keep their existing mounts and are
NOT re-specified here.

## W9 — Chat-bar focus (WorldScreen.kt:2082)

`WorldChatBar` gains `onMessageSent`: on send it calls
`requestViewportFocus(clearComposeFocus = false)`. Only the
onMessageSent + focus-clear half belongs to this rework; the
WorldChatBar geometry (max width, padding) is the queued 4-new-packs
piece and is NOT pinned here. The focus rule pins (clear_compose = 0,
request_viewport = 1) — unlike touch-down / overlay-close, which pass
true (D-C347-7).

## Qt 6 consumption (Linux parameters)

- Cockpit row: a horizontally scrolling `QWidget` row at the top of
  the Filament viewport; the four essentials are `QToolButton`s (min
  height 48 dp equivalent at the shell's device-pixel-ratio mapping —
  dp values are Android layout, D-C347-4, no px factor is invented
  here); Stand / Beacon / XR chips appear and disappear with the
  state in `LpWorldChromeCockpitState`; Zen is a standalone
  top-right `QToolButton`.
- Tools drawer: a docked panel (`TopStart`, top 112 dp, max 380 dp)
  with a `FlowLayout` of chips; visibility per
  `lp_world_chrome_tools_item_visible`.
- Movement pad: bottom-start `QWidget`; JOYSTICK mounts the cycle-338
  joystick widget, otherwise the DPad column; the corner toggle calls
  `lp_world_chrome_set_movement_style` (which resets the stick) and
  the shell additionally resets its local stick state via
  `lp_world_chrome_joystick_reset_for_style_change`.
- Cam/Hover: an expandable bottom-end cluster; the Cam toggle calls
  `lp_world_chrome_cam_toggle_next`; zoom / hover / HUD-scale buttons
  call the counted verbs; the hover popover reuses the cycle-344
  hover set verb.
- Drawers: QuickPrefs / AO / Tools mount at the W8 geometry; content
  comes from the cycle-344 / cycle-339 contracts.
- Chat bar: on send, the shell calls `lp_world_chrome_message_sent`
  (which clears focus and requests viewport focus with
  clear_compose = 0).
- Keyboard-first: Tab/Enter/Esc navigate the cockpit row, the pad,
  and the drawers; Esc closes an open drawer (and the hover popover)
  before anything else. XDG config: no new pref keys in this cycle —
  the movement style key (`movement_control_style`) and the hover
  keys (`avatar_hover_z_<uuid>`) already exist from cycles 338/344.

## Test vectors (V1–V16)

- **V1 — AO label.** Enabled + slot "Sitting" → "AO · Sitting".
  Disabled → "AO". Enabled + empty slot → "AO".
- **V2 — Tools chip active.** Open tool TOOLS_MENU / PHOTOTOOLS /
  AREA_SEARCH / GESTURES / RLVA_AUDIT / DIAGNOSTICS → active.
  QUICK_PREFS / AO / VOICE_MIXER / NONE with everything off → not
  active. Quick-touch on, RLVa restrictions present, or filter
  overrides → active even with NONE open.
- **V3 — Tools items.** Photo / Gestures / Search / Camera /
  Quick-Touch always visible. RLVa visible only when enabled.
  Inspect 3D visible only when developerMode AND NOT pick mode.
- **V4 — Drawer mounts.** QUICK_PREFS → TopStart / 112 / 420. AO →
  TopStart / 112 / 420. TOOLS_MENU → TopStart / 112 / 380. Unknown
  kind → `LP_INVALID_ARGUMENT`.
- **V5 — Pad gate.** IME visible → pad hidden. IME hidden → pad
  shown. Hardware active + keyboard (or gamepad) → 0.45 alpha;
  otherwise 1.0.
- **V6 — Style toggle.** DPAD → JOYSTICK, JOYSTICK → DPAD, unknown
  → DPAD (fail-closed).
- **V7 — NEUTRAL reset (§10.5).** A live stick state (fwd 1, strafe
  −1, turn 0.6, detent 1, active 1, norms ±) resets to all-zero with
  active 0 — on every style-change path, not just the corner toggle.
- **V8 — Cam toggle.** Closing Cam (expanded + popover) → collapsed
  AND popover hidden, hover height / fly / HUD flags unchanged.
  Opening Cam → expanded, popover stays as it was.
- **V9 — Hover chip label.** "Hover" at 0.0 and at exactly 0.004.
  "Hover +0.02m" at +0.02, "Hover -0.05m" at −0.05 (no space).
- **V10 — Hover step.** 0.10 + 1 → 0.11; −1 → 0.09; 0 or 2 → 0.10
  unchanged.
- **V11 — Zoom step.** +1 → +1.4 m (out); −1 → −1.4 m (in); 0 / 2
  → 0.0.
- **V12 — Cam chip selected.** Expanded → selected. Collapsed +
  |hover| > 0.004 → selected. Collapsed + 0.004 exactly → not.
- **V13 — Popover gate.** Visible only when Cam expanded AND popover
  open.
- **V14 — Fly / HUD gates.** Up/Down only while flying. HUD scale
  only when a HUD is worn.
- **V15 — Chat after send.** (clear_compose = 0, request_viewport
  = 1). NULL outs → `LP_INVALID_ARGUMENT`.
- **V16 — Counted verbs.** `lp_world_chrome_set_movement_style`,
  `clear_beacon`, `recenter_xr`, `exit_stereo`, `toggle_zen`,
  `camera_zoom`, `adjust_hud_scale`, `reset_hud_layout`,
  `message_sent` all fail honestly as `LP_NOT_LINKED` vs the stub;
  bad directions / unknown style → `LP_INVALID_ARGUMENT`.

## Traps (not copied)

- Do NOT re-land the QuickPrefs/AO contracts — W8 mounts specify
  against the cycle-344/339 contracts already landed on Linux.
- Do NOT land the 4-new-packs NavChrome geometry (ThemedToolChrome /
  WorldChatBar geometry / AdaptiveSplitCockpit) — only onMessageSent
  + focus-clear belongs to W9 here.
- The QuickPrefs style-change path does NOT reset the joystick on
  Android — the Linux contract makes the reset mandatory on every
  path (§10.5 fix).
- The hover chip label and the popover title use DIFFERENT formats
  ("%+.2fm" vs "%+.2f m") — do not merge them.
- Zoom sign: +1.4 m is OUT, −1.4 m is IN — the opposite of the
  intuitive "plus = closer".
- The chat-bar onMessageSent does NOT clear Compose focus
  (clear_compose = 0) — unlike touch-down / overlay-close.
- The Zen toggle here is the WorldScreen 3D-view toggle, NOT the
  layout-pack zen (`lp_layout_set_zen`).
- Stand reuses `lp_game_control_stand_up`; hover set reuses
  `lp_quickprefs_set_hover_height` — no new symbols for either.

## Forward/back answer

This contract does NOT change forward/back movement behaviour on
Linux — there is no Linux forward/back path to change (cycle 346).
W5–W9 touch no dispatch symbol: fwd and turn stay SEPARATE
parameters in `lp_movement_dispatch`, and the W6 style toggle's
NEUTRAL reset exists so a stale joystick state cannot keep driving
fwd/turn after the style flips.

## Pending (honest, not faked)

Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet —
NONE of the W5–W9 verbs exist in linkpoint-base; the export must add
the cycle-346 follow-ups B346-1–B346-4 plus this section's counted
verbs); live chrome legs (cockpit chips → drawers, pad style flip
with a live stick, Cam/Hover collapse, drawer mounts at the W8
geometry, chat send → viewport focus) wait on the .so + the future
world viewport. The 4-new-packs NavChrome geometry remains queued as
its own piece.
