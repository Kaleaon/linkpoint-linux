# C561 — Handheld gyro camera (Linux parameters)

Mirror cycle 561. Target: Android PR #487, merge
`4d6b86a5ef6d717b5b34014e34e2fb1596a3f75e` (74 files,
+2238/-181): `GyroCameraController` + HUD recenter,
`CameraRig.applyGyroDelta`, QuickPrefs camera-motion
section, `handheld_gyro_enabled` default off.

## Linux translation

Most desktops have no gyro, and this contract never
fakes one:

- Usable sources only: QtSensors `QRotationSensor`,
  a raw IIO device exposing quaternion/rotation
  matrix, or an evdev IMU with orientation.
  iio-sensor-proxy alone (coarse orientation /
  accelerometer / compass, no rotation vector) is
  reported **unavailable**, switch disabled, summary
  "Rotation sensor unavailable on this device".
- No deltas are ever synthesised from mouse,
  keyboard, or accelerometer tilt.
- Prefs (XDG): `gyro_look_enabled` (default off),
  `gyro_look_sensitivity` (default 1.0, clamped
  0.1–3.0; non-finite keeps the previous value).
  Android has no sensitivity pref; convertibles and
  tablets need one.
- Gate: track only when enabled + usable source +
  window active + stereo/XR inactive + Phototools
  gyro viewfinder inactive. HUD "Recenter Gyro"
  chip mirrors Android visibility exactly.
- Monitor/tablet rotation (0/90/180/270) replaces
  Android display rotation; rotation change, stale
  sample (>1 s), recenter, and first sample all
  re-baseline with no delta spike.
- Constants pinned from Android: deadzone 0.0015
  rad, smoothing alpha 0.35, settle 1e-4, max step
  0.35 rad/sample, zenith horizontal epsilon 0.08.
  CameraRig pitch clamps: mouselook [-1.42, 1.42],
  other modes [-0.45, 1.42] with inverted sign.

## Defects not copied

NaN/inf matrix validation (Android `wrapAngleRad`
loops forever on inf), pending-angle conservation
instead of re-emitting a decaying smoothed tail,
cumulative deadzone (slow motion is not discarded),
recenter-before-first-sample arms instead of
inversing identity, registration failure and low
accuracy are reported/paused instead of silent.

## Pending (labelled, not faked)

Qt6 `QRotationSensor`/IIO wiring, HUD chip and
QuickPrefs switch in the Qt shell, base linux `.so`
(U-66). Contract-only until then; verified by
`tools/gyro_camera_harness.cpp` against the stub.
