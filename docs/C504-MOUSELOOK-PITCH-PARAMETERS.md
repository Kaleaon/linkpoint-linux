# C504 — Mouselook pitch parameters (Linux)

Mirror cycle 504 (Dec 12, 2026). Android delta
`8707335d..30a0456e` (10 commits, 31 files: PR #324
mouselook pitch, #358 overlay semantics, #362
phototools dismiss, #375 shell CSUB registry, #384
voice FGS). Slice: PR #324, merge `fad2e07f`, feature
`b81f166e5b22724d9d080a19e2242627731d46e1`, 4 files
(`CameraRig.kt` +62/−50, three tests +220/−9), read
exact via PAT `gh.py` (compare + commit + contents at
`30a0456e`, `GH_LIMIT=1000000`). #375/#384 are large
Android-shell/service slices and stay queued; #358/#362
likewise unmirrored this cycle. Credits cycle-415
CameraRig coupling — its stub resolvers are updated in
place, not duplicated. Camera-bookmark Linux leg still
owed separately; only its raw-restore pitch rule is
recorded here (D-C504-5), the bookmark surface is not
landed. Base untouched (U-67 in flight, no claim);
shared-core candidate: the conversion/orbit sign rules
belong in base commonMain when U-67 lands.

## Semantics (exact)

Orbit-family pitch is camera elevation (positive =
looking down); MOUSELOOK pitch is look elevation
(positive = looking up). PR #324 centralizes the sign
flip in the `mode` setter: leaving MOUSELOOK
`pitch = clamp(-pitch, -0.45, 1.42)`, entering
`pitch = clamp(-pitch, -1.2, 1.2)`, other/same-mode
sets untouched; zoom/pan/focus/enter*/toggle/cycle no
longer hand-negate. `orbit()` input is look-normalized
(`MOUSELOOK ? +delta : -delta`, clamp min −1.42 ML /
−0.45 else, max 1.42), drag is mode-uniform
`orbit(-dx*0.006, -dy*0.004)` outside FREE_PAN,
`captureCustomAngle` negates in MOUSELOOK so snap
restore keeps look direction, `copyFrom`/
`applyBookmark` restore mode+pitch raw, and
`applySitCamera(forceMouselook)` is idempotent.
Full decisions D-C504-1..7 and 9 defects-not-copied
(non-finite pitch, asymmetric-clamp loss, entry vs
orbit bound mismatch, same-mode no re-clamp, unclamped
bookmark pitch, capture mode change, FREE_PAN drag
untested, direct pitch writes, formatting churn) are
in `include/linkpoint_linux/MouselookPitch.h`.

## Linux contract

`MouselookPitch.h` (Qt-free policy) + C504 C ABI in
`linkpoint_base.h`/stub; the C415 resolvers
(orbit/drag/pan/zoom/enter*/toggle/cycle/snap/capture/
reset) now route every mode change through the one
conversion site. Qt translation: mouse drag and
keyboard mode keys call the same resolvers — no
shell-side sign flips; per-viewport rig state for
multi-window; pitch persisted only in capture/bookmark
raw forms (XDG config). Contract-only: Qt 6 /
Filament / base linux .so wiring pending, labelled.

## Verification

`tools/mouselook_pitch_harness.cpp` (Android vectors +
conversion matrix + C415 stub integration) and the
updated `camera_rig_coupling_harness` expectations;
counts in `docs/VERIFICATION.md` cycle-504 record.
No Qt build, no Filament compile, no live leg.
