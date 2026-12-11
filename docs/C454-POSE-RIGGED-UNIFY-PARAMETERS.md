# C454 — Pose coordination + rigged skinning unification (Linux parameters)

Mirror cycle 454. Target: Android PR #112 merge
`ea17f1bc7adc0f76b8274e2ca9ba13510a8869eb` (5 files,
+412/−630): "Unify pose coordination and rigged
skinning across Filament and GLES renderers". Read
exact via the PAT route (PR JSON + merge-commit file
patches, GH_LIMIT=1000000, uppercase GET).

## What PR #112 changed (pinned contract)

- **One coordinator**: `SharedAvatarPoseCoordinator`
  owns avatar/Animesh pose state for both renderers.
  `AvatarRenderer` (Filament) now delegates pose
  state, `updateJointOverrides`, `updatePoses` (both
  overloads), `refreshHiddenClassicSlots`,
  `attachmentWorldTransform`, `flattenBonePalette`,
  and `clear` to an owned coordinator; its duplicated
  `AvatarState`/`AnimeshState`, pose stepping, BoM/ARC
  helpers, and attachment math were deleted
  (AvatarRenderer +89/−506). `uploadBonePalette`
  reuses `coordinator.flattenBonePalette`.
- **Poser overrides in the coordinator** (was
  Filament-only): `@Volatile var selfPoserOverrides:
  Map<String, Quat>` with a change-detecting setter —
  on actual change it assigns and marks **every**
  tracked avatar state `overridesDirty`; an equal
  re-assign does not re-dirty. `processAvatar` passes
  `poserOverrides` to `AvatarRig.computePose` for the
  **local avatar only** (empty map otherwise), on both
  the frame-0 creation path and the stepping path.
  GLES `avatarPoseState` setter now forwards
  `AvatarPoser.toQuaternionMap(value)` into
  `avatarTracker.selfPoserOverrides` (change-detecting
  on the pose-state side too).
- **MESH-only Animesh**: indexed
  `updatePoses(scene: SceneStore, …)` now filters
  `scene.animeshObjects()` by
  `o.sculpt?.kind == SculptKind.MESH` before tracking
  (non-mesh Animesh is neither processed nor counted
  as seen), matching the list overload.
- **Unified rigged helpers**: `buildRiggedFaces`
  (was attachment/Animesh pair; pose owner = Animesh
  object itself else owner avatar; Animesh fallback
  pose clamps scaleZ to [0.5, 3], attachment fallback
  does not), `reskinRiggedIfNeeded` (was pair),
  WorldRenderer `buildRiggedOrStaticMeshDrawn`
  (isAnimesh = ownerAvatar == null; undecodable →
  missing-asset callback + null; rigged = skin +
  any rigged face; GPU faces when eligible else CPU;
  progressive-streaming priority = owner is self or
  dist < AVATAR_SKIN_DISTANCE) and
  `reskinRiggedIfWithinDistance` (limit = GPU-skin
  d² for GPU-skinned, CPU-skin d² otherwise;
  inclusive ≤).
- **JellyDoll reskin guard everywhere**: unified
  reskin order is skin → owner state → `if
  (st.jellyDolled) return` (**attachments only**;
  Animesh has no such guard) → applied-revision
  equality → reskin + stamp `appliedPoseRevision`.
  GLES gained the guard it was missing.
- **Tests** (+157): poser self-only + dirty marking +
  frame-0 application; indexed MESH filtering +
  JellyDoll tracking; source-parity (coordinator
  Filament/GLES-import-free, delegation present,
  duplicated classes/helpers absent, GLES poser
  wiring + JellyDoll guard present).

## Linux translation (decisions)

- **D-C454-1**: no avatar/renderer surface in `src/`
  yet (main/LoginDialog/SessionController only), so
  the exact decision logic lands Qt-free in
  `include/linkpoint_linux/PoseCoordination.h`
  (coordinator core with the exact setter semantics,
  reskin/build/distance/priority resolvers) + C454
  contract in `linkpoint_base.h` + stub +
  `tools/pose_coordination_harness.cpp`. One
  coordinator instance will own pose state in the
  future Qt6/Filament-Vulkan renderer; shell code
  delegates, never duplicates state.
- **D-C454-2**: Linux has no GLES renderer; the GLES
  poser-forwarding fix becomes a single-renderer
  rule — the shell's pose-state setter must forward
  the quaternion map into the coordinator, whose
  setter does the change detection + dirty marking.
- **D-C454-3**: the JellyDoll attachment-reskin guard
  is renderer-independent and pinned in the reskin
  decision order; Animesh stays unguarded.
- **D-C454-4**: GPU-skinning eligibility, materials,
  bone cap 255, and compaction are cycle 429's
  contract (`lp_gpu_skin_*`, docs/C429) — credited,
  not re-landed. This cycle unifies *coordination*,
  not skinning eligibility.
- **D-C454-5**: header stays Qt/Filament/GL-free (the
  purity PR #112's test pins on the coordinator), so
  the harness proves it with the system g++.

## Not mirrored (catch-up)

Qt6/Filament renderer wiring (no surface in `src/`,
no Qt 6 on this VM — build pending, not claimed);
live avatar/Animesh pose leg; base promotion of the
coordinator (U-67 in flight, base untouched).
