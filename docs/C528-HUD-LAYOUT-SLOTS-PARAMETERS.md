# C528 — Measured HUD layout slots + compact controls (Linux)

Mirror cycle 528. Origin: Android PR #347 "Measure Compose HUD
layout slots and add compact phone controls", merge
`0b6df8fa2dfe11b4496d0fd33623366b7d414af9`, head
`6b0493e156700b2812ff48ea60342025e193958f`, base
`3bb6ed93c20416397c8834dbabe09b0ec6b39301`, 6 files +928/-170,
read exact via PAT `gh.py GET pulls/347` + `pulls/347/files`
(GH_LIMIT=10000000, uppercase). Credits c484 WorldHudSlots,
c472 HUD coordinator, c477 ≥48 targets, U-79 minimap. Contract:
`include/linkpoint_linux/HudLayoutSlots.h`, Qt-free; Qt6/.so
live link pending U-66 — contract-only, labelled.

## Origin semantics

- Measured, not hardcoded: top-end row width, top-centre banner
  height and both bottom cluster heights are measured
  (`onSizeChanged`); the top-start essentials bar's trailing
  padding is `max(measured top-end, 56) + 8` (was `end = 64.dp`).
  MCP kill chip stays inside top-end before the bell; Zen toggle
  present in normal and Zen modes.
- Banner-aware minimap: on compact phones (<600) an active
  banner (autopilot strip, MCP approval, …) pushes the minimap
  below `max(measured banner, 48) + 8`. Minimap 168 wide / 140
  radar canvas under 420, else 196/160; hint single-line
  ellipsis; RLVa and visibility gates unchanged.
- Pure geometry solver: `HudRect` (strict overlap, signed gaps)
  plus `solveTopSlots` / `solveBottomSlots` bounding boxes for
  top-start/top-end/banner/minimap and movement pad / action
  cluster / seated Stand / chat bar; zero overlap asserted over
  360×780, 390×844, 412×915 × LEFT/RIGHT/AUTO_HIDE × joystick/
  D-pad × MCP off/112/124 × banner none/56/180 × seated ×
  worn-HUD.
- Narrow action stack (<430): bottom-end chips in two compact
  rows ([Sit, HUD] above [Cam, Fly], Jump/Crouch row), worn-HUD
  scale/pan/reset collapsed behind "Adjust HUD" until active.
  Seated Stand in a centred band above both measured clusters
  + 8 gutter.
- Compact chat (<420): range toggle + channel label stacked in
  one 48 pill (range over `Ch 0`); tags
  `world_chat_range_toggle`, `world_chat_channel_label`,
  `world_chat_input` and send-on-Enter preserved; input width
  182 at 360 (≥180), 212 at 390, 234 at 412 by the pinned
  chrome formula. Wide form unchanged.

## Linux decisions (D-C528-1..7, in the header)

1. Strict `<` thresholds in Qt logical pixels (600/430/420/420);
   exactly at a threshold is the wide form. Never re-multiply by
   devicePixelRatio.
2. Clearance formulas pure and total (NaN/negative measurements
   fall back to pinned minimums; first frame seeded with
   minimums). Defects not copied: minimap-under-banner and the
   Stand band apply at any width when present — origin's
   compact-only gating overlaps at medium/wide widths.
3. Top solver geometry exact (edge 8, Zen mute+bell+toggle,
   banner `min(w-24, 460)` centred, minimap right `w-10`,
   hidden in Zen).
4. Bottom solver exact (edge 12, clearance 70/16, chat
   `min(w-16, 680)`, pad 48 / 152×208 / 112-or-136 joystick,
   action rows/widths 156/158/162/166 compact, 160/228/312
   wide, Adjust-HUD +2 expanded rows, placement mirroring,
   Stand 128×48 centred).
5. Compact minimap is size selection after the visible/RLVa
   gate; ≥48 targets and focus stops in both forms.
6. Compact chat pill: Say→Shout→Whisper cycle, accessible name
   carries range + channel; measured pill width feeds the
   input-width formula (origin assumed 48 while the pill is
   minWidth 48, so "Whisper" could silently break ≥180).
7. Qt6 translation: QLayout sizeHints / resizeEvent supply
   measurements; compact forms engage on narrow resizable /
   tiling / split-screen windows; focus and focus order survive
   compact↔wide toggles; AT-SPI names; no new XDG keys
   (placement stays c484's `thumbstick_placement`); Filament
   Vulkan viewport under the slots.

## Verification

`tools/hud_layout_slots_harness.cpp` (75 checks, ASan+UBSan):
origin top/bottom collision matrices, clearance formulas, chat
widths 182/212/234, threshold strictness, Zen/MCP/banner forms,
placement mirroring, minimap/chat forms, C528 ABI + stub.
Suite total 48438 [ok] / 249 harnesses (48356 + 75 + 7 manifest).

Pending (honest): Qt6 layout wiring, base linux .so link and a
live narrow-window leg — U-66. Nothing here claims a rendered
HUD.
