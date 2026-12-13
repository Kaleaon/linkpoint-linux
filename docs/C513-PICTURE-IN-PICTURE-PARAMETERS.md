# C513 — Picture-in-Picture (Android PR #390)

Mirror cycle 513 (Linux). Android origin: PR #390 merge
`671b9b4e3f4ee569fa9275c1f80d8d2ff0a301a4`, head
`27a88e770295101de07296c255c52f8c361425a2`, base
`2969e5701db536ae1266f8b21fc721f763bdce03`, 21 files
+770/-71, read exact via PAT (`gh.py GET pulls/390` +
`pulls/390/files` + `pulls/390/commits`, GH_LIMIT=1000000,
uppercase). Contract:
`include/linkpoint_linux/PictureInPicture.h`
(D-C513-1..7), harness `picture_in_picture_harness`,
C ABI `lp_c513_pip_*` + labelled stub. Credits c509
thermal/30 FPS, c512 owning-window focus, c507
AgentPause, c511 clear-held. Camera-bookmark Linux leg
still owed.

## Linux translation (not a copy)

- Opt-in `picture_in_picture_enabled` (default off).
  Eligible only when connected/reconnecting on the World
  tab with the viewport visible, no modal open, and
  window-system support present (support defaults false,
  not Android's true).
- No Android PiP service exists on Linux and Wayland
  clients cannot demand always-on-top or placement. The
  world `QMainWindow` transforms in place: chrome hides,
  it resizes to a 16:9 mini viewport (480x270 logical
  default, work-area clamped), and keep-above is
  requested — `_NET_WM_STATE_ABOVE` on X11, a KWin rule
  on KDE Wayland, honestly unsupported/no-guarantee on
  generic Wayland. Same window preserves the Filament
  Vulkan surface/swapchain across the resize; other
  windows are untouched. Source-rect hint is the
  viewport rect, not the whole window.
- Two actions in order: voice mute toggle (disabled
  without a voice session) and restore, which returns
  saved geometry and maximized/fullscreen state exactly.
  Keyboard shortcuts, context menu, AT-SPI labels.
- Mini visible counts as foreground (AgentPause
  suppressed) until mini closes and no window remains
  visible; rendering continues visible-and-not-minimized
  regardless of focus. Disconnect, setting-off, or
  leaving World auto-exits mini (Android shows the login
  screen inside PiP); WM close in mini restores, never
  quits. Entering clears held input and halts movement;
  world input is inactive in mini.
- Chrome-free: no nav, banners, toasts, crash/MCP/update
  surfaces, notification drawer, appearance/balance/
  profile/abuse/URI dialogs, snapshot sheet, RLVa
  vignette, or worn-HUD pass in mini.
- Render caps: 30 FPS via `ceil(refresh/30)` divisor
  (never above 30), 0.50–0.65 render scale, lightweight
  upscaling, post-FX capped, worn HUD paused. With
  dynamic resolution off the scale is fixed at 0.65
  rather than forced dynamic.

## Defects not copied

Settings summary claims leaving the World tab shrinks
the viewport (Android enters on leaving the app);
`deviceSupported` defaults true with no visible/modal
check; no exit on disconnect/setting-off/tab change;
notification drawer not suppressed and Compose HUD
overlays mostly still render despite the PR claim;
source-rect hint is the whole decor view with fixed
16:9; mute offered with no voice session; dynamic
resolution forced on and the GLES path caps only max
scale with `batterySaverActive` ignoring PiP;
`isPowerConstrained` treats PiP as power pressure and
the badge masks Eco; unsynchronised telemetry
read-modify-write; unrelated `nanoClock` injection
bundled in NativeBufferPool/SharedTextureCacheCoordinator
(not mirrored here).

## Pending (contract-only, labelled)

Qt6 window transform / keep-above requests, Filament
Vulkan resize, base linuxX64/linuxArm64 `.so` link, and
a live X11/Wayland mini-window leg are pending — no
Qt/live claim is made from this contract + harness.
Generic Wayland keep-above remains compositor-dependent.
