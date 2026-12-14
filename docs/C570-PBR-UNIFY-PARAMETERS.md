# C570 — PBR unify parameters (Linux)

Mirror cycle 570: Android PR #527 "Unify static and GPU-skinned PBR
materials with lit blending" (merge acda9de9, head 84feca0b, base
4d6b86a5, 49f +840/-2124). Linux translation: desktop Vulkan
Filament, Qt6 graphics-settings surface, XDG prefs. Qt6 wiring,
base linuxX64/linuxArm64 `.so`, and desktop `.filamat` recompile
are U-66 pending — contract-only, labelled. Credits c466
materials/matc, c519 LitTransparentBlend, c554 LitShaderContract,
c429 GPU skinning, E-5 glow.

- D-C570-1 Canonical set: `prim_lit`, `prim_lit_mask`,
  `prim_lit_blend`, `prim`, `prim_blend` for static AND GPU-skinned
  faces. Retired: `prim_lit_skinned`, `prim_lit_skinned_mask`,
  `prim_lit_skinned_blend`, `prim_unlit_skinned` (never loaded or
  preloaded; name→canonical mapping kept for migration diagnostics).
- D-C570-2 Skinning is a variant: default `vertexDomain : object`,
  no `variantFilter : [skinning]`, matc compiles skinning variants
  into every core material. `gpu_skinning_enabled` default on;
  settings copy names the core-material variant, never a retired
  `.filamat`.
- D-C570-3 Routing: HIDDEN→MASKED_LIT; MASK→MASKED_LIT even when
  glowing (fullbright→UNLIT_BLEND); BLEND→BLEND_LIT unless
  fullbright or Battery Saver/CONSERVE `allowLitBlend` off;
  OPAQUE semi-transparent (alpha < 0.99 or blend flag)→BLEND_LIT
  under the same gate; HUD stays unlit.
- D-C570-4 `uGlow` declared in all three lit materials, additive
  into emissive before assignment; blend premultiplies by alpha
  (`c.rgb * c.a`). Emissive weight 0.0 (c554).
- D-C570-5 Cache keys: `cutoff` and `glow` separate fields (old
  `cutoffOrGlow` collision removed); `doubleSided` in unlit and lit
  keys; skinned key classes and caches gone; isolation key kept.
- D-C570-6 Eight shared includes under `materials/include/`
  (params/helpers/base_sample/channels/normal_and_post/water_fog
  params/helpers/fog), expanded identically by compile script and
  runtime `.mat` fallback. Defects not copied: origin expansion is
  single-pass with no cycle detection and accepts `../` traversal —
  Linux contract is recursive, depth-capped (8), cycle-checked,
  traversal/absolute names rejected, missing include is an error.
- D-C570-7 Renderer: skinned avatars/rigged meshes on canonical
  materials, `uUvXform`/`uRotation` unified (no
  `usesLitSkinnedUvParams` branch), refog/forEach broadcast to lit
  opaque+masked+blended, `AVATAR_SKIN_PBR` metallic=0 fallback for
  non-PBR rigged bodies/clothing preserved.
- D-C570-8 Diagnostics/bundles: `prim_lit_blend` joins the
  UNLIT_WHITE_UNTEXTURED check (>0.90 RGB, alpha >0.25, no texture)
  without UNLIT_ALPHA_BLEND; 18 `.filamat` remain, 4 optional
  preloads removed (~845 KB on Android), matc pin 1.81.1.

Defects/divergences not copied: non-recursive include expansion,
cycle/traversal acceptance, NaN cutoff/glow key fields, masked+
blended key states, stringly-typed shader-path diagnostics (kept
only as the wire label), and the glowing-mask deviation from the
viewer's canRenderAsMask note (llface.cpp) — recorded as a
deliberate Filament-side divergence, not viewer parity. Voice
churn in the PR is out of scope. Linux `materials/` still carries
`prim_lit_skinned_mask.mat`/`prim_unlit_skinned.mat`; deleting them
plus desktop-Vulkan recompile is U-66 catch-up, not claimed here.
