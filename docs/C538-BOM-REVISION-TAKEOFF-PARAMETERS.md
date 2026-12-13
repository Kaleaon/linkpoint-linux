# C538 — BoM BASE_COLOR precedence, revision flows, per-item take-off

Mirror cycle 538 (Linux), Android PR #379 remainder deferred in
cycle 531. Merge `531c9dc7b5ddd32c2fed8878e4bec0d04b475a08`,
head `6a5890a454a0ee14318a9d5bf3ad17e1ed5798a0`, base
`5486102b2ab66db7e2cfcf6103d881f7788db06b` (15 files
+1069/-298, read exact via PAT `gh.py` pulls/379/files,
GH_LIMIT=1000000, uppercase; AvatarAppearance.kt at merge for
the BOM sentinel map). Contract: `BomRevisionTakeoff.h`
(D-C538-1..8), harness `bom_revision_takeoff_harness`.
Credits c501 (renderer hidden-slot scan + completion events),
c493 (take-off outcome), c531 (editor state). Camera-bookmark
closed c525 — not revived.

## Semantics landed

- **Structural revision flow**: every former
  `structuralVersion++` site bumps a StateFlow; pure motion
  bumps neither. Linux: one atomic counter is both version
  and revision, saturating, observers notified outside the
  lock; Qt bridges via queued signal.
- **Completion revision flow**: cache completion counter gains
  a StateFlow twin at the same four bump sites (job success,
  release removed, trim removed-any, clear non-empty);
  `MaterialFetcher` delegates. Peek never bumps; late
  subscribers replay the current value.
- **BoM BASE_COLOR precedence (card)**: override
  `textures[BASE_COLOR]` wins, else `materialIds[face]`
  (non-null) peeked in the material cache, else null;
  `hasPbrOverrides` = overrides non-empty. Hidden classic
  slots: HEAD 8, UPPER 9, LOWER 10, EYES 11, SKIRT 19,
  HAIR 20, LEFTARM 40, LEFTLEG 41, AUX1 42, AUX2 43,
  AUX3 44. Peek-only — resolving never downloads.
- **Card recompute keys**: attachments on
  (self, structural, appearance) — motion/`scene.version`
  is not a key; hidden slots on (attachments, structural,
  material). Linux dependency-scopes material invalidation
  to referenced material ids instead of global recompose.
- **Per-item take-off**: chips carry `itemId` (worn path
  `item.id`, live path `worn.itemId`); callback is
  `(itemId, slot, name)` and both call sites use
  `takeOffWearableItemResult(itemId)`, never slot-keyed
  removal. Blank/null item ids are rejected, not dispatched.
- **SharedTexture clock stray**: injected monotonic
  `clockNs`; `beginFrameBudget` captures once for both
  branches, per-check sites capture fresh. Linux:
  `steady_clock` (CLOCK_MONOTONIC), backwards readings clamp.

## Linux parameters

Resizable dock/dialog card, keyboard-first chip traversal
(Delete/Enter = take off that item), AT-SPI live region for
hidden-slot and take-off status, no new XDG keys (revisions
and hidden slots are session state), one resolver shared by
the card and the Filament Vulkan face binder.

## Defects not copied

Non-atomic `structuralVersion++` beside the flow (divergence
race); `_completionRevision.value = incrementAndGet()` assign
race (flow can go backwards); global material recompose;
override masking/fall-through recorded and matched
deliberately; silent duplicate-chip suppression (counted);
source-string tests; per-check clock straddling; conflated
flows used as recompute keys only, never an event log.

## Pending

Qt6 card wiring, base linux .so, live grid — U-66,
contract-only labelled. Revision flow + BoM resolver are
shared-core candidates for base U-67 (noted, not claimed;
base untouched).
