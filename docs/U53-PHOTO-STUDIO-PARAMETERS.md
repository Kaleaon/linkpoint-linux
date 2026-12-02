# U-53 Photo studio / poser — Linux parameters

Core: LANDED in linkpoint-base remote main `64bf57bc` (Nov 30, 2026;
suite 955 -> 986, +31: 20 PoserTest + 6 PhotoToolsTest + 5
PoserSessionTest; live legs A+C green against the local OpenSim).
Verified present on current remote base main `f251ca87` (blob SHAs
match the local base-seed files exactly): `scene/Poser.kt` blob
`e5fb34e0`, `scene/PhotoTools.kt` blob `e441724b`,
`ViewerSession.kt` blob `1188ea69`, `scene/Math.kt` blob `6648392c`,
`scene/AnimationPlayer.kt` blob `e681c7c2`,
`scene/AvatarSkeleton.kt` blob `ca94e799`. Survey: Apple loop
session 293 (full Firestorm poser read — six files, 2,094 lines @
`4c731f55`). Design §14 U-53.

Linux: C ABI contract in `include/linkpoint_base.h` ("Photo studio /
poser (U-53)" section) + `tools/photo_studio_harness.cpp` + stub
extension + CMake target (mirror cycle 53). The 26 counted session
verbs are PROPOSED-ONLY — the freeze moves 244 -> 270 standalone /
254 -> 280 standing order until the U-53 C-ABI claim freezes them.

## 1. What the core gives the shell

- **The poser** (`Poser` / `PoserSession` / `JointOverride` /
  `MotionState`): an override map over the AnimationPlayer
  pose-map level (survey F293.1) — NOT an additive-motion blender
  extension (the base has no additive concept) and NOT a motion fed
  to the player. Each joint keeps a base (the live joint's blended
  rotation/position, falling back to the skeleton rest pose) and a
  delta the user edits: target rotation = delta * base, target
  position = delta + base, target scale = delta + baseScale
  (Firestorm's `FSJointPose` shape). `Poser.posedPose` applies the
  map; the session's U-31 bounds verbs (`avatarSpatialExtents`,
  `riggedAttachmentBounds`) read the posed map, so a posed avatar
  culls by its posed bounds and rigged-attachment skinning flows
  through `SkinningBounds` with no further plumbing. While the
  subject is not being posed, `posedPose` returns the player's map
  unchanged — the same map, byte-identical.
- **Interpolation** (Firestorm's `FSPosingMotion`): exponential,
  time constant 0.25 s, snap when the residual is below 1e-6. A
  first call (or a clock jump) applies the target outright. A 300 ms
  wait is only ~70% converged — live probes must settle ~4 s. There
  is NO tick symbol: the shell samples `lp_poser_pose` once per
  frame and the core computes the approach from the previous sample
  time.
- **The bone table**: `AvatarSkeleton.BONE_TABLE`, 133 bones incl.
  the 30 finger bones (`mHand<Index|Middle|Ring|Pinky|Thumb><1|2|3>
  <Left|Right>`), plus collision volumes. `isKnown` = bone names +
  collision-volume names. The table lives in the core — there is NO
  bone-table symbol in the C ABI; the shell's bone picker lists
  names from §2 below. Unknown joint names are REFUSED (false),
  never stored.
- **Mirror / clone / swap** (Firestorm's `mirrorRotationFrom` /
  `cloneRotationFrom` / `swapRotationWith`): mirror reflects the
  source's target rotation (x and z quaternion components negated,
  exactly `FSJointState::reflectRotation`) and stores the delta
  that reproduces it against the target's base; clone copies the
  target rotation; swap exchanges two joints' target rotations. The
  target keeps its own position/scale deltas.
- **Undo / redo**: WHOLE-MAP snapshots (not Firestorm's per-joint
  deque), bounded to 64 entries (oldest drop). **T-pose CLEARS the
  undo queue** (Firestorm: a T-pose is a fresh start, not an edit).
  T-pose poses every bone at its rest rotation (rotations only,
  collision volumes untouched); the delta per bone is
  `rest * inverse(base)`.
- **Scale**: overrides are SAVED but NOT rendered (stated, not
  hidden) — `JointPose` carries rotation plus an optional position,
  no scale channel. A scale override is stored and saved (dropping
  it would corrupt a round-trip) but does not change the rendered
  pose until a scale channel lands in the pose map. There is NO
  scale-render symbol.
- **Pose save / load** (survey F293.2): an LLSD record, always a
  DELTA save — the overrides ARE deltas, so the record holds only
  the user's novel work. Form (`Poser.savePose`, versioned):
  `{ "format": "linkpoint-pose", "version": 1, "delta_save": true,
  "joints": [ { "name": ..., "rotation": [x, y, z, w],
  "position": [x, y, z], "scale": [x, y, z],
  "zero_base": false } ... ],
  "motion_states": [ { "motion": "<uuid>",
  "last_update_time": ..., "capture_order": 0,
  "in_layer_order": 0, "joint_numbers": [] } ... ] }`.
  Joints with no override are absent; rotation / position / scale
  are optional when absent. Only the LLSD-XML TEXT crosses the ABI
  — there is NO pose-file I/O symbol; the shell persists the string
  per account under `~/.config/linkpoint/poses/`. Load: a record
  without a `version` is read as a LEGACY ABSOLUTE pose
  (Firestorm's pre-format-version-4 rule); version 1 is read as
  deltas; any other version, a wrong format, or a malformed
  joint/motion entry fails the WHOLE load and applies nothing;
  unknown joint names are SKIPPED, not failed. The load is one
  undoable change.
- **Motion-state capture** (Firestorm's
  `FSPoseState::captureMotionStates`): one `MotionState` per playing
  animation, `lastUpdateTime` = how long it had played (from
  `AnimationPlayer.playingStartedAt`), `captureOrder` 0,
  `inLayerOrder` = play order; an empty `jointNumbersAnimated`
  means all joints. The capture replaces any earlier one; it is
  what `savePose` writes. `startPoseAnimations` starts the loaded
  pose's captured animations on SELF ONLY, as one batched
  `AgentAnimation` message; no-op when no motion states are
  captured, or when not connected.
- **Presets**: NAMED SAVED POSES in-session (no invented joint
  angles): save/load/delete by name, blank names refused. The core
  holds no files — the shell persists them per account (same store
  as the pose files).
- **Legacy pose-as-animation** (Firestorm's `FSPose::setPose`):
  `setLegacyPoseAnimation` stops the old pose animation, then
  starts the new one, as ONE batched `AgentAnimation` message;
  null clears the pose (stops it, `FSPose::stopPose`). No-op when
  the requested pose is already the current one.
- **Wire: NONE for the poser itself** — it sends only ordinary
  `AgentAnimation` START/STOP.
- **Photo tools** (`PhotoSettings`): a TYPED SETTINGS MODEL the
  shell's Filament post-processing consumes (no rendering in core).
  Every field is nullable: null means "not overridden — the shell
  leaves its own default alone". Nothing here invents a Filament
  default value; the defaults live in the shell's Filament options.
  DoF = `DepthOfFieldOptions` + `Camera::setFocusDistance`; lens
  flare = `BloomOptions.lensFlare`; vignette = `VignetteOptions`;
  B&W = color-grading saturation 0.0 in LINEAR space; shadow
  distance = `LightManager::ShadowOptions.shadowFar` + the three
  `cascadeSplitPositions` as fractions of `shadowFar`, INDEPENDENT
  of the camera far plane / draw distance (survey F293.4). Motion
  blur has NO Filament 1.81.0 built-in (survey F293.3): the setting
  is carried so a shell can implement it with a custom post-process
  material (velocity buffer); a shell with no such material ignores
  it. Default off. There is NO motion-blur implementation symbol
  and NO Filament/renderer symbol in this section.
- **Math**: `Quat.conjugated()` / `inversed()` (`Math.kt`); a zero
  quaternion inverts to IDENTITY, never NaN.
  `AnimationPlayer.playingStartedAt()` feeds the capture.

## 2. Qt 6 consumption (Linux parameters)

- **Poser window**: a resizable child window (Qt 6 `QDialog` /
  dock widget), keyboard-first (Tab/Enter/Esc; arrow keys nudge
  the selected joint's rotation; `Ctrl+Z` / `Ctrl+Shift+Z` undo /
  redo; `T` T-pose with a confirm step — T-pose clears undo).
  Bone picker: a tree grouped by the skeleton groups (Torso,
  Spine, Legs, Arms, Hands, Face, Wings, Tail, Extra) listing the
  `BONE_TABLE` names — `mPelvis`, `mChest`, `mHead`, `mShoulderLeft`
  / `mShoulderRight`, the 30 finger bones
  (`mHandIndex1Left` … `mHandThumb3Right`), and the rest — plus
  collision volumes where the core names them. The picker NEVER
  invents a name: a name the core refuses (`lp_poser_set_bone_
  override` returning `LP_INVALID_ARGUMENT`) is a picker bug, not
  a core bug.
- **Pose files**: per account, `~/.config/linkpoint/poses/<name>.
  llsl` (the LLSD-XML text from `lp_poser_save_pose_text`, written
  verbatim — the shell never re-serialises it). Presets live in the
  same store: `~/.config/linkpoint/poses/presets/<name>.llsl`.
  The shell reads the file text and hands it to
  `lp_poser_load_pose_text`; a file that is not a pose record is
  reported as corrupt and nothing is applied (the core's whole-load
  failure, surfaced, never partially applied).
- **Presets**: a preset picker (name list + Save / Load / Delete);
  blank names refused at the UI (the core refuses them too).
  Presets are per account; the in-session store is a cache of the
  files, never the source of truth.
- **Legacy pose animation**: a UUID field + Set / Clear; the
  currently started pose (if any) is shown from
  `lp_poser_legacy_animation`. Setting the same UUID twice is a
  no-op (the core no-ops it).
- **Motion states**: after a load, the captured motion states
  (`lp_poser_motion_states_json`) are shown in the poser window;
  a "Play captured motions" button calls
  `lp_poser_start_pose_animations` (self only; no-op when empty
  or disconnected — the button stays enabled and reports the
  no-op, it does not fake a play).
- **Photo-tools panel**: a Settings section (Photo studio) with
  one group per effect, each with an enable checkbox + its fields
  (DoF focus distance in metres, cocScale, max aperture diameter,
  ring count, max CoC; flare starburst / ghost count / spacing /
  halo thickness / radius / threshold / chromatic aberration;
  vignette mid-point / roundness / feather / colour; B&W on/off;
  motion blur on/off + strength; shadowFar in metres + three
  cascade split fractions). Every field has a "default" (unset)
  state — unset means the shell's Filament default applies, and
  the panel shows which fields are unset. Validation mirrors
  `lp_photo_tools_validate` (the core's init-block rules) and runs
  in the panel before `lp_photo_tools_set` is called; an invalid
  value is refused at the field, never sent.
- **Filament consumption** (specified, not built — no Filament on
  this VM): DoF focus distance -> `Camera::setFocusDistance` +
  `DepthOfFieldOptions` (cocScale, maxApertureDiameter, ring
  counts, max CoC); lens flare -> `BloomOptions.lensFlare`
  (starburst, ghostCount, ghostSpacing, haloThickness, haloRadius,
  haloThreshold, chromaticAberration) — flare requires bloom on;
  vignette -> `VignetteOptions` (midPoint, roundness, feather,
  colour, linear RGB); B&W -> color-grading saturation 0.0 in
  LINEAR space (not sRGB); shadow distance ->
  `LightManager::ShadowOptions.shadowFar` + `cascadeSplitPositions`
  — decoupled from draw distance, so changing draw distance never
  moves the shadow far plane; motion blur -> a CUSTOM post-process
  material (velocity buffer) — there is NO Filament built-in, so
  the panel's motion-blur group carries the honest note "custom
  material required; ignored until it lands" and defaults off.
  The posed map from `lp_poser_pose` feeds the Filament avatar
  joints (rotation + optional position per joint; scale deltas
  are NOT passed to the renderer — there is no scale channel).
- **XDG config**: pose/preset files under
  `~/.config/linkpoint/poses/` (per account); photo-settings
  persistence is per account in the same settings store as the
  other U-53-adjacent sections (key `photo_tools`, LLSD form —
  the exact file shape is the shell's, the values are the
  `LpPhotoTools` struct). No new global key is invented here.
- **Status-bar diagnostics**: "Posing <subject>" while a session
  is live; the posed-joint count; undo depth (0–64); the T-pose
  clear is logged as a fresh start, not an edit.

## 3. Rules the shell must not break (pinned)

- Scale is saved, never rendered. Do not pass scale deltas to the
  renderer, and do not drop them from the save record.
- A 300 ms sample is ~70% converged. Live probes settle ~4 s;
  never assert a posed value before it has settled.
- Undo is whole-map, bounded 64, T-pose clears it. The shell's
  undo button undoes the last CHANGE (one call = one snapshot),
  never one joint.
- Identity delta clears the entry. An override that becomes
  identity (and is not zero-base) disappears from the map.
- Unknown joint names are refused, never stored. The picker lists
  only core names.
- Mirror negates the x/z quaternion components. Do not mirror by
  negating y, and do not mirror positions.
- zero-base is rotation-only. It never changes position/scale.
- Absent `version` loads as absolutes, version 1 as deltas,
  anything else fails the whole load. A failed load applies
  NOTHING — never a partial pose.
- Unknown joints on load are skipped, not failed; a
  present-but-malformed channel fails the whole load.
- Presets are in-session only in the core. The files are the
  persistence; the session store is a cache.
- The legacy pose path is stop-old-then-start-new in ONE batched
  `AgentAnimation` message. Never send the start before the stop.
- `startPoseAnimations` is self-only and no-ops when disconnected
  or empty. Never call it for another avatar.
- Motion blur has no Filament built-in (custom material, default
  off). Never claim the effect is live without the material.
- `shadowFar` is decoupled from draw distance. Never tie the two
  sliders together.
- Cascade splits are ascending fractions in (0, 1). Never accept
  0, 1, or a non-ascending triple.
- B&W is saturation 0.0 in LINEAR space. Never apply it in sRGB.
- `posedPose` returns the same base map while not posing. The
  shell must not copy or re-key the map in that case (bounds stay
  byte-identical).
- `Quat.inversed()` of a zero quaternion is IDENTITY, never NaN
  (the stub matches the core here).
- `lp_poser_undo` / `lp_poser_redo` return `LpStatus`, not a
  boolean: the core returns a boolean (false = nothing to undo),
  and the C-ABI claim may split these into a boolean form. Until
  then the shell distinguishes "undid" from "nothing to undo"
  only through a following `lp_poser_pose` read.

## 4. Follow-up (NOT this chunk)

- BVH export (survey O293.5 — the per-joint `zeroBase` flag is
  carried so the BVH zero-base intent round-trips).
- Orbit camera (survey O293.3 — overlaps U-61/U-66).
- Snapshot / readback seam (the seam for taking the photo itself
  is shell-side; no core contract yet).
- A scale channel in the pose map (until it lands, scale is saved,
  not rendered).
- The Qt 6 poser window, bone picker, preset picker, photo-tools
  panel, and Filament post-processing consumption — specified in
  §2, not built.
- The boolean form of undo/redo (C-ABI claim's call).
- The `lp_poser_pose` JSON shape is the shell's readout form; a
  per-joint `lp_poser_joint_pose` accessor is a claim decision,
  not this chunk's.

## 5. Vectors (base vectors, adapted to the shell)

From `PoserTest` (20) + `PhotoToolsTest` (6) + `PoserSessionTest`
(5) — the harness ports the stub-computable ones; the rest are
real-.so checks:

- **T1** interpolation factor: 0 at dt=0, 1-e^-1 at 0.25 s,
  ~0.6988 at 0.3 s (the 300 ms trap), ~0.9817 at 1 s, ~1 at 4 s,
  1 at infinity (first call), 1 at NaN (clock jump).
- **T2** snap: residual < 1e-6 snaps — not snapped at 3.0 s
  (e^-12 ~ 6.1e-6), snapped at 3.5 s (e^-14 ~ 8.3e-7).
- **T3** mirror: identity mirrors to identity; Z+90 mirrors to
  Z-90; mirroring twice returns the original.
- **T4** delta-for: target * inverse(base) — Z90 over identity
  is Z90, Z45 over Z45 is identity, Z90 over Z45 is Z45; a zero
  base inverts to identity, never NaN.
- **T5** target rotation: delta * base, or delta when zero-base.
- **T6** bone identity: rotation/position/scale deltas break it;
  zero-base alone does not.
- **T7** photo defaults: everything off / unset, validates LP_OK.
- **T8** photo validation boundaries: focusDistance 0 valid,
  -0.5 invalid; maxApertureDiameter 0 invalid; ringCount 0
  invalid; haloThreshold 1.0 valid, 1.5 invalid; roundness -1.0
  valid, 1.5 invalid; motion-blur strength 1.0 valid, 1.5
  invalid; shadowFar 0 invalid; cascade splits 0.1/0.5/0.9 valid,
  non-ascending / 0.0 / 1.0 invalid; absent fields never
  validated.
- **T9** empty pose text: the `linkpoint-pose` v1 record with no
  joints and no motion states, byte-for-byte (Llsd.toXml order:
  format / version / delta_save / joints / motion_states).
- **T10** session verbs fail honestly vs the stub (LP_NOT_LINKED);
  argument errors are LP_INVALID_ARGUMENT; `is_posing` is -1
  with no session.
- **T11** (real-.so) live leg A: shoulder 90-degree override
  moves the posed map and the spatial extents (max z 2.061 ->
  2.414); T-pose returns the avatar to its rest extents exactly;
  save -> clear -> load round-trips the chest override; preset
  save/load/delete; legacy pose animation START then STOP on the
  wire; photo settings held (DoF focus 3.5 m, shadowFar 200 m).
- **T12** (real-.so) live leg C (native): a real AgentAnimation
  START then STOP of the pose animation (SIT_GENERIC) from the
  tester's live circuit, then the restore.

## 6. Live legs (not claimed)

- **L1** V1–V10 (see the harness header): interpolation
  convergence live, T-pose rest extents, save/clear/load
  round-trip, preset save/load/delete, legacy animation
  START/STOP on the wire, motion-state capture + batched start,
  photo settings held, bounds verbs read posedPose,
  mirror/clone/swap on a live pose, undo/redo across a whole-map
  snapshot with the 64-entry bound.
- **L2** Pose file round-trip in the real
  `~/.config/linkpoint/poses/` layout (write, reload, load a
  legacy absolute record, load a corrupt record — nothing
  applied).
- **L3** Filament consumption: DoF focus + lens flare + vignette
  + B&W + shadowFar + cascade splits applied to a live 3D view;
  custom motion-blur material (when it lands).
- **L4** Qt 6 poser window + bone picker + preset picker +
  photo-tools panel + keyboard-first controls, on a machine
  with Qt 6.

All four wait on the `.so` + a live session + the Filament 3D view.
The sim's AvatarAnimation echo is unproven live in this sandbox
(the core's own honest limit, carried here).

## 7. Decisions + gaps (this chunk)

- **D-U53-L1** — the bone picker lists names from this doc's §2
  groups; the core owns the table and refuses unknown names, so
  the picker never needs the table itself.
- **D-U53-L2** — pose/preset files are the LLSD-XML text written
  verbatim (`~/.config/linkpoint/poses/<name>.llsl`,
  presets under `poses/presets/`); the shell never re-serialises.
- **D-U53-L3** — `lp_poser_pose` returns the posed map as JSON
  text (the shell's readout form); a per-joint accessor is a
  claim decision.
- **D-U53-L4** — `lp_poser_undo` / `lp_poser_redo` stay
  `LpStatus` in this chunk (the core returns a boolean); the
  claim may split them into a boolean form.
- **G-U53-L1** — the boolean form of undo/redo is undecided
  (claim's call).
- **G-U53-L2** — per-joint `lp_poser_joint_pose` accessor is
  undecided (claim's call).
- **G-U53-L3** — the photo-settings file shape (key
  `photo_tools`, LLSD form) is the shell's; the values are the
  `LpPhotoTools` struct.
- **G-U53-L4** — the custom motion-blur post-process material
  does not exist yet; the panel notes it honestly and defaults
  off.
- **K-U53-1** — scale is saved, never rendered (core KDoc,
  stated not hidden).
- **K-U53-2** — the 300 ms / ~70% convergence trap (live probes
  settle ~4 s).
- **K-U53-3** — T-pose clears undo (Firestorm behaviour, kept).
- **K-U53-4** — `Quat.inversed()` of a zero quaternion is
  IDENTITY (Math.kt:39-45); the stub matches.
- **K-U53-5** — the empty pose LLSD form is byte-pinned in the
  header KDoc, the stub, and the harness (T9).
