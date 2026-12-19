# C762 — RLVa reach blocked notice policy (Linux)

Origin: Android `a95f8c19` "Keep unknown RLVa
reach limits distinct from zero in action
sheet" (`a73ea1ce..e804e93e`, 3c/18f exact via
PAT compare; `529bd129` CI/spotless/experience-
owner and `e804e93e` test-only queued/noted).
Apple `8905a478..73a2b3dd` quick-reply toast
10 s TTL + per-conversation fold keys is
already Linux c759. Linux had the c748
shared-media touch notice and c591 sit string
keys, but no unified touch+sit reach-notice
builder for the action sheet / object details
sites (grep-verified; c591 `tooFarNotice(float)`
would fabricate a limit).

Desktop translation: Qt6 mouse+keyboard,
multi-window action pane and object-details
dialog over the base linuxX64/linuxArm64 C
ABI. No protocol behaviour invented — the
limit arrives from base; only its presentation
is governed, and presentation never unblocks.

## Decisions

- **D-C762-1 unknown is not zero, both
  actions.** A limit shows only when known,
  finite and >= 0. Unknown, NaN, +/-infinity
  and negative limits use the distance-free
  KEY with no format argument, never a
  fabricated "max 0 m".
- **D-C762-2 genuine zero stays zero.** Known
  0.0 (and -0.0 normalised to +0.0) uses the
  max-distance KEY with the zero argument
  intact, for touch and sit alike.
- **D-C762-3 exact keys + sit-chip rule.**
  Touch max `world_action_sheet_touch_blocked_rlva_max`,
  touch unknown
  `world_shared_media_error_touch_rlva_unknown_distance`,
  sit max `world_action_sheet_sit_blocked_rlva_max`,
  sit unknown `world_action_sit_blocked_rlva`.
  Sit blocked other than too-far always uses
  the distance-free sit KEY even with a known
  limit. Same notice on both surfaces.
- **D-C762-4 consumer.** Qt objectName + KEY
  only (`rlva_reach_blocked_status` /
  `shell.world.rlva_reach_blocked_status`),
  polite AT-SPI, no focus steal; counters
  known/zero/unknown/not-too-far; teardown
  refuses and stays blocked.

## Defects not copied

Coercing unknown to 0; rendering non-finite
or negative limits; dummy format argument on
distance-free strings; hardcoded English
"Sit blocked by RLVa" chip; retry affordance
on a policy block.

## Pending (U-66)

Qt6/moc action-pane + object-details mount,
base .so RLVa reach feed and catalogue keys
are contract-only until the base C ABI exports
them. arm64 full suite CI pending. #776
untouched. Queued: settings subtitle/category
l10n search, `@fartouch` l10n, Apple RLVa
notice `e5c9e55c`, experience-owner backfill
`529bd129`, contributor.
