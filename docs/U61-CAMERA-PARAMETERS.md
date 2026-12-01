# U-61 Camera Presets + LEAP-Style Camera API — Linux Parameters

Mirror cycle 9 (Nov 30, 2026). Core landed in linkpoint-base remote
main `fe95aaba` (20:45 CST; suite 1189 → 1218, +29: CameraTest 20 +
CameraSessionTest 9; konanc linux_x64 clean; live leg LIVE-LEG-OK vs
the local OpenSim). This doc is the Linux shell's consumption of
that core surface — C++ + Qt 6, Filament on Vulkan — written from
the remote commit itself (Camera.kt, LeapCamera.kt,
ViewerSession.kt :2097-2210, ViewerMode.kt), NOT from the stale
local base-seed clone. Contract: `include/linkpoint_base.h`
(U-61 section); harness: `tools/camera_harness.cpp`.

## 1. What the core owns (read-only from the shell)

- **The six preset values** (`CameraPreset.BUILT_INS`) — verbatim
  from the official viewer preset files at cf586871 and Penny
  Patton's over-the-shoulder table (Inara tutorial):

  | Preset | Camera offset (x, y, z) | Focus offset (x, y, z) | Scale |
  |---|---|---|---|
  | Front View | (2.2, 0, 0) | (0, 0, 0) | 1.0 |
  | Rear View | (-3.0, 0, 0.75) | (1.0, 0, 1.0) | 1.0 |
  | Side View | (-1.0, 0.7, 0.5) | (1.5, 0.7, 1.0) | 1.0 |
  | Over the Shoulder — Left | (-2.0, 0.4, -0.2) | (0.9, 0.7, 0.2) | 1.5 |
  | Over the Shoulder — Centre | (-2.0, 0, -0.2) | (0.9, 0, 0.2) | 1.5 |
  | Over the Shoulder — Right | (-2.0, -0.4, -0.2) | (0.9, -0.7, 0.2) | 1.5 |

  Offsets are in the avatar's frame: x = forward (negative =
  behind), y = side (positive = left), z = up. All six share
  FoV 1.047197551 rad (60°, the official `CameraAngle`) and
  zoomFraction 0.90322577953338623 (the preset-file value — the
  survey's 0.9 is the rounded settings default, NOT the file
  value). Default active preset: **"Rear View"** (the files'
  `PresetCameraActive` "Default" is a leftover).
- **The resolve math** (official viewer 26.5.1,
  `llagentcamera.cpp`, `calcCameraPositionTargetGlobal`): focus =
  avatar root position + rotated focus offset (**unscaled** — no
  scale key exists for the focus offset); camera = focus +
  rotated camera offset × zoomFraction × offsetScale; the camera
  looks at the focus (`CameraState.lookAt`, +X onto the focus
  direction, up (0,0,1) unless near-vertical).
- **The settings format** (`# linkpoint-camera-presets v1`) —
  core owns the format, the shell owns the file (D56.5/D60.4
  pattern). Parse is tolerant and fails safe (unknown active
  name → "Rear View", bad number → preset default, blank-named
  custom block dropped).
- **The LEAP read-out** (`LeapCameraApi`): LLAgent/getCamera
  replies `position` [x,y,z], `rotation` [x,y,z,w], `fov`
  (radians), `focus_position` [x,y,z] — agent coordinates.
  `getCamera` exists at cf586871 too; 26.5's note announced it,
  it is not 26.5-new in code.
- **First-person default D56.4**: mouselook is a mode, avatar
  visibility follows `ViewerMode.firstPersonAvatarVisible`
  (Scenegate shows the avatar below the neck, the official
  viewer hides it).

## 2. What the Linux shell owns

- **The per-account settings file**: `~/.config/linkpoint/`
  (XDG), one file per account, in the core's format, written via
  `lp_camera_settings_text` and loaded via
  `lp_camera_load_settings_text`. Never beside the binary.
  Settings are a per-account preference — NOT cleared on
  connect/disconnect.
- **The preset picker**: a Qt 6 menu / combo in the 3D view
  toolbar listing the six built-ins plus the user's customs,
  calling `lp_camera_apply_preset(name)`. Applying resolves
  the camera at the avatar and makes the preset active.
- **Custom preset CRUD**: a Save flow (name + current camera
  state → `lp_camera_save_preset`; a custom sharing a
  built-in's name replaces it, as the official Save floater
  permits), a Delete flow (`lp_camera_delete_preset`; built-ins
  cannot be deleted — only replaced and reset; deleting the
  active custom falls back to "Rear View"), and Reset
  (`lp_camera_reset_presets`: Rear View active, no customs,
  camera re-resolved at the avatar).
- **The live camera drive**: the shell owns the live camera
  (mouselook / flycam / orbit / focus changes) and pushes it
  into the core via `lp_camera_update_state` — the core holds
  the state of record for LEAP + consumers. The camera state is
  cleared to the default Rear View state on disconnect.
- **The Filament camera**: each frame the shell reads
  `lp_camera_get_state` and sets the Filament camera's eye /
  look-at / vertical FoV from it. The core's resolve starts
  from the avatar root position — the shell refines with head
  height, because the viewer's live camera adds
  `mThirdPersonHeadOffset` on top of the frame centre and the
  core does not model it.
- **The LEAP read-out**: `lp_camera_get_camera` /
  `lp_camera_dispatch_leap` expose the current state in the
  exact reply shape. There is NO transport behind these calls —
  if the shell ever speaks LEAP it routes the reply to the
  request's `reply` pump itself.

## 3. Linux parameters (Qt 6 shell)

- **Window**: resizable desktop window; the 3D view fills it;
  the preset picker lives in the view toolbar, not in a modal.
- **Input**: keyboard-first — Tab moves between the picker, the
  3D view and the preset buttons; Enter applies the highlighted
  preset; Esc closes the picker / cancels a save; arrow keys
  step through presets. Mouse: click a preset to apply it.
- **Preferences page**: Camera page under Preferences, showing
  the active preset, the custom list (save / delete / reset),
  and the FoV display (read-only in this chunk — see §5).
- **Config location**: `~/.config/linkpoint/` for the
  per-account presets file, alongside the macro settings file
  (U-59) and the text-mode settings file (U-60). Same XDG home,
  one file per feature, core-owned formats.
- **Status display**: the status bar shows the active preset
  name (e.g. "Rear View") next to the region name; it updates
  when `lp_camera_get_settings` changes.

## 4. Worked examples (real-.so expectations)

- Rear View at the origin facing +X: focus (1, 0, 1);
  position (-1.70967734, 0, 1.67741933); mode ThirdPerson.
- Front View at the origin facing +X: focus (0, 0, 0);
  position (1.98709672, 0, 0).
- Side View at the origin facing +X: focus (1.5, 0.7, 1.0);
  position (0.59677422, 1.33225805, 1.45161289).
- Penny Patton Left at the origin facing +X: focus
  (0.9, 0.7, 0.2); position (-1.80967734, 1.24193547,
  -0.07096774).
- LEAP getCamera on the default state: position
  (-1.70967734, 0, 1.67741933), fov 1.047197551,
  focus_position (1, 0, 1); rotation is the lookAt quaternion
  from that eye to that focus.

## 5. Follow-up (shell-side, NOT in this chunk)

- **Camera floater + FoV slider**: the native Qt 6 camera
  floater (preset editor with live FoV slider) is shell-side
  follow-up. The FoV lives in the preset (`fov_radians`); the
  slider writes a custom preset through `lp_camera_save_preset`
  — it never invents a base call.
- **Orbit controller**: U-66's job. `CameraMode.Orbit` exists
  as a mode value only; no controller symbol exists here.
- **LEAP transport**: the child process + stdin/stdout LLSD
  pumps do not exist in core. No transport symbol is declared;
  the read-out above is the whole surface.
- **Follow-cam**: `setCameraParams` / `removeCameraParams`
  (permission-gated) are not in scope.

## 6. Deliberately NOT declared (never invent)

- No LEAP transport symbol; no Kokua extra presets
  (Left/Right/Top/FPS/Nearer — UNPINNED, values never
  invented); no orbit-controller symbol; no follow-cam
  symbols; no `CameraOffsetBuild` / `AvatarSitRotation` /
  `TrackFocusObject` symbols (global build-mode offset /
  identity quaternion / constant 1 — not per-preset values).

## 7. Verification status

- Harness (`tools/camera_harness.cpp`) compiles clean
  (`g++ -std=c++17 -Wall -Wextra`) and runs: all checks pass
  against the stub — the six preset values are pinned and pass
  (they are contract constants), every session call fails
  honestly as `base_not_linked`.
- Live leg (presets resolved at the live region position,
  LEAP getCamera read-back, custom save/apply/delete/reset
  vs the local OpenSim) waits on the base `.so` + the
  Filament 3D view — it replays the base's own live leg
  through `lp_camera_*`.
- Qt 6 build: pending (no Qt 6 on this VM). Base `.so` link:
  pending (the base exports no C ABI yet).
