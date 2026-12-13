# C541 — Parent-frame handling (Linux parameters)

Mirror cycle 541: Android PR #341 "Fix parent-frame handling
across SceneStore, CameraRig, and ViewerSession" (merge
`1adc38c3ebf3a47c5223740012cf4d35113b436c`, head
`dd4f72c073d3b104452777da2d395bfaa0ca6793`, base
`fea8865c9b9f31272fa3ee10196a6c05cac631ca`, 9 files +386/-81,
read exact via PAT `gh.py` GET pulls/341+files
GH_LIMIT=1000000 uppercase; SceneStore.kt at merge for
constants). The brief's `aaf71c41` head note does not match
the PR head — recorded in STATE.md; identity verified by
merge commit and title. Contract:
`include/linkpoint_linux/ParentFrame.h` (D-C541-1..8),
harness `tools/parent_frame_harness.cpp`. Qt-free; live
Qt6/base .so/grid wiring remains U-66 — contract-only,
labelled honestly. Base untouched (U-67 in flight); the
kinematics gate and `resolveAvatarWorldPosition` are shared
candidates for base commonMain, noted only.

## The three fixes, translated

1. **No double-extrapolation (D-C541-1..4).** Linear
   dead-reckoning is root-only (`parentId == 0`, strict
   `> 1e-6` squared-epsilon on velocity or acceleration).
   Sims echo vehicle linear kinematics onto seated avatars
   and child prims; extrapolating parent and child
   double-advances the child. Angular dead-reckoning
   survives parenting for non-avatar children (spinning
   wheels/propellers) but not seated avatars. One gate
   predicate serves interpolation, motion-state recording,
   and active-mover pruning. dt clamps to [0, 0.5 s];
   world transform composes up the chain (missing parent
   or depth > 8 → none). Active-mover count and the
   per-frame update set (movers + descendants to depth 8)
   are different questions: the seated avatar is not a
   mover but is updated via its parent.
2. **Scripted sit camera in the seat frame (D-C541-5..7).**
   The rig holds a live seat origin/rotation, updated each
   frame from the parent's interpolated world transform
   before pose resolution, cleared on stand-up the same
   frame, cleared with the offsets by `clearSitCamera`
   (including the force-mouselook path), preserved by
   `copyFrom`. Eye/center = seat origin + seat rotation
   applied to the `AvatarSitResponse` offsets, falling back
   to avatar position + identity when no frame is set;
   zero at-offset looks at the head; stereo centres on the
   mono sit pose. Linux: rig state on the GUI thread,
   updated from the Filament Vulkan render tick, no XDG
   persistence (per-session state), keyboard/mouse camera
   controls unchanged.
3. **Seated-avatar world coordinates (D-C541-8).**
   `resolveAvatarWorldPosition` composes the scene parent
   chain first and falls back to coarse nearby coordinates
   only when the scene object or chain is missing.
   Distance, autopilot follow, follow gate, and teleport
   all consume it — never raw local position (a seated
   target's local `(0,0,0.5)` is not near the origin).

Android vectors reproduced exactly in the harness: vehicle
(100,50,25) v=(12,0,0) a=(4,0,0), seated avatar local
(0,0,0.5) with echoed kinematics → world (103.125,50,25.5)
at dt=0.25, zero drift, mover count 1, update set {200,201};
wheel child → (43,20,22), yaw π/8, mover count 2; seat
(180,90,25) yaw +90°, eye offset (−3,0,1.5), at offset
(1,0,0.8) → eye (180,87,26.5), center (180,91,25.8);
seated target resolves (180,90,25.5), distance 10.0 m from
(170,90,25.5), orphan falls back to coarse (210,120,40).

## Origin defects not copied (8)

Teleport coarse-z clamp dropped by the shared helper (kept
at the teleport consumer); partial sit frame silently mixing
seat origin with identity rotation (rejected, previous frame
kept); non-finite frame/offset propagation (rejected);
static `worldTransform` rotation unnormalised while the
interpolated path normalises (both normalised); depth
off-by-one between compose (>8 after increment = 9 links)
and descendant expansion (8) — one pinned
`kMaxParentDepth = 8`; source-string wiring test (harness
tests behaviour); coarse fallback without provenance
(position carries a Scene/Coarse source tag); divergent
second kinematics predicate (exactly one gate).
