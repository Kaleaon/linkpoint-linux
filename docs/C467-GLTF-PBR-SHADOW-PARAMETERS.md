# C467 — glTF 2.0 PBR + Sun/Moon PCF shadows (PR #121), Linux parameters

Mirror cycle 467. Android PR #121 "Add glTF 2.0 PBR shaders and
Sun/Moon PCF shadows to OpenGL ES renderer": merge
`08aa6ce93ec6a4066e2900e8476d6347047603fb`, feature
`738da60bec156a6c8f8e36a5c28d9eff4d0ab29c`, 8 files +1100/-77,
read exact via PAT route (gh.py GET, GH_LIMIT=1000000, uppercase).
Credits cycle-466 Linux material freshness: the desktop-Vulkan
`.filamat` set + canonical `materials/` are what these PBR
parameters feed on this shell. No GLES GLSL is copied here.

## Android semantics (exact)

- Per-face glTF resolution: `SimObject.materialIds` (NULL_ID
  skipped) + `session.scene.overridesFor` → `ResolvedPbr.resolve`;
  `materialFetcher` wired through both `RenderBackendProbe` paths;
  `peekMaterial` into predictive preload (was `{ null }`); a
  pending fetch (peek null, no failure) marks pending textures;
  diagnostics now report `pbrAlphaMode` (was null).
- 4 slots (base color, normal, ORM metallic-roughness/occlusion,
  emissive), VRAM-budgeted cache uploads, avatar-appearance
  resolution, jelly faces load no slots and zero emissive.
  Defaults metallic 0, roughness 0.85, emissive 0, doubleSided
  false. ORM: r=occlusion, g=roughness, b=metallic, each times
  its factor; roughness clamp [0.04, 1], metallic [0, 1].
- AlphaMode OPAQUE (not transparent, cutoff 0, effective alpha
  forced 1) / MASK (cutoff = alphaCutoff) / BLEND (transparent,
  cutoff 0); face alpha = clamp(raw × baseColor.a); baseColor
  multiplies face rgb. Cull unless doubleSided (opaque + shadow
  passes); transparent pass and terrain never cull; back-face
  normal flip.
- Shading values: F0 = mix(0.04, albedo, metallic), GGX
  a=r², k=(r+1)²/8, direct radiance ×2.2 (sun × shadow, points
  × att×2.2), env ambient mix(0.68, 1.18, hemi)×ao, envSpec
  ×mix(ambient, fog, 0.45)×(1−0.7r)×ao, sRGB→linear piecewise,
  gamma 1/2.2 out. KHR_texture_transform per slot, identity
  (0,0,1,1)/(1,0) when absent. Derivative cotangent frame keeps
  32 B static / 64 B rigged strides.
- Shadow: single map, gate ES3 + detail ≥1 + !batterySaver +
  depth program + light len ≥1e-4 + dirZ > 0.03. Size
  clamp(blurHappySize(clamp(max(vw,vh),512,2048), scale), 256,
  2048), blurHappySize(x,s) = ((int)(x·s+16)) & ~15. Ortho
  halfExtent 48 m, lightDist 96, near 2, far 240, texel snap,
  DEPTH_COMPONENT24 → 16 fallback, NEAREST/CLAMP/compare NONE,
  polygon offset (2,4), terrain + opaque static/rigged once per
  frame before scene/post/stereo, freed in destroy().
- PCF: 4 taps (±0.5t, ±0.5t), t = 1/size (0.001 if 0),
  bias = max(0.0025(1−ndl), 0.35·0.0025), strength 0.68, edge
  fade 1−smoothstep(0.85, 1, edge), outside frustum → lit.
  Units base 0 / normal 1 / MR 2 / emissive 3 / shadow 4
  (terrain 5). Programs 10 → 12 (+SHADOW_DEPTH, +SHADOW_RIGGED).
  ES2 fallback: base color + emissiveFactor + unshadowed
  Blinn-Phong, no derivatives, no shadow sampler.
- Capability gating: Filament = 4-cascade PCF + projectors;
  GLES3 = single-map PCF, projectors disabled "Filament only",
  detail 2→1; GLES2 = shadows off "ES 3.0+", detail forced 0,
  resolution slider hidden.

## Linux desktop translation (D-C467-1..6)

Linux is the Filament row: C++ + Qt 6, Filament on Vulkan,
mouse+keyboard multi-window. 4-cascade CSM + spot projectors
enabled; PBR parameters land on Filament material instances
compiled by cycle-466's desktop-Vulkan route — never a GLES
shader port, never Android mobile `.filamat`. The single-map
size/PCF numbers are kept as the labelled fallback contract
(same blurHappySize formula per cascade map). Battery-saver
gate becomes a desktop power-saver flag, default off. Exact
contract: `include/linkpoint_linux/GltfPbrShadow.h` (Qt-free),
C467 C ABI in `include/linkpoint_base.h` + labelled stub,
`tools/gltf_pbr_shadow_harness.cpp`. Base untouched (U-67).

PENDING (honest, not faked): Qt6 build (absent), Qt/Filament
renderer + material-instance wiring (no surface in src/),
base .so link, live PBR/shadow leg on a real GPU.
