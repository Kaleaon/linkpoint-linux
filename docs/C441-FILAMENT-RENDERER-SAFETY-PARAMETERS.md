# C441 — Filament MaterialInstance / texture / shadow-cascade crash prevention (Android PR70)

Mirror cycle 441 (Dec 11, 2026). Target: Android PR #70 merge
`3e699e623f843035ee60ad4f77f5d713dfa8388f` (parents `3409846b` +
`9fc84b79`, 4 files +555/-88), read exact via the PAT route
(gh.py GET, GH_LIMIT=1000000, uppercase), plus `Materials.kt`,
`WorldRenderer.kt`, `HudRenderer.kt` and
`FilamentRenderPolicy.kt` at that commit for surrounding
semantics. Linux has no Qt/Filament renderer surface in `src/`
yet, so this is a pure plan contract for the future Qt 6 +
Filament/Vulkan shell — contract-only, labelled. It does not
re-mirror cycle 427's #71 refused-destroy re-queue (e258-B).

## The three crash paths (Filament 1.81.0)

1. **Premature MaterialInstance destruction (#53/#48).** Java
   `RenderableManager.getMaterialInstanceAt(ri, i)` allocates a
   fresh `MaterialInstance` wrapper around the same native
   handle on every call, so the old active set keyed by wrapper
   identity never matched retired instances and they were
   destroyed while still bound to a primitive.
2. **Destroyed texture still bound (#38).** `FMaterialInstance::
   commit()` validates every bound sampler and aborts
   (SIGABRT) if any holds a destroyed texture handle.
3. **Cascade split indexing (#49).** Java
   `LightManager.ShadowOptions.setCascadeSplitPositions(float[])`
   unconditionally reads indices 0..2.

## What Android did

- `safeMaterialNativeObject` / `safeTextureNativeObject`:
  null → 0; `nativeObject` throwing `IllegalStateException`
  (already destroyed) → 0; else the native pointer as `Long`.
- `MaterialRetirementLogic.reclaimUnused` (pure): retired entry
  with handle 0 is purged from tracking without double-destroy
  (not counted in the return); handle not in the active
  `Set<Long>` is removed and batch-destroyed (counted); handle
  still active is kept. `Materials.reclaimUnusedRetired`
  removes purged/destroyed items from all four retired sets
  (lit, litMasked, unlit, unlitBlend), purges their
  `textureBindings` slots (dropping emptied lists) before any
  engine destroy, and re-checks `safeMaterialNativeObject != 0`
  at destroy time.
- Active collection (`WorldRenderer.reclaimUnusedRetiredMaterials`
  + `HudRenderer.collectActiveMaterialInstances`): `HashSet<Long>`
  sized `drawn.size * 2`; for every drawn/HUD renderable with
  instance != 0, scan **all** `rm.getPrimitiveCount(ri)` slots
  (not `faces.indices`), adding nonzero safe handles. Beacon
  renderable primitives are now collected too; `beaconMaterial`
  is added only when not custom-filamat. HUD collection is a
  no-op once the HUD renderer is destroyed.
- `TextureRebindLogic.rebindSlots` (pure) +
  `Materials.onBeforeDestroyTexture`: the bindings entry for
  the dying texture is removed first; dead instances are
  skipped untouched; live slots rebind to the valid replacement
  or white, clear their use-flag only when there is no valid
  replacement, re-track a trackable replacement (never white /
  whiteCubemap), then retire the stale cache key embedding the
  old native handle (ABA address-reuse hazard). Projector half:
  only when `currentProjectorTexture === oldTexture`, live
  lit/masked/retired instances get `uProjMap` = target (and
  `uUseProjector` = 0 with no valid replacement),
  `currentProjectorTexture` becomes the valid replacement, and
  `lastAppliedProjector` clears only when replacement is
  invalid/absent.
- Validated-texture layer at every `Materials` entry (`face`,
  `faceLit`, `faceLitMasked`, `litSkinned`, `reproject`): each
  texture (base/normal/MR/emissive) is `takeIf` safe-handle
  nonzero; a dead texture reads as absent for the cache key
  native, the use-flag, the bind (white placeholder) and
  binding tracking. `reproject` is active only with a projector
  AND a valid texture.
- `WorldRenderer.refreshTextures` re-resolves resident textures
  after all four PBR slots are fetched, before
  `instanceForWithLabel` + `setMaterialInstanceAt`, so an
  intra-frame preview-mip promotion on a shared UUID cannot
  leave a destroyed handle: `liveTex = effectiveId?.let {
  gpuTextures.peekResident(it) } ?: tex` (likewise normal/MR/
  emissive).
- `syncSunShadows`: `clampedCascades = cascades.coerceIn(1, 4)`
  feeds `shadowCascades` and, only when > 1,
  `selectCascadeSplitPositions(options.splitFractions,
  clampedCascades)`; map size `coerceIn(512, maxMapSize)`,
  `stable = true`, `shadowFar = LIGHT_FAR_CLIP`,
  `constantBias = 0.001f`, `normalBias = 1.0f`,
  contact shadows as before.
- `Materials.destroy`: identity set over instances + lit +
  litMasked + litSkinned + retired; destroy only safe handle
  nonzero; then clear caches/retired sets, destroy white +
  whiteCubemap, then the 14 materials (+ optional beacon /
  primLitSkinned / auroraSky / godRays / weatherPrecip).
- New `FilamentRendererSafetyTest.kt` (+318): retirement bound
  at primitive index 7/0, zero-handle purge, source guards,
  eviction rebind, promotion-then-eviction re-track, dead-slot
  skip, peekResident guard, cascade matrix (6 inputs × cascades
  -1..5, always 3 strictly increasing splits in (0,1) accepted
  by ShadowOptions), syncSunShadows clamp guard.

## Linux translation (decisions D-C441-1..6)

- **D-C441-1** Native identity is an `int64_t` token, 0 =
  null/already-destroyed. C++ dialect verified against the
  local Filament 1.81.0 linux headers:
  `RenderableManager::getMaterialInstanceAt` returns
  `MaterialInstance*` (nullable), `getPrimitiveCount` returns
  `size_t`, `ShadowOptions::cascadeSplitPositions` is
  `float[3]` — pointer identity IS native identity, no wrapper
  layer. But a dangling C++ pointer cannot be probed the way
  Java `nativeObject` throws: the Qt shell must clear /
  generation-stamp its pointers on destroy and pass 0 for dead.
  Never dereference a suspect pointer to test it.
- **D-C441-2** No Qt/Filament/Vulkan/GPU verb is declared; the
  contract returns plans (actions, targets, flags) only.
- **D-C441-3** `selectCascadeSplitPositions` was already
  contracted in cycle 414
  (`lp_render_policy_select_cascade_split_positions`); PR70's
  delta is the 1..4 clamp + >1 gate. `appliedSunCascades`
  still stores the **unclamped** count — mirrored as-is,
  flagged (a later needsOptions comparison can therefore
  re-apply when the raw count moves outside 1..4).
- **D-C441-4** Resident re-resolve is Elvis-shaped: peek null
  falls **back** to the fetched texture, even if that was the
  destroyed one. The validated-texture layer then nulls dead
  handles. Two layers; neither alone is the fix.
- **D-C441-5** Replacement == white/whiteCubemap is a valid
  replacement (target = it, use-flag NOT cleared) but is never
  tracked as a binding.
- **D-C441-6** Reclaim's return counts destroy candidates even
  when the batch-time recheck finds 0 and skips the engine
  call; zero-handle purges are removed and binding-purged but
  not counted and never double-destroyed. Distinct from cycle
  427's #71 refused-destroy re-queue — not re-mirrored.

Qt 6 consumption when the renderer lands: a
`FilamentRendererSafety.cpp` in the shell owns the retired sets
+ texture-binding registry, runs collect → reclaim on the
render thread after scene sync, runs rebind before every
`engine->destroyTexture`, validates textures at material-cache
entry, re-resolves residents after PBR fetch, and builds
`ShadowOptions` from the shadow plan. Keyboard/window/XDG
parameters are unaffected (no UI surface in this target).

## Verification

`tools/filament_renderer_safety_harness.cpp` replays the
Android test vectors plus the collect-plan, projector,
validated-texture, resident-Elvis and destroy matrices and the
guard audit. Full-suite counts are recorded in
`docs/VERIFICATION.md` (cycle 441).

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM); base
`.so` link (no C ABI export yet — contract only);
`FilamentRendererSafety.cpp` + Qt/Filament renderer wiring (no
surface in `src/`); live bound-primitive / texture-eviction /
cascade leg on Linux hardware. Base untouched (U-67); the
safety policy is a base candidate.
