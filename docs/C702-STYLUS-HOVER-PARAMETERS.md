# C702 — Stylus hover reticle (Linux parameters)

Mirror cycle 702. Newest Android delta
`084bb47d..879a2f03` is 15 commits: PR #1554 UI
localization sweep (ratchets to zero), a CI
sync-branch split, and wall-clock polling removed
from unit tests. Linux already carries a
localization ratchet, so no genuine new feature
lands from that delta; this advances the #1252
remainder queued at c701 — stylus hover reticle
targeting with a primary side-button context menu
(Android `StylusHoverTracker.kt` @879a2f03).
Policy: `include/linkpoint_linux/StylusHoverPolicy.h`,
decisions D-C702-1..4. Cockpit cross-pane
drag-and-drop (the other half of #1252) stays queued.

## Behaviour mirrored

- Only stylus and eraser tools feed hover; mouse and
  touch never drive the reticle.
- Accessibility exploration runs first and wins:
  while it is active the tracker stays silent
  (TalkBack touch exploration on Android; AT-SPI
  exploration on Linux).
- Hover moves throttle to at most ~30 Hz: 34 ms
  minimum interval and 3 px minimum displacement,
  so hover ray-casts never stall frame pacing.
  Enter and exit forward immediately; exit forwards
  only when actually hovering; the first move after
  a reset dispatches.
- The primary side button is a rising-edge signal:
  it bypasses the throttle, never repeats while
  held, and release re-arms it. Styli that report
  the button as a separate generic press/release
  share the same edge state.
- A primary-button press opens the context menu at
  the reticle pick and swallows the gesture: no
  camera orbit, no tap-to-click.
- Detach / proximity loss resets tracking state.

## Linux parameters

- Qt6 desktop: `QTabletEvent` proximity enter/leave
  and hover for pen/eraser pointer types; mouse
  hover keeps its existing path. Resizable
  multi-window, AT-SPI names from catalogue keys
  (`shell.viewport.stylus_hover_status`), never
  hard-coded copy.
- Filament/Vulkan pick feed and the Qt6/moc tablet
  mount are pending U-66 — contract only, not
  claimed. Base linuxX64 `.so` C ABI carries the
  `lp_c702_stylus_*` surface; arm64 full-suite CI
  still pending.

## Defects not copied

- Android's `Long.MIN_VALUE` sentinel could overflow
  the elapsed subtraction on a backwards clock; Linux
  treats non-monotonic time as not-yet-due (first
  dispatch excepted).
- Android forwarded NaN coordinates toward the pick;
  Linux refuses non-finite positions without
  disturbing tracker state.
