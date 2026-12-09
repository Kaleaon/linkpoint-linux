# C349 — SettingsThemeStyle 4-new-pack branches (R1) — Linux parameters

Mirror cycle 349, Dec 9, 2026. Source: Android commit a60b1d1c
("feat(viewer): add new UI layout packs and movement preferences",
v2.0.0.106 "Linkpoint 2.0.4", LIVE), remote Android main d7557524,
parent cea65f1a. File: `app/src/main/kotlin/app/linkpoint/viewer/ui/SettingsThemeStyle.kt`
(head blob 28b87d21bab361ff6e01efa1bed129aa6962ecb1, 418 lines) vs parent
blob ba8b27eed3387456b4a1d2c0fee2e44a5e20a867 (399 lines). The Android
parity spec does not exist; the values below are pinned from the diff
computed locally this cycle (saved as goal
hidden_files/scratch-c349-linux/settings-theme-style.diff).

R1 is the FIRST bounded piece of the §1c remainder named in D348-18 —
NOT DesignPackShells (991 lines), NOT MoreScreens / PeopleScreens /
AppearancePicker, NOT the Root 4-shell dispatch; those stay queued.

## What R1 is

Four pure style tables in `SettingsThemeStyle`, the object that styles
`SettingsScreen` and `AppearancePicker`. All four branch ONLY on the
layout pack's `navChrome` (except one arm, noted below). The contract
is `include/linkpoint_base.h` (C349 section) + the stub's pure
companions; the harness is `tools/settingsthemestyle_harness.cpp`
(114 checks).

### 1. List spacing — `lp_settings_list_spacing`

`SettingsThemeStyle.listSpacing` (:86-94). Spacing between rows in the
settings list, in dp:

| Spacing | Chromes |
|---|---|
| 10 dp | COMPACT_DOCK, BOTTOM_TERMINAL, PIP_BOY |
| 12 dp | LCARS_SPLIT_FRAME, STARGATE_COMMAND, LEFT_RAIL, ORBITAL_HUD |
| 14 dp | BOTTOM_DOCK, BOTTOM_EDITORIAL, TOP_PIVOT, LIQUID_GLASS, M3_EXPRESSIVE |

The 4 new packs join existing arms: PIP_BOY at 10, STARGATE_COMMAND at
12, LIQUID_GLASS + M3_EXPRESSIVE at 14. The Android test's invariant
holds for every pack: spacing >= 8 dp.

Qt 6 consumption: `QVBoxLayout` spacing (converted through the shell's
device-pixel-ratio mapping, D-C347-4) on the Settings page; the value
is a layout constant, not a user preference — no settings-file entry.

### 2. Button shape — `lp_settings_button_shape`

`SettingsThemeStyle.buttonShape` (:96-110). Uniform corner radius for
settings buttons, in dp (`LpSettingsShape`: `is_rectangle` or
`radius_dp`; 999 dp = pill):

| Shape | Chromes |
|---|---|
| Rectangle | TOP_PIVOT |
| 2 dp | BOTTOM_TERMINAL, PIP_BOY, BOTTOM_EDITORIAL |
| 4 dp | LEFT_RAIL, STARGATE_COMMAND |
| 8 dp | COMPACT_DOCK |
| 999 dp (pill) | LCARS_SPLIT_FRAME, ORBITAL_HUD, LIQUID_GLASS, M3_EXPRESSIVE |
| pack's cornerSmall | BOTTOM_DOCK |

The 4 new packs: PIP_BOY at 2, STARGATE_COMMAND at 4, LIQUID_GLASS +
M3_EXPRESSIVE at 999. BOTTOM_DOCK is the only arm that reads the pack
(`layout.cornerSmall`), so the helper takes `corner_small_dp` as a
parameter (D-C349-1, the cycle-348 pack-corners pattern) — the harness
proves it follows the parameter with two different values (3 and 12).

Qt 6 consumption: `QPushButton` stylesheet `border-radius` on the
Settings page; TOP_PIVOT's rectangle is a sharp corner, not a zero
radius — the shell must not round it.

### 3. Badge shape — `lp_settings_badge_shape`

`SettingsThemeStyle.badgeShape` (:112-124). Same shape family as the
button, with its own table:

| Shape | Chromes |
|---|---|
| Rectangle | TOP_PIVOT |
| 2 dp | BOTTOM_TERMINAL, BOTTOM_EDITORIAL, PIP_BOY |
| 4 dp | LEFT_RAIL, STARGATE_COMMAND |
| 6 dp | COMPACT_DOCK |
| 999 dp (pill) | LCARS_SPLIT_FRAME, ORBITAL_HUD, BOTTOM_DOCK, LIQUID_GLASS, M3_EXPRESSIVE |

Note the two differences from the button table: COMPACT_DOCK is 6 dp
here (8 dp for buttons) and BOTTOM_DOCK is a 999 dp pill here (its
cornerSmall for buttons). Do not share one shape between buttons and
badges. The badge shape is consumed by `SettingsAccentBadge` and by
the hero banner's swatch strip — both ride this helper.

Qt 6 consumption: the small status/category badge pill on the Settings
page (`QLabel` with rounded stylesheet) and the hero banner's swatch
strip corners.

### 4. Preset-group header marker — `lp_settings_group_marker`

`PresetGroupHeaderStrip` (:331-352), the marker drawn before each
palette preset-group label. One marker per chrome (`LpSettingsGroupMarker`):

| Marker | Chromes | Geometry |
|---|---|---|
| 22x10 dp pill, radius 999 | LCARS_SPLIT_FRAME | `PILL` |
| Text `::` | BOTTOM_TERMINAL | `TEXT` |
| Text `[::]` | PIP_BOY | `TEXT` |
| 14x6 dp chevron, radius 2 | STARGATE_COMMAND | `CHEVRON` |
| 3x16 dp bar, no clip | LEFT_RAIL, BOTTOM_EDITORIAL | `BAR` |
| 10x10 dp box clipped to badgeShape | TOP_PIVOT, COMPACT_DOCK, BOTTOM_DOCK, ORBITAL_HUD, LIQUID_GLASS, M3_EXPRESSIVE | `BOX` |

The 4 new packs: PIP_BOY shares the BOTTOM_TERMINAL arm but with
`[::]` instead of `::`; STARGATE_COMMAND gets its own chevron arm;
LIQUID_GLASS + M3_EXPRESSIVE fall to the `else` box. For the `BOX`
kind the struct carries the badge-shape radius (TOP_PIVOT → rectangle,
COMPACT_DOCK → 6 dp, the rest → 999 dp), computed by the badge-shape
helper (D-C349-5) — the shell must not hard-code the box radius.

The marker's colour is the preset-group accent — a ROLE, not an ARGB
value (D-C349-2). The Qt shell resolves it through `lp_theme_*`.

Qt 6 consumption: a small `QWidget` (pill / chevron / bar / box) or a
`QLabel` (text marker) at the head of each preset-group section in
the Appearance picker; text markers use the label font at
`labelMedium` size — no separate font is pinned.

## What is NOT in R1

- `presetGroupTagline` / `formatTitle` / `presetGroupAccent` /
  `sectionAccent` — unchanged in a60b1d1c; taglines are cycle 115,
  the palette/group catalogue is cycle 337.
- The `PresetGroupHeaderStrip` body around the marker (label, tagline,
  count badge, expand/collapse icon) — cycle 115.
- `SettingsAccentBadge` / `SettingsHeroBanner` as widgets — Qt 6 shell
  UI, follow-up; only their shape inputs (badgeShape) are pinned here.
- Any colour value — roles only (D-C349-2).
- Any dispatch / movement / joystick symbol — this piece touches no
  forward/back path (see below).

## V-910.1 — stands, not touched

The LCARS chat-bar input shape is 20/10/20/10 and the feed shape is
16/8/8/8 (cycle 348, `lp_nav_chrome_chat_bar_shape` /
`lp_nav_chrome_chat_feed_shape`). `SettingsThemeStyle` has NO
inputShape / feed shape — the harness re-pins both values as a
non-regression check (D-C349-4). A shell porting this piece must not
copy a chat-bar radius into a settings shape, or vice versa.

## Forward / back

This contract does NOT change forward/back movement behaviour on
Linux — the four functions are pure style tables; no dispatch symbol
is declared or touched; fwd and turn stay SEPARATE parameters in
`lp_movement_dispatch`. The style-toggle NEUTRAL reset (D-C347-3,
restated as D-C349-6) is a contract rule on EVERY style-change path:
a settings screen that lets the user pick a layout pack must reset
the joystick to NEUTRAL through
`lp_world_chrome_joystick_reset_for_style_change` before applying the
new pack, so a stale joystick state cannot keep driving fwd/turn
after the style flips. This piece adds no style-change call site.

## Linux parameters

- Resizable desktop window; keyboard-first Tab / Enter / Esc; the
  settings page is reached from the menu bar, not a drawer.
- Settings persist in XDG config `~/.config/linkpoint/`; layout-pack
  selection is the existing `theme.json` (`LP_THEME_CONFIG_FILENAME`,
  cycle 337) — no new settings file for this piece.
- Password never stored (unchanged by this piece).
- dp is Android layout; the Qt 6 shell converts through its own
  device-pixel-ratio mapping (D-C347-4). No px conversion is invented.

## Traps (do not copy)

- Do not use the button shape for badges or vice versa: COMPACT_DOCK
  differs (8 vs 6 dp) and BOTTOM_DOCK differs (cornerSmall vs pill).
- Do not give PIP_BOY the `::` marker: it is `[::]`, BOTTOM_TERMINAL
  alone keeps `::`.
- Do not treat the STARGATE chevron as a pill: 14x6 dp with radius 2.
- Do not invent a spacing for an unknown chrome: `lp_settings_list_spacing`
  returns LP_THEME_VALUE_UNPINNED (-1.0f) for NONE / unknown (D-C349-7).
- Do not hard-code the `else`-box radius: it is the badge shape for
  that chrome (D-C349-5).
- The Android test file did NOT change in a60b1d1c — do not claim the
  Android test pins the 4-pack values; the Linux harness pins them
  from the diff.

## Verification

`tools/settingsthemestyle_harness.cpp` compiles clean
(g++ -std=c++17 -Wall -Wextra, zero warnings) and runs 114/114 [ok]
against the stub (pure companions computed for real): 12 exact
list-spacing values + 12 >= 8 dp invariant checks + 2 invalid-chrome
checks; 12 button shapes + BOTTOM_DOCK parameter-following proof +
4 invalid-input checks; 12 badge shapes + 3 invalid-input checks;
12 header markers + 3 invalid-input checks; 4 V-910.1 non-regression
checks. Full-suite re-run with zero drift — see docs/VERIFICATION.md.

## Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); the Qt settings page consuming these
  four helpers is follow-up work.
- Base .so link (no C ABI export yet — this section is pure style
  tables, so nothing here waits on the export except the eventual Qt
  widgets consuming it).
- Live legs (settings page rendering against the real scheme + a live
  session) wait on Qt 6 + the future settings UI.
- The §1c remainder after R1: DesignPackShells.kt, MoreScreens.kt,
  PeopleScreens.kt, AppearancePicker.kt, Root 4-shell dispatch —
  queued for later cycles.
