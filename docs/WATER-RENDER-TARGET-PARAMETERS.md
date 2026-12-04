# Water render-target pass scaffold on Linux

Mirror cycle 117 (Dec 3, 2026): the screen-sample pass scaffold
for Killer Frost water prims (Phase 5 track, step (c)+(d)) — the
chunk the cycle-112 R/D/P resolver was written for (BF-RDP-3,
the cycle-112 recorded next chunk). Trunk: Linkpoint-Android
remote main 9ec76b87 (parent 738b1860; "feat(water):
render-target pass scaffold — water layer + second View +
offscreen target"; CI #56 + Publish #77 completed/success,
v2.0.0.77 live).

## 1. Trunk provenance (verified this cycle)

- Commit 9ec76b8764c92d125aded992f11fd2628753b171, tree
  a36a4d0c2065b53e39a35979d047789099987372, parent
  738b1860b69ba1c8903ce0e9b801bb9ae8277caf, committed
  2026-12-03T22:59:21Z (16:59:21 CST), pushed 17:23:25 CST —
  fetched via the GitHub API (PAT route), NOT from the stale
  local Android tree.
- Files in 9ec76b87 (6, +288/−3):
  `core/.../scene/WaterRenderLayers.kt` (new, +69, blob
  e2912daa…, 2,947 B), `core/.../WaterRenderLayersTest.kt`
  (new, +60, blob 6e9c7e9c…, 2,122 B),
  `app/.../world/RefractionPass.kt` (new, +122, blob
  09b1d311…, 5,052 B), `WorldRenderer.kt` (+20, blob
  80a62181…, 143,756 B), `WaterPrimRenderer.kt` (+11/−2, blob
  16cc7327…, 29,622 B), `EnvironmentRenderer.kt` (+6/−1, blob
  befb9893…, 46,069 B). All six blobs SHA-1-verified by
  recomputation (git blob frame, all MATCH). The full diff
  was also fetched via the compare API and read in full.
- Saved in the goal hidden_files/scratch-c117-linux/ (the six
  .kt files + commit.json with shas, paths, parent and tree +
  compare.json with the full patch).

## 2. The trunk test vectors (WaterRenderLayersTest 10/10)

All ten transcribed into tools/water_target_harness.cpp
(T1–T10); 56 [ok] checks total with the target-size (S1),
describe (S2), entity-predicate (S3), lifecycle (S4), NULL
(S5) and consistency (S6) groups, 0 failures.

| # | Trunk test | What it pins |
|---|-----------|--------------|
| T1 | waterLayerIsBitOne | WATER_LAYER 1, WATER_LAYER_MASK 0x02 |
| T2 | defaultLayerIsBitZero | DEFAULT_LAYER_MASK 0x01 |
| T3 | mainViewShowsDefaultPlusWater | MAIN_VIEW_LAYERS 0x03, waterVisible true |
| T4 | refractionViewShowsDefaultOnly | REFRACTION_VIEW_LAYERS 0x01, waterVisible false |
| T5 | layerMaskSelectAndValues | WATER_LAYER_SELECT 0x03, WATER_LAYER_VALUES 0x02 |
| T6 | defaultRenderableMovesToWaterOnly | waterOnlyLayerMask(0x01) == 0x02 |
| T7 | waterOnlyKeepsHigherBits | waterOnlyLayerMask(0xFF) == 0xFE |
| T8 | waterOnlyIsIdempotent | waterOnlyLayerMask(0x02) == 0x02 |
| T9 | isOnWaterLayer | 0x02/0x03 true, 0x01/0x00 false |
| T10 | waterVisiblePredicate | 0x02/0xFF true, 0x01/0x00 false |

## 3. The model

`LpWaterRenderLayer` constants + `LpWaterRefractionTarget` +
`LpWaterRefractionPass` (opaque, one per session) +
`lp_water_refraction_pass_*` lifecycle verbs. The pure
helpers (`lp_water_render_layer_mask`,
`lp_water_render_layer_is_on_water`,
`lp_water_render_layer_water_visible`,
`lp_water_render_entity_on_water_layer`,
`lp_water_refraction_target_size`,
`lp_water_refraction_target_describe`) are computed for real
by the stub and are NOT counted names; the lifecycle verbs
are +5 session verbs.

- **Layers.** Filament layers are an 8-bit mask. A renderable
  defaults to layer 0 only (mask 0x01) and a View shows only
  layer 0 by default. Water lives on bit 1 (mask 0x02) — the
  trunk choice; no other layer is assigned yet, so bit 1 is
  free for the whole water set. The main View shows 0x03
  (layer 0 + water); the refraction View shows 0x01 (layer
  0 only).
- **Which entities move.** The region water (EnvironmentRenderer,
  one 3072 m quad), the prim-water surfaces (WaterPrimRenderer,
  one entity per kept prim) and the finite-box walls
  (WaterPrimRenderer, one entity per kept wall) — all three
  call `.layerMask(SELECT, VALUES)` = `.layerMask(0x03,
  0x02)`, i.e. bits 0–1 are replaced by 0x02 and all higher
  bits are kept. The underwater variant swaps material
  instances on the SAME surface entity, so it needs no
  separate layer and moves with the surface. Nothing else
  moves: non-water renderables stay on layer 0.
- **Main View opt-in.** `view.setLayerEnabled(WATER_LAYER,
  true)` — without it the water would vanish from the main
  render, because a View shows only layer 0 by default.
- **Refraction View opt-out.**
  `view.setLayerEnabled(WATER_LAYER, false)` — the explicit
  form of the default, surviving any later main-View layer
  change.
- **The target.** Half the viewport size, same aspect (the
  main Camera's projection stays valid): w = max(viewportW /
  2, 1), h = max(viewportH / 2, 1) — integer division, then
  coerceAtLeast(1). It has its OWN depth texture: the pass
  renders a full 3D scene, so it needs depth testing, not
  just a colour attachment. Colour: RGBA8, 1 level,
  SAMPLER_2D, COLOR_ATTACHMENT | SAMPLEABLE. Depth: DEPTH24,
  1 level, SAMPLER_2D, DEPTH_ATTACHMENT. RenderTarget:
  COLOR0 = colour, DEPTH = depth; view.viewport = (0, 0, w,
  h).
- **Frame-loop hook (mono path only).** Resize in
  surfaceChanged; render in doFrame between beginFrame and
  endFrame, BEFORE the main view; destroy with the renderer.
  Resize is a no-op when the size is unchanged and a target
  already exists; render is a no-op before the first resize.
  The stereoscopic preview and the 360° cubemap capture get
  NO refraction pass yet (the texture is unconsumed; a
  per-eye pass is a follow-up for the shader-consumption
  chunk).
- **Scaffold only.** The texture is NOT sampled by any shader
  yet: water.mat has no refraction sampler and the resolved
  R/D/P offset (cycle 112) is not applied anywhere. R/D/P
  still change no pixel until the shader-consumption chunk
  lands. This chunk does not pretend otherwise, and declares
  NO readback / sampler symbol.
  UPDATE cycle 118: the shader-consumption chunk HAS now
  landed on the trunk (11b5e5d2 — water.mat samples the
  RefractionPass texture with the resolved offset); the
  consumption contract lives in
  docs/WATER-REFRACTION-PARAMETERS.md. The scaffold record
  above stands as written.

## 4. Filament consumption (specified, not built)

The Linux shell owns the Filament objects directly (Qt 6 +
Filament on Vulkan; the design doc's Filament render-target
verdict, NEW-VERSION-DESIGN.md §6, confirms the path:
`RenderTarget.Builder().texture(AttachmentPoint.COLOR0, …)`
+ `View.setRenderTarget(RenderTarget)` + `Renderer.render(View)`
renders into a Filament-owned `Texture`):

- One `Filament::View` per session for the pass, sharing the
  main `Scene` and `Camera`; `setVisibleLayers(0x01)` (water
  deselected) — equivalently `setLayerEnabled(1, false)`.
- Main `View`: `setLayerEnabled(1, true)` — the opt-in the
  trunk adds in `WorldRenderer.init`; without it the region
  water, prim surfaces and walls disappear from the main
  render the moment they move layers.
- One `RenderTarget` + colour `Texture` (RGBA8, SAMPLEABLE)
  + depth `Texture` (DEPTH24), recreated on surface resize
  at half the viewport, destroyed with the renderer.
  Viewport (0, 0, w, h) on the refraction View.
- Water renderables (region quad, prim surfaces, finite-box
  walls): `RenderableManager.Builder::layerMask(0x03, 0x02)`
  at build time — bits 0–1 replaced by 0x02, higher bits
  kept. The underwater variant needs no call: it swaps
  material instances on the same entity.
- Frame loop (mono path only): `renderer.render(refractionView)`
  between `beginFrame` and `endFrame`, before
  `renderer.render(mainView)`; skip before the first resize.
  Stereo preview + cubemap capture: no pass (follow-up).
- The C ABI carries the layer + target contract (the pure
  helpers above); the Filament objects themselves stay
  shell-side — no Texture / RenderTarget / View handle
  crosses the ABI.

## 5. Qt 6 consumption (no Qt 6 on this VM — contract only)

- No new UI in this chunk: the pass is renderer-internal.
  The Graphics panel (cycle 116) gains nothing; a future
  "refraction quality" control would ride the render
  settings, not a new panel.
- Resize hook: the shell's `QWindow::resizeEvent` /
  surfaceChanged path calls
  `lp_water_refraction_pass_resize` with the new viewport
  size; the pass recreates its target (no-op when the size
  is unchanged).
- Diagnostics (follow-up): a status-bar line reporting the
  pass state (`is_ready` + target size) once the Filament
  view exists — specified here, not built.
- Linux parameters (unchanged): resizable desktop window,
  keyboard-first Tab/Enter/Esc, XDG config
  `~/.config/linkpoint/`, password never stored, per-install
  device id hashed by base.

## 6. What does NOT move with this chunk

- The R/D/P plan (cycle 112) is unchanged — the resolver is
  the same pure helper; the pass is what will consume it.
- The water draw sync (`lp_water_prim_draw_sync`), the
  displacer cuts, the analytic fallback, the env-map bind,
  the underwater variant, the cubemap source: all untouched.
- No shader changes: water.mat / underwater.mat gain no
  sampler, no uniform, no .mat recompile.
- No readback: no `readPixels`, no CPU copy of the target,
  no texture upload from the target.

## 7. Traps (do not "fix" them)

- The main View must opt IN — a View shows layer 0 ONLY by
  default, so the scaffold without
  `setLayerEnabled(WATER_LAYER, true)` deletes the water
  from the main render. The trunk adds the call in
  `WorldRenderer.init` in the same commit; the opt-in is
  part of the scaffold, not an afterthought.
- The refraction View's deselect is the explicit form of the
  default, not a redundant call — it survives any later
  main-View layer change.
- `waterOnlyLayerMask` replaces bits 0–1 and KEEPS higher
  bits (0xFF -> 0xFE, not 0x02) — a renderable with other
  layers keeps them.
- The half-res target keeps the aspect by halving BOTH
  dimensions (w/2 AND h/2, integer division, then
  coerceAtLeast(1)); the Camera projection is untouched.
- The depth texture is NOT optional — a full 3D scene
  without depth testing is not the pass.
- The texture is unconsumed — declaring a sampler /
  readback symbol now would be inventing the next chunk.
- Stereo + cubemap have no pass — a caller rendering them
  must not assume a refraction texture exists for those
  paths.
- The underwater variant is NOT a fourth entity kind — it
  swaps material instances on the same surface entity
  (trunk KDoc, verified in the WaterPrimRenderer diff: only
  two `.layerMask` call sites, walls + surfaces).

## 8. Live legs

| # | Leg | Needs |
|---|-----|-------|
| L-WT-1 | Layer constants live: region water + prim surface + wall all on layer 0x02, main view shows them, refraction target excludes them | .so + Filament view + live session with scripted water prims |
| L-WT-2 | Half-res target: 1920×1080 viewport → 960×540 RGBA8 + DEPTH24 target, viewport (0,0,960,540) | .so + Filament view |
| L-WT-3 | Resize: viewport change recreates the target; unchanged size is a no-op | .so + Filament view + resizable window |
| L-WT-4 | Frame order: refraction render runs before the main view in the mono path; no-op before first resize | .so + Filament view |
| L-WT-5 | Main-view opt-in: water visible in the main render after the layer move (the regression the opt-in prevents) | .so + Filament view |
| L-WT-6 | Stereo/cubemap: no refraction pass on those paths (texture absent, not stale) | .so + Filament view + stereo preview |
| L-WT-7 | Shader consumption (NEXT CHUNK): water.mat samples the target with the resolved R/D/P offset — R/D/P change pixels for the first time | next chunk + .so + Filament view |

## 9. Base follow-ups

- BF-WT-1 — WaterRenderLayers.kt is trunk core/, NOT
  linkpoint-base commonMain: whether the layer constants
  port to base first is a base decision, not this cycle's.
  The C ABI contract here is the target the base-side
  export must satisfy.
- BF-WT-2 — The shader-consumption chunk (water.mat sampler
  + resolved R/D/P offset) is the trunk's next chunk; mirror
  it when it lands, do not invent it here.
- BF-WT-3 — The base C ABI export itself (still owed for the
  whole header): until it lands, every harness in this repo
  reports base_not_linked, including this one.

## 10. Deliberately NOT declared

- No readback / screen-sample symbol (the texture is NOT
  sampled by any shader yet — the next chunk owns the sample
  + the resolved R/D/P offset).
- No shader-consumption symbol (no .mat declares the
  refraction texture).
- No per-eye / stereo pass symbol (mono path only — the
  stereoscopic preview and the 360° cubemap capture get no
  refraction pass yet).
- No Filament Texture / RenderTarget / View handle symbol
  (Filament-owned objects stay shell-side; the ABI carries
  the layer + target contract, not the handles).
- No surfaceChanged symbol beyond the pass resize (the shell
  calls resize from its own surfaceChanged).
- No underwater-variant layer symbol (same entity, material
  swap only).
- No layer assignment for any other entity kind (bit 1 is
  water's alone; no other layer is assigned yet).
- No Qt symbol (Qt 6 owns only the surrounding UI).
