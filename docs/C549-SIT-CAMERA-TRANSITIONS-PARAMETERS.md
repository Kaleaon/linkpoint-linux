# C549 — Sit-camera transition clearing parameters (Linux)

Mirror cycle 549 (Dec 13, 2026). Target: Android PR #403
"Clear sit camera on mode, preset, custom angle, and
bookmark transitions", merge
`dfc728a056209ccd0f0655f4356333503387ab37`, head
`5b657651155cdb7504b6589c9b59d7c0c5cc7109`, base
`aaf71c4159af414b2926d3260ed380963ca9763c`, 2 files
+160/-0, read exact via PAT `gh.py` compare
`aaf71c41...518cac30` + `pulls/403` (GH_LIMIT=1000000,
uppercase) and `CameraRig.kt` at merge (blob
`035c4007d0ddd15c3075c180e16abe90cadf0df8`).

Identification: Android `aaf71c41->518cac30` since cycle
548 is five CI merges (#396/#397/#400/#401/#402) plus
#403, the only substantive app change. Base
`ecf69357->be4b4163` is a shared-core PR wave belonging
in base commonMain (U-67), not duplicated per shell, so
#403 is the target rather than the #279 fallback.

## Contract (`include/linkpoint_linux/SitCameraTransitions.h`)

`clearSitCamera()` (nulls sit eye/at offsets and seat
frame origin/rotation) is the first statement of nine
transitions: `focusOn`, `enterMovementFollow`,
`enterCameraOnlyOrbit`, `enterCameraOnlyPan`,
`toggleMouselook`, `cycleMode`, `snapToPreset`,
`snapToCustomAngle`, `applyBookmark`. Transition bodies
are otherwise exact: focus distance cap 48 (not rig max
64) then RLVa clamp; mouselook exit distance floor 4.5
then clamp; cycle order ORBIT→FOCUS→FREE_PAN→MOUSELOOK
→ORBIT; preset table BEHIND/SHOULDER/FRONT/LEFT/RIGHT/
OVERHEAD with coupled/decoupled routing; bookmark
focus/free kept only in FOCUS/FREE_PAN; mode-setter
pitch flip across MOUSELOOK. The Android test vector
(avatar 128,128,25; eyeOff 0,10,4; atOff 0,2,1; seat
140,132,26 yaw +90°) is reproduced: every transition
clears all four sit fields and the ORBIT pose equals a
fresh rig's.

Credits: c541 ParentFrame `SitCamera` (reused), c504
mouselook pitch, c525 camera bookmark, c415 camera-rig
coupling, c533 sit latch.

## Linux parameters (translation, not copy)

Qt6 desktop: rig lives on the GUI thread of the owner
window in a resizable multi-window shell; transitions
bind to menu/toolbar actions and keyboard shortcuts
(mouse+keyboard); each window clears only its own sit
camera; mode changes announce once via AT-SPI from the
owner window; sit state is per-session simulator data,
never persisted to XDG config. Filament Vulkan viewport
consumes `resolveMono` per frame after the seat-frame
update (c541 order).

## Defects not copied (8)

1. Direct `mode=` assignment retained sit camera →
   Linux user-path `setMode()` clears; internal bypass
   only for `applySitCamera`/`copyFrom`.
2. `applyBookmark` raw `_mode`/pitch → pitch clamped to
   destination mode range.
3. Clear-first non-atomic on non-finite input → validate
   first, reject atomically, sit camera untouched.
4. Stale seat frame pairing with later offsets → frame
   updates only while armed; re-apply clears old frame.
5. Already-FREE_PAN entry kept stale `focusTarget` →
   cleared every pan entry, `freeOffset` preserved.
6. `cycleMode` FOCUS/FREE_PAN steps left
   `lockedYawOffset` armed → cleared every step.
7. Preset locked offset raw vs custom wrapped → both
   wrapped.
8. Focus cap 48 vs max 64 undocumented → pinned as
   `kFocusMaxDistance` with clamp order tested.

## Pending

Contract only. Qt6 action/key wiring, base linuxX64/
linuxArm64 `.so` linkage and live-grid sit behaviour are
U-66 pending, labelled. Transition table is a base
commonMain candidate (U-67 note only); base untouched.
