# C591 — RLVa run + sit locks (Linux parameters)

Mirror cycle 591. Target: Android PR #796 merge
`1eac544c27780af37606c581f1a23910529f813d` (head
`d365f747f1e861c03d9858f6322274f729ac47b2`, base
`a5f9cf0776d2e32738e1c674f5dca1beb1f150bb`, 21 files
+510/-45: core gates/session, WorldScreen/
WorldActionSheet/SocialAndRlvaUi, 5 string keys x 11
locale folders, tests, plus one unrelated
InventoryRepositoryTest FakeAisTransport hunk from
cycle 588's transport rename — not mirrored here).

## Audit result: genuine Linux gap

`RlvaEngine.h` (cycle 456) had `canSit`/`canUnsit`/
`maxTouchDistance` but no `canAlwaysRun`, `canTempRun`,
`canSitGround`, or sit-distance limit. Those four now
live in the engine; `RlvaRunSitLocks.h` (D-C591-1..8)
is the session/UI contract over them.

## Semantics pinned

- `@alwaysrun=n` / `@temprun=n` / `@sitground=n` gates;
  disabled RLVa ignores commands and allows all.
- `@sittp` bare = 1.5 m; `@sittp:<dist>` minimum finite
  non-negative value across objects wins (0 allowed);
  looser rules never weaken; release/clear restores.
- Owner-say: locked persistent/transient run state is
  cleared immediately, FAST_AT/FAST_LEFT/FAST_UP stripped
  and `isRunning` cleared when no effective run remains,
  SetAlwaysRun synced (connected, deduped), AgentUpdate
  only on actual flag strip / fly clear.
- `setAlwaysRun(true)` under lock rejected with
  "Always Run is restricted by RLVa"; disabling always
  allowed. Movement/autopilot/joystick sprint masked by
  `@temprun`; autopilot fast is `horizDist > 8.0 &&
  canTempRun`.
- `sitOn` order connected → circuit → `@sit` → `@sittp`
  3D avatar→target distance `> max + 1e-3` → unsit lock.
  `sitOnGround` adds `@sitground` after `@sit`.
  `@sit:<uuid>=force` bypasses sit+sittp only.

## Defects not copied

Android accepted `@sittp:inf` (limit Infinity) and
failed open on NaN/unknown sit distance; Linux ignores
non-finite limits and fails closed under a limit. The
Android action sheet gated on pick/hit distance while
the session checked avatar→target distance; Linux uses
avatar→target for both. Hard-coded English audit/status
strings are pinned as keys/labels only, not as final
localization.

## Linux parameters

Qt 6 desktop (mouse+keyboard): Always Run toggle (both
placements) disabled+dimmed+lock badge+locked
stateDescription under `@alwaysrun=n`; ground-sit chip
disabled unless `canSit && canSitGround`; action-sheet
Sit disabled with inline RLVa notice row when blocked
(not seated, target present); audit sheet flags in
order Fly / Always Run / Sprint / Sit / Ground sit /
"Sit ≤ X.Xm"; emergency clear and disable-RLVa always
enabled. Five string keys (`world_always_run_locked_cd`,
`world_always_run_state_locked`, `world_rlva_locked_state`,
`world_action_sit_blocked_rlva`,
`world_action_sit_blocked_rlva_max`) pinned with en
values; Linux `.ts` wiring pending.

## Pending (honest)

Qt 6 build, base linuxX64/linuxArm64 `.so` link and live
session proof remain U-66 pending; contract + harness
only, no live RLVa run/sit proof claimed.
