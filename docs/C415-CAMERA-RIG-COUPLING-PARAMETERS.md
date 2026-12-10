# C415 — CameraRig coupling parameters (Linux)

Mirror cycle 415 (Dec 10, 2026). Target: the CameraRig
chunk of Android `96331384cc0617617a6f7446fd00bb86f71b55bb`
(parent `fe51689d`): `core/.../scene/CameraRig.kt`
+313/−25 (blob `da8e7a23`) and new
`core/.../CameraRigCouplingTest.kt` +233 (blob
`c0ed596d`), both read at that exact ref via `gh.py`.
This closes the CameraRig part of the D-C414-5 catch-up;
renderer/environment/terrain/particles deltas of the same
commit remain unmirrored.

## What changed on Android

- Modes renamed to their coupling semantics: ORBIT
  "Follow" and MOUSELOOK are coupled
  (`couplesAvatarHeading` — turning the camera turns the
  avatar); FOCUS "Free Orbit" and FREE_PAN "Camera Pan"
  are camera-only and never move/turn the avatar.
- `lockedYawOffset` (0 = directly behind the head) plus
  `enterMovementFollow` / `enterCameraOnlyOrbit` /
  `enterCameraOnlyPan`, `handleTouchDrag` (pan in
  FREE_PAN, orbit otherwise), deterministic
  `CameraSnapPreset` (Behind/Shoulder/Front/Left/Right/
  Overhead), user-saved `CameraSnapAngle`
  (capture/serialize/parse), `avatarHeadingForMovement`,
  and the pure `resolveMovementStep` dispatch decision
  (turn ±1 while coupled heading changes, one turn=0
  settle tick, idle silence, thresholds 0.02 moving /
  0.03 idle).
- Zoom-in to mouselook now only from ORBIT; cycle order
  is ORBIT→FOCUS→FREE_PAN→MOUSELOOK→ORBIT; orbit yaw
  wraps; bookmark application clears focus/free/locked
  and wraps yaw (recorded here, D-C415-5 — bookmark
  surface itself unchanged).

## Linux contract

`include/linkpoint_base.h` C415 section: contract-local
`LpCameraRigMode` (D-C415-1, NOT `LpCameraMode`),
`LpCameraRigState`, snap preset table + custom angle,
pure in/out transition resolvers, `resolveMovementStep`
and `resolveMono` (D-C415-2: no session/movement verb —
the Qt shell owns dispatch and feeds the decision into
its existing movement path). `wrapAngle` pins the code's
[−π, π) range, not its comment (D-C415-3). Serialize is
`%.9g|%.9g|%.9g|1|0`; parse rejects blank/≠4 parts/
non-finite/bad boolean and clamps pitch/distance
(D-C415-4).

## Qt 6 consumption (Linux parameters)

- Mouse drag in the Filament viewport maps to
  `lp_camera_rig_handle_drag` with pixel deltas (same
  per-pixel scales); wheel maps to `lp_camera_rig_zoom`;
  keyboard turn keys stay explicit-turn input to
  `lp_camera_rig_resolve_movement_step`, never a second
  heading path. Camera-only modes must not emit movement
  or turn updates from camera motion alone.
- Preset/custom-angle UI is shell chrome (design-gated);
  persistence of the serialized custom angle belongs in
  XDG config (`~/.config/linkpoint/`), value format
  exactly the serialize string.
- `resolveMono` eye/center feed the Filament camera
  lookAt in Z-up region space; conversion to Filament's
  Y-up is the renderer's existing transform, unchanged.

## Deliberately not mirrored

- WorldRenderer / EnvironmentRenderer / Terrain /
  Particles / WorldScreen deltas of 96331384 (catch-up).
- Stereo/cubemap/bookmark surfaces (unchanged except the
  bookmark clearing noted above, D-C415-5).
- Any movement-dispatch/session verb.

## Verification

`tools/camera_rig_coupling_harness.cpp` (166 checks)
transcribes the trunk test's four cases plus transition
edges; see `docs/VERIFICATION.md` cycle-415 record. No
Qt 6 build, no Filament compile, no live leg on this VM.
