# C665 — Flexible prim step policy (Linux parameters)

Mirror cycle 665. Origin: Android `b985a099..e3f0b8d6`
(25 commits; genuine delta `d3ba73cb` SharedFlexiblePrimPolicy
+ governor/resolved-budget flexi fields; the rest is merges,
test-race and lint fixes). Linux had no flexi step policy.

## Decisions

- **D-C665-1 cadence.** Divisors exact: FULL 1, BALANCED 2,
  CONSERVE/thermal-throttling 3, power-saver 4. Power-saver
  outranks thermal outranks tier (max semantics). Resolved
  budget divisor is `max(governor snapshot, freshly resolved)`
  so a stale snapshot never loosens cadence; max distance is
  the fixed 48 m cap. Linux translation: Android Battery Saver
  becomes the power-saver profile input (UPower /
  power-profiles-daemon); plugged-in desktops never raise it.
  Governor tier/thermal types are c598 EffectsBudgets.
- **D-C665-2 cull.** 48 m distance cap inclusive; frustum gate
  bypassed inside the 8 m near-camera guard; bend-expanded
  bounding radius (softness clamped 0..3, tension floored
  0.25, scale floored 0.01, radius floored 0.5 m) so a prim
  bending into view does not pop. Verdicts are distinct
  (Step / CulledDistance / CulledFrustum / DeferredCadence /
  RejectedInvalid) for honest HUD counters. Origin defect not
  copied: NaN positions passed every comparison and deformed;
  non-finite inputs reject here.
- **D-C665-3 stagger.** Deterministic floorMod slots over
  localId/frameIndex; divisor clamped ≥ 1; even spread, every
  prim steps exactly once per divisor-frame cycle, no
  per-object state map. Negative ids/frames spread too.
- **D-C665-4 scratch pool + consumer.** Grow-only
  positions/normals (equal capacity, overflow refused instead
  of wrapping), fixed 6-float bounds, one pool per renderer,
  render-thread-owned, never shared across threads. FrameGate
  owns budget + frame index + pool + per-verdict frame/total
  counters. `src/main.cpp` constructs the gate for the single
  desktop viewport; a second window would get its own.

## Pending (labelled, not faked)

Qt6/moc compile of the main.cpp wiring; real base .so scene
feed calling the gate per prim (U-66 contract-only — nothing
deforms yet, no live parity claimed); power-saver/thermal
signal wiring; arm64 full-suite CI. #776 untouched.
