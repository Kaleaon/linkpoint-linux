# C344 — QuickPrefsDrawer — Linux Parameters

Mirror cycle 344 (Dec 9, 2026). Android source:
`QuickPrefsDrawer.kt`, NEW in commit a60b1d1c ("feat(viewer): add
new UI layout packs and movement preferences", v2.0.0.106), blob
ace465e8c94a054bada1262de3102aaa1a1e738a (16,047 B / 396 lines),
fetched fresh via the GitHub API and SHA-verified this cycle
(`git hash-object` matches the recorded blob). Host verbs:
`ViewerHost.kt` blob a545103611e0f825089b4340a1482bfd01ddaf7e
(85,979 B — the cycle-342 fetch). Mount: `WorldScreen.kt` blob
005e11213901af53a959f0ea54829bea25f1cc4b (112,775 B — the
cycle-343 fetch). Camera rig: `core/scene/CameraRig.kt` blob
31f529d42f2216c4e47ae8b30db077cb69d5a7ec (8,646 B). Session verbs:
the Android TRUNK `core/ViewerSession.kt` blob
f43ea556c8de61372c75d2bcd7fb547f9c09f111 (287,671 B — NOT
base-seed; see BASE FOLLOW-UP). Render bounds:
`viewer/world/WorldRenderOptimization.kt` blob
4b2f03d21ea675273ce29983c30d0591addfbd35 (23,767 B).
`core/scene/AvatarComplexity.kt` blob
05bdf731c4611d7df037d141208caab36297a094 (4,040 B). Presence core:
`core/tools/PresenceAndAo.kt` blob
983ef37b09264cc763f6e77f8c6354d93495f57d (17,013 B; presence half
lines 1..96). Sky builder: `viewer/ui/PhototoolsDrawer.kt` blob
0532724db42932639f7997c71f56a2bca94b3f82 (23,331 B;
`buildPhototoolsSky` :441). Prefs keys: `Prefs.kt` blob
10a46f9e (31,367 B / 622 lines).

This is the seventh bounded piece of the rest of a60b1d1c (after
theme data c337, movement prefs / joystick c338, D261 AO c339,
ChatLogStore c340, SavedAccountProfiles c341,
InventoryShoppingToolsUi c342, PresenceAndLogsUi c343). It does
NOT redeclare the cycle-338 movement style / joystick axis enums
and get/set verbs, the cycle-343 `lp_presence_set_status` verb,
or the render-settings `lp_render_get/set_prefs` surface — it
consumes them. The movement chips (`quick_prefs_move_*`) were
cycle 338; the ChatLogStore UI was 340/343; presence was 343.

## What Android landed

One composable, `QuickPrefsDrawer(host, cameraRig, isFlying,
onToggleFly, onCameraChanged, onClose)`, a compact theme-adapted
in-world Quick-Prefs drawer (Firestorm Quick Preferences
inspiration) reachable from the World HUD cockpit bar without
leaving the 3D scene or burying daily-driver adjustments inside
Settings. Title "Quick-Prefs", subtitle "Movement · Camera ·
Lighting · Graphics", testTag `world_quick_prefs_drawer`.

Mount (`WorldScreen.kt`): the "Quick" chip (Tune icon, testTag
`world_quick_prefs_chip`, :1155) toggles
`ActiveWorldTool.QUICK_PREFS`; the drawer mounts at :1802,
TopStart, padding top 112 dp / start 10 dp / end 10 dp, widthIn
max 420 dp. The panel caps at 440 dp tall and scrolls vertically.
`onClose` sets the active tool to NONE. `onCameraChanged`
refreshes the HUD camera-mode label from
`renderer.cameraRig.mode.label`.

Sections, in order, with a divider between each pair:

1. **Presence** — one FilterChip per `PresenceStatus` entry
   (ONLINE / AWAY / BUSY), selected on `presenceCfg.status`,
   label `status.shortLabel` ("Online" / "Away" / "Busy"),
   testTag `quick_prefs_presence_<lowercase name>`, onClick ->
   `host.setPresenceStatus(status)`.
2. **Movement & Controls** — one FilterChip per
   `MovementControlStyle` entry, label `style.label` ("D-Pad" /
   "Touch Joystick"), testTag `quick_prefs_move_<lowercase name>`;
   the joystick-axis row (one chip per `JoystickHorizontalMode`
   entry, label `axis.label` — "Turn Left / Right" / "Strafe Left
   / Right", testTag `quick_prefs_stick_<lowercase name>`) shows
   ONLY when the style is JOYSTICK. "Always Run" switch
   (`quick_prefs_always_run`) -> `host.session.setAlwaysRun`.
   "Flight Mode" switch (`quick_prefs_fly`) toggles
   WorldScreen-local `fly`. Hover Height row: label "%+.2f m"
   (Locale.US), slider -0.50..+0.50 with snap |next| < 0.015 ->
   0 (`quick_prefs_hover_slider`), Reset button "Reset 0.00m"
   (`quick_prefs_hover_reset`, min height 48 dp) enabled iff
   |hoverHeight| > 0.004, calls `setLocalHoverHeight(0f,
   syncImmediately = true)`.
3. **Camera Presets** — "Reset" chip (`quick_prefs_cam_reset`,
   RestartAlt icon) -> `cameraRig.resetToDefault()` (no avatarYaw
   arg) + active preset "Rear" + `onCameraChanged()`. Five preset
   chips (`quick_prefs_cam_<rear|front|side|overhead|mouselook>`),
   see Pinned values.
4. **Sky & Lighting** — five preset chips
   (`quick_prefs_sky_<region|midday|portrait|sunset|midnight>`),
   see Pinned values.
5. **Graphics & Performance** — Draw Distance slider 64..256 m
   (`quick_prefs_draw_distance`, formatter "<round>m"), Max Avatar
   Complexity slider 20,000..350,000 step 5,000
   (`quick_prefs_max_complexity`, formatter "<k>k ARC"), Glow /
   Bloom switch (`quick_prefs_glow`), Battery Saver (30 FPS)
   switch (`quick_prefs_battery_saver`).

## Pinned values

- **Drawer geometry:** max width 420 dp, max height 440 dp;
  mount TopStart, padding top 112 dp / start 10 dp / end 10 dp.
- **Persistence verdict:** NOTHING in the drawer itself persists.
  Prefs-backed: movement style, joystick axis mode, glow, max
  complexity, draw distance, battery saver, per-avatar hover.
  Session-local: alwaysRun, fly, fixed environment. Remember-
  state: the active sky / camera preset chips reset to Region /
  Rear EVERY time the drawer opens — the chip selection is NOT
  the state of record; the rig / fixed environment is. A shell
  that restores the chip from the rig would be inventing
  behaviour — do not.
- **Always Run** (trunk `ViewerSession.kt` :241-242, :3932):
  `_alwaysRun` StateFlow(false); `setAlwaysRun` sends
  `Messages.setAlwaysRun` (SetAlwaysRun, Low 88) when CONNECTED.
  NOT persisted — every login starts with Always Run off.
  `runActive = (fast || alwaysRun) && (forward != 0 || strafe
  != 0)` (:5936).
- **Flight Mode:** WorldScreen-local `fly` (:545; TOGGLE_FLY
  action :646 flips it and cancels the up-step job when turning
  off; :825 feeds it into `session.setMovement(fly=fly)` every
  frame). No session verb of its own.
- **Hover** (`ViewerHost.kt` :1070, :374; `Prefs.kt` :553-558):
  clamp +/-0.50, |raw| < 0.004 -> 0; persist per-avatar under
  key `avatar_hover_z_<uuid>`; `session.setLocalHoverHeight`
  with `syncToGrid = syncImmediately`, else a 220 ms debounce
  job syncs to the grid. On CONNECTED the saved hover is
  restored and synced iff |saved| > 0.005; on DISCONNECTED the
  flow resets to 0. `ViewerSession.setLocalHoverHeight` (trunk
  :3435) writes `VisualParams.IDX_HOVER` when syncing.
- **Camera rig** (`CameraRig.kt`): defaults mode ORBIT, yaw 0,
  pitch 0.32, distance 7.5, fovDegrees 60, MIN_DISTANCE 1.2,
  MAX_DISTANCE 64. `resetToDefault()` with no avatarYaw arg:
  ORBIT, pitch 0.32, distance 7.5, yaw UNCHANGED.
  `toggleMouselook()`: entering MOUSELOOK clamps pitch to
  [-1.2, 1.2]; leaving it -> ORBIT, distance coerceAtLeast(4.5),
  pitch coerceIn(-0.45, 1.42). Yaw is never normalised —
  Front/Side accumulate PI on repeat taps.
- **Camera presets** (`applyQuickCameraPreset`, verbatim):
  Rear ORBIT pitch 0.28 distance 6.5 (yaw unchanged); Front
  ORBIT yaw += PI pitch 0.14 distance 3.8; Side ORBIT yaw +=
  PI/2 pitch 0.18 distance 4.6; Overhead ORBIT pitch 1.15
  distance 12.0 (yaw unchanged); Mouselook
  `toggleMouselook()` iff not already MOUSELOOK.
- **Sky presets** (`applyQuickSkyPreset`, verbatim — the eight
  override parameters; everything else comes from the base sky):
  Region -> `clearFixedEnvironment()`; Midday az 20 el 76 sun
  (0.95,0.96,1.0) amb (0.32,0.34,0.38) blueHorizon
  (0.45,0.56,0.78) blueDensity (0.22,0.48,0.84) haze 0.14 stars
  0.0; Portrait (CalWL-inspired) az 42 el 52 sun (0.92,0.91,0.90)
  amb (0.56,0.56,0.58) blueHorizon (0.62,0.72,0.86) blueDensity
  (0.28,0.46,0.72) haze 0.12 stars 0.0; Sunset az 265 el 6 sun
  (0.98,0.44,0.24) amb (0.22,0.16,0.22) blueHorizon
  (0.84,0.34,0.28) blueDensity (0.22,0.24,0.48) haze 0.46 stars
  120.0; Midnight az 180 el -28 sun (0.08,0.10,0.16) amb
  (0.08,0.10,0.16) blueHorizon (0.06,0.09,0.18) blueDensity
  (0.04,0.07,0.16) haze 0.20 stars 500.0. `buildPhototoolsSky`
  (`PhototoolsDrawer.kt` :441) builds from `Env.DEFAULT_SKY`;
  the moon quaternion is azimuth+180 / -elevation (derived, not
  a parameter). `setFixedEnvironment` (trunk :342) installs
  `RegionEnvironment.fixed` and sticks across region changes and
  teleports until `clearFixedEnvironment` (:351); sourceAssetId
  is null for quick presets. Never persisted.
- **Draw distance:** slider 64..256 m is the UI range only; the
  pref spans 32..512 m, default 128 m
  (`WorldRenderOptimization` MIN/MAX/DEFAULT). Prefs TRAP (code
  governs, the comment lies): the `drawDistanceMeters` comment
  says "(64..256 m, default 160 m)" but the code reads the
  128 default with coerceIn 32..512 — the header's
  `LP_RENDER_*` values (32..512 / 128, cycle-116 correction)
  are the correct ones.
- **Max complexity:** pref default 120,000, coerceIn
  20,000..350,000; slider step 5,000
  (`(it / 5_000f).roundToInt() * 5_000`); formatter
  `"<(it/1000).roundToInt()>k ARC"`. `roundToInt` is half UP
  toward +inf (D-C344-4): 22,500 -> 25,000; 2,500 -> "3k ARC".
- **Glow:** pref `glow_on`, default on (`GLOW_DEFAULT` /
  `LP_RENDER_GLOW_DEFAULT` 1).
- **Battery saver** (`WorldRenderOptimization.kt` :324-328):
  TARGET_FPS 30, FRAME_INTERVAL_NS 1e9/30, TOLERANCE 2,000,000
  ns, MIN_RES_SCALE 0.50, MAX_RES_SCALE 0.72 — already
  `LP_RENDER_BATTERY_SAVER_*`.
- **Pref keys** (byte-exact, `Prefs.kt`): `glow_on`,
  `max_avatar_complexity`, `avatar_hover_z_<uuid>`,
  `draw_distance_meters`, `battery_saver_enabled`,
  `movement_control_style`, `joystick_horizontal_mode`.
  Presence message keys (`presence_away_message` /
  `presence_busy_message`, take(500)) and
  `presence_busy_auto_decline_tp` belong to cycle 343 and are
  NOT touched here.

## C ABI contract (include/linkpoint_base.h, cycle-344 section)

`LpQuickPrefsDrawerState` — the drawer state model (open,
is_flying, always_run, presence_status, movement_style,
joystick_axis_mode, hover_height, draw_distance_meters,
max_avatar_complexity, glow_on, battery_saver_enabled,
active_sky_preset, active_cam_preset).
`LpQuickPrefsCameraRig` — mode (LpCameraMode) / yaw / pitch /
distance. `LpQuickPrefsSkyParams` — the eight sky overrides.

Pure helpers (computed FOR REAL by the stub):
`lp_quickprefs_defaults`, `lp_quickprefs_open` (resets active
presets to Region / Rear), `lp_quickprefs_close`,
`lp_quickprefs_is_open`, `lp_quickprefs_set_flying`,
`lp_quickprefs_movement_style_label`,
`lp_quickprefs_joystick_mode_label`,
`lp_quickprefs_show_axis_row` (JOYSTICK only),
`lp_quickprefs_hover_clamp` / `_snap` / `_reset_enabled` /
`_needs_sync` / `_key` / `_format`,
`lp_quickprefs_complexity_step` / `_label`,
`lp_quickprefs_draw_in_ui_range`,
`lp_quickprefs_camera_rig_defaults` / `_reset` /
`_preset_apply` / `_preset_label`,
`lp_quickprefs_sky_preset_is_fixed` / `_params` / `_label`.

Counted session verbs (LP_NOT_LINKED until the export lands):
`lp_quickprefs_get_state` (fills defaults, like
`lp_presence_get_config`), `lp_quickprefs_set_always_run`,
`lp_quickprefs_set_hover_height`,
`lp_quickprefs_apply_sky_preset` (Region -> clear),
`lp_quickprefs_clear_fixed_environment`.

Reuse (no symbol redeclared): movement style / axis enums +
from_key + get/set (cycle 338); `lp_presence_set_status` +
short labels (cycle 343); draw distance / battery saver / glow
/ max-complexity prefs, bounds and defaults
(`LP_RENDER_PREF_*`, `LP_RENDER_DRAW_DISTANCE_*`,
`LP_RENDER_BATTERY_SAVER_*`, `LP_RENDER_GLOW_DEFAULT`,
`LP_RENDER_MAX_ARC_DEFAULT`, `LpGraphicsQualitySnapshot`,
`lp_render_get/set_prefs`); `LpCameraMode` ORBIT / MOUSELOOK
values (D-C344-5: the header's values are Linux-side, never
trunk ordinals; the trunk CameraMode also has FOCUS / FREE_PAN
with no counterpart here, and no THIRD_PERSON / FLYCAM).

Decisions (named in the header): D-C344-1 (only three new pref
keys), D-C344-2 (drawer state shell-side, presets reset on
open), D-C344-3 ("%+.2f m" under the C locale), D-C344-4
(Kotlin roundToInt = floor(v + 0.5)), D-C344-5 (rig struct uses
LpCameraMode, ORBIT/MOUSELOOK only), D-C344-6 (sky presets are
override params only; Region = clear), D-C344-7 (fly is
drawer-local, no fly verb), D-C344-8 (always_run / fixed env
session-local; hover per-avatar), D-C344-9 (fixed buffers are
the ABI bound), D-C344-10 (no new wire protocol; SetAlwaysRun
Low 88 is the only wire message).

## Qt 6 consumption (Linux parameters)

- The drawer is a docked panel in the World window, NOT a
  separate window: same mount as Android (top-start of the
  viewport, below the HUD bar), max width 420 logical px, max
  height 440 logical px, vertically scrollable. Keyboard-first:
  Tab walks the chip rows and switches in order, Enter/Space
  activates the focused chip or switch, Esc closes the drawer
  (and returns focus to the "Quick" toolbar button). The "Quick"
  toolbar button toggles the drawer open/closed, exactly like
  the Android chip.
- The drawer never owns the 3D view: it reads the live values
  from the host flows (the `LpQuickPrefsDrawerState` snapshot)
  and writes through the contract verbs + the reused pref
  surfaces. Closing the drawer never cancels a pending hover
  sync (the 220 ms debounce job runs to completion) and never
  clears a fixed environment.
- Presence chips: three toggle chips, selected state from
  `presence_status`; on click -> `lp_presence_set_status`.
  Reuse the cycle-343 status labels; do NOT re-implement the
  settings dialog here (that is `PresenceSettingsDialog`).
- Movement chips: two chips ("D-Pad" / "Touch Joystick") from
  `lp_quickprefs_movement_style_label`; the axis row ("Turn
  Left / Right" / "Strafe Left / Right") appears only when the
  style is JOYSTICK (`lp_quickprefs_show_axis_row`). Writes go
  through `lp_movement_set_style` / `lp_movement_set_mode`
  (cycle 338), which persist the same two keys in XDG config
  (`~/.config/linkpoint/`).
- Always Run / Flight Mode: two switches bound to
  `always_run` / `is_flying` in the drawer state. Always Run
  writes through `lp_quickprefs_set_always_run` (sends
  SetAlwaysRun when connected; resets to off on every login —
  never persist it). Flight Mode is local state only; turning
  it off cancels the up-step (the Qt world view must stop the
  active climb, D-C344-7). Both feed the movement channel each
  frame, exactly as Android feeds `session.setMovement`.
- Hover Height: a slider -0.50..+0.50 m with the label
  `"%+.2f m"` and a "Reset 0.00m" button (enabled iff
  |hover| > 0.004 m). Slider drag applies the snap
  (`lp_quickprefs_hover_snap`) then
  `lp_quickprefs_set_hover_height(value, sync=0)`; Reset calls
  it with (0, sync=1). The value persists per-avatar in XDG
  config under `avatar_hover_z_<uuid>` (one file, one value,
  like `ao.conf` — D-C341-3 class) and is restored on login,
  syncing to the grid iff |saved| > 0.005 m.
- Camera presets: five chips + a Reset chip. The chips resolve
  through `lp_quickprefs_camera_preset_apply` against the live
  rig and write the result to the Filament camera controller;
  Reset calls `lp_quickprefs_camera_reset`. The active chip
  resets to Rear on every open (D-C344-2) — do NOT restore it
  from the rig. Mouselook switches the viewport to first-person
  with the reticle; leaving it returns to orbit at distance
  >= 4.5 m.
- Sky presets: five chips. Region calls
  `lp_quickprefs_clear_fixed_environment`; the other four call
  `lp_quickprefs_apply_sky_preset` (the export builds the sky
  from `Env.DEFAULT_SKY` + the resolved overrides and installs
  it as the LOCAL environment). The fixed environment sticks
  across region changes and teleports until cleared; it is never
  written to XDG config. The active chip resets to Region on
  every open.
- Graphics sliders: Draw Distance 64..256 m writes through
  `lp_render_set_prefs` (snapshot `draw_distance_meters` — the
  pref spans 32..512 m; the slider is the narrower UI range, do
  NOT clamp the pref to the slider range). Max Avatar
  Complexity writes the snapshot `max_avatar_complexity`
  through the step helper (`lp_quickprefs_complexity_step`) and
  displays `lp_quickprefs_complexity_label`. Glow writes the
  snapshot `glow_on`. Battery Saver writes
  `LpRenderPrefs.battery_saver_enabled` (30 FPS cap, 50..72%
  render scale — the Qt renderer applies the same profile
  `lp_render_resolution_profile` computes).
- XDG persistence summary: `movement_control_style`,
  `joystick_horizontal_mode`, `glow_on`,
  `max_avatar_complexity`, `draw_distance_meters`,
  `battery_saver_enabled` in `~/.config/linkpoint/` (same key
  strings as Android SharedPreferences); hover per-avatar in
  `avatar_hover_z_<uuid>`; alwaysRun / fly / fixed environment
  / active preset chips are never persisted.

## Vectors (harness)

`tools/quickprefs_harness.cpp` — 229 checks, 0 failures:

- V1 defaults: closed, not flying, Always Run off, ONLINE,
  DPAD / TURN, hover 0, draw 128 m, complexity 120,000, glow
  on, battery saver off, Region / Rear; NULL -> INVALID.
- V2 open/close: open sets the flag and resets the active
  presets to Region / Rear even when they were Midnight /
  Mouselook; close clears the flag and keeps the presets;
  NULL open/close -> INVALID; NULL is_open -> 0.
- V3 flying: set 1 / 0 round-trips; 2 -> INVALID; NULL ->
  INVALID.
- V4 movement labels: "D-Pad" / "Touch Joystick", "Turn Left /
  Right" / "Strafe Left / Right", verbatim; unknown / tiny /
  NULL -> INVALID; axis row hidden for DPAD, shown for
  JOYSTICK.
- V5 hover clamp/snap: -0.6 -> -0.5, 0.6 -> 0.5, +/-0.003 -> 0,
  +/-0.004 kept; snap 0.014 -> 0, 0.015 kept.
- V6 hover reset/sync: Reset enabled iff |hover| > 0.004;
  restore syncs iff |saved| > 0.005 (0.005 itself does not).
- V7 hover key/format: `avatar_hover_z_<uuid>`; NULL / empty
  uuid / tiny buffer -> INVALID; "+0.25 m", "-0.50 m", "+0.00 m".
- V8 complexity step/label: 22,500 -> 25,000 (half-up, NOT
  half-even), 27,500 -> 30,000, 123,456 -> 125,000, out of
  range clamps to 20,000 / 350,000; labels "120k ARC",
  "20k ARC", "350k ARC", 2,500 -> "3k ARC".
- V9 draw UI range: 64 and 256 in, 63.9 and 256.1 out.
- V10 camera rig: defaults ORBIT / 0 / 0.32 / 7.5; Reset keeps
  yaw, sets ORBIT / 0.32 / 7.5; NULL -> INVALID.
- V11 camera presets: Rear / Front (yaw +PI) / Side (yaw
  +PI/2) / Overhead verbatim; Mouselook enter clamps pitch to
  1.2; Mouselook leave floors distance at 4.5 and clamps pitch
  to 1.42; unknown preset / NULL -> INVALID; all five labels
  verbatim.
- V12 sky presets: Region is not fixed and has no params
  (INVALID); the four fixed presets carry the exact eight
  numbers (azimuth, elevation, sunlight, ambient, blueHorizon,
  blueDensity, haze, stars — all pinned); all five labels
  verbatim.
- V13 session verbs: get_state NOT_LINKED and echoes the
  defaults; set_always_run 0/1 NOT_LINKED, 2 INVALID;
  set_hover_height NOT_LINKED, sync 2 INVALID; apply_sky_preset
  NOT_LINKED, unknown INVALID; clear_fixed NOT_LINKED.
- V14 no-redeclare: the harness uses — never redefines — the
  cycle-338 movement enums/verbs, the cycle-343 presence
  verb/labels, and the render-settings pref surface; a grep for
  `lp_movement_` / `lp_presence_` / `lp_render_` definitions
  inside the cycle-344 header section returns nothing new.

## BASE FOLLOW-UP (specified, not faked)

NONE of the drawer's session verbs exist in linkpoint-base
(read-only check this cycle: base-seed
`src/commonMain/kotlin/app/linkpoint/core/ViewerSession.kt`
has no `alwaysRun` / `setAlwaysRun`, no
`setFixedEnvironment` / `clearFixedEnvironment`, no
`setLocalHoverHeight`, no `setPresence` — those live in the
Android TRUNK core, which has diverged from base-seed). The
export must add: `setAlwaysRun` (`Messages.setAlwaysRun`, Low
88), `setLocalHoverHeight` (`VisualParams.IDX_HOVER` sync),
`setFixedEnvironment` / `clearFixedEnvironment`
(`RegionEnvironment.fixed`, LOCAL selection), `setPresence`
(already the cycle-343 follow-up), plus the Prefs-backed flows
`setDrawDistanceMeters` / `setMaxAvatarComplexity` /
`setGlowOn` / `setBatterySaverEnabled` /
`setMovementControlStyle` / `setJoystickHorizontalMode`.
Whether the trunk core merges into base or the export
re-implements them is the base sessions' decision, not this
contract's. `Env.DEFAULT_SKY` / `Env.DEFAULT_WATER` and
`buildPhototoolsSky`'s base-sky behaviour travel with the
environment surface (E-1 / photo-tools), not with this drawer.

## Pending (honest, not faked)

Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export
yet — NONE of the drawer session verbs exist in linkpoint-base;
see the base follow-up above); live QuickPrefs legs (chip taps
driving a real session: presence status -> AgentControl.AWAY +
built-in anims, Always Run -> SetAlwaysRun on the wire, hover
slider -> IDX_HOVER sync + per-avatar restore on relog, camera
preset -> Filament rig move, sky preset -> fixed environment
sticking across a teleport, draw/complexity/glow/battery
switches -> live renderer change) wait on the .so + Qt 6.
Login changes, WorldScreen rework, and core ViewerSession
changes remain queued for cycles 345+.
