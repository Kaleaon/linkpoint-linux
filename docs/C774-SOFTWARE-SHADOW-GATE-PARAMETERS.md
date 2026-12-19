# C774 — Software-GLES shadow gate (Linux parameters)

Mirror cycle 774. Origin: Android `b0a1c1b5` "Publish #649:
gate Filament shadow mapping off on software OpenGL ES".
With post-processing (#646) and GPU skinning (#648) already
gated off, the multi-teleport soak hung at teleport-cycle-3
on SwiftShader with no logcat for 114 s: shadow mapping was
the remaining multi-pass feature (default detail 2 =
3-cascade CSM, 1536-class maps, screen-space contact
shadows, spot maps at detail >= 2, projector pass), every
caster drawn into each cascade through Filament's built-in
depth material and every lit material carrying the
shadow-sampling variant, re-compiled as the frame governor
stepped down. Android `isShadowsSupportedOnOpenGlEs`
delegates to the FXAA software classifier; the renderer
resolves support once at construction (non-GLES always
supported), derives effective detail (0 unsupported, picked
verbatim supported), view shadowing from effective detail,
shadow type pinned PCF, spot detail from effective detail,
and no renderable casts or receives shadows unsupported.
c774 deltas: Android `a890df4b..b0a1c1b5` 5c/16f (genuine
head `b0a1c1b5`; `11fbea72` stale-swimming and `6313d525`
PiP l10n queued, viewport/spotless test-only), Apple
`cbe871a8..38769b0d` 1c/11f stale-API test repair.
Linux gap: c467 shadow gate (ES3-class + detail>=1 +
!powerSaver) has no software-renderer classifier, no
effective-detail hard-off, cast/receive ungated by
renderer. Translated to Linux parameters: Qt6 desktop,
mouse + keyboard, Filament on Vulkan primary over the base
linuxX64/linuxArm64 C ABI (`lp_c774_softshadow_*`); the
GLES fallback path is where this gate bites, Vulkan never
consults it (Android exact). Renderer/build-identity
strings arrive from the shell probe via base; no protocol
behaviour invented.

## Decisions

- **D-C774-1 classifier exact.** Software iff lowercased
  GL_RENDERER contains `swiftshader` / `llvmpipe` /
  `lavapipe` / `android emulator`, or lowercased build
  identity (fingerprint+model+hardware+product) contains
  `sdk_gphone` / `sdk_slim` / `emulator64` / `goldfish` /
  `ranchu`. Case-insensitive substring; unknown/blank is
  not software (real GPUs keep shadows). Renderer tokens
  read only from the renderer, build tokens only from
  build identity.
- **D-C774-2 support + effective detail.** Supported iff
  backend is not OpenGL ES (Vulkan/other never consult the
  classifier, lavapipe-on-Vulkan included) or the GLES
  renderer is not software; resolved once at construction.
  Effective detail = picked verbatim when supported (0
  stays 0, 2/3 pass through — Android test pins), else 0.
  The picked setting is never rewritten.
- **D-C774-3 every consumer reads the gate.** View
  shadowing iff effective detail >= 1 (c467); shadow type
  pinned PCF, never PCSS; spot detail 0 when budget
  disallows / GPU overloaded / battery saver, else the
  effective detail; cast iff supported + not HUD + wanted;
  receive iff supported + not HUD (split/blend iff
  supported). Unsupported compiles no depth/shadow-
  sampling variant and rasterizes no cascade/contact/
  spot/projector pass — unshadowed, never half-shadowed.
  HUD never casts or receives on any renderer.
- **D-C774-4 consumer.** Qt objectName + KEY only, reason
  distinguishes non-GLES bypass / real-GLES / software-
  GLES; polite AT-SPI, no focus steal, no English
  literals; counters per reason; teardown clears counters
  and refuses shadows (effective 0, no cast/receive) —
  fail unshadowed, never fail wedged.

Defects not copied: shadows left on software GLES; picked
detail read past the gate; Vulkan gated by the GLES
classifier; blank/unknown treated as software; cast/receive
surviving unsupported; HUD casting/receiving; PCSS on
software; user setting rewritten to 0; English literals.

## Pending (honest labels)

Qt6/moc renderer mount and base .so renderer-probe feed are
U-66 contract-only; arm64 full suite CI pending; #776
untouched. Queued next: ground-sit teleport queue
`af0bbf05`, stale-swimming `11fbea72`, PiP l10n `6313d525`.
