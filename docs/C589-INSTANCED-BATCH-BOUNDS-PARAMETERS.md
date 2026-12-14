# C589 — Instanced batch bounds + kinematic exclusion (Android PR #694, Linux parameters)

Android PR #694 (merge `a2f1efe7`, head `88bcb89f`, base
`764e98e0`, 2 files +205/-49) fixes frustum culling and
projector-shadow synchronisation when batched or kinematic
prims move. macOS landed the same contract in cycle 588
(`640b21ce`); this is the owed Linux leg, translated to
Linux parameters, not copied from either shell. No prior
Linux static-instancing contract existed.

Linux expression (C++ Qt 6, Filament on Vulkan, contract-only;
Qt build and base linux `.so` proof U-66 pending), in
`include/linkpoint_linux/InstancedBatchBounds.h`:

- Eligibility: a prim with any non-zero velocity,
  acceleration, or angular velocity is excluded from static
  hardware instancing and stays on an individual drawn
  entity, atop the existing avatar/non-prim,
  owner-avatar/attach-root, flexible, animesh, water-hidden,
  enabled texture-animation, and media-face exclusions.
- Each batch member stores a bound radius parallel to its
  transform: `sqrt((|sx|hx)^2+(|sy|hy)^2+(|sz|hz)^2)` from
  absolute scale and the shared local half extents, floored
  at 0.05 (rotation-invariant, conservative sphere).
- The batch axis-aligned bounding box is the union of the
  member spheres (translation ± radius), centre + half
  extents floored at 0.05, applied through Filament's
  `setAxisAlignedBoundingBox` on the Vulkan backend.
- Recompute triggers: batch creation, a reused batch whose
  member transforms changed, and an in-place member update.
  An unchanged member update is a no-op (returns false; no
  upload, no dirty flags). A changed update rewrites that
  member's radius (its scale may have changed) and uploads.
- `boundsDirty` deferral: if the batch's renderable instance
  is not ready yet (`ri == 0`), the refresh stays pending
  instead of being dropped; the next sync refreshes on
  `transformsChanged || boundsDirty` and clears the flag
  only after the box actually applies.
- Projector-shadow scene motion is marked dirty exactly when
  a member actually moved (in-place update returned true, or
  reused-batch transforms changed) — a deferred bounds flush
  alone is not new motion.
- Linux parameters: each Qt 6 `QWindow`/Vulkan-surface
  renderer owns its own batch pool. Bounds are world-space,
  so window resize, DPI change, and multi-monitor moves
  change the frustum only — they never invalidate a union
  box, and one window's batch never culls another window's
  scene. No UI/AT-SPI/XDG surface; nothing is persisted.

Defects not copied: Android bound math propagates NaN/Inf
(scale, position, radius) into a NaN union box that silently
breaks culling, and throws/indexes on empty or mismatched
arrays — here non-finite inputs yield no box (caller disables
culling or rebuilds), empty/mismatched inputs are rejected,
and non-finite kinematics count as moving. Android re-checks
eligibility only when batches re-form, so a prim gaining
kinematics while batched stays in the batch until
re-partition — here kinematics onset evicts to a singleton
immediately. Android's source-substring wiring tests are
replaced by behavioural harness checks.

Catch-up, not faked: live wiring into the Linux Filament
renderer's static-instance pool (eligibility, radii, union
box, eviction) per window, plus Qt6/`.so` proof (U-66),
remain owed.
