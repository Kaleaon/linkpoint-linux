# C484 — Slot-managed World HUD + categorized tool hub (PR #278)

Target: Android PR #278 merge
`7ba8e83b00402c58b68d4054ed9e5ce2b42d5e48`, head
`979a28e958676a0fcc0378131f85dbec7e06ba45`, base
`c66e14bca8124766f32145eea7a31e1679e9507e`, 19 files
+2243/-1947, read exact via PAT gh.py
(`GET pulls/278` + `pulls/278/files`, GH_LIMIT large;
WorldScreen.kt patch omitted by API, read at head via
contents). Android main had moved to b28b84cb at read
time; briefed cbe5c2df is an ancestor. Credits c472
HUD slot coordinator, c468 ShellChrome, c477
EntityA11y. PR #292 remains queued.

## Android contract (exact)

- Insets/slots (D-C484-1): `WindowInsets.safeDrawing`
  unconditional on the HUD container in normal and
  Zen modes. Four non-overlapping slots: top-start
  Voice/Quick/Tools pill bar (audio-mute chip also
  present), top-end 1-tap Zen (+MCP kill chip,
  notification badge), top-centre single banner,
  bottom thumb zone (movement pad + opposing
  Cam/Fly). All controls ≥48×48dp. Chat bar iff
  !zen && no pick; bottom clearance 70dp with chat
  else 16dp; joystick 112dp below 600dp width else
  136dp; pad hidden in Zen/IME.
- Banner (D-C484-2): strict priority HUD_ADJUST >
  DIAGNOSTIC_PICK > MCP_APPROVAL > LOVENSE_CONSENT >
  RENDER_FALLBACK > AUTOPILOT > CAPTURE_STATUS, one
  at a time, none when idle. Call-site gating: all
  kinds !zen except MCP approval (Zen-visible);
  Lovense consent also !DND && enabled && pending.
- Thumbstick placement (D-C484-3): LEFT/RIGHT/
  AUTO_HIDE (Left/Right/Auto-Hide, short Auto),
  `fromKey` trim + case-insensitive + default LEFT,
  persisted `thumbstick_placement`, ViewerHost flow
  + setter (persist then publish), QuickPrefs
  selector. LEFT pad BottomStart / CamFly BottomEnd;
  RIGHT mirrored; AUTO_HIDE = LEFT + auto-hide with
  manual reveal/hide buttons, revealed=false at
  start and reset on Zen change.
- Coverage (D-C484-4): modelled chrome fraction
  (210×48 top bar, 48×48 Zen, joystick circle,
  48×48 style toggle, 132×48 Cam/Fly, chat
  min(max(w−16,0),680)×48) / viewport, clamped;
  390×844 ≈ 14.83% ≤ 15% guardrail.
- Cam sheet (D-C484-5): `world_cam_bottom_sheet`
  replaces 336dp floating panel + 300dp hover
  popover; shown iff !zen && no pick && expanded.
  Camera Mode (Follow/Free Orbit/Pan Only/
  Mouselook), Angle Presets + custom angle +
  bookmarks (only when non-empty), Zoom & Pitch,
  Hover Height canonical home (−0.5..+0.5 m,
  ±0.01 m, reset iff |h|>0.004).
- Tools sheet: `world_tools_drawer` replaces flat
  13-chip row + top drawers. In-World Daily 3-column
  grid: Photo, Poser, Mini-Map, AO, Quick-Touch,
  Teleports (+searchable history), Body Shape,
  Stats, Inspect (developer only). Safety &
  Integrations only when RLVa/Lovense/MCP/kill
  active: RLVa (count), Lovense/Paused, Panic Stop,
  Kill Switch (source "World Tools"). Open in More:
  Gestures/Area Search/MCP Agent/Diagnostics →
  canonical MoreScreen with returnTab=WORLD
  (1-tap Return to World); MCP_CENTER aliases
  MCP_AGENT. `anyBottomSheetExpanded` (cam/tool/
  pick/shared-media) auto-hides the minimap.
- Dedup: stand-up chip and camera-mode chip removed
  (bottom stand button / Cam sheet canonical);
  QuickPrefs drops Movement Style, Joystick Axis,
  Always Run, Flight, Hover, Camera Presets, keeps
  Presence, Thumbstick, Sky & Lighting, Graphics &
  Performance; 6 orphan strings pruned. New test
  WorldHudSlotArchitectureTest (220 lines) plus
  updated contract tests; PR verification headless,
  on-device rendering explicitly not executed.

## Linux desktop translation (never Android copy)

D-C484-6: Filament/Vulkan viewport as central
widget; Slot1 QToolBar, Slot2 corner toolbar, Slot3
single banner strip (AT-SPI alert for approval/
consent), Slot4 bottom-dock corners mirrored by the
same placement enum in QSettings
(`thumbstick_placement`, shared across windows).
Cam/Tools as resizable QDockWidget/QDialog, not
modal bottom sheets; keyboard-first (slot Tab
order, Esc closes, Tools/Cam/Zen shortcuts), ≥48
logical-px targets, insets from available geometry/
panel struts applied in Zen too, minimap dock
auto-hidden while Cam/Tools/pick/media surface is
open. Contract-only: no HUD surface in `src/` yet,
Qt6 absent on VM — wiring labelled pending.

## Defects not copied

(a) Coverage is a model omitting mute chip, stats,
stand button, XR/beacon chips, banner, minimap,
insets, padding — Linux measures real rects.
(b) AUTO_HIDE has no idle timer (manual reveal/hide
only; state survives placement/tool changes) —
Linux adds idle timeout + placement reset.
(c) Banner "queue" never queues/ages; lower kinds
starve, and Lovense consent is Zen/DND-suppressed
while MCP approval is not — Linux never suppresses
consent/safety banners. (d) Safety pills keyed on
config-enabled, not active output (Panic Stop gone
if Lovense disabled mid-output); ≤2-tap claim fails
in Zen. (e) QuickPrefs dedup orphans Always Run /
Joystick Axis with no canonical surface in the PR.
(f) Source-substring tests, no rendered-layout or
on-device proof in the PR.
