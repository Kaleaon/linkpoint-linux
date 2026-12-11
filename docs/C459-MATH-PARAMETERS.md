# C459 — Centralized 3D math (PR #116)

Target: Android PR #116 feature
`4ea36fc33a9aefff9769a6c751c0cd491179becc`
(parent `abbdd3dd77388387cfc8e0e6d4cbae73919d3254`),
22 files: `core/scene/Math.kt` +173 (217 lines total)
and new `MathTest.kt` +171, deduplicating 20 call-site
files (Geometry, WorldRenderer, SharedSceneDiagnostics,
OpenXrSessionManager, SceneDiagnostics, AuroraAtmosphere,
AnimConstraints, AvatarBodyMesh, AvatarRig, CameraRig,
ColladaToGltfConverter, DynamicPrimEffects, FrustumCuller,
Glow, LlMesh, MeshUploadEncoder, PredictiveTexturePreloader,
PrimVolume, Sculpt, WorldPicker). Read exact via PAT route.

## Linux form

`include/linkpoint_linux/Math.h` (Qt-free, header-only,
namespace `linkpoint::math`) is the canonical header;
C ABI `lp_c459_*` in `include/linkpoint_base.h` reuses
existing `LpVec3`/`LpQuat`, computed for real in the
labelled stub by delegating to Math.h. No Qt/Filament
renderer surface exists in `src/` yet (LoginDialog /
SessionController / main only), so this is contract +
canonical header, not renderer wiring. Qt build pending
(no Qt 6 on VM), labelled, not claimed. Base untouched.

## Exact semantics

- `Vec3`: +,-,scalar *,dot,cross,length; `normalized`
  default eps `1e-12f`, fallback `+Z`, strict `>`.
- `Quat`: Hamilton *, `rotate` in Math.kt form
  `v + t*w + u×t` with `t=2(u×v)`, `inverse`=conjugate
  (unit only), `normalized` default eps `1e-6f`
  (distinct from Vec3), fallback IDENTITY, strict `>`,
  `fromPacked` w=`sqrt(1-|xyz|²)` if remainder >0 else 0
  (never renormalized), `aroundZ`.
- `smoothstep`: Hermite, equal-edge guard, t clamped.
- `composeTrsMatrix`: column-major `T*R*diag(s)`,
  scalar / Vec3+Quat / uniform overloads, quaternion
  used as-is, writes into caller `out[16]`.
- `normalizeVec3Array`: in-place, trailing partial
  triple untouched, same buffer returned.
- `computeSmoothNormals`: area-weighted, output size =
  positions size, out-of-range index skips whole
  triangle, partial index triple ignored, fallback
  Vec3, or per-component `fallbackNormals` getOrElse
  divided by `max(len,eps)` (zero fallback stays zero).

## Dedupe audit (Linux)

- DEDUPED: stub `lp_aurora_smoothstep` was byte-identical
  semantics to canonical smoothstep; now delegates to
  `linkpoint::math::smoothstep`.
- RETAINED, deliberately: `lp_glow_smoothstep` (clamps x
  to edges, no equal-edge guard — different), weather-precip
  double smoothstep (double precision), director `dir_v3_*`
  (normalize fallback is zero, not +Z; rotate float order
  differs), anim/avatar quat helpers (pinned by earlier
  cycles). Migrating those would change pinned behaviour;
  they are follow-up only where semantics match exactly.

## Decisions

- D-C459-1: Math.h is the one canonical copy; new Linux
  math code includes it, never re-derives helpers.
- D-C459-2: eps defaults stay distinct (Vec3 1e-12,
  Quat 1e-6); unifying them would break MathTest vectors.
- D-C459-3: rotate keeps Math.kt float operation order.
- D-C459-4: C ABI is pure (no session/renderer verb);
  array functions take explicit counts (C has no size).
- D-C459-5: Qt/Filament consumption (QVector3D/QQuaternion
  conversion at the Filament boundary, renderer call sites)
  is catch-up when a renderer surface lands; no conversion
  layer invented now.

## Verification

`tools/math_harness.cpp` transcribes every MathTest
vector plus Vec3/Quat basics, edge cases (length==eps,
reversed smoothstep, partial triples, short/zero
fallbackNormals, reversed winding), C ABI delegates,
and the dedupe audit. Full suite counts in
`docs/VERIFICATION.md`.
