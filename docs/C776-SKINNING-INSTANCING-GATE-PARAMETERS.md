# C776 — Software-GLES skinning + instancing gate (Linux parameters)

Mirror cycle 776. Origin: Android `22b809a7` "gate Filament
shadow mapping, GPU skinning, and instancing off on software
OpenGL ES" (queued since c775). Shadow mapping landed Linux
c774, offscreen passes c775; this is the genuine remainder:
hardware GPU skinning + static instancing. On software GLES
3.0 (SwiftShader/emulator) `GL_MAX_VERTEX_UNIFORM_VECTORS`
is 256: Filament `SKINNING_OR_MORPHING` shaders declare
`BonesUniforms[256]` + `MorphingUniforms[256]` and abort
linking; `CONFIG_MAX_INSTANCES` uniform arrays likewise
fail. Android exact: `hardwareGpuSkinningSupported` /
`staticInstancingSupported` false only on software GLES
(non-GLES never consults the classifier);
`effectiveGpuSkinningEnabled = user toggle && supported`
feeds the avatar GPU path, `canUseOpaqueGpuSkinning`,
skin-distance selection and the draw signature; CPU skinning
fallback renders/animates identically; static-instancing
eligibility returns false first when unsupported and prims
render individually. Linux gap grep-verified: no skinning/
instancing supported policy (c589 eligibility and the c429
opaque rule existed ungated). Translated to Linux parameters:
Qt6 desktop, mouse + keyboard, Filament on Vulkan primary
over the base linuxX64/linuxArm64 C ABI (`lp_c776_skininst_*`);
the GLES fallback path is where this gate bites, Vulkan never
consults it (Android exact). Renderer/build strings arrive
from the shell probe via base; no protocol behaviour invented.
Qt6/moc renderer mount + base .so renderer-probe feed U-66
pending; arm64 full suite CI pending; #776 untouched.
Queued: ground-sit `af0bbf05`, stale-swimming `11fbea72`,
PiP l10n `6313d525`.

## Decisions

- **D-C776-1 support.** hardwareSkinningSupported and
  staticInstancingSupported share the c774 classifier shape:
  non-GLES (Vulkan lavapipe included) never consults it,
  software GLES unsupported, blank/unknown real. The 256
  uniform-vector cap is the recorded cause, never a knob.
- **D-C776-2 skinning.** effectiveGpuSkinningEnabled = user
  toggle && supported; toggle never rewritten. Every consumer
  reads effective, never raw: avatar GPU-skin path, opaque GPU
  skinning (effective && materialReady && !cpuSkinRequired &&
  bones 1..255 && allFacesRigged && !anyFaceRequiresCpu),
  skin-distance active selection, draw-signature term.
  Unsupported or user-off falls back to CPU skinning.
- **D-C776-3 instancing.** Eligible iff supported && c589
  eligibility. Unsupported otherwise-eligible prims render
  individually, distinct from ineligible-by-shape; no batch
  formed, bounds pool untouched.
- **D-C776-4 consumer.** Qt objectName + KEY only, reason
  non-GLES/real/software/user-off (software outranks user-off);
  polite AT-SPI, no focus steal, no English literals; counters
  per reason; teardown clears counters and refuses GPU
  skinning + instancing (CPU + individual fallback).

Defects not copied: GPU skinning/instancing on software GLES;
raw toggle read; Vulkan gated; blank=software; toggle
rewritten; bones 0/256 opaque; individual fallback conflated
with ineligible; English literals.
