# C583 — HUD overlay layout settings & padding (Linux parameters)

Mirror cycle 583. Target: Android `764e98e0dbb5ac7a6b9874a4cdd124138e926502`
("feat(viewer): add HUD overlay layout settings and padding configuration",
parent `c2e179b2`, 40 files +3734/−282), newest substantive in
`906752ac..764e98e0` (ahead 9; PR #615 PlanetRenderer perf and PR #637
teardown hardening also in range). Bounded chunk: the titled HUD overlay
layout/padding surface. The BoM-layer, StreamPlayer and VoiceApm parts of
that dump, and PR #615/#637, are queued separately. Not shipped: latest
Android release v2.0.0.574 predates the tip.

Contract: `include/linkpoint_linux/HudOverlayLayout.h` (D-C583-1..8),
harness `tools/hud_overlay_layout_harness.cpp`, C ABI `lp_c583_hudlayout_*`.
Qt6 wiring + base linux .so (U-66) pending — contract-only, labelled.

## Decisions

- **D-C583-1 Presets** — none 0/0/0, compact .04/.06/.08, comfortable
  .08/.12/.16, safe_inset .14/.18/.22 (horizontal/top/bottom). Key lookup
  case-insensitive; Linux also trims whitespace (Android does not — defect
  not copied); unknown/empty → no preset.
- **D-C583-2 Settings** — global scale default 1.0, clamp [0.50, 1.75];
  paddings default 0, clamp [0, 0.30] (settings cap; renderer cap 0.35);
  non-finite → per-field default. `isDefault` uses abs() on every field
  (Android's bare `< eps` treats negative padding as default — not copied).
  Percents are round(normalized × 100).
- **D-C583-3 Matching** — a preset matches when all three paddings are
  within 0.006 (scale ignored, as Android); otherwise Custom. Applying a
  preset replaces only paddings and preserves scale. Reset = defaults.
- **D-C583-4 Anchor math** — `anchorViewPosition`: padding clamped
  [0, 0.35], non-finite → 0. x pulls edge anchors inward by 2·padH·aspect;
  y pushes top anchors down 2·padTop, bottom anchors up 2·padBottom, and a
  vertically centred HUD shifts by padBottom − padTop. Zero padding reduces
  to (−anchorY·aspect, anchorZ). Aspect floors at 0.1; non-finite aspect →
  1 (Android propagates NaN through coerceAtLeast — not copied).
- **D-C583-5 Fit/pick** — draw matrix and ray picking share the same padded
  anchor and are exact inverses; the same padding snapshot must reach the
  Filament/Vulkan draw, picking, and AT-SPI bounds (one read, three uses).
- **D-C583-6 Effective scale** — per-HUD raw × global, clamped [0.25, 2.5];
  global-layout updates clamp scale to that range and padding to [0, 0.35],
  non-finite scale → 1 / padding → 0, and report changed only on a real
  difference so unchanged settings never churn layout.
- **D-C583-7 2D insets** — extra cockpit inset = round(pad × 80) logical
  px (0..24 at the 0.30 cap), added to the existing 8/12 px gutters, never
  replacing them. Safe-rect guide inset = max(minInset, dim × pad) clamped
  to half the dimension (Android can invert the rect on tiny windows — not
  copied). Desktop note: no notch/curved bezel, but the same insets keep
  HUDs clear of docked panels and window edges on multi-monitor setups.
- **D-C583-8 Qt6 controls** — QSlider scale 0.50..1.75 in 0.05 steps
  (24 intermediate stops), padding sliders 0..30% in 0.02 steps (14 stops);
  preset radio chips + Custom badge; Reset; live preview whose AT-SPI
  description carries the four percents; objectNames
  `<prefix>_controls/_preview/_global_scale_slider/_padding_*_slider/
  _preset_<key>/_padding_custom_badge/_reset_button`; one shared state
  behind the QuickPrefs dock and the Settings panel. Persisted XDG keys
  exactly `hud_global_scale`, `hud_padding_horizontal`, `hud_padding_top`,
  `hud_padding_bottom`; writes normalized first, no-change writes nothing.
  Keyboard: slider arrows/Home/End, chip arrows+Space; changes apply live.
  13 string keys (12 `hud_layout_*` + menu entry).

## Pending / catch-up

Qt6 slider/chip/preview wiring, .ts entries, AT-SPI live description, and
base linux .so live HUD layout (U-66) — contract-only until then.
Camera-bookmark and Linux #549 remain owed separately.
