# C597 — PlanetRenderer budgets (Linux parameters)

Mirror cycle 597. Android origin: PR #798 merge
`1aebebab5ce50738802d999a999a3ff3a421e837`, head
`2779b6c84da13098d745b703b8932fea27dd0620`, base
`e9ac03e43ee11be645e09a4a23b698b3a2a96c38`, 11 files +665/-55.
Contract: `include/linkpoint_linux/PlanetRenderBudgets.h`,
harness `tools/planet_render_budgets_harness.cpp`.
Qt 6 + base linux `.so` U-66 pending — contract-only, labelled;
no live planet render proof claimed.

## Decisions

- D-C597-1 Profile resolution: device tier (Constrained/Standard/
  HighEnd) × battery-saver × thermal (Normal/PreThrottle/Throttled)
  × PiP. Scale permille, precedence PiP 500–650 > battery/Throttled
  500–720 > PreThrottle base–900 > Constrained 600–1000 > normal
  700–1000. User dynamic-resolution toggle honoured only in the
  normal branch; every constrained branch forces it on.
- D-C597-2 Mesh resolution: Constrained terrain/sea 24/16
  (5,484 verts, 29,952 indices), else 48/32 (20,940 verts,
  119,808 indices), >70% vertex reduction. Resolution never feeds
  collision (`heightAt` invariant). Crossing a boundary requires
  regeneration.
- D-C597-3 Reduced quality = Constrained or Throttled only: AA off
  (FXAA/TAA off, MSAA forced 1) and temporal dithering off.
  Battery-saver/PiP/PreThrottle cap scale+fps but keep AA.
  Post-processing stays on (Android hard-true, kept explicit).
- D-C597-4 30 FPS cap = Constrained, battery-saver, Throttled, or
  PiP. Pacing gate 33,333,333 ns interval, 2 ms tolerance; 60/90/
  120 Hz capped displays render 30/s, uncapped renders every vsync,
  cubemap capture bypasses.
- D-C597-5 Pre-flight: Vulkan eligible → Filament/Vulkan; else
  GL ≥3 → Filament/GL; else labelled fallback and Filament must
  not initialise. A known Filament init failure forces fallback.
  One evaluation, reused via generation token.
- D-C597-6 Memory trim: one active renderer (SL engine or planet
  surface, either backend) receives Normal/Moderate/Aggressive
  trim; only the SL engine receives invalidate-GPU-caches.
  Identity+generation unregister never clobbers a newer renderer.
  Dispatcher coalesces to max pending tier: started → drain in
  frame loop, stopped → one posted drain (flush only if teardown
  has not already flushed), destroyed → cancel, later requests
  dropped and counted.
- D-C597-7 Apply: PiP update idempotent (no change, no dirty
  flags), queued if the surface is not ready yet. Filament
  dynamic-resolution/TAA/MSAA option objects allocated once and
  reused; the frame path allocates none.
- D-C597-8 Qt 6 parameters: profile is per-QWindow (multi-window
  independence, DPR/resize per window), mouse+keyboard, XDG
  config, status as localised key (`planet.budget.*`) with AT-SPI
  name `planet_budget_status`, never hard-coded English.

## Defects not copied

- `resolveRenderProfile` dropped `deviceTier` into the resolution
  resolver (Constrained max scale 1.0 by accident of tier defaults).
- GLES planet surface no-oped PiP and trim — fallback got no
  budgets, pacing, or trim at all.
- Mesh resolution resolved only at renderer init; tier/quality
  changes never regenerated the mesh.
- PlanetScreen passed `filamentInitError=null`, discarding a known
  init failure, and probed twice per surface.
- Pacing `last==0` sentinel and silent backwards-clock fail-open;
  here `hasLast` is explicit and a backwards clock rebases loudly.
- Stopped trim drain `flushAndWait` even after surface-teardown
  flush; here flush-once.

## Pending / catch-up

Qt 6 Filament/Vulkan planet-window wiring per QWindow + base linux
`.so` U-66 (contract-only labelled); live tier/thermal/PiP/trim
proof on hardware. Camera-bookmark + Linux #549 still owed
separately.
