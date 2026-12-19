# C781 — Software-GL surface cap 480 (Linux)

Mirror cycle 781, queued parity: Linux
`SoftwareGlSurfacePacingPolicy` cap 720 (c779,
landed c780 `81d56ebe`) trailed Android cap 480.
Android exact, audited via PAT route:
`2832a7d31b0ea35b71bf61dd6ce92283c967342f`
"world: cap software-GL surface at 480 long edge
(Publish #663 soak)" — 1 file, +1/-1:
`SOFTWARE_GL_MAX_SURFACE_DIMENSION` 720 -> 480 in
`WorldRenderer.kt`. Rationale verbatim in substance:
Publish #663 soak wedged at teleport-cycle-1 despite
the 720 cap and 24 FPS pacing; watchdog heartbeat
stopped, host CPU saturated by SwiftShader
rasterising the surface; software-GL users get a
softer image instead of a frozen one. Compositor
upscales; Vulkan/real GPUs keep native surface.
Nothing else changed — gate, proportional scale,
pacing untouched. Translated: Qt6 desktop,
mouse + keyboard, resizable windows, llvmpipe
software rasteriser, over base linuxX64/linuxArm64
C ABI (`lp_c781_softgl_*`, c779 ABI values updated);
no protocol invented. Qt6/moc renderer mount +
base .so renderer-probe feed U-66 pending; arm64
CI pending; #776 untouched. Queued: Notecard CRLF
`db9c8a25`, stale-swimming `11fbea72`, PiP l10n
`6313d525`, shape-persisted `325a6ca6`.

## Decisions

- **D-C781-1 cap480.** Supersedes D-C779-2
  threshold: software && `max(w,h) > 480` => long
  edge 480, short edge proportional truncated,
  min 1 px, compositor upscales, viewport deferred
  until follow-up capped size. 1080x2400 -> 216x480.
- **D-C781-2 boundary.** `<=480` native (480x320
  native, 481 capped); old 720x480 now capped to
  480x320. Invalid dims refuse.
- **D-C781-3 unchanged.** Software gate
  (`!postProcessingSupported`), hardware/Vulkan
  native + user cap incl. uncapped, 24 FPS ceiling,
  lower user cap stays lower.
- **D-C781-4 consumer.** Capped key
  `software_gl_surface_capped_480`, pending
  follow-up must match the 480-capped size (old
  324x720 follow-up now mismatches), counters,
  Qt KEY-only polite AT-SPI, teardown refuses/clears.

Defects not copied: retaining 720 after the #663
soak wedge; capping Vulkan/real GPU; raising pacing
above a lower user cap; accepting the superseded
720-capped follow-up size; English literals.
