# C519 — Lit transparent blend PBR materials (Android PR #392)

Mirror cycle 519, Linux leg. Android origin: PR #392
"feat(renderer): add lit transparent blend PBR materials
for AlphaMode.BLEND faces", merge
`c4e8460f4aa1da2d3ee6bfca51ba1e86a6159d8c`, head
`ad872d78150ab25c9401f892b96bda847a24210f`, base
`4d6b9f65d89ce55e1e03776508bd6e72abe76e0c`, 16 files
+709/-53 (exact via PAT `gh.py pulls/392` + files,
`GH_LIMIT=10000000`). This cycle mirrors ONE bounded
slice: the blend/lit-transparent material policy
(registry, routing, performance fallback, colour,
caches, transparency parsing, camera/priority) as a
Qt-free contract. Camera-bookmark Linux leg still owed;
it does not displace this target.

Credits: c471 async material preload (13 core/7 optional
registry extended here to 14/8), c466 material
freshness/matc, c369 materials, glTF PBR alpha, glow
lit-variant rule. No duplicate contract.

## Contract (D-C519-1..9 in the header)

- `prim_lit_blend` core (14th): lit, transparent,
  depthWrite false, transparency default, premultiplied
  baseColor, PBR maps, uGlow, projector, amblit,
  underwater fog. `prim_lit_skinned_blend` optional
  (8th): GPU-skinned translucent, same premultiply/glow,
  no projector/amblit/fog (pinned).
- Routing: BLEND → LitVariant.BLEND / BLEND_LIT when
  not fullbright and allowed (glow does not divert);
  fullbright or disallowed → unlit blend. HUD always
  unlit. Skinned fallback to `prim_unlit_skinned`; CPU
  skinning only when both skinned shaders absent.
- Fallback: `!batterySaver && tier != CONSERVE`; tier
  flip resyncs blend-path faces only, never HUD
  (Android resyncs HUD prim_blend — not copied).
- Colour: uColor = TE × baseColor including alpha;
  premultiply rgb×a. Short/NaN channels defaulted and
  clamped (Android direct indexing crashes — not copied).
- Caches 256/128, trim to half, retired identity set,
  fog/destroy coverage; masked&&blended key invalid.
- Transparency: default/twoPassesOneSide/
  twoPassesTwoSides; unknown invalid, never silently
  default (Android else-branch — not copied).
- Camera-inside hide + transparent priority recognise
  both lit blend paths (Android camera set omits the
  skinned path despite its PR body — fixed here).

## Linux parameters

C++ + Qt 6 desktop, Filament Vulkan, base
linuxX64/linuxArm64 `.so` C ABI. One registry shared by
all windows; materials compile `--platform=desktop
--api=vulkan`, never copied mobile `.filamat`; fallback
reads desktop power profile / frame-governor tier.

## Verification / pending

`lit_transparent_blend_harness` (Qt-free, ASan+UBSan)
covers registry/defs, routing, fallback/skinning,
colour, caches, transparency, camera/priority, and the
C519 C ABI against the labelled stub. PENDING,
contract-only labelled: .mat sources + desktop matc
compile, Qt6/Filament loader and instance wiring, base
linux `.so` link, live render leg. Remainder recorded
in D-C519-8.
