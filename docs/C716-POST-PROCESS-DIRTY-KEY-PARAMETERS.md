# C716 — Post-process dirty keys + deferred ULTRA LUT (Linux)

Mirror cycle 716. Newest Android `66458bda..ae55a3d1` is
10 commits / 63 files (exact via PAT compare); the genuine
renderer contract is `fba6c521` "Decouple post-process
dirty keys and defer ULTRA LUT promotion" (PR #1581).
Sealed core reasons (`034946ab`) and core-telecom voice
(`8fdf656d`) queue behind it; Apple `5bf65462..5028c867`
(47 commits / 55 files) queues too. Linux had no grading
build key, LUT quality, or settle policy (grep-verified).

- D-C716-1 activity split: `colorGradingActive` = non-neutral
  look filter or tone mapper, or any of exposure /
  contrast−1 / saturation−1 / temperature / tint / shadows /
  midtones / highlights beyond 0.02. `active` = DoF enabled
  OR grading-active, so a DoF-only look keeps post on
  without selecting the ULTRA LUT (profile stays HIGH).
- D-C716-2 exact build key: tone mapper, exposure, contrast,
  saturation, temperature, tint, shadows/midtones/highlights
  balance, LUT quality, wide gamut — exactly what Filament's
  `ColorGrading.Builder` consumes. Bloom, DoF, and view flags
  are excluded, so those edits never rebuild the 3D LUT.
  `hasSameGradingInputs` ignores LUT/gamut for the settle
  clock. Non-finite inputs sanitize to neutral; −0.0
  normalizes to 0.0.
- D-C716-3 decoupled dirty keys + deferred ULTRA: bloom, DoF
  (init / enabled / focus-while-enabled), dithering, and
  post-processing-enabled each apply only when their own key
  changes; grading rebuilds only on build-key change and
  destroys the previous handle. Interactive ULTRA (64³) is
  capped at HIGH (32³) while grading inputs keep changing,
  promoting after a 200 ms settle window; first frame builds
  immediately at the requested quality; MEDIUM/HIGH never
  promote. Timestamps are monotonic nanoseconds.
- D-C716-4 consumer: rebuild/destroy/bloom/DoF/dithering/
  post-toggle/deferred/promotion counters, status line,
  teardown dropping the applied key and settle clock.

Linux translation: Qt6 phototools dock sliders (mouse +
keyboard, AT-SPI) feed the resolved grade; the Filament
Vulkan render loop asks the tracker for a per-frame apply
plan and touches only the dirty View/ColorGrading handles.
Qt6/moc mount + Filament view + base .so grade feed pending
U-66 — contract only, not claimed. No protocol invented;
grade values are owned by the cinematic look resolver.

Defects not copied: Android's float equality distinguishes
−0.0f from 0.0f and a NaN input would rebuild every frame
(Linux sanitizes before keying), and its applied profile
holds the capped HIGH quality while promotion is pending,
needing a separate early-out guard (Linux keeps requested
vs effective quality distinct in the plan). Queued: sealed
core reasons, core-telecom voice, Apple burst, fog default,
teardown race, reconnect guard, stylus hover label hide.
