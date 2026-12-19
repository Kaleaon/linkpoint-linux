# C786 — software-GLES GPU mipmap gate (Linux parameters)

Origin: Android `f664833e` "Gate software GLES GPU mipmaps and avoid
nDestroySwapChain wedge on flush timeout" (newest genuine in
709373c2..45c37a6b, 9c/18f exact via PAT compare; Apple
a45d5341..554625d2 splits platform). Queued, not duplicated: cubemap
GGX prefilter gate `526f6474`, null-capability poisoning
`30bf10fb`/`91fa4cf4`, MCP clipboard l10n `cb329cc4`/`6d34010d`.
The flush-timeout swapchain-wedge half is Android surface lifecycle;
no Linux contract, not mirrored.

Android exact: `isGpuMipmapGenerationSupportedOnOpenGlEs` delegates
to the same software-GLES classifier as c774. `WorldRenderer`
resolves `gpuMipmapGenerationSupported` once at construction
(non-GLES never consults it) and passes `allowGpuMipmapGeneration`
into `GpuTextures`, where `supportsSrgb8A8Mipmaps`,
`supportsRgb565Mipmaps` and `supportsRgba8Mipmaps` each become
`resolveGpuMipmapSupport(allow, probeFormatMipmappable(format))`
= `allow && probe`. Software GLES stalls/wedges Filament's backend
thread on `glGenerateMipmap(GL_TEXTURE_2D_ARRAY)` for `SRGB8_A8`
terrain detail arrays (and heavy uncompressed chains) during
multi-teleport soaks; gated off, uncompressed 2D and 2D-array
textures clamp to `levels = 1` without invoking
`Texture.generateMipmaps`, while pre-generated CPU mip chains for
compressed textures are kept. Vulkan and real GLES GPUs keep full
GPU mipmap generation.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan primary over linkpoint-base linuxX64/linuxArm64
C ABI; GLES fallback is where the gate bites):

- D-C786-1 support: `gpuMipmapGenerationSupported` shares the c774
  classifier shape — non-GLES (Vulkan lavapipe included) never
  consults it, software GLES unsupported, blank/unknown renderer
  counts real. Resolved once at construction.
- D-C786-2 format resolution: each of SRGB8_A8 / RGB565 / RGBA8
  support = `allow && formatMipmappable`; a failed probe is false,
  never assumed; gate off overrides a true probe for every format
  identically.
- D-C786-3 upload plan: uncompressed 2D / 2D-array levels = full
  chain (`floor(log2(max(w,h))) + 1`) iff resolved support, else
  clamped to 1; `generateGpuMipmaps` and GEN_MIPMAPPABLE usage iff
  levels > 1 via GPU generation. Compressed textures keep their
  CPU chain levels verbatim under the gate and never
  `generateMipmaps` (c508). Invalid dims/chain refuse, never
  coerce.
- D-C786-4 consumer: Qt objectName `gpu_mipmap_gate_status` + KEY
  `shell.render.gpu_mipmap_gate_status` only; reason
  non-GLES/real/software/format-not-mipmappable (software outranks
  probe); polite AT-SPI, no focus steal, no English literals;
  counters per reason; teardown clears counters and refuses GPU
  generation (levels=1) until re-created.

Defects not copied: generateMipmaps on software GLES; probe trusted
past the gate; compressed CPU chain stripped by the gate; Vulkan
gated; blank = software; GEN_MIPMAPPABLE at levels 1; English
literals.

Pending honestly: Qt6/moc renderer mount + base .so renderer-probe
feed U-66 contract-only; arm64 full suite CI pending; #776
untouched.
