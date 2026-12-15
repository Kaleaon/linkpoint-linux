# C598 — Unified light/particle/weather budgets (Linux parameters)

Mirror cycle 598. Android origin: PR #765 merge
`de42519549a8cf33a95e862a8674ec5bf3736071`, head
`8cb5896ca4de8e68811c2be72ac31e22e1ee7c39`, base
`e9ac03e43ee11be645e09a4a23b698b3a2a96c38`, 13 files +725/-34.
Contract: `include/linkpoint_linux/EffectsBudgets.h`,
harness `tools/effects_budgets_harness.cpp`.
Qt 6 + base linux `.so` U-66 pending — contract-only, labelled;
no live render proof claimed. Scales are permille (1000 = 1.0).

## Decisions

- D-C598-1 Preset ceilings levels 0..6 (Filament lights / GL
  lights / particles / weather drops): 6/2/256/256, 10/4/512/384,
  16/6/1024/640, 20/7/1280/768, then 24/8/1536/1024 for HIGH,
  HIGH_ULTRA and ULTRA. Monotonic; saved presets omitting the new
  fields decode to these defaults (codec compatibility).
- D-C598-2 Device-tier ceilings: Constrained 6/2/256/256,
  Standard 16/6/1024/640, HighEnd 24/8/1536/1024. Base =
  min(preset, tier) for every tier, so LOW/CONSTRAINED cap from
  frame one. (Android applied only the CONSTRAINED ceiling —
  see defects.)
- D-C598-3 Governor snapshot: FULL light/weather scale 1.0,
  shelter x1, projector prefetch on; BALANCED 0.5/0.5, shelter
  x2, prefetch on; CONSERVE 0.25/0, shelter x4, prefetch off.
  Governor particle cap/divisor and draw-distance scale are
  inputs, not re-invented.
- D-C598-4 Resolver: hard throttle = battery-saver or thermal
  THROTTLING (ELEVATED is not hard): light scale min(scale,
  0.25), weather scale 0, particle cap min(cap, 384), step
  divisor max(divisor, 3), shelter scale max(scale, x4),
  prefetch and weather off. Counts round half-up; positive
  scale on positive base yields at least 1 light/drop; caps
  Filament 24, GL 8, weather capacity 1024. Shelter query =
  weather allowed, interval = base (default 350 ms) x scale,
  saturating.
- D-C598-5 Light range = min(effective draw distance, draw
  distance, far clip default 256 m, floored at 1 m); effective
  applies the governor draw-distance scale. The same range
  feeds light selection and the fader.
- D-C598-6 Zero-reallocation weather scaling: buffers sized once
  at capacity, scaling changes only the drawn index count
  (drops x6) and only when changed; applied count moves only on
  a successful geometry set, so failure retries next frame.
  Destroy resets applied count to capacity.
- D-C598-7 One resolve per frame generation, shared by lights,
  particles, weather and shelter across Filament/Vulkan and the
  GL fallback; preset level is an explicit input.
- D-C598-8 Qt 6 parameters: budget per QWindow (resizable,
  multi-window independence), preset by keyboard in Preferences,
  persisted at XDG `graphics/preset_level`, status as localised
  key (`effects.budget.*`) with AT-SPI name
  `effects_budget_status`, never hard-coded English.

## Defects not copied

- Android resolver applied the tier ceiling only for
  CONSTRAINED; STANDARD/HIGH_END ceilings were dead code under
  an "unify explicitly" title. Here every tier caps.
- Zero light scale still forced MIN_LOCAL_LIGHTS = 1; here an
  explicit zero scale means zero lights.
- Float `coerceIn` let NaN scales/draw distance through to
  `roundToInt` (throws); here permille ints clamp and
  non-finite distances sanitize + flag.
- Shelter interval `(base * scale).toLong()` could overflow /
  truncate through float; here exact integer, saturating.
- Preset re-inferred per resolve via `nearestPresetLevel` with
  hardcoded VRAM 256 MB / complexity 120000, and resolved 3-4x
  per frame so surfaces could disagree; here explicit preset,
  one cached resolve per frame.
- Weather `appliedDropCount` updated with no failure signal
  from `setGeometryAt`; here success is explicit and failure
  retries.

## Pending / catch-up

Qt 6 Filament/Vulkan + GL-fallback wiring per QWindow and base
linux `.so` U-66 (contract-only labelled); live
preset/tier/governor/thermal proof on hardware. Camera-bookmark
+ Linux #549 still owed separately.
