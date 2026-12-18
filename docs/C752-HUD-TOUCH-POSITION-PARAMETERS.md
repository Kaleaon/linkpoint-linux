# C752 — HUD touch position (Linux parameters)

Mirror cycle 752. Origin: Android `08945107`
(newest-delta audit Android `826b93c7..307bf43b`
54c/67f, pc `26b27d8e..49d214c5` 21c/13f, Apple
`f6036e23..7a24e974` 1c/6f): scale the horizontal
HUD anchor by aspect ratio in `touchPosition`,
guard non-finite anchors. Linux UnifiedHud had
anchor/pickRay but no ObjectGrab SurfaceInfo
touch position. Translated, not copied: Qt6
desktop mouse click, multi-window panes over
the base linuxX64/linuxArm64 C ABI. No protocol
behaviour invented.

## Decisions

- **D-C752-1 aspect-scaled anchor.** Result
  `(0, anchorY*aspect + localY, anchorZ + localZ)`,
  local by inverting the fit in orthographic view
  space. Same screen pixel, same y for every
  attachment point under the default transform.
- **D-C752-2 round-trip invariance.** Axes
  normalise by viewport height; a sample local
  point projected under any userScale, pan
  offsets and edge padding converts back to
  `anchorY*aspect+sampleY, anchorZ+sampleZ`.
- **D-C752-3 guards.** Non-finite anchor -> 0,
  click -> centre, invalid viewport -> 1x1,
  aspect floored 0.1, userScale clamped
  [0.05,10] x native 2.0, padding [0,0.35];
  every output finite, x always 0.
- **D-C752-4 consumer.** Qt objectName + KEY
  only (`hud_touch_position_status` /
  `shell.hud.touch_position_status`), polite
  AT-SPI, no focus steal; counters
  computed/guarded; teardown refuses.

## Defects not copied

Unscaled anchorY; non-finite anchor propagating
into SurfaceInfo; width-normalised x; English
literal labels.

## Pending (U-66)

Qt6/moc HUD click mount, base .so anchor/click
feed and catalogue keys are contract-only until
the base C ABI exports them. arm64 full suite CI
pending. #776 untouched. Queued: contributor /
filamat / fingerprint+breadcrumbs / @recvim=n,
remaining newest Android/pc/Apple deltas.
