# C554 — Lit-shader normal ordering + exposure-independent emissive (Android PR #546)

Mirror cycle 554 (Linux). Target Android PR #546 merge
`7fc0b2a0f9e8a061bcbe2a160845a2e65a76fff3`, head
`ec0104f0cd5dbb212d136758d407b14de4cc7756`, base
`671827d3ae528b39da0315f4abba740feb7fc3d4`, 14 files +167/-45
(6 `.mat`, 6 `.filamat`, `LitShaderContractTest` +120,
`GlowFaceMaterialTest` anchor 1.0 → 0.0). Deterministic queue
pick: first in #546/#549/#554/#542/#541/#520/#519/#517, merged,
substantive, not mirrored all-shells before (MIRROR-STATE grep:
queue mentions only; #568 c552, #574 c553 done). No skips.

## Android semantics (exact)

All six lit PBR shaders (static `prim_lit`, `prim_lit_mask`,
`prim_lit_blend`; GPU-skinned `prim_lit_skinned`,
`prim_lit_skinned_mask`, `prim_lit_skinned_blend`):

- TextureEntry UV first, then gated `material.normal`
  assignment strictly **before** `prepareMaterial(material)`
  (Filament transforms tangent-space `material.normal` into
  world `shading_normal` inside `prepareMaterial`; later
  assignments are ignored by directional + IBL lighting).
  Static gate `materialParams.uUseNormalMap > 0.5`, sampler
  `materialParams_uNormalMap`; skinned
  `materialParams.useNormalMap > 0.5`,
  `materialParams_normalMap`. Sample at
  `khrUv(uv, uKhrNormalXform, uKhrNormalRotation)`, decode
  `normalize(rgb * 2.0 - 1.0)`, linear — never sRGB-decoded.
  No map → geometric normal.
- `material.emissive = vec4(emissive, 0.0)` (was `1.0`):
  exposure weight 0, so normalized glTF emissive +
  TextureEntry glow are independent of Sunny-16 camera
  exposure and can reach the 1.0 bloom threshold. Camera
  exposure / light calibration untouched.
- Glow additive precedes assignment: opaque+masked
  `emissive += c.rgb * glow`, blended
  `emissive += c.rgb * c.a * glow` (static `uGlow`, skinned
  `glowStrength`).

## Linux translation (desktop parameters)

- This shell carries one of the six sources,
  `materials/prim_lit_skinned_mask.mat` (c466), and it had the
  exact defect. Fixed in place: TE UV → gated normal →
  `prepareMaterial` → emissive weight `0.0`. The Linux shader
  has no KHR normal-transform parameters yet, so the sample
  stays at the TE uv (remainder, not invented).
- Recompiled desktop-Vulkan `.filamat` with pinned matc
  1.81.0 (`tools/compile_materials.sh`, `--platform=desktop
  --api=vulkan --optimize-size`); never Android mobile
  bundles. Only the changed bundle differs; the other two
  recompiled byte-identical (freshness gate).
- `include/linkpoint_linux/LitShaderContract.h`: six-shader
  spec table (gate/sampler/glow tokens, blend, Linux-present
  flag), `validateSource()` source gate every future imported
  lit source must pass before its `.filamat` is committed,
  `decodeNormal`, `composeEmissive`, gate rule. C554 ABI
  (`lp_c554_litshader_*`) + stub, `lit_shader_contract_harness`.
- Credits: c466 materials/matc, c519 LitTransparentBlend,
  c467 GltfPbrShadow, E-5 glow ABI. No Qt/XDG surface.

## Defects not copied

(a) Android substring test fooled by comments, first-match
only → comments stripped, every assignment counted, exactly
one normal + one emissive. (b) Second `1.0` emissive could
hide → weight parsed on the sole assignment. (c) Line-based
srgb check misses multi-line samples → whole gated block
scanned. (d) `normalize(0)` on flat texel undefined →
degenerate/non-finite falls back to geometric, flagged.
(e) NaN glow/emissive propagates → sanitized, flagged.
(f) NaN gate undefined → map off. (g) Glow-before-assign
unguarded in skinned/blend → checked all six. (h) `.filamat`
freshness CI-only → matc recompile + diff recorded here.

## Remainder / pending (honest)

Other five lit sources + KHR normal-transform parameters +
Qt6/Filament loader wiring + base linux `.so` + live render
pending U-66. Shader source + contract only, labelled as
such. Camera-bookmark still owed separately. Base untouched
(U-67, no WORK-QUEUE claim); six-shader table is a base
candidate note only.
