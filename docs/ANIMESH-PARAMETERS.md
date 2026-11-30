# Linux parameters for the U-58 Animesh shell side

Target contract for the Animesh shell remainder, written against
linkpoint-base U-58 (main `2fe32317`, local `9942442`, tree
`6799cbda`). The base side is DONE and read-only; this document is
what the Linux shell must do once the base `.so` lands. Nothing here
is implemented yet — the C ABI declarations live in
`include/linkpoint_base.h` (§ Animesh) and the harness
`tools/animesh_harness.cpp` proves only the header/request shape
against the labelled stub. No live animesh is drawn, culled or
costed by this cycle.

## What the base already owns (do not re-implement)

- Detection: linkset root's `0x70` extended-mesh flag (single LE
  U32, `LLExtendedMeshParams`, official viewer `llprimitive.cpp` @
  `cf586871` :2273-2285). Store flips on the root flag only; an
  ObjectAnimation naming an object is the pose feed, never the
  detector.
- Pose feed: ObjectAnimation (High 30) consumed internally by
  `ViewerSession.onMessage` into the subject-generic AnimationPlayer
  keyed by the object id. The shell has no feed call.
- Cost: attached roots cost as control avatars (ARC +1250 base term
  + 1000 surcharge, goldens 2770) and join the owner's total, never
  the attachment list; in-world animeshes carry their own control
  cost with no avatar total. The U-57 only-myself filter exempts
  them.
- Settings shape + defaults: `allowLeftClick=false`,
  `maxLegalOffset=3.0`, `maxLegalSize=64.0`, `debug=false` — the core
  owns the shape, the shell persists the values.

## Settings UI placement (Linux parameters)

- Animesh settings live in the Preferences dialog, under a
  **Graphics → Animesh** page (Qt Widgets, same dialog as the
  render settings), not in the login dialog and not in a floating
  panel. Keyboard-first: full Tab order, Enter applies, Esc cancels.
- Four controls, one per base field: "Allow left-click on animesh"
  checkbox; "Maximum legal offset (m)" spin box, default 3.0;
  "Maximum legal size (m)" spin box, default 64.0; "Animesh debug
  output" checkbox. Values persist in `~/.config/linkpoint/`
  (QSettings `Linkpoint` / `Linkpoint Viewer`) and are pushed to the
  base via `lp_animesh_set_settings` on apply; on startup the shell
  reads them back with `lp_animesh_get_settings` and restores the
  page. Defaults come from the base, never hard-coded in the shell.
- Enforcement is shell-side: the settings gate what the shell does
  with an animesh (see below), the base does not police the shell.

## Control-avatar draw decision

- The 3D view (Filament on Vulkan, once it lands) draws an animesh
  root as a control avatar, not as a static object: rigged mesh
  deformed by the current pose. Per frame, for each known root
  (`lp_animesh_is_animesh`):
  1. If the rig is unresolved, call `lp_animesh_request_rig` once
     (local id of the root or any child); until it resolves, draw the
     root mesh unposed, unculled.
  2. Pull the pose with `lp_animesh_pose_count` /
     `lp_animesh_pose_joint` and skin the root mesh with it.
  3. Read the render decision through the base's
     `renderDecisionFor` surface (the control avatar's own cap can
     fire — `complexityFor` falls back to the control-avatar map):
     a hidden control avatar is not drawn, exactly like a hidden
     avatar. The U-57 hiding modes never hide an animesh (only-myself
     exempts them; `RenderAvatarFriendsOnly` "does not affect inworld
     control avatars (animeshes), nor self").
- A killed linkset child does not recompute the cost (same staleness
  class as U-57's attachment kills) — documented, not worked around.

## Bounds culling hook

- Per frame, before drawing a resolved animesh, call
  `lp_animesh_bounds`. On success (0), cull against the returned
  pose-aware AABB in the animesh's local space (transformed to world
  by the root's transform). On 1 (mesh not arrived / rig unresolved)
  draw UNCULED — never cull on a stale or absent bound. On -1
  (unknown root) treat as a non-animesh object.
- The bound is exact for the current pose, so it is recomputed per
  frame the animesh is visible; the shell must not cache it across
  pose changes.

## U-57 warning bar — animesh line

- The U-57 complexity warning bar (shown when an avatar exceeds its
  render cap) gains one animesh line, in plain words, when the
  over-budget avatar's total includes a control-avatar component:
  e.g. "Includes an animesh (control avatar) costing N ARC."
  The number N comes from `lp_animesh_control_cost` for the
  offending root; when the cost is -1 (not computed yet) the line
  reads "Includes an animesh (cost not computed yet)." — never a
  guessed number.
- The line appears only for the attached-root case (the root joins
  its owner's total); an in-world animesh's own cap fires on its own
  warning, with its own cost.

## Verification owed (once the .so lands)

1. Harness against the real `.so`: settings round-trip, rig request
   on a scripted animesh, pose/bounds non-null, control cost 2770
   golden on the scripted attached root.
2. Live leg vs local OpenSim (`http://127.0.0.1:9000/`): the grid
   sends no `0x70`, so the negative holds (store empty after login);
   scripted object traffic proves detection, the ObjectAnimation feed
   and the cost — mirroring the base's own live leg.
3. Qt 6 build of the Preferences page on a machine with Qt 6 (no Qt
   6 on this VM; disk at the 55 GB floor — no downloads).
