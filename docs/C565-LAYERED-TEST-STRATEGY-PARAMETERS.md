# C565 — Layered test strategy (Linux parameters)

Mirror cycle 565. Origin: Android PR #573
"test(app): add layered Robolectric Compose UI tests and GMD
instrumentation suite", merge
16c066df4497cf47fbd6687eb3d7c5b2b345c194, head
73e314cbbe56135592a8302557fb07b2c1168d2b, base
8e18e321e893e6dbc768fb58817c50c4db952c19, 17 files +4040/-295.
Also landed since #538 and queued, not folded: #540 shared-state
kit/SimStats, #537 wearable UDP persistence.

Linux translation (C++ + Qt6, keyboard-first, XDG), contract in
`include/linkpoint_linux/LayeredTestStrategy.h` D-C565-1..8:

- L1 headless Qt Test, `QT_QPA_PLATFORM=offscreen`, AT-SPI
  semantics; L2 Xvfb/headless-Weston compositor instrumentation
  (focus, D-Bus second-instance activation); L3 native .so smoke
  (dlopen/dlsym/lifecycle, lavapipe); L4 live OpenSim gate only
  for network tests. L1–L3 hermetic; unavailable layer fails or
  reports unavailable, never silently passes. Only sanctioned
  skip: preflight proves no app/core change, reported skipped.
- Testable app seam: `initNativeGraphics()` virtual, test app
  no-ops Filament/Vulkan/base-.so while prefs/bug-reporter/
  image-cache/host stay wired; production must init.
- Pinned offline deps (origin pins: Robolectric 4.14.1,
  android-all 15-robolectric-12650502-i7, androidx-test
  1.6.1/1.2.1/1.6.2/1.6.1, sdk=35, managed API 34): exact
  versions, prepared before run, offline at run, checksums /
  strict verification, no `latest`/range/runtime download.
- Deep links: `.desktop` `x-scheme-handler/secondlife;sl;hop`,
  argv `%u` first launch, D-Bus activation after; SLURL and
  maps.secondlife.com routes persist startLocation (XDG
  config), presence-friends and voice routes do not; other
  schemes, credentials, control chars, oversize rejected.
- Login semantics: keyboard-first, named controls, password
  masked by default, explicit toggle, re-mask on focus loss,
  layout-pack switch (pipboy→swiss) preserves input/focus,
  never submits.
- Components: desktop entry, D-Bus service, opt-in systemd
  --user units, notification actions, XDG data
  shared/updates/bug_reports with traversal-proof joins.
- Native smoke: ASTC_4X4/ETC2_EAC_RGBA8/ETC2_RGB8 mip-chain
  byte sizes exact; base linux .so + voice APM symbols probed;
  unavailable is U-66 honest, not a pass.
- CI: required context, preflight, 60-min timeout, software
  GPU, cache read-only on PR, strict verification, report
  always.

Qt6 wiring + base linux .so U-66 pending, contract-only
labelled. Camera-bookmark + Linux #549 (c557) still owed.
