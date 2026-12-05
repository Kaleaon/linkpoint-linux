# .anim Joint Constraints — Linux Parameters (mirror cycle 175)

Mirror of Android remote main `e62cc9fb` ("feat(core): .anim joint
constraints — POINT/PLANE solver, player collection, rig FK apply
(Phase 1)", parent `d8dc1da7`; +729/−26, 5 files). The solver lives
in the Android trunk core, NOT in linkpoint-base — there is no
AvatarRig/computePose surface in base-seed and the base has NO
exported C ABI yet — so the Linux piece is a C ABI contract in
`include/linkpoint_base.h` (`LpAnimConstraint`,
`LpAnimConstraintApplication`, `lp_anim_constraint_weight`,
`lp_anim_constraint_clamp_rescale`,
`lp_anim_constraint_shortest_arc`, `lp_anim_constraint_applies`,
`lp_anim_pose_is_nonnull`, `lp_anim_constraint_decode_record`,
`lp_anim_constraints_solve`) plus this doc and
`tools/anim_constraints_harness.cpp`. Base-seed untouched (U-67 in
flight there; Session 2 flag blocks base-seed ops). No WORK-QUEUE
claim.

## 1. Model (from AnimConstraints.kt + AnimDecoder.kt + AvatarRig.kt + AnimationPlayer.kt + AvatarRenderer.kt, all read at e62cc9fb via the GitHub API)

- **Constraint record** (`KeyframeAnim.AnimConstraint`, decoded from
  an 86-byte record after the joint list, `numConstraints in
  1..64`): chain length u8, type u8, source volume (16-byte fixed
  string), source offset (3 LE floats), target volume (16-byte
  fixed string), target offset (3 LE floats), target direction
  (3 LE floats), ease windows (4 LE floats: easeInStart,
  easeInStop, easeOutStart, easeOutStop).
- **Types**: 0 = POINT (source volume pulled straight at the
  target point), 1 = PLANE (target projected onto the plane
  through the keyframed source position whose normal points from
  the target joint to the target point). Unknown types skipped.
- **Chain length is NOT inclusive of the source bone**: source
  `R_HAND` chain 2 = `R_LOWER_ARM` (elbow) + `R_UPPER_ARM`
  (shoulder). Chain index 0 is the source joint's parent, index
  `chainLength` is the root. Only 0..3 are applied (wiki: 4
  crashes the viewer, > 4 prevents the animation from playing).
- **Weight** is the constraint's own ease-window factor:
  `min(clampRescale(time, easeInStart, easeInStop, 0, 1),
  clampRescale(time, easeOutStart, easeOutStop, 1, 0))`, 0 before
  `easeInStart`, 0 after `easeOutStop` — including the viewer's
  quirk that `easeOutStop == 0` deactivates the constraint for
  any `time > 0` while the weight formula itself treats 0 as
  "no ease-out" (weight 1 at time 0). Mirrored exactly; the
  quirk is pinned, never "fixed".
- **Chain solve**: shear the chain toward the goal (each
  intermediate joint moves toward its keyframed position plus
  its fraction of the source-to-target vector), relax segment
  lengths with the viewer's verlet step (`JOINT_LENGTH_K = 0.7`,
  max 20 iterations, early exit when every acceleration is
  below `0.0005^2`), then rotate each chain joint root-down
  with a shortest-arc fixup so its child points at the relaxed
  position. The end joint keeps its pre-solve world
  orientation. A `chainLength == 0` constraint is positional
  only: the source joint's local position offset moves by
  `source_to_target * weight` in the source joint's parent
  space.
- **Skips**: `targetVolume == "GROUND"` (no ground in
  avatar-root space), unknown type, chain > 3, unreachable
  target (root-to-target distance × 0.95 slop exceeds the chain
  length), weight ≤ 1e-4, unknown source/target volumes.
- **Player collection**: `AnimationPlayer.evaluate` collects the
  live animations' constraints into `BlendedPose.constraints`,
  each paired with that animation's sample time — the shell's
  player must do the same flatMap, never re-time a constraint
  to the frame clock.
- **Rig apply**: `AvatarRig.computePose` solves AFTER the first
  FK pass and re-runs FK with the solved rotations/positions
  (the FK is re-run after each joint fixup, so the next fixup
  sees live values, exactly as the viewer's live joints do).
- **Renderer rule**: a constraints-only pose (no joint tracks)
  is non-null — `AvatarRenderer` treats it as a pose because
  its constraints solve in `computePose`.

## 2. Known deviations from the viewer (stateless first cut)

Carried verbatim from the trunk's file KDoc into the header
contract; the Linux solver must reproduce them, not improve
them:

1. The viewer smooths the reachability weight over frames
   (`mWeight` lerps 0.3/frame toward 1 when reachable, 0.1/frame
   toward 0 when not) and keeps the previous frame's
   intermediate positions in pelvis space (`mPositions`,
   `mFixupDistanceRMS`). Here the reachability weight applies
   immediately (1 / 0) and each frame starts from the keyframed
   pose — constraints are slightly stiffer frame-to-frame.
2. The viewer scales the relaxation iteration count by the
   character's pixel area (1..20); here it is always at most 20
   with the same early exit.
3. The viewer's `velocities` array is uninitialised stack memory
   on the first frame; here it starts at zero (the sane value).
4. The viewer requires every chain joint to have a joint-motion
   track in the animation. Here any rig joint may be a chain
   joint (the procedural locomotion pose supplies rotations the
   animation does not track).
5. A `chainLength == 0` constraint moves the source joint itself
   here. The viewer moves the END joint (the source joint's
   parent) and only when its joint state has POS usage (pelvis
   only in practice). The two agree on the source point's world
   delta; the rig has no parent above `mPelvis` and no
   POS-usage flags, so moving the source joint is the adaptation
   that preserves the delta.
6. `targetDir` / `mUseTargetOffset` are parsed but unused by the
   viewer's `applyConstraint` in this source version, so they are
   unused here too.

## 3. Linux parameters

- **Window**: resizable Qt 6 desktop window; the constrained
  pose renders in the Filament 3D view exactly like any other
  avatar pose — no separate constraint UI in this chunk.
- **Input**: keyboard-first (Tab/Enter/Esc); no pointer gesture
  drives a constraint. Constraints come from `.anim` assets,
  never from user input.
- **Config**: XDG layout (`~/.config/linkpoint/`); no new config
  key in this chunk — constraint behaviour is asset-driven, not
  a preference. If a future per-account constraint toggle is
  added, it lives in the per-account v1 settings file under
  `~/.config/linkpoint/`, never in a global file.
- **Device id**: per-install device id (as for login); the
  solver never sends a device id anywhere.
- **No Qt 6 on this VM**: no Qt compile; the harness is g++
  only. The Filament avatar draw that consumes the solved pose
  is specified, not built.

## 4. Test vectors (harness V-AC-1..V-AC-8; Android test values)

- **V-AC-1** ease windows (easeIn 1..2, easeOut 8..9): 0 at 0.5,
  0.5 at 1.5, 1 at 5, 0.5 at 8.5, 0 at 9.5; NULL → NaN.
- **V-AC-2** quirk (all ease times 0): weight 0 at t=0.5,
  weight 1 at t=0.
- **V-AC-3** clampRescale: 0.5 mid-window, clamps at both ends,
  degenerate zero-span maps to outMax iff value ≥ inMin.
- **V-AC-4** shortest arc: (1,0,0)→(0,1,0) gives z = w =
  0.70710677 and maps (1,0,0) onto (0,1,0); parallel gives
  identity; opposite maps (1,0,0) onto (−1,0,0); zero-length
  input gives identity; NULL out → −1.
- **V-AC-5** skip predicate: type 2, chain 4, GROUND target,
  and zero weight all do not apply; valid POINT chain-1
  applies at t=5; NULL → −1. Unknown volumes are the
  solver's skip (live leg L-AC-2).
- **V-AC-6** renderer rule: constraints-only pose is non-null;
  empty pose is null; rotations-only pose is non-null.
- **V-AC-7** decoder record: chain 2, PLANE, L_HAND → R_HAND,
  offsets (0.01, 0.05, 0) / (0.01, −0.05, 0), target dir
  (0, 0, 1), ease 0/1/9/10; NULL record/out → −1; chain-4
  record decodes (rc 0) but is not applied.
- **V-AC-8** solver entry points fail honestly `LP_NOT_LINKED`
  vs the stub (chain solve, chainLength-0 moves, unreachable
  target); NULL joint names / NULL applications / negative
  joint count → `LP_INVALID_ARGUMENT`. The chain FK used to
  build the solver inputs is checked for real: B sits at
  (2,0,0).

## 5. Live legs (wait on the .so link + a live session)

- **L-AC-1** chain solve end to end: source B at (2,0,0),
  target R + (0,2,0), chain 1 — root R rotates +90° about Z
  (z = w = 0.70710677), end joint A counter-rotates −90° so
  its world orientation is unchanged (identity), B lands at
  (1,1,0), √2 from the target.
- **L-AC-2** unreachable target (0,10,0) vs a 3 m chain applies
  nothing (rotations and positions both empty); unknown
  source/target volumes are skipped without touching the pose.
- **L-AC-3** chainLength-0 exact delta: source A at (1,0,0),
  target B at (2,0,0) → extra position (1,0,0) at weight 1,
  rotations empty.
- **L-AC-4** chainLength-0 parent-space conversion: root R
  rotated +90° about Z → world delta (0,1,0) becomes (1,0,0)
  in R's space; A lands at (0,2,0).
- **L-AC-5** end-to-end rig: left hand constrained at the chest
  (chain 2, reachable) ends closer to the chest than the
  unconstrained pose, deterministically (same result on a
  repeat call).
- **L-AC-6** PLANE projection: target projected onto the plane
  through the keyframed source position (normal from target
  joint to target point); degenerate normal (target joint at
  the target point) falls back to the source offset rotated by
  the source joint's world rotation, negated.
- **L-AC-7** player collection: a live animation carrying one
  constraint yields exactly one collected application with the
  animation's sample time (5 s) and the constraint's source
  volume.

## 6. Deliberately NOT declared

- No FK symbol of its own: the export runs FK internally after
  each fixup (the trunk's `runFk` closure) — there is no FK
  callback across the C ABI.
- No per-constraint state symbol (`mWeight`, `mPositions`,
  `mFixupDistanceRMS`): the first cut is stateless; stateful
  smoothing is a later chunk, decided with the base.
- No GROUND solver symbol: there is no ground in avatar-root
  space; GROUND is a skip, never a ground-plane fit.
- No `targetDir` / `mUseTargetOffset` behaviour symbol: parsed
  but unused, exactly as in the viewer.
- No `.anim` decoder symbol beyond the single constraint
  record: the full animation decode (joints, keys, loops) is
  base-side; the shell's observable end is the constraint
  record + the solver.
- No Filament/renderer symbol: the solved pose feeds the
  existing avatar draw path; no new draw call in this chunk.
- No constraint UI / preference symbol: constraints are
  asset-driven; any future toggle is a design decision, not a
  Linux invention.
