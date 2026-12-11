# C429 — GPU skinning for alpha/BoM/fullbright/Bento + dynamic VB churn (Linux parameters)

Mirror cycle 429. Target: Android PR #73 merge
`bc125f746fff99584c5265a09986681705402681` (19 files,
+1591/−162): "Enable GPU skinning for
alpha/BoM/fullbright/Bento meshes and eliminate dynamic
vertex buffer churn". Read exact via the PAT route
(commit JSON, GH_LIMIT=1000000) plus
`WorldRenderOptimization.kt` at that commit for the
pre-existing `shouldHideTransparentFace` /
`canUseOpaqueGpuSkinning` bodies PR73 calls.

## What PR73 changed (pinned contract)

- **Two new Filament materials** (landed here verbatim
  under `materials/`, same material language on
  Vulkan): `prim_lit_skinned_mask.mat` (lit, masked,
  maskThreshold 0.5, 15 parameters) and
  `prim_unlit_skinned.mat` (unlit, transparent,
  depthWrite false, 10 parameters incl. `uFullbright`,
  `uGlow`). Both `vertexDomain: object`, `doubleSided:
  false`, require `uv0, tangents, boneIndices,
  boneWeights`.
- **Eligibility** (`faceRequiresCpuSkinning` rewritten):
  a rigged face falls back to CPU skinning *only* when
  the specific skinned variant it needs is unavailable.
  Order: hidden → masked; BoM (non-PBR-opaque and
  alpha < 0.99 → unlit; alpha texture not fully
  transparent → masked; else lit); fullbright → unlit;
  PBR MASK (glow > 0 → unlit, else masked); PBR BLEND →
  unlit; opaque/none (alpha < 0.99 or alpha texture →
  unlit, else lit). BoM is evaluated before fullbright.
  Hidden = invisible texture, or alpha ≤ 0.01, or
  fully-transparent non-BoM texture (never HUD, never
  PBR OPAQUE). Hidden faces dispatch to masked with
  cutoff 1.0; masked cutoff otherwise resolved ?: 0.5.
  `prim_unlit_skinned` counts as blend for transparent
  render priority.
- **Bone cap**: Filament path 1..255 bones (ubyte
  indices); `canUseOpaqueGpuSkinning` also requires
  enabled, material ready, no CPU-required flag, all
  faces rigged, no face requiring CPU. System avatar
  body is now GPU-skinned when enabled and both
  `prim_lit_skinned` and `prim_lit_skinned_mask` loaded
  (unlit not required); pose-revision change uploads
  the bone palette instead of re-uploading vertex
  buffers. Avatar body geometry key asset
  `00000000-0000-4000-8000-0000a0a7a700`, lod `"body"`,
  maxIdx = clamp(jointCount−1, 0, 255).
- **Bento compaction** (core `AvatarRig.kt` +109, base
  candidate — base untouched, U-67 in flight):
  `compactFaceJoints` keeps only weighted (w > 1e-6)
  in-range joints in first-seen order, remaps to a
  compact 0..N−1 palette, returns null (per-face CPU
  fallback) over `maxBones`; zero active joints ⇒
  joint 0 alone; unweighted/out-of-range slots remap
  to 0. `flattenCompactedPalette` gathers active
  matrices column-major (16 floats each), reusing a
  scratch array when capacity suffices.
- **VB churn elimination**: each dynamic `GpuFace`
  owns two persistent direct buffers, alternating
  (xor 1); the pair is (re)allocated only when capacity
  < byteCount, resetting the index; steady state does
  zero `allocateDirect`. Dynamic packing writes stride
  28 (position f32×3, tangent quat SNORM16×4, uv f32×2)
  directly, with a pure-code normal→TBN-quaternion
  encoder (zero normal ⇒ +Z, |nz| < 0.999 branch, qw
  forced positive with 1/32767 min bias) replacing JNI
  `SurfaceOrientation`. Bounds half extents floor 1e-4.
  Skin stride 20 (4×ubyte indices + 4×f32 weights).
- **Cache keys**: `LitSkinnedMaterialKey` gains
  `masked` + `cutoff` (opaque factory sets false/0,
  masked factory true/cutoff); new
  `UnlitSkinnedMaterialKey` (color, glow, fullbright,
  texture native, UV transform, doubleSided);
  `RiggedMesh` geometry key gains `maxBonesLimit`
  (default 255). `baseColorFactor` alpha is now
  app × resolved (was app only). Unlit instances join
  relight; masked/unlit caches retire like lit-skinned
  (unlit via retired-unlit list).

## Linux translation (decisions)

- **D-C429-1**: no avatar/renderer surface in `src/`
  yet (LoginDialog/SessionController/main only), so
  this lands as pure C++ policy resolvers in
  `include/linkpoint_base.h` + stub implementation +
  `tools/gpu_skinning_harness.cpp`, plus the two `.mat`
  files. Qt/Filament wiring (material compile via
  matc, RenderableManager bone upload, texture-binding
  retirement) is catch-up, not faked.
- **D-C429-2**: Linux Filament/Vulkan bone cap is 255.
  The GLES leg is Android-only; its intent — per-face
  compaction under a cap, pooled staging — is mirrored
  via the compaction resolver, with 56 (ES 3.0) / 24
  (ES 2.0) kept as named constants for parity tests.
- **D-C429-3**: BoM-before-fullbright dispatch order
  preserved exactly.
- **D-C429-4**: never bind a non-skinned material on a
  GPU-skinned entity; missing masked shader ⇒
  CPU-skin-required + force sync (modelled as
  CPU_FALLBACK dispatch).
- **D-C429-5**: dynamic-buffer pair grows only on
  capacity < byteCount; freed on destroy.
- **D-C429-6**: unlit-skinned = transparent priority.

## Not mirrored (catch-up)

Qt/Filament renderer wiring (no surface in `src/`);
GLES shader/geometry-cache leg (Android-only, intent
mirrored); live alpha/BoM/fullbright/Bento avatar leg;
base promotion of the AvatarRig compaction half
(U-67 in flight, base untouched).
