# C508 — Hardware texture compression (Linux parameters)

Mirror cycle 508: Android PR #391 (merge
`38a8ddb027fdf09b9da544a37063e16e144e08db`, head
`53b1c7669f507a3f47d92817c957617de5ce17f3`, base
`3b24f1dad6e774a112e7c765c83bbc751b96c17d`, 15 files
+2005/-141) — ASTC 4x4 / ETC2 transcoding of decoded
JPEG2000 world textures into compressed mip chains
before Filament upload. Briefed PR #331 was CI /
Dependabot / tooling only, so the leg fell through to
#391 per brief order. Contract:
`include/linkpoint_linux/TextureCompression.h`
(D-C508-1..7), harness `texture_compression_harness`.
Camera-bookmark Linux leg still owed; not claimed here.

## Linux translation (never copy)

- Desktop Vulkan feature probe, once per physical
  device (re-probe on device switch):
  `textureCompressionBC` first — BC7 for opaque and
  alpha (wireId 4, cacheTag `bc7`, a Linux extension
  that cannot collide with the Android wire ids) —
  then `textureCompressionASTC_LDR` (ASTC 4x4 both),
  then `textureCompressionETC2` (ETC2_RGB8 opaque /
  ETC2_EAC_RGBA8 alpha), else RGBA8. Android's
  ASTC-first ladder is a mobile-GPU ladder; desktop
  GPUs are BC-first and often lack ASTC/ETC2.
- A probed profile reaches the fetcher only when it is
  enabled AND a block compressor is available;
  otherwise textures stay RGBA8 with GPU-generated
  mips. Compressor output is validated level-by-level
  (full pyramid to 1x1, exact block byte sizes)
  before it is trusted or disk-cached.
- LPTC disk cache (20-byte LE header, version 1,
  `texc`/`texcm` keys with profile suffix) under
  `QStandardPaths::CacheLocation`; decode rejects bad
  magic/version/wireId, unknown flag bits, truncated
  chains, wrong level sizes and trailing bytes.
- Upload: compressed chains upload every level
  top-down with usage DEFAULT and never call
  `generateMipmaps`; staging slabs release in the
  completion callback and on throw. Uncompressed
  uploads level 0 top-row-first and generates mips.
- Eviction charges exact compressed pyramid bytes
  (BC7/ASTC/ETC2-RGBA 1.0 B/px, ETC2-RGB 0.5 B/px).
- Encode on a worker pool (QtConcurrent), never the
  GUI/render thread. Preferences → Graphics shows the
  probed profile as AT-SPI-labelled read-only status
  with an Auto/Off choice (Off = uncompressed).
  Mouse/keyboard/multi-window behaviour unaffected.

## Defects in the Android slice, not copied

Encode-side level-size validation missing; decode
accepts truncated chains and unknown flag bits;
`targetMaxDimension` unchecked on decode;
`mipLevelBytes` coerces non-positive dims to 1;
compressor output trusted if merely non-empty;
profile never re-probed on device recreation;
sRGB-space 2x2 box downsample recorded as an encoder
quality choice, not inherited silently; native
library load failure silent; cache invalidation by
manual version tag only. See header for the full list.

## Pending (honest)

Qt 6 build (absent on VM), Filament Vulkan wiring,
BC7 encoder, base linux .so C ABI, and a live
texture-memory leg are all pending — this cycle is
contract + harness only, labelled as such.
