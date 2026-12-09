# C350 — AppearancePicker wireframe preview 4-pack branches + live preview card (R2) — Linux parameters

Mirror cycle 350, Dec 9, 2026. Source: Android commit a60b1d1c
("feat(viewer): add new UI layout packs and movement preferences",
v2.0.0.106 "Linkpoint 2.0.4", LIVE), remote Android main d7557524,
parent cea65f1a. File: `app/src/main/kotlin/app/linkpoint/viewer/ui/AppearancePicker.kt`
(head blob 5e08c1e3db9d14006bd766f0f0c3ff9b43d85c47, 954 lines)
vs parent blob 6dcb1fe69617f975b56bb9c8bc2a559c890829ae (680 lines);
diff +279/−5, computed locally this cycle from the two SHA-1-verified
blobs (saved as goal hidden_files/scratch-c350-linux/appearancepicker.diff).
Companion data: `theme/LayoutPacks.kt` head blob
3d6acd3799498e0a8359a0214f93708bdc496a80 vs parent
e019d86a8a6c77ffc941de1f1ff74048c255f5d0 (diff: layoutpacks.diff) —
the FEATURED_COMBOS catalogue and the 4 new pack definitions.

R2 is the SECOND bounded piece of the §1c remainder named in D348-18 —
NOT DesignPackShells (991 lines), NOT MoreScreens / PeopleScreens,
NOT the Root 4-shell dispatch; those stay queued (R3 PeopleScreens,
R4 MoreScreens, R5 DesignPackShells + Root dispatch + CRT riders).
Depends on R1 (cycle 349, remote 92e37cb5): the PresetGroupHeaderStrip
markers R1 landed are the contract this piece's picker consumes.

## What R2 is

Five changes in `AppearancePicker.kt`, all in the appearance picker
(the sheet + the standalone settings-items list). The contract is
`include/linkpoint_base.h` (C350 section) + the stub's pure
companions; the harness is `tools/appearancepicker_harness.cpp`
(259 checks).

### 1. Wireframe frame corner radius — `lp_appearance_wireframe_corner_radius`

`LayoutWireframePreview`'s `r` when. The frame radius, in canvas units:

| Radius | Chromes |
|---|---|
| 10 | ORBITAL_HUD, LIQUID_GLASS |
| 9 | M3_EXPRESSIVE |
| 8 | LCARS_SPLIT_FRAME |
| 6 | BOTTOM_DOCK |
| 3 | COMPACT_DOCK, STARGATE_COMMAND |
| 0 (rectangle) | TOP_PIVOT, BOTTOM_EDITORIAL |
| 2 | BOTTOM_TERMINAL, LEFT_RAIL, PIP_BOY |

The a60b1d1c delta here is small but real: ORBITAL_HUD moves 9 → 10
(it now shares the arm with LIQUID_GLASS), M3_EXPRESSIVE gets its own
9 arm, STARGATE_COMMAND joins COMPACT_DOCK at 3. Everything else is
unchanged. NONE / unknown returns LP_THEME_VALUE_UNPINNED (-1.0f,
D-C349-7 convention).

The frame background is black iff LCARS_SPLIT_FRAME, else the
background role — `lp_appearance_wireframe_frame_bg_black`
(1 / 0, -1 for NONE / unknown).

Qt 6 consumption: the `QPainter` frame round-rect for the 72×48 dp
miniature; the radius is a canvas unit at that preview size, scaled
by the shell's own factor (D-C350-1).

### 2. Wireframe draw ops — `lp_appearance_wireframe_op_count` / `lp_appearance_wireframe_op`

`LayoutWireframePreview` draws one `when` branch per chrome on a
`Canvas`. Each op is one Canvas draw call, modelled as
`LpAppearanceWireframeOp`: kind (LINE / RECT / ROUND_RECT), colour
ROLE (frame-bg / accent / muted / surface / tertiary — D-C350-2),
and four affine geometry fields, each `coeff * base + offset` where
base is a constant, the canvas width w, or the canvas height h
(D-C350-1). For LINE ops the w/h fields are the END point, not a
size. Stroke width is set only for LINE; corner radius only for
ROUND_RECT; alpha is 1.0 unless the source copies one.

Op counts: BOTTOM_DOCK 2, ORBITAL_HUD 3, COMPACT_DOCK 3,
BOTTOM_TERMINAL 3, LCARS_SPLIT_FRAME 4, TOP_PIVOT 4, LEFT_RAIL 3,
BOTTOM_EDITORIAL 3, PIP_BOY 8, STARGATE_COMMAND 9, LIQUID_GLASS 3,
M3_EXPRESSIVE 3 — 48 ops total. The 8 pre-existing branches are
non-regression anchors transcribed from the PARENT blob (D-C350-7);
the 4 new branches are the delta:

**PIP_BOY (8 ops)** — notched top CRT tab bar + phosphor scanline
screen + segmented bottom telemetry footer:
1. LINE accent (2,7)→(w−2,7), stroke 1.5
2. RECT accent tab (4,3), size (w×0.28, 4)
3. RECT surface screen (2,9), size (w−4, h−16)
4. LINE accent alpha 0.25 (3, h×0.42)→(w−3, h×0.42), stroke 1
5. LINE accent alpha 0.25 (3, h×0.58)→(w−3, h×0.58), stroke 1
6–8. Three bottom segments, segW = (w−8)/3, at (2, h−5), size
(segW, 3): segment 0 accent, segments 1–2 muted.

**STARGATE_COMMAND (9 ops)** — 7-chevron strip at top + angular
viewport + tactical bottom dock:
1–7. Seven chevrons, segW = (w−10)/7, at (2 + i×(segW+1), 2), size
(segW, 3): chevron 2 accent, the rest muted.
8. RECT surface viewport (2,7), size (w−4, h−14)
9. RECT accent dock bar (2, h−5), size (w−4, 3)

**LIQUID_GLASS (3 ops)** — floating translucent capsule canopy +
floating capsule dock island:
1. ROUND_RECT accent alpha 0.45 (5,2), size (w−10, 5), radius 6
2. ROUND_RECT surface (3,9), size (w−6, h−17), radius 6
3. ROUND_RECT accent (6, h−7), size (w−12, 5), radius 8

**M3_EXPRESSIVE (3 ops)** — sculpted rounded viewport + bold
oversized pill indicator inside the bottom NavigationBar:
1. ROUND_RECT surface (2,3), size (w−4, h−11), radius 6
2. RECT muted alpha 0.5 (2, h−7), size (w−4, 5)
3. ROUND_RECT accent (w×0.16, h−6), size (w×0.28, 3.5), radius 4

Qt 6 consumption: a `QWidget` with `paintEvent` replaying the op list
for the current chrome (72×48 dp in the live card; the tile size is
the shell's choice — the affine form is size-independent). The accent
role resolves to primary when selected, secondary when not; muted is
outlineVariant; surface is surfaceVariant; tertiary is the tertiary
role (LCARS only).

### 3. Live preview card — `lp_appearance_live_preview_*`

`LiveDesignPreviewCard`, the card at the top of the picker showing
the currently selected Layout Pack × Palette:

- Wireframe 72×48 dp (`LayoutWireframePreview`, selected = true),
  card padding 12 dp, row spacing 12 dp, column spacing 4 dp, chip
  row spacing 6 dp.
- Border width = pack.borderWidth coerced to at least 1 dp
  (`lp_appearance_live_preview_border_width`): PIP_BOY 1.5,
  STARGATE 1.25, LIQUID_GLASS / M3 1.0, anything sub-1 → 1.0.
  Border colour is primary at alpha 0.65; surface is
  surfaceContainer (roles, not ARGB).
- Title via `SettingsThemeStyle.formatTitle` of the pre-formatTitle
  string (`lp_appearance_live_preview_title`, D-C350-3):
  "[ name · palette ]" for PIP_BOY, "name · palette" otherwise
  (middle dot U+00B7). Uppercasing rides formatTitle +
  `LpLayoutPack.uppercase_headers` and is NOT re-landed here.
- Subtitle = pack.subtitle (rides `lp_layout_pack_subtitle`).
- First badge = palette family label (rides the cycle-337 family
  helper). Second badge (`lp_appearance_live_preview_second_badge`):
  PIP_BOY → "CRT ON" (role ok) / "CRT OFF" (role onSurfaceVariant);
  every other pack → "Daylight" / "Dark" (role info) by
  `palette.light`.
- CRT overlay (`lp_appearance_live_preview_crt_overlay`): 1 iff
  PIP_BOY AND CRT effects enabled. The overlay itself
  (`CrtScanlineOverlay`) is a Qt/Filament render effect, not
  modelled (D-C350-10).
- testTag `appearance_live_preview_card`.

Qt 6 consumption: a card `QWidget` at the top of the Appearance page;
the title is a bold `labelLarge` (ellipsised, max 1 line), the
subtitle `labelSmall` (max 2 lines), badges are small pills.

### 4. Featured design combos — `lp_appearance_featured_combo_*`

`FeaturedDesignCombosStrip`: "Featured Design Combos", a horizontally
scrolling strip of one-tap curated combos
(`LayoutPacks.FEATURED_COMBOS`, 6 entries, in source order):

| # | id | label | layout | palette |
|---|---|---|---|---|
| 0 | pipboy_3000 | Pip-Boy 3000 | pipboy | pipboy_green |
| 1 | mojave_amber | Mojave Amber | pipboy | pipboy_amber |
| 2 | stargate_atlantis | Stargate Atlantis | stargate | stargate_atlantis |
| 3 | liquid_glass_light | Liquid Glass | liquid_glass | liquid_glass |
| 4 | m3_expressive_dark | M3 Expressive | m3_expressive | material_design_dark |
| 5 | lcars_tng | LCARS TNG | lcars | lcars_tng |

Each chip: 3 swatch dots (palette tokens bg/pri/sec, 10 dp, spacing
2 dp), label via formatTitle, minHeight 48 dp, padding 10 dp
horizontal / 8 dp vertical, chip spacing 8 dp, strip title spacing
6 dp. Selected (layout key AND palette key both match — exact,
D-C350-5) = primaryContainer at alpha 0.65 + 1.5 dp primary border;
else surfaceContainerLow + 1 dp outlineVariant. A tap selects the
layout AND the palette together — a style-change call site, so the
NEUTRAL reset rule (D-C350-6) applies before applying the combo.
testTags `appearance_featured_combos` / `featured_combo_<id>`.

The combo catalogue pins KEYS only (D-C350-8): colour values ride the
cycle-337 palette token helpers, never this struct. Two of the keys
(pipboy_green, pipboy_amber) belong to the 10 new palettes, whose
colour values are the queued palette-parity piece.

Qt 6 consumption: a horizontal `QScrollArea` of chip buttons above
the layout-pack section; swatch dots resolve through
`lp_theme_palette_token` for bg/pri/sec.

### 5. Layout-pack section title, subtitle, CRT switch

`AppearanceLayoutPackSection` changes:

- Title is now "Layout Pack (N)" — `lp_appearance_layout_pack_section_title`
  takes the layout count (Android: 12 at a60b1d1c).
- Subtitle now names the palette count, verbatim: "Structural
  geometry, framing, typography and navigation chrome — pairs
  independently with any of the N colour presets."
  (`lp_appearance_layout_pack_section_subtitle`, N as a parameter:
  Android's is 51 at a60b1d1c; Linux pins 51 too since cycle 355
  — `LP_APPEARANCE_PALETTE_COUNT`, an alias of
  `LP_THEME_PALETTE_COUNT`, D-C350-8 CLOSED).
- CRT switch row (`lp_appearance_crt_switch_visible`,
  `lp_appearance_crt_set` / `lp_appearance_crt_is_enabled`):
  visible iff the pack is PIP_BOY AND a toggle handler exists.
  Title "CRT scanlines & phosphor vignette", summary "Subtle retro
  CRT texture over Pip-Boy chrome", testTag
  `appearance_crt_scanlines_switch`. The toggle state is a plain
  struct; its default is NOT pinned (D-C350-4) — the diff shows two
  different defaults (the sheet's `LocalCrtEffectsEnabled.current`,
  the standalone list's `true`) and the host default lives in
  `ViewerHost`, not in this file. The shell owns the initial value
  until the base export pins it; persistence (theme.json vs a
  settings file) is a Qt-shell decision.
- Tile taps now haptic-tap before selecting (CHIP_TAP is a
  shell-side effect, no symbol — D-C350-10).

## What is NOT in R2

- The 10 new `Palettes.kt` palettes (pipboy_green/amber/blue/white,
  synthwave, cyber_ice, lcars_picard, stargate_destiny,
  pipboy_manual, liquid_sky — Android 41 → 51 palettes in this
  commit) and the `LayoutPacks.family()` set additions for them:
  the PALETTE-PARITY piece, CLOSED in mirror cycle 355 (D-C350-8)
  — see "Cycle 355 — D-C350-8 closed" below. Colour values live
  in the cycle-337 theme catalogue and are consumed, not
  duplicated, by this contract.
- The `LayoutPacks.typographyFor` headline-weight reshuffle: already
  in `LpThemeHeadlineWeight`, not re-landed.
- `CrtScanlineOverlay` itself, the CHIP_TAP haptic, the
  AnimatedVisibility enter/exit: shell-side effects (D-C350-10).
- `formatTitle` / `presetGroupTagline` / `presetGroupAccent` /
  `sectionAccent`: unchanged in a60b1d1c for this file (cycles
  115/337/349).
- Any colour value — roles only (D-C350-2).
- Any dispatch / movement / joystick symbol — this piece touches no
  forward/back path (see below).

## V-910.1 — stands, not touched

The LCARS chat-bar input shape is 20/10/20/10 and the feed shape is
16/8/8/8 (cycle 348, `lp_nav_chrome_chat_bar_shape` /
`lp_nav_chrome_chat_feed_shape`). `AppearancePicker` has NO
inputShape / feed shape — the harness re-pins both values as a
non-regression check (D-C349-4). A shell porting this piece must not
copy a chat-bar radius into a wireframe radius, or vice versa.

## Forward / back

This contract does NOT change forward/back movement behaviour on
Linux — the wireframe branches, the live card, the combo strip, the
CRT switch and the section titles are pure preview/style tables and
state; no dispatch symbol is declared or touched; fwd and turn stay
SEPARATE parameters in `lp_movement_dispatch`. The one
movement-adjacent rule is the style-toggle NEUTRAL reset (D-C347-3,
restated as D-C350-6): this piece ADDS two style-change call sites
(the featured-combo tap and the layout-pack tile tap), and both MUST
reset the joystick to NEUTRAL through
`lp_world_chrome_joystick_reset_for_style_change` BEFORE applying
the new pack, so a stale joystick state cannot keep driving fwd/turn
after the style flips.

## Linux parameters

- Resizable desktop window; keyboard-first Tab / Enter / Esc; the
  appearance picker is reached from the menu bar / settings page,
  not a drawer or bottom sheet.
- Settings persist in XDG config `~/.config/linkpoint/`; layout-pack
  selection is the existing `theme.json` (`LP_THEME_CONFIG_FILENAME`,
  cycle 337) — the CRT toggle's persistence file is a Qt-shell
  decision (theme.json vs a settings file), not pinned here.
- Password never stored (unchanged by this piece).
- dp is Android layout; the Qt 6 shell converts through its own
  device-pixel-ratio mapping (D-C347-4). No px conversion is invented.

## Traps (do not copy)

- Do not read the wireframe radius as a dp value from the wrong
  table: ORBITAL_HUD is 10 here (it was 9 before this commit) and
  M3_EXPRESSIVE has its own 9 — the C349 button/badge tables are
  different tables with different numbers.
- Do not give PIP_BOY the `else` 2 dp radius by accident and stop
  there: PIP_BOY's radius IS 2 (the `else` arm), but its 8 draw ops
  are new — the radius and the branch are separate facts.
- Do not flatten the segment/chevron groups: PIP_BOY has 3 segments
  (first accent, rest muted) and STARGATE has 7 chevrons (chevron 2
  accent, rest muted) — the accent index is the pin, not "one accent
  somewhere".
- Do not treat the scanline / canopy / bar alphas as 1.0: PIP_BOY
  scanlines are 0.25, LIQUID_GLASS canopy 0.45, M3 bar 0.5.
- Do not use the combo strip's swatch tokens beyond bg/pri/sec: the
  strip draws exactly 3 dots, not the palette row's 5.
- Do not invent a CRT default: the diff shows two different ones
  and the host default is elsewhere (D-C350-4). Start UNSET.
- Do not apply a combo by layout key alone: selection is the exact
  key PAIR (D-C350-5), and applying it needs the NEUTRAL reset first
  (D-C350-6).
- The 51-palette count IS the Linux count since cycle 355
  (`LP_APPEARANCE_PALETTE_COUNT` = `LP_THEME_PALETTE_COUNT` = 51,
  D-C350-8 CLOSED): the subtitle helper still takes the count as a
  parameter, and the Linux caller passes 51. Do not reintroduce a
  41 anywhere in this contract.
- The Android test file did NOT change in a60b1d1c for this file —
  do not claim an Android test pins the 4-pack values; the Linux
  harness pins them from the diff.

## Verification

`tools/appearancepicker_harness.cpp` compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) and runs 493/493 [ok]
against the stub (pure companions computed for real): the 259
cycle-350 checks (12 exact wireframe radii + 2 invalid-chrome
checks; 12 frame-bg checks + 2 invalid; 12 op counts (24 checks)
+ 3 invalid-input checks; 48 ops × 2 checks (rc + full affine
struct) + 5 invalid-op checks; 6 live border-width coercions; 3
live titles + 3 invalid-input checks; 4 second badges + 2
invalid-input checks; 3 CRT-overlay checks; 6-combo catalogue
(1 count + 30 field checks + 3 invalid-input checks); 6
selection-rule checks; 5 section-title + 5 section-subtitle
checks; 3 CRT-switch visibility + 3 verbatim strings + 7
CRT-state checks; 4 V-910.1 non-regression checks) plus the 234
cycle-355 D-C350-8 checks: picker count 51 (constant, theme
count, `lp_theme_palette_count`, subtitle at the Linux count);
10 new palettes' identity (key round-trip, name, light flag,
family — 5 each); 6 featured-combo palettes resolving in the
picker catalogue (layout + palette key round-trips, family,
family label — 7 each) + the live-title catalogue-name
cross-check (3) + bg/pri/sec swatch tokens for the two new
featured palettes (12); full 51-key family cross-check (by_index
rc + trunk-rule family match per palette, group counts 16/12/12/11
against the literals AND the `LP_PRESET_GROUP_COUNT_*` constants,
sum 51, `lp_preset_group_count` for all 5 families).
Full-suite re-run with zero drift — see docs/VERIFICATION.md.

## Cycle 355 — D-C350-8 closed (Dec 9, 2026)

The palette-parity piece lands in this contract as verified
consumption of the cycle-337 theme catalogue — no colour value
is duplicated here:

- `LP_APPEARANCE_PALETTE_COUNT` (header, C350 section) = 51, an
  alias of `LP_THEME_PALETTE_COUNT`, so the picker's count and the
  theme catalogue's count cannot drift. The subtitle's Linux count
  is "51 colour presets."
- All 6 featured-combo palettes resolve in the picker catalogue
  (key round-trips through `lp_theme_palette_by_key` /
  `lp_theme_layout_by_key` — the rc alone is NOT proof, both
  helpers fall back on unknown keys and still return 0): their
  families are pipboy_green TERMINAL_NEON, pipboy_amber
  CONSOLE_AMBER, stargate_atlantis CONSOLE_AMBER, liquid_glass
  DAYLIGHT (light), material_design_dark TERMINAL_NEON, lcars_tng
  CONSOLE_AMBER; their family labels are the trunk
  `PaletteFamily.label` strings via `lp_preset_group_label`.
  The combo strip's 3 swatch dots (bg/pri/sec) are pinned for the
  two new featured palettes.
- The 10 new palettes' identity (key, name, light flag, family)
  is pinned in this harness; their 230 token values stay pinned
  in the c337 theme harness.
- Family-set zero drift: the harness re-derives the family of
  every one of the 51 palettes from the trunk `family()` rule
  (light → DAYLIGHT; TERMINAL 16 / CONSOLE 12 explicit key sets;
  else METAL_JEWEL) and compares it with the catalogue's family
  column, and re-counts the groups (16/12/12/11) against both the
  literals and the `LP_PRESET_GROUP_COUNT_*` constants and
  `lp_preset_group_count`. The rule sets were verified against the
  fetched Palettes.kt blob (7c14e8c3…) this cycle: the derived
  METAL_JEWEL 12 and DAYLIGHT 11 key lists match the header's
  pinned lists exactly, and the stub's 51-row palette table
  matches the blob on key order, light flag, and family with zero
  mismatches — no disagreement between the blob and the in-tree
  c337 ground truth, so no finding to record.
- Decisions: D-C350-8 CLOSED — palette values and family sets are
  consumed via the cycle-337 helpers, never re-declared in this
  section; the picker's own additions are the count alias and the
  harness cross-checks. The D-C350-6 NEUTRAL-reset rule is
  unchanged by this piece (no new call site: no combo or tile tap
  is added, only the catalogue behind the existing taps grows).
  Forward/back untouched — pure style data; fwd and turn stay
  SEPARATE in `lp_movement_dispatch`. V-910.1 stands (re-pinned).
  Evidence: Linux goal
  hidden_files/scratch-c355-linux/c355-evidence.txt.

## Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); the Qt appearance picker consuming
  these helpers (live card, combo strip, CRT switch, wireframe
  widget) is follow-up work.
- Base .so link (no C ABI export yet — this section is pure preview
  / style tables plus a plain toggle struct, so nothing here waits
  on the export except the eventual Qt widgets consuming it and the
  host CRT session verb).
- Live legs (picker rendering against the real scheme + a live
  session, CRT toggle round-trip, combo tap applying layout +
  palette with the NEUTRAL reset) wait on Qt 6 + the future
  appearance UI.
- The §1c remainder after R2: DesignPackShells.kt, MoreScreens.kt,
  PeopleScreens.kt, Root 4-shell dispatch (R3–R5) — landed in
  cycles 351–353. The palette-parity piece (10 new palettes +
  family() sets) is CLOSED in cycle 355 (D-C350-8) — see above.
