# O7-a slice 1 — TOGGLE_HUD rename + alias, atomic layout save, saved viewport — Linux parameters

Mirror cycle 138 (Dec 4, 2026): linkpoint-pc remote main
`be19cf5b`, "Modernization pass 2: O7-a slice 1 (TOGGLE_HUD
rename + alias, atomic layout save, saved viewport), ...",
local twin `c257520` in pc-seed; `PcLayoutModel.kt` +14,
`GamepadMapping.kt` +6, `PcDockedWindow.kt` viewport/resize
hunks, `Main.kt` layout-save/viewport hunks, `SelfTest.kt`
`runO7ZenPersistenceChecks`, 4 vectors. ONLY slice 1 is
mirrored here — the other six bundle slices (chat
modernisation, inventory favourites, minimap, adaptive
quality, font scaling, O4 panels) are queued for later
cycles, and the Main.kt frame-wiring half of O7-a
(D-O7-1/2/4/5/6/7/10 + V-O7-1..6/9/10) lands as slice 2.
Contract: `include/linkpoint_base.h`, "O7-A SLICE 1"
section (`LpWindowGeometry`, `lp_layout_saved_viewport`,
`lp_viewport_save_geometry` / `lp_viewport_restore_geometry`,
`lp_layout_file_path` / `lp_viewport_file_path`,
`lp_layout_save_atomic`, `lp_world_action_from_name` /
`lp_world_action_name`, `LP_WORLD_TOGGLE_HUD` alias).
Harness: `tools/o7a_slice1_harness.cpp` (73 checks, all
passing against the stub).

## 1. What the PC landed (slice 1 only)

- **Rename (D-O7-3, V-O7-11):** `PcWorldAction.TOGGLE_ZEN_HUD`
  becomes `TOGGLE_HUD` — in `WorldInput.kt` (the enum entry,
  the default Ctrl+Alt+H chord, the gamepad SELECT = 109
  binding), in `GamepadMapping.kt` (both presets), in
  `Main.kt` (the dispatch arm), and in the labels
  ("Hide / Show HUD", "Hide HUD"). A `resolveWorldAction`
  helper makes the old name an alias: config lines written
  before the rename (`k.` or `g.` `TOGGLE_ZEN_HUD`) bind
  `TOGGLE_HUD`; serialisation writes the new name only.
- **Atomic save (D-O7-9, V-O7-7):** `PcDockedSessionWindow.
  saveLayoutState` writes through `AtomicFiles` (temp file +
  `ATOMIC_MOVE`, plain-replace fallback) so a crash mid-write
  can never truncate the only copy of all six packs' state;
  the temp file is removed on the failure path; a failed save
  logs "layout save failed" and returns false; the O5
  merge-save semantics are unchanged. The test round-trips
  all six packs' states, checks no temp file remains, and
  checks a failed save (target parent is a regular file)
  returns false and logs.
- **Saved viewport (D-O7-8, V-O7-8):** `toProperties` writes
  additive `layout.viewportWidthDp` / `layout.viewportHeightDp`
  keys (schema stays v1) and `loadLayoutState` reads them back
  as the load viewport, so a load never crushes a wide-monitor
  layout with the 880x560 placeholder: a 1200-wide float rect
  saved at 1600x900 survives a load at a live 880x560 viewport.
  Files written before O7 carry neither key and load exactly as
  today (fail-open: the live viewport is the load viewport).
- **Quit-in-Zen (V-O7-12):** save with zen = true -> load ->
  zen true and the pre-Zen dock state byte-identical to the
  saved state (O1 §7 re-pinned).

## 2. The Linux translation

### 2.1 Rename + alias

- `LP_WORLD_TOGGLE_HUD` is a source-level alias enumerator
  with the SAME value as `LP_WORLD_TOGGLE_ZEN_HUD` (which is
  kept, deprecated in the comment). No ordinal moves,
  `LP_WORLD_ACTION_COUNT` is unchanged, and every other
  action's value is untouched.
- The stub's action table carries the new name `"TOGGLE_HUD"`
  with the unchanged label `"Hide / Show HUD"`, so
  `lp_world_input_config_serialize` writes `g.TOGGLE_HUD=`
  (and `k.TOGGLE_HUD=...`) and never the old name.
- `lp_world_action_from_name` resolves both spellings to
  `LP_WORLD_TOGGLE_HUD`; `lp_world_action_name` writes the
  canonical name only. Unknown names return
  `LP_INVALID_ARGUMENT`.
- Defaults unchanged: key chord Ctrl+Alt+H (`LP_WORLD_KEY_H`,
  ctrl = 1, alt = 1, shift = 0), gamepad SELECT = 109
  (`LP_WORLD_PAD_SELECT`). Canonical keybinding names — the
  Linux shell speaks Qt key codes, never Android codes
  (the gamepad numbering is the shared `LP_WORLD_PAD_*`
  numbering, as before).

### 2.2 Atomic layout save

- `lp_layout_save_atomic(path, properties_text)`: writes the
  text to `<path>.tmp-<pid>` in the SAME directory, flushes
  to disk (`fflush` + `fsync`), then `rename(2)`s it over
  `path` — the POSIX equivalent of the PC's temp +
  `ATOMIC_MOVE`. A crash or interrupt mid-write can never
  leave a torn layout file, and the previous file survives
  byte-identical on any failure. No temp file remains after
  a successful save; the temp file is removed on the failure
  path. Returns `LP_OK`, `LP_INVALID_ARGUMENT` (NULL args),
  or `LP_ILLEGAL_STATE` (temp create/write/flush/rename
  failure — the caller logs "layout save failed", as the PC
  logs via `AppLog`).
- The layout file is `~/.config/linkpoint/layout.properties`
  (`lp_layout_file_path`, XDG: `$XDG_CONFIG_HOME` when set).
  This is a local filesystem operation — it runs for real in
  the stub, no base link needed. It composes with the O5
  merge-save: the shell merge-saves all six packs into one
  properties text (`lp_layout_merge_save_properties`) and
  hands the whole text to `lp_layout_save_atomic`.

### 2.3 Saved viewport

- The stub's `o1_to_properties_text` now writes the two
  additive keys from the state's viewport
  (`layout.viewportWidthDp` / `layout.viewportHeightDp`);
  the schema stays v1 and files written before O7 are
  unaffected.
- `lp_layout_saved_viewport(properties_text, live_viewport,
  &out)`: both keys present and > 0 -> the saved viewport;
  otherwise the live viewport (fail-open). The shell loads
  with the resolved viewport, so a 1200-wide float rect
  saved at 1600x900 is not clamped to a live 880x560
  viewport; a pre-O7 file clamps exactly as today.
- One key only is not a saved viewport (the live viewport
  is returned).

### 2.4 Window geometry (the Linux half)

The PC's saved viewport is a layout-file record; the Linux
shell ALSO persists the resizable desktop window's own
geometry, because a desktop window has a position and a
maximised state the layout file does not own:

- `LpWindowGeometry {x_dp, y_dp, width_dp, height_dp,
  maximised}` — position in dp (`LP_VIEWPORT_CENTRED` = -1
  centres on the primary display), size in dp, maximised
  flag.
- `lp_viewport_save_geometry` serialises to the `window.*`
  keys (`window.xDp` / `window.yDp` / `window.widthDp` /
  `window.heightDp` / `window.maximised`); `lp_viewport_
  restore_geometry` parses them back. Missing/invalid keys
  fail open to the defaults (880x560, centred, not
  maximised — the PC's default open until Joe answers O-3,
  D-O3-3); a non-positive width/height falls back to the
  default size; maximised is exactly `"true"` only.
- Persisted at `~/.config/linkpoint/window-geometry.properties`
  (`lp_viewport_file_path`, XDG); restored on launch.
- Note the asymmetry, pinned here so it is not "fixed"
  later: the maximised open the PC defaults to in docked
  mode is a default, NOT stored state (cycle 137), while
  the window-geometry maximised flag IS stored — it records
  the window's state at quit so a maximised session
  restores maximised.

### 2.5 Quit-in-Zen

No new symbol: the round-trip runs through
`lp_layout_to_properties` /
`lp_layout_from_properties_for_pack` (zen is already a
top-level key, `layout.zen`); the harness pins that a
zen = true save loads back zen-true with the pre-Zen dock
state identical.

## 3. Vectors (transcribed from the PC's runO7ZenPersistenceChecks)

- **V-O7-7 atomic save:** six packs (`polished`,
  `terminal`, `lcars`, `metro`, `rule_rail`, `press`)
  merge-saved into one text, saved atomically, loaded back
  per pack — every pack's state round-trips (serialised text
  identical); no `layout.properties.tmp-*` file remains
  after success; a failed save (target parent is a regular
  file) returns non-OK and leaves the previous file
  byte-identical; NULL args are `LP_INVALID_ARGUMENT`.
- **V-O7-8 saved viewport:** save at 1600x900 with the
  `teleport` panel floated to a 1200-wide rect -> the
  properties carry both viewport keys -> the saved viewport
  resolves 1600x900 -> loading with it keeps the 1200-wide
  rect; stripping both keys -> the live viewport (880x560)
  -> the rect clamps to 880; one key only -> the live
  viewport.
- **V-O7-11 rename:** old name resolves to `TOGGLE_HUD`;
  alias == canonical value; new name resolves; unknown
  name is `LP_INVALID_ARGUMENT`; canonical name is
  `"TOGGLE_HUD"`; label stays `"Hide / Show HUD"`; parse of
  `g.TOGGLE_ZEN_HUD=109` binds `TOGGLE_HUD`; default chord
  Ctrl+Alt+H; default gamepad binding SELECT (109);
  serialise writes `g.TOGGLE_HUD=` and never
  `TOGGLE_ZEN_HUD`.
- **V-O7-12 quit-in-Zen:** save with zen = true -> load ->
  zen true and the serialised state identical.
- **Geometry:** save/restore round-trips (incl. maximised);
  empty/NULL text fails open to 880x560 centred, not
  maximised; non-positive size falls back to the default
  size; maximised is exactly `"true"` only; both file paths
  are the XDG `~/.config/linkpoint/` paths and
  `XDG_CONFIG_HOME` is honoured.

## 4. Qt 6 consumption

- The input-settings UI reads the canonical action name for
  display and rebind; old user config files keep working
  through the alias — no migration step, no user-visible
  change except the name in the binding list.
- The session window saves its layout through
  `lp_layout_save_atomic` (never a direct write) and
  restores its geometry from `window-geometry.properties`
  on launch (maximised restores maximised; otherwise the
  stored position/size, centred when no record exists).
- The docked-window loader resolves the load viewport with
  `lp_layout_saved_viewport` before calling
  `lp_layout_from_properties_for_pack`.

## 5. Deliberately NOT mirrored

- `AppConfig.kt` +4 (`adaptiveQualityEnabled`) — that is the
  adaptive-quality slice, not O7-a.
- The `mute_list` FLOATING default change in
  `PcLayoutModel.kt` — that is the O4 slice. UPDATE
  (mirror cycle 145): it landed as be19cf5b slice 7 —
  see docs/O4-PANELS-LAUNCHER-PARAMETERS.md.
- The Main.kt frame-wiring half (D-O7-1/2/4/5/6/7/10 +
  V-O7-1..6/9/10) — slice 2.
- The other six bundle slices (chat modernisation,
  inventory favourites, minimap, adaptive quality, font
  scaling, O4 panels) — queued for later cycles.
- No Qt widget / QMainWindow symbol, no Java `AtomicFiles`
  symbol, no Filament/renderer symbol.

## 6. Traps pinned

- The serialised name is `TOGGLE_HUD`, never
  `TOGGLE_ZEN_HUD` — but the old name still parses.
- The rename changes no binding: Ctrl+Alt+H and SELECT
  (109) are the same before and after.
- The atomic save's temp file lives in the SAME directory
  as the target (a cross-filesystem rename would not be
  atomic); its name carries the pid so two processes
  saving at once do not share a temp file.
- The saved viewport keys are additive and the schema stays
  v1 — a file with neither key loads exactly as today.
- A maximised session window restores maximised (stored
  geometry flag); the docked maximised OPEN stays a
  default, not stored state.
