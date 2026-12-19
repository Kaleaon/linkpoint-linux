# C779 — Software-GL surface cap + 24 FPS pacing (Linux)

Mirror cycle 779. Newest genuine delta: Android
`a72f57c7` "pace software-GL rendering at 24 FPS"
(Publish #662 soak) in `3c09740b..325a6ca6` (rest
CI/merge/chat-i18n/shape-persisted `325a6ca6`);
Apple `8c4211ab..84129467` group-notice wiring.
Queued `23437bc7` surface cap lands with it — one
software-GL degradation contract. Android exact:
software OpenGL ES (SwiftShader/llvmpipe/emulator,
proxied by `!postProcessingSupported`) rasterises
every pixel on CPU; 1080x2400 at display refresh
saturated the host until the watchdog heartbeat
stopped (Publish #661/#662 wedges). Cap long edge
720 px (`setFixedSize`, compositor upscales,
follow-up `surfaceChanged` carries capped size,
viewport deferred); feed `FrameRateCap.FPS_24`
(existing lowest user cap) to pacing. Vulkan/real
GPUs keep native surface + user cap. Linux gap
grep-verified: c775/c776 gates, no cap/pacing.
Translated: Qt6 desktop, mouse + keyboard,
resizable windows, llvmpipe software rasteriser,
over base linuxX64/linuxArm64 C ABI
(`lp_c779_softgl_*`); no protocol invented.
Qt6/moc renderer mount + base .so renderer-probe
feed U-66 pending; arm64 CI pending; #776
untouched. Queued: Notecard CRLF `db9c8a25`,
stale-swimming `11fbea72`, PiP l10n `6313d525`,
shape-persisted `325a6ca6`.

## Decisions

- **D-C779-1 gate.** Software GL iff post-processing
  unsupported (Android proxy verbatim); supported
  => native surface + user cap, even 4K/uncapped.
- **D-C779-2 surface cap.** Software &&
  `max(w,h) > 720` => long edge 720, short edge
  proportional truncated, min 1 px, compositor
  upscales, viewport deferred until follow-up
  capped size. `<=720` native. Invalid dims refuse.
- **D-C779-3 pacing.** Software => 24 FPS ceiling;
  lower user cap stays lower (never raise above
  user/battery choice); uncapped becomes 24.
  Hardware keeps user cap incl. uncapped.
- **D-C779-4 consumer.** Combined plan,
  capped/paced/native/refused counters, pending
  fixed-size follow-up must match, Qt KEY-only
  polite AT-SPI keys, teardown refuses/clears.

Defects not copied: full-res CPU raster starving
watchdog; display-refresh pacing on software GL;
cap on Vulkan/real GPU; viewport set uncapped
before follow-up; pacing raised above lower user
cap; zero/negative surface accepted; English
literals.
