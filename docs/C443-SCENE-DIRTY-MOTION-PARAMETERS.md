# C443 — SceneStore dirty scans + structural/motion version split (Android PR #66)

Target: Android PR #66 merge `43b637ee46a85ad5c50da21acb7c89cdeb6f6890`
(parents `e46dd861` + `0f909b94`, 15 files +835/−57), read exact via the
PAT route (`gh.py GET`, `GH_LIMIT=1000000`, uppercase) plus `SceneStore.kt`,
`ViewerSession.kt`, `WorldRenderer.kt`, `GlesWorldRenderer.kt` at that
commit. PR #77's delta (cycle 435) is not re-mirrored.

Linux translation: `src/` has no Qt scene/renderer surface (LoginDialog /
SessionController / main only) and linkpoint-base exports no `.so`, so this
is a C ABI contract + a stub that computes the store and plans for real —
contract-only, labelled (D-C443-2). No Qt/Filament/Vulkan/GLES verb is
declared.

## What PR66 changed

- `SceneStore.structuralVersion` splits from `version`: `version` bumps on
  every `process()` call and every mutator; `structuralVersion` bumps only
  on topology/appearance/media/override/texture-bearing updates — at most
  once per `process()` batch, however many structural events it carried.
- Texture-free `ObjectChange.Motion` no longer bumps `structuralVersion`;
  instead the moved root + linkset descendants (depth cap 8) are queued to
  per-consumer bounded motion queues (`MotionConsumer.FILAMENT`/`GLES`,
  `MAX_DIRTY_MOTION_IDS = 2048`, dedupe by localId). Exceeding 2048 clears
  the queue and signals `overflowed`; adds while overflowed are ignored
  until drained (D-C443-4). Drain of an overflowed queue is empty +
  `overflowed=true`, then reset. `clearMotionDirty` discards + resets.
- Dirty sets replace full-scene scans: `dirtyMediaLocalIds`,
  `dirtyWaterLocalIds`, `killedFullIds`. `recordMediaAndWaterDirty(prev,
  next)` runs on Full updates, `putForTest`, and `updateObjectLocal`:
  media dirty iff mediaVersion appeared/changed or fullId changed with a
  mediaVersion present; water dirty iff text appeared/changed, the
  attachment link (parentId/attachmentPoint/isAvatar) changed, or fullId
  changed; a link change also dirties text-bearing descendants to depth 8.
  A replaced fullId is emitted as killed. KillObject removes the object
  from both dirty sets and emits its fullId as killed.
- `ViewerSession.checkObjectMedia(killed)`: prune killed media impls
  first (O(k), even with no cap), then no `ObjectMedia` cap → return with
  dirty still queued; else drain and launch at most
  `MAX_MEDIA_FETCHES_PER_SYNC = 8`, requeueing cap-overflow, active-job,
  and cooldown (`MEDIA_FETCH_COOLDOWN_MS = 30000`) items, dropping
  missing-fullId / unparseable / not-newer items. Caps arrival with
  `ObjectMedia` present calls `markAllMediaDirty()` + `checkObjectMedia()`.
- `checkWaterPrimMarkers(killed)`: killed prune of `_waterPrims` (only if
  nonempty and any killed present) + `WaterPrimTracker.removeAll(killed)`,
  then drain always (no cap gate), launch at most
  `MAX_WATER_PRIM_FETCHES_PER_SYNC = 8` `requestObjectPropertiesFamily`
  fetches, requeueing when there is no circuit or the cap is hit; Clear
  events drop the prim from `_waterPrims`. Attachments
  (`attachmentPoint != 0` or an attachment root) and avatars are not
  eligible markers (tracker `note` input).
- Object-message dispatch: need-full ids chunked by 255, then
  `drainKilledFullIds()` feeds both checks.
- Structural consumers switched from `scene.version`:
  `OutfitBomDialogs` self-attachments `remember`, `BackgroundAssetCache`
  prefetch gate, `BackgroundFramePrepWorker` `versionAtStart`, the GLES
  retained draw cache key, and both renderers' sync gate.
- Filament `WorldRenderer`: drains `FILAMENT` motion every frame before
  the sync decision; overflow forces sync; sync runs
  `syncObjects(now, dt)` (poses updated with real dt inside, so
  `updateAvatarsEveryFrame(posesAlreadyUpdated=true)` skips its own
  `updatePoses` — no double pose step, D-C443-5) and discards the motion
  batch; no sync + motion → `patchMovedDrawnTransforms` O(k) in-place
  transform patch (avatar/animesh-rigged scale 1; non-animated attachment
  via attachment transform; plain prim abs scale + mesh-LOD recheck with
  `meshRadius = 0.5·|scale|`, LOD change sets `forceSync` for next frame).
  `effectiveLodFactor = max(lodFactor · lodScaleMultiplier, 0.25)`.
- GLES `GlesWorldRenderer`: same shape; sync iff force / structural
  changed / >200 ms since last sync, with worn-HUD, lights, water-prim,
  and media-texture-prune side effects only on sync; patch updates `d.tx`
  in place and invalidates the retained draw cache only for transparent
  faces (`GlesDrawnObject.hasTransparentFace`, reset per drawn entry when
  the object is present, set when any face `isTransparent`:
  `!useAlphaMask && (alpha < 0.98 || (!bomClearAlphaSkin && tex.hasAlpha))`,
  `useAlphaMask` = BoM + alpha texture + not fully transparent +
  alpha ≥ 0.98, cutoff 0.5) or a mesh-LOD change (radius
  `max(|sx|,|sy|,|sz|,0.5)`, owner avatar → `max(rad, 0.85)`).

## Decisions

- D-C443-1: Linux has one renderer (Filament/Vulkan) and drains consumer 0
  only. Consumer 1 (Android GLES) and its patch/frame plans are retained
  in the contract for exact parity and as the retained-cache analogue; no
  second Linux renderer is implied.
- D-C443-2: contract-only. No Qt scene graph, Filament `TransformManager`,
  or base `.so` exists on this VM; wiring is catch-up.
- D-C443-3: text/media `NULL` = absent, `""` = present at the SceneStore
  layer. The decoder nulls empty strings (empty mediaVersion/text never
  dirty in the Android tests); callers pass `NULL` for decoded-empty.
- D-C443-4: overflow semantics mirrored exactly, including adds being
  ignored while overflowed until a drain/clear resets the queue.
- D-C443-5: motion is drained every frame before the sync decision; a
  structural sync discards the batch (the sync covers it) and updates
  poses with dt, suppressing the every-frame pose step that frame.
- D-C443-6: gaps/traps mirrored as-is, flagged: texture-bearing motion
  for an unknown object still bumps `structuralVersion`;
  `setAvatarHoverHeight` bumps both versions even when unchanged;
  `applyObjectMedia` for an unknown object is pending with no bump while
  `applyOverride` bumps even when unknown; `checkObjectMedia` with no cap
  leaves dirty queued (caps-arrival `markAllMediaDirty` is the catch-up);
  `hasTransparentFace` goes stale if the object vanishes before the reset;
  background-prep culling freshness is now structural, so candidate
  positions may lag pure motion (the patch covers drawn transforms).

## Verification

`tools/scene_dirty_motion_harness.cpp` — 427 checks: constants/strings,
10-deep chain motion enqueue (root + 8), 200 pure motions with constant
structuralVersion, texture-bearing/unknown motion, batch version/structural
once-only, all five mutators, owner, media/water dirty lifecycles incl.
markAll/requeue/kill/fullId-replacement/link-change descendants, 2048 cap
exact + overflow + dedupe + clear, `clear()`, `updateObjectLocal`, media/
water check plans (caps, requeue vs drop, prune order), caps arrival,
255-chunk dispatch, prune guards, Filament/GLES frame plans, patch items,
LOD inputs, transparent-face derivation, guard audit. Android vectors
reproduced: `SceneStoreMotionVersionTest`, `ObjectMediaTest` dirty tests,
`WaterPrimTest` dirty tests, `AdaptiveOptimizationPipelineTest` 200-packet
cache/prep hit (as version-constancy + frame-plan checks; the live worker
leg is catch-up).

PENDING (honest): Qt 6 build (absent), base `.so` link (no C ABI export),
Qt/Filament `SceneDirty.cpp` + renderer wiring, live motion/media/water
leg vs a region. Core SceneStore logic is a base candidate.
