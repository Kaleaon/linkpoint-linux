# U-61 camera floater + FoV slider — Linux parameters

Mirror cycle 11 (Nov 30, 2026). The shell-side follow-up to the
U-61 camera presets core (linkpoint-base remote fe95aaba, tree
9e63fb91; cycle 9 landed the Linux camera piece). The control
map is a TRANSLATION of the Windows session-160 UI spec
(`~/workspace/goals/linkpoint-viewer-for-windows-continual-development/hidden_files/u61-camera-presets-ui-spec.md`)
into Linux parameters — never a copy of WinUI 3 controls. The
base surface was re-pinned this cycle field-for-field via the
GitHub API + contents reads of Camera.kt (379 lines:
DEFAULT_FOV_RADIANS 1.047197551f, DEFAULT_ZOOM_FRACTION
0.90322577953338623f, DEFAULT_ACTIVE_NAME "Rear View", all six
BUILT_INS values identical to the cycle-9 contract),
LeapCamera.kt (API_NAME "LLAgent", OP_GET_CAMERA "getCamera")
and ViewerSession.kt camera verbs (:2111–2205, same lines as
cycle 9) — NOT from the stale local base-seed clone.

## 1. What this is: a floater, not a screen

The camera UI is a floater, not one of the 22 numbered screens
(the official viewer's camera UI is floaters; the LCARS
canonical table has NO camera screen code). On Linux it is a
Qt 6 child window (non-modal, owned by the session window, one
instance), titled `CAMERA · PRESETS`. Entry point: a CAMERA
button in the session window's header action row, live on the
live session only (disabled on the login window — no session,
no camera state of record). Closing the floater never touches
the camera state; closing the session window closes the
floater with it.

Linux window parameters (translated from the WinUI 3 child
`Window`): `QDialog` (or `QWidget` with `Qt::Window`) with the
session window as parent; **resizable** (the user keeps it open
while working — a persistent panel, not a transient flyout);
**keyboard-first**: Tab moves through preset list → sliders →
buttons, Enter activates the focused button, Esc is edit-cancel
(§4), not window-close; the window honours the shell's density
/ large-type prefs. Theming: Ktheme tokens per the session
window (LCARS geometry, token roles not hex).

The floater is a preset manager + pose readout. Until the
Filament 3D view exists (M3/B8.11), no preset choice has a
render effect — the sliders edit the SELECTED preset's saved
values and persist on SAVE; the values take effect in M3.
APPLY stays contract-only until the B8.11 claim lands the
apply call (§7).

## 2. Control map (Qt 6)

| Control | Qt 6 | Content / rule |
|---|---|---|
| Header | `QLabel` | `CAMERA · PRESETS` — LCARS panel title, no invented screen code |
| Preset list | `QListWidget`, single-select | Six built-ins + customs from the per-account file, in file order after the built-ins. Row = name + `CUSTOM` tag on customs + `ACTIVE` badge on the active preset. A built-in replaced by a custom shows the custom's values with a `MODIFIED` tag |
| APPLY | `QPushButton` | Applies the SELECTED preset — **contract-only** until the apply call lands (§7). Disabled with the honest line until then |
| SAVE CURRENT | `QPushButton` → name prompt (`QInputDialog`) | Saves the CURRENT slider values as a custom under the typed name (blank name refused with the core's notice text). Replacing a built-in by name asks for confirm (the official floater permits it with no confirmation — the confirm is the shell's guard, a deliberate deviation) |
| DELETE | `QPushButton` | Deletes the selected CUSTOM only. Built-in selected → disabled with the core's notice text. No confirmation — delete is undoable via re-save |
| RESET TO DEFAULTS | `QPushButton` → confirm (`QMessageBox`) | Restores Rear View active + drops customs. Confirm required — this destroys user customs |
| Zoom slider | `QSlider` (horizontal) + value `QLabel` | Edits the SELECTED preset's `zoomFraction`. Value shown as a plain number (3 decimals). **Range unpinned — open pin O-U61-UI-3** (§5) |
| FoV slider | `QSlider` (horizontal) + value `QLabel` | Edits the SELECTED preset's `fovRadians`, shown in DEGREES, 1 decimal (default 60.0°). FoV is storable per preset (serialised as `fov=`). **Range unpinned — open pin O-U61-UI-3** (§5) |
| Current-pose readout | `QLabel` block, read-only | `POSITION x, y, z` / `FOCUS x, y, z` / `FoV °` / `MODE` — from `lp_camera_floater_pose_json` (§6). `—` before the first real arrival (the defined empty form — never invented values) |
| Mode row | `QLabel` + mode buttons | Shows the current `CameraMode`. Mode SWITCHING is contract-only until M3 |
| LEAP line | `QLabel`, muted | `LEAP getCamera — READ-ONLY · NO TRANSPORT` (§6). Never presented as a live LEAP server |

## 3. Floater state machine (the C ABI surface)

`LpCameraFloaterState` (`include/linkpoint_base.h`):

- `selected` — the SELECTED preset's SAVED values (from the
  per-account file, or the built-in table).
- `draft` — the values the sliders are currently editing.
- `dirty` — 1 exactly when the draft differs from the selected
  saved values in any editable field (zoomFraction /
  fovRadians).
- `active_name` — the active preset's name (the last applied
  one — the file's `active=` line).

Calls (`lp_camera_floater_*`):

| Call | Behaviour |
|---|---|
| `get_state` | Read selected + draft + dirty + active name |
| `select_preset(name)` | Loads the preset's SAVED values into both `selected` and `draft`, clears `dirty`. Selecting another preset discards unsaved edits (no silent save). 1 selected, 0 unknown name, -1 base not linked |
| `set_draft_zoom(zoomFraction)` | The zoom slider. Memory only; sets `dirty` when the value differs from the saved one |
| `set_draft_fov(fovRadians)` | The FoV slider. Writes radians; the label renders degrees. Memory only |
| `set_draft_preset(draft)` | Replace the whole draft (the single call a future editor uses). The draft's name must match the selected preset's name |
| `commit_draft()` | SAVE: persist the draft as a custom under the selected preset's name (`lp_camera_save_preset` semantics — a custom sharing a built-in's name replaces it; the file is rewritten and re-read). After commit, draft == selected, `dirty` 0. 1 saved, 0 blank name, -1 base not linked. This is SAVE, not apply |
| `discard_draft()` | Esc-cancel: draft snaps back to the selected preset's SAVED values, `dirty` 0. Nothing is written to the file |
| `pose_json(out, len)` | The current-pose readout (§6) |
| `get_mode(out)` | The current `CameraMode` (§6) |

The LEAP getCamera read-out the floater displays is the
cycle-9 `lp_camera_get_camera` (read-only display of the same
reply — no new symbol; there is NO transport behind it).

## 4. Behaviour

**Selection vs active.** Selecting a preset loads its values
into the sliders for editing; it does NOT make it active. The
ACTIVE badge marks the preset named in the file's `active=`
line. Help line: `SELECT TO EDIT · APPLY MAKES IT ACTIVE`.

**Save.** SAVE CURRENT prompts for a name (prefilled with the
selected preset's name when editing a custom; blank for a new
custom from a built-in). On confirm: the shell writes the
custom into the file (replace-by-name) and re-reads it. Blank
name → the core's notice text (`"Camera preset needs a
name"`) in the status line, no write. Saving a custom that
shares a built-in's name asks for confirm first.

**Delete.** DELETE on a custom removes it from the file. If
the deleted custom was active, the file's `active=` falls back
to "Rear View" (the core's `deleteCameraPreset` rule — the
shell mirrors it file-side so the file and the session rule
agree). DELETE on a built-in is disabled with the core's
notice text (`Built-in camera presets can't be deleted —
reset restores the defaults`). No confirmation (re-save
restores a deleted custom).

**Reset.** RESET TO DEFAULTS asks for confirm, then rewrites
the file to the v1 header + `active=Rear View` with no custom
blocks, and re-reads it. Help line after a reset: `DEFAULTS
RESTORED IN THE FILE · THE LIVE CAMERA FOLLOWS AT NEXT APPLY`
(the session's camera state is only re-resolved by the core's
`resetCameraPresets`, which the shell cannot call until the
apply call lands).

**Sliders + Esc (Catznip snap, kept as edit-cancel).** Moving
a slider edits the SELECTED preset's unsaved values (the
draft) in memory only. SAVE persists them. **Esc discards the
unsaved slider edits and snaps both sliders back to the
selected preset's saved values** — the Catznip "snapping to
default on Esc" behaviour, kept as edit-cancel semantics (no
live camera exists to snap, so the snap target is the saved
preset, not a render default — a deliberate adaptation).
Selecting another preset also discards unsaved slider edits.

**FoV per preset.** The FoV slider edits only the selected
preset's `fov`. Changing one preset's FoV never touches
another preset's. The displayed degrees are `fovRadians ×
180/π`, 1 decimal; the stored value is the exact radian float
(no degree-round-trip loss).

**Failures.** File write failure (disk, permissions) → the
status line shows the OS error, the list keeps the last good
state, no partial write (write to a temp file + rename, the
same atomic pattern as the text-mode settings file). Parse
failure of a hand-edited file → tolerant parse (cycle 9);
a file the core's parser rejects outright loads as defaults
with a one-line status note naming the file.

**Persistence timing.** The file is written on SAVE / DELETE /
RESET only — never on slider movement, never on selection.
The shell loads the file at login (before the session window
opens) and re-reads it after every write it performs.

## 5. Slider ranges — OPEN (O-U61-UI-3)

The official / Catznip slider ranges are not in the pinned
sources. The range is a SINGLE named constant,
`LP_CAMERA_FLOATER_SLIDER_RANGE_UNPINNED` (= 1) — the Qt
sliders bind to the preset's values and must NOT invent
bounds. The follow-up pins min/max/step from Catznip R13 or
`llfloatercamerapresets.cpp`. The sliders' DEFAULT positions
are the pinned preset values: zoom
`LP_CAMERA_DEFAULT_ZOOM_FRACTION` (0.90322577953338623 — the
preset-file value, NOT the rounded 0.9 settings default),
FoV `LP_CAMERA_DEFAULT_FOV_RADIANS` (1.047197551 rad = 60°).

## 6. Pose readout + LEAP line + mode row

**Pose readout** (`lp_camera_floater_pose_json`): the LEAP
answer shape + the `mode` field (the claim's O3 decision —
PROPOSED schema until the B8.11 claim pins it):

```json
{"position":[x,y,z],"rotation":[x,y,z,w],"fov":radians,
 "focus":[x,y,z],"mode":"third_person"}
```

All in agent coordinates; `mode` is one of
`third_person` | `mouselook` | `flycam` | `orbit`. Before
any pose is published the getter returns the DEFINED EMPTY
FORM (`LP_CAMERA_FLOATER_POSE_JSON_EMPTY` — all nulls) and
the floater shows `—` on every row; it never invents a pose.
The readout is READ-ONLY: it renders the pose the layer
holds. Head-height delta: the core resolves from the avatar
root position; the viewer's live camera adds
`mThirdPersonHeadOffset` — in M3 the shell refines the
resolved pose with head height before publishing; the M2
readout shows the core's root-based pose as-is.

**LEAP line:** the readout IS the LEAP answer shape
(`position`, `rotation` [x,y,z,w], `fov`, `focus_position` —
`LeapCameraApi.getCameraReply`, pinned from official viewer
26.5.1 `llagentlistener.cpp`; the op is `LLAgent` /
`getCamera`, NOT `llleaplistener.cpp`, which has zero camera
ops; `getCamera` exists at cf586871 too — 26.5's note
announced it, it is not 26.5-new in code). The LEAP TRANSPORT
(child process, stdin/stdout LLSD pumps, the request's
`reply` pump name) does NOT exist in core and is NOT in this
floater. The LEAP line reads `LEAP getCamera — READ-ONLY ·
NO TRANSPORT` until a transport exists (a follow-up). The set
side (`setCameraParams` / `removeCameraParams` — follow-cam,
permission-gated in LSL terms) is out of scope.

**Mode row:** shows the current `CameraMode` from
`lp_camera_floater_get_mode`. The four modes in the floater:

| Mode | Display | Switching |
|---|---|---|
| ThirdPerson | `THIRD PERSON` + active preset name | N/A (the preset-resolvable mode) |
| Mouselook | `MOUSELOOK` | Contract-only — `MOUSELOOK NEEDS THE 3D VIEW` |
| Flycam | `FLYCAM` | Contract-only — same line |
| Orbit | `ORBIT` | Contract-only + `ORBIT IS U-66` |

First-person default: D56.4 resolves the dependency
(mouselook is a mode; avatar visibility follows
`ViewerMode.firstPersonAvatarVisible`) — the login-default-mode
SETTING is still open (G1 / O-U61-UI-4). The floater never
assumes Mouselook on login.

## 7. The apply call — NOT in this chunk (claim's decision)

The floater's APPLY stays contract-only. The Windows spec
proposes `lp_apply_camera_preset_values` (numbers-only apply,
D-U61-UI-5): the shell passes the preset's NUMBERS
(cameraOffset, focusOffset, fovRadians, zoomFraction,
offsetScale) — no preset name crosses the C-ABI, ever — and
the layer resolves exactly as `applyCameraPreset` does. The
alternative is shell-side resolve (the shell re-implements
`calcCameraPositionTargetGlobal` in C++ and publishes via
`lp_set_camera_pose`). The B8.11 claim decides (a) vs (b)
(O-U61-UI-1); this chunk declares neither. Freeze delta if
the claim takes (b): +1 action.

## 8. The per-account file (Linux)

D56.5/D60.4 pattern — shell owns the file, core owns the
format. XDG config home (`$XDG_CONFIG_HOME/linkpoint` when
set, else `~/.config/linkpoint/`), one file per account:

```
~/.config/linkpoint/<normalized-account>/linkpoint-camera-presets.txt
```

Format `# linkpoint-camera-presets v1` (cycle 9 contract):
header line, `active=<name>`, then one `[preset "…"]` block
per custom with `camera_offset=`, `focus_offset=`, `fov=`,
`offset_scale=`, `zoom_fraction=` lines. Parse is tolerant
and fails safe (blank lines, `#` comments and unknown keys
ignored; a missing/unparseable value falls back to its
default; an unknown active name falls back to "Rear View";
a custom block with a blank name is dropped). A custom may
share a built-in's name (that replaces the built-in); reset
restores the built-ins and drops the customs. Built-ins
cannot be deleted, only replaced and reset.

## 9. Test vectors (adapted from the Windows spec T1–T10)

Vectors are computed against the core's pinned values; the
float32 core values are asserted with a 1e-6 tolerance. No
live-socket tests in this sandbox; the live leg is Joe-gated.

- **T1 — Built-in values.** The six presets load with exactly
  the cycle-9 tabled numbers (cameraOffset, focusOffset,
  offsetScale, fov 1.047197551, zoomFraction
  0.90322577953338623). Any deviation is a spec/core mismatch.
- **T2 — Resolve vectors** (avatar at origin, facing +X,
  identity rotation): Rear focus (1.0, 0, 1.0), position
  (-1.709677, 0, 1.677419); Front focus (0, 0, 0), position
  (1.987097, 0, 0); Side focus (1.5, 0.7, 1.0), position
  (0.596774, 1.332258, 1.451613); Over the Shoulder — Left
  focus (0.9, 0.7, 0.2), position (-1.809677, 1.241935,
  -0.070968); Centre focus (0.9, 0.0, 0.2), position
  (-1.809677, 0.0, -0.070968). (The core's `CameraTest`
  resolve tests are the oracle.)
- **T3 — File round-trip.** A settings file with two customs
  (one replacing "Rear View" by name) serialises via the
  core's `serialize()` and parses back identical (active name,
  custom values incl. `fov=` per preset); `reset()` restores
  Rear View active + zero customs.
- **T4 — Tolerant parse.** Unknown keys ignored; a bad number
  fails safe to the preset default; a blank-name custom block
  is dropped; an unknown `active=` fails safe to "Rear View";
  a missing file loads defaults (no error dialog).
- **T5 — Delete refusal.** DELETE on a built-in is disabled
  and the status line shows exactly: `Built-in camera presets
  can't be deleted — reset restores the defaults`. DELETE on
  the active custom falls the active name back to "Rear View".
- **T6 — Esc snap.** Move both sliders off the saved values,
  press Esc: both sliders return to the selected preset's
  saved values; nothing is written to the file. (Harness:
  `set_draft_zoom`/`set_draft_fov` fail honestly vs the stub,
  `discard_draft` fails honestly, and the re-read draft still
  equals the selected saved values.)
- **T7 — FoV per preset.** Change FoV on "Side View", save,
  reload the file: only Side View's `fov=` changed; Rear View
  still 1.047197551. The label shows degrees (60.0° default);
  the file stores radians (no degree-round-trip loss).
- **T8 — Pose readout.** Once the pose JSON carries a real
  pose, the readout shows position / rotation quaternion /
  fov / focus exactly as the LEAP reply shape for the current
  state; before that, all rows show `—` (the defined empty
  form). The readout never shows a fabricated origin pose.
- **T9 — Mode display.** With the pose JSON carrying `mode`,
  the mode row shows `THIRD PERSON` (+ active preset name)
  after an apply; Mouselook/Flycam/Orbit buttons stay disabled
  with their honest lines. Without the mode field, the row
  shows `—`, never a guessed mode.
- **T10 — Draft/dirty.** After a slider move, `dirty` is 1 and
  the draft differs from the selected saved values only in
  the edited field; after commit, draft == selected and
  `dirty` is 0; after discard, draft == selected and `dirty`
  is 0 with no file write.

## 10. Deliberately NOT declared (never invent)

- No LEAP transport symbol; no numbers-only apply call
  (the B8.11 claim's decision, O-U61-UI-1); no Kokua extra
  presets (Left/Right/Top/FPS/Nearer — UNPINNED, values never
  invented); no orbit-controller symbol (U-66); no follow-cam
  symbols (`setCameraParams` / `removeCameraParams`); no
  Filament / renderer symbol; no smoothing / transition
  symbols (`CameraPositionSmoothing` /
  `CameraFocusTransitionTime` have no core home — G4); no
  near/far control (no near/far value exists);
  no `CameraOffsetBuild` / `AvatarSitRotation` /
  `TrackFocusObject` symbols (cycle 9).

## 11. Verification status

- Harness (`tools/camera_floater_harness.cpp`) compiles clean
  (`g++ -std=c++17 -Wall -Wextra`) and runs: all checks pass
  against the stub — the floater state echoes the pinned Rear
  View defaults, the draft never takes a caller value, the
  pose JSON returns the defined empty form, every floater call
  fails honestly as `base_not_linked`.
- Live leg (draft/commit/discard against a live session, pose
  JSON + LEAP read-back vs the local OpenSim, file round-trip
  in the real `~/.config/linkpoint/` layout) waits on the base
  `.so` + the Filament 3D view — it replays the base's own
  live leg through `lp_camera_floater_*`.
- Qt 6 build: pending (no Qt 6 on this VM). Base `.so` link:
  pending (the base exports no C ABI yet).
- Slider ranges: OPEN (O-U61-UI-3) — pin from Catznip R13 or
  `llfloatercamerapresets.cpp`; never invented.
