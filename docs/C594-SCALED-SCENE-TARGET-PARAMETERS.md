# C594 — Scaled scene target (Android PR #662, Linux parameters)

Target: Android PR #662 merge `aa60dca03f6edc6811fb6abb3398f7e735133db3`
head `39e56524d398bbacee897b5b34144b88264e8083` base
`934c1c61ccc557abc117c1689b604c1e802558d5` (6f +940/-90): GLES offscreen
scaled-scene FBO, discrete render-scale ladder, conditional bloom/DoF
allocation, bilinear composite, governor draw-distance scaling, thermal/GPU
governor signals, applied-scale telemetry, ES3 capability gate.

Linux translation (never a GLES copy): Qt 6 `QWindow` + Filament/Vulkan.
Contract: `include/linkpoint_linux/ScaledSceneTarget.h` (D-C594-1..8),
harness `tools/scaled_scene_target_harness.cpp`. Qt6 build + base linux
`.so` (U-66) pending — contract-only, no live GPU proof claimed.

## Rules

- Ladder 0.50/0.65/0.72/0.80/0.90/1.00, hysteresis 0.03, load-pressure
  ratio 1.08 (`sqrt(target/EMA)` under pressure), 500 ms transition
  cooldown; first transition immediate, forced mode switches and
  over-ceiling scales bypass cooldown, backwards clock holds.
- Capability is Vulkan format features (color attachment + sampled +
  linear filter + linear blit), not an ES version. Unsupported or broken
  target fails closed: direct native swapchain render, settings toggle
  disabled with a localised reason/badge, never a partial/stale target.
- Sizes are physical pixels (logical × `devicePixelRatio`) per window;
  multi-window controllers/target sets are independent. Even scaled
  dimensions, 16 px floor, tiny axes (<32 native) stay native so aspect
  is never distorted. 64-bit byte-budget check before allocation.
- Allocation is conditional: scene target always (when offscreen wanted),
  bloom pair only with bloom, DoF pair + sampleable depth only with DoF
  and a sampleable depth format. Battery-saver/PiP without post effects
  allocate only the scene target. Effect allocation failure disables
  that effect only.
- Lifetime is per (window, generation, size, format): resize, DPR change,
  screen move, or device loss frees before reallocating; broken state is
  per-generation so resize/new device retries. Stale-generation composite
  is refused. Resize drags coalesce through the cooldown.
- Composite is linear-filtered to the full native viewport; HUD/QML chrome
  then draws at native resolution. Cubemap capture and stereo/preview
  never use the scaled target.
- Effective draw distance = user × governor scale, 64 m floor (or the
  user's own lower setting), preference never mutated, applied to
  culling/labels/sync/lights/particles/preload uniformly. Telemetry
  reports the applied percent (50–100).
- Settings persist in XDG config; objectNames + AT-SPI; localised string
  keys only, no hard-coded English.

## Defects not copied

NaN/Inf scale/profile/EMA silently coerced onto a step; backwards clock
bypassing cooldown; 17×17@0.5 → 16×16 aspect distortion; permanent
`fboBroken` with no resize/context retry; bloom allocation failure
destroying the valid scene target; unchecked blit result.
