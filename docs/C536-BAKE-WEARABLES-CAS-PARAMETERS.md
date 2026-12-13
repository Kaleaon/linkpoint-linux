# C536 — Appearance-bake / wearables CAS slice (Android PR #382)

Mirror cycle 536 (Linux). Android origin: PR #382 merge
`fea8865c9b9f31272fa3ee10196a6c05cac631ca`, head
`45702e846a94ec01b2c925e20e2f1cf883e6f9d7`, base
`3bb6ed93c20416397c8834dbabe09b0ec6b39301`, 7 files
+584/-71, read exact via PAT (`gh.py GET pulls/382/files`,
GH_LIMIT=1000000, uppercase). Cycle 512 mirrored the
background-notification consolidation and split this
bundled slice out unmirrored; this lands only that slice:
`ViewerSession.kt` +21/-13, `AppearanceBakeCoordinator.kt`
+7/-3, `AppearanceBakeCoordinatorTest.kt` +48. Contract:
`include/linkpoint_linux/BakeWearablesCas.h`
(D-C536-1..7), harness `bake_wearables_cas_harness`,
C ABI `lp_c536_bakecas_*` + labelled stub. Credits c488
`WearablesGate`, c493 outfit actions, c479 SSA shape save.
Camera-bookmark Linux catch-up remains owed separately
and is not substituted by this chunk.

## Slice semantics (exact)

- `legacyBakeMutex` serializes legacy bakes: the launched
  job `withLock`s around `ensureActive()`,
  Baking("Requesting grid bake…"),
  `performLegacyBake(forcedRebakeIndices)`,
  Succeeded("Appearance synced to grid") /
  Failed(message ?: "Appearance bake failed.",
  retryable=true); CancellationException rethrown.
  `appearanceBakeJob.getAndSet(next)?.cancel()` supersedes
  the previous job, but cooperative cancellation alone
  cannot stop overlap — the mutex does.
- `wearablesRequestSent` CAS false→true gates
  `AgentWearablesRequest` in two outfit paths when
  wearables are unsynced: wear-item (Failed + error notice
  "Syncing current wearables from server; try again in a
  moment") and wear-outfit-folder (only with wearable
  items present; Failed, no notice).
- `requestSync(immediate && !isSsaEnabled)` cancels the
  pending debounced bake under `scheduleLock`, merges
  `pendingRebake || isRebake` and the union of pending +
  forced rebake indices, clears pending state, and
  dispatches legacy appearance exactly once. The Android
  test vector (debounce 80 ms, enqueue, immediate forced
  {0}, wait 180 ms) requires legacy calls == [(false,{0})]:
  the superseded debounced job never fires and cannot
  clobber forced indices.

## Prior Linux check (genuine gap only)

c488 already CAS-gates enter/movement/foreground
wearables requests with logout reset; c493 outfit outcomes
set `requestWearables=true` unconditionally on both
unsynced paths; c479 has sync-state strings but no
coordinator, debounce, or bake serializer. This chunk
adds the coordinator + serializer whole, and applies the
existing c488 gate to the outfit paths (composition, no
second latch).

## Linux translation (not a copy)

- `std::mutex` + atomic generation token instead of
  coroutines: a superseded queued bake never runs and
  never publishes Baking; a bake superseded mid-run
  cannot publish Succeeded/Failed over the newer bake.
- Qt6: single-shot `QTimer` debounce on the GUI thread,
  immediate dispatch stops the timer first, worker bake
  reports status by queued signal, AT-SPI live region
  announces Baking/Succeeded/Failed, session-scoped state
  only — nothing persists to XDG config/cache.
- Notices are catalogue keys, not hardcoded English.
- Forced rebake indices outside EBakedTextureIndex 0..10
  (c488 slot map) are dropped and counted.

## Defects not copied

CAS never reset in the #382 diff (lost request latches
forever — Linux re-arms on sync arrival and disconnect);
stale bake publishing over a newer one; unvalidated
forced indices; hardcoded English notice.

## Pending (contract-only, labelled)

Qt6 `QTimer`/worker wiring, base linuxX64/linuxArm64
`.so` link, and a live-grid bake leg (U-66) are pending —
no Qt/live claim is made from this contract + harness.
