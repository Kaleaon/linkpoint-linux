# C775 — Software-GLES offscreen-pass gate (Linux parameters)

Mirror cycle 775. Origin: Android `29484160` "Publish #650:
gate offscreen passes off on software OpenGL ES". With
post-processing (#646), GPU skinning (#648) and shadow
mapping (#649, Linux c774) already gated, the multi-teleport
soak still wedged at teleport-cycle-1 on SwiftShader with no
logcat for ~117 s. The remaining multi-pass renders were the
offscreen passes never gated: the reflections cubemap rebuild
with its GPU GGX prefilter (dynamicSkyIbl defaults on,
rebuilds on teleport environment change), the local-probe
capture, the planar mirror pass, and the custom water
RefractionPass — which still ran because shouldRunRefractionPass
was fed the user shadowDetail (2), not the effective gated
detail (0), so its analytic-water fallback never engaged.
Each is a full extra scene render through the software
translator. Android fix, exact: `effectiveDynamicSkyIbl =
dynamicSkyIbl && postProcessingSupported` gates the
reflections/GGX rebuild, local-probe capture and ambiance,
and environment sync; mono and stereo refraction and the
planar mirror require postProcessingSupported; every
shadowDetail fed to refraction/mirror policy (moderate-load,
shouldRun, shouldRelease) is the effective gated detail.
Flat-colour skybox, ambient/directional lighting and analytic
water — the existing dynamicSkyIbl-off / shadowDetail-0
fallbacks — stand alone on software renderers; Vulkan and
real GPUs keep every pass. The soak wedge watchdog / bounded
main-thread hop in the same Android commit is test
diagnostics, not mirrored. c775 deltas: Android
`b0a1c1b5..97c2d214` 24c/42f (genuine `29484160` newest
bounded; `22b809a7` instancing gate, ground-sit `af0bbf05`,
stale-swimming `11fbea72`, PiP l10n `6313d525` queued; rest
CI/test/merges/dependabot). Linux gap: c774 shadow gate only,
no effectiveDynamicSkyIbl / postProcessingSupported /
offscreen-pass policy. Translated to Linux parameters: Qt6
desktop, mouse + keyboard, Filament on Vulkan primary over
the base linuxX64/linuxArm64 C ABI (`lp_c775_offscreen_*`);
the GLES fallback path is where this gate bites, Vulkan never
consults it (Android exact). Renderer/build strings arrive
from the shell probe via base; no protocol behaviour invented.

## Decisions

- **D-C775-1 support + effective toggle.**
  postProcessingSupported iff backend is not OpenGL ES
  (Vulkan/other never consult the classifier, lavapipe-on-
  Vulkan included) or the GLES renderer is not software
  (c774 classifier exact, blank/unknown real).
  effectiveDynamicSkyIbl = user toggle && supported. The
  user toggle is never rewritten.
- **D-C775-2 dynamic-IBL consumers read the effective
  toggle, never the raw one.** Reflections rebuild +
  apply-ready (also power-policy rebuild allowance), GGX
  prefilter, local-probe capture (base allowance still
  required), local-probe target release when effective is
  off, local-probe ambiance apply (only on an update),
  environment-sync currentDynamicSkyIbl and stats
  dynamicSkyIbl both report the effective value.
- **D-C775-3 refraction + mirror require
  postProcessingSupported** on top of their base policy
  allowance (mono also viewport size + water visible):
  mono refraction, stereo refraction and planar mirror
  never run on software GLES however the base policy
  votes. Every shadowDetail fed to refraction/mirror
  policy is the c774 effective detail, never the picked
  one: moderateLoad = balanced tier || effective <= 1,
  and the detail handed to shouldRun/shouldRelease is the
  effective detail verbatim. Fallbacks stand alone
  unsupported: flat-colour skybox, ambient/directional
  lighting, analytic water.
- **D-C775-4 consumer.** Qt objectName + KEY only, reason
  distinguishes non-GLES bypass / real-GLES / software-
  GLES / user-off; polite AT-SPI, no focus steal, no
  English literals; counters per reason; teardown clears
  counters and refuses every offscreen pass (effective
  off, no refraction/mirror/probe/reflections) — fail
  fallback-only, never fail wedged.

Defects not copied: offscreen passes on software GLES;
picked shadowDetail fed to refraction/mirror past the c774
gate; raw dynamicSkyIbl read by any consumer; Vulkan gated
by the GLES classifier; blank/unknown treated as software;
user toggle rewritten off; stats/env-sync reporting the raw
toggle; English literals.

## Pending (honest labels)

Qt6/moc renderer mount and base .so renderer-probe feed are
U-66 contract-only; arm64 full suite CI pending; #776
untouched. Queued next: instancing gate `22b809a7`,
ground-sit teleport queue `af0bbf05`, stale-swimming
`11fbea72`, PiP l10n `6313d525`.
