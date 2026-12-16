# C666 — Flexible prim renderer consumer (Linux parameters)

Mirror cycle 666. Origin: Apple `23c27292..4fe41456` (s1382)
is formatting-only canonicalisation of the cycle-665 flexi
policy/tests plus a reachability-allowlist entry naming the
pending renderer consumer (deform + upload through the scratch
pool, gated by the step policy). No new contract; Linux already
mirrors the policy (c665). This lands that consumer as the
queued Qt/.so U-66 next subset, in Linux desktop parameters:
one Filament/Vulkan viewport, render-thread-owned.

## Decisions

- **D-C666-1 job plan.** From the c665 verdict: Step →
  DeformAndUpload with exact per-stream bytes
  (`vertexCount * 3 * sizeof(float)`, positions == normals);
  culled/deferred → RetainLastPose (rest pose would pop), or
  RestPose when no pose exists yet; RejectedInvalid → RestPose
  always (a pose from non-finite inputs is never retained);
  zero vertices → RefusedEmpty, byte-overflow →
  RefusedCapacity, both distinct from culling.
- **D-C666-2 bounds.** Exact min/max over deformed positions
  into the scratch pool's 6-float bounds; empty/null/non-finite
  is invalid, never a zero box passed off as real. Upload is
  ready only for DeformAndUpload with sane bounds
  (finite, min ≤ max per axis).
- **D-C666-3 frame step budget.** Optional per-frame deform
  cap (0 = unlimited default; no number invented — the
  governor supplies it when wired). Deterministic first-come
  admission; excess becomes DeferredFrameBudget with bytes
  zeroed and the id remembered in a cap-bounded pending-retry
  list so next frame can prioritise it instead of the stagger
  slot adding a divisor cycle of latency. Non-upload plans
  never consume budget; admission clears pending.
- **D-C666-4 lifecycle.** Consumer owns the c665 gate + budget
  for the single viewport; `src/main.cpp` constructs it
  (replacing the bare c665 gate). Upload tokens are
  (generation, sequence), completion exactly-once and only for
  the latest token of the current generation — a stale async
  upload after region change/teleport/window reset mutates
  nothing. Reset keeps scratch capacity and cumulative totals,
  zeroes contents/bounds, clears pending + frame counters.

## Pending (labelled, not faked)

Qt6/moc compile of the main.cpp wiring; real base .so scene
feed calling `planPrim` per prim and the Filament/Vulkan
vertex upload itself (U-66 contract-only — nothing deforms
yet, no live parity claimed); governor-supplied frame cap;
arm64 full-suite CI. #776 untouched.
