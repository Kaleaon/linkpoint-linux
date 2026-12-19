# C782 — Shader variant warmup gate (Linux parameters)

Mirror cycle 782. Origin: Android `949629da` "Gate Filament
shader variant warmup on software OpenGL ES renderers"
(newest genuine in Android `6008154d..de592ab7` 4c/5f; rest
soak-test/merge; Apple `d193a3d4..08e35bb6` PiP
defaultEnabled key + resampler rounding queued). Android
exact: `isShaderVariantWarmupSupportedOnOpenGlEs` delegates
to the same software-GLES classifier as c774;
`shaderVariantWarmupSupported` resolved once at construction
(non-GLES never consults it); both `warmCoreMaterialVariants`
and `warmOptionalMaterialVariant` return early when
unsupported or destroyed — no eager
`Material.compile(HIGH, ...)` queue of 180+ GLSL variants
whose `SKINNING`/`SHADOW_RECEIVER` variants exceed
SwiftShader's 256 vertex-uniform-vector cap or wedge its
translator; exact active variants compile lazily on draw.
Where warmup runs, `variantMaskFor` strips
`SHADOW_RECEIVER`+`VSM` when `allowShadows=false` and
`SKINNING` when `allowSkinning=false`; `vsmEnabled` is
itself gated by `shadowsSupported` at both call sites, and
`allowShadows`/`allowSkinning` carry
`shadowsSupported`/`gpuSkinningSupported` (c774/c776).
Linux gap grep-verified: no variant-warmup policy.
Translated to Linux parameters: Qt6 desktop, mouse +
keyboard, Filament on Vulkan primary over the base
linuxX64/linuxArm64 C ABI (`lp_c782_shaderwarm_*`); the GLES
fallback path is where this gate bites, Vulkan never
consults it (Android exact). Renderer/build strings arrive
from the shell probe via base; no protocol behaviour
invented. Qt6/moc renderer mount + base .so renderer-probe
feed U-66 pending; arm64 full suite CI pending; #776
untouched. Queued: Notecard CRLF `db9c8a25`, stale-swimming
`11fbea72`, PiP l10n `6313d525` + Apple PiP key
`5a29e982`/resampler `08e35bb6`, shape-persisted `325a6ca6`.

## Decisions

- **D-C782-1 support.** shaderVariantWarmupSupported shares
  the c774 classifier shape: non-GLES (Vulkan lavapipe
  included) never consults it, software GLES unsupported,
  blank/unknown real. Resolved once at construction; the
  180+ variant flood / 256 cap are the recorded cause,
  never new knobs.
- **D-C782-2 scheduling.** Core and optional warmup schedule
  iff supported and not destroyed; unsupported/destroyed
  schedule zero and fall back to lazy on-draw compile of
  exact active variants, never a partial queue.
- **D-C782-3 masks.** variantMaskFor exact Android name
  classes (lit-skinned, `prim_lit_blend_2pass` no VSM,
  lit-static, unlit-skinned, unlit-base 0, unlit-fog, else
  scene) over Filament `UserVariantFilterBit` values; SSR
  bit iff ssrEnabled on lit classes, VSM bit iff
  vsmEnabled && allowShadows; `!allowShadows` strips
  `SHADOW_RECEIVER`+`VSM`, `!allowSkinning` strips
  `SKINNING`, other bits preserved verbatim.
- **D-C782-4 consumer.** Qt objectName + KEY only, reason
  non-GLES/real/software/destroyed (destroyed outranks
  software); polite AT-SPI, no focus steal, no English
  literals; counters per reason; teardown clears counters
  and refuses all warmup (lazy only) until re-created.

Defects not copied: eager HIGH compile flood on software
GLES; warmup after destroy; shadow/VSM/skinning variants
warmed past their gates; vsmEnabled read raw; Vulkan gated;
blank=software; partial queue; English literals.
