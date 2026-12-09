# C370 — Theme-Data Half: 5 Palettes, 5 Packs, Glass Toggle

Mirror cycle 370 (Dec 9, 2026). Source: Android 2.0.5 landing
853f4c00 'feat(materials): enable depth culling and correct sky
dome clipping' (full sha 853f4c00de4f3b547d96b8634549550af847167a,
parent d7557524; remote Android main fe51689d is a README-only
marker on top; v2.0.0.107 LIVE). Cycle 369 landed the
materials/renderer half of the same commit on Linux (remote
c1be766e). This cycle lands ONLY the theme-data piece of the
UI-shell half: `Palettes.kt` (+5 palettes), `LayoutPacks.kt`
(+5 packs, +5 NavChrome values, `supportsGlassEffects()`),
`Prefs.kt` (glass toggle), `Theme.kt` (glass param), and the
`ThemeAndLayoutTest` count deltas. The rest of the UI-shell
half — `ClassicAppShells.kt` (+1216), `LiquidGlassShaders.kt`
(+719), `SkinNativeControls.kt` (+927) and the screen deltas
(DesignPackShells, LoginScreen, MoreScreens, PeopleScreens,
Root, SettingsThemeStyle, WorldChatBar, WorldDiagnosticsPanel,
AccessibleControls, ThemedToolChrome, AdaptiveSplitCockpit,
ViewerHost) — is DESIGN-GATED and is NOT landed here. No
design contract exists for those files; design lands first per
Joe's rule. No symbol for them exists in this repo yet.

## What the trunk changed

| File | Change |
| --- | --- |
| `theme/Palettes.kt` | +5 palettes, 51 → 56: `winamp_classic`, `aero_aurora`, `xmb_wave`, `win95_classic`, `aqua_pinstripe` (full 22-token hex rows each) |
| `theme/LayoutPacks.kt` | +5 packs, 12 → 17: `WINAMP`/`winamp`, `WIN95`/`win95`, `FRUTIGER_AERO`/`frutiger_aero`, `PSP_XMB`/`psp_xmb`, `MAC_AQUA`/`mac_aqua`; +5 NavChrome values `WINAMP_CLASSIC`, `WIN95_CLASSIC`, `FRUTIGER_AERO`, `PSP_XMB`, `MAC_AQUA`; `LIQUID_GLASS` subtitle change; NEW `supportsGlassEffects()` predicate |
| `data/Prefs.kt` | `glassEffectsEnabled` toggle, key `glass_effects_enabled`, default `true` |
| `theme/Theme.kt` | `LocalGlassEffectsEnabled` + `LinkpointTheme glassEffectsEnabled` param, default `true` |
| `test/.../ThemeAndLayoutTest.kt` | count assertions 51 → 56 / 12 → 17, combos ≥ 12, family partition 17/13/13/13 |

The catalogue is now **17 packs × 56 palettes = 952
combinations — exactly Android's**.

## Linux parameters

- **Resizable desktop window, keyboard-first.** Theme and
  layout choice live in the desktop Preferences panel; the
  glass toggle sits beside the theme picker, not behind a
  touch gesture. No long-press, no swipe — every theme
  action has a keyboard path.
- **XDG config `~/.config/linkpoint/`.** The persisted
  theme state lives in `theme.json` there, including the
  `glass_effects_enabled` key (default `true`). The shell
  owns the persisted bit; the C ABI carries the key name
  (`LP_THEME_PREFS_GLASS_EFFECTS_KEY`) and the default
  (`LP_THEME_GLASS_EFFECTS_DEFAULT` = 1) only — there is
  NO session verb for glass (D-C370-5). Reading the toggle
  is a config read; applying it is shell-side Qt state.
- **Glass effects are a rendering hint, not a layout.**
  `lp_nav_chrome_supports_glass_effects` is a pure
  predicate over the chrome enum: 1 for `LIQUID_GLASS`,
  `FRUTIGER_AERO`, `MAC_AQUA`, `ORBITAL_HUD`,
  `BOTTOM_DOCK`, `PSP_XMB`; 0 for `NONE`, every other
  chrome, and out-of-range values. Whether glass actually
  renders is a Qt/Filament decision on the dev machine —
  this VM has no Qt 6 and no live leg.
- **Qt 6 build still not possible on this VM** (no Qt 6 —
  needs `qt6-base-dev` on a dev machine); the base `.so`
  link still waits on the base-side C ABI export. The
  harness proves header/request shape only, against the
  labelled stub. Standing honest limit, unchanged.

## The frutiger_aero merge (D-C370-2)

The trunk pack key `frutiger_aero` COLLIDES with the design
pack already at catalogue index 2 (unlanded, `geometry_pinned`
= 0, chrome `NONE`). This cycle MERGES, it does not append a
duplicate row — a second `frutiger_aero` row would break the
unique-keys invariant Android asserts (17 keys, 17 packs).
The merged index-2 row keeps the design classification
(`TABS` / `ROUNDED` / `COMFORTABLE`, `"Nunito Sans"`) and
takes trunk geometry verbatim (corners 10/14/18 dp, border
1 dp, spacing 10 dp, tracking 0.2, SansSerif, uppercase
false), `geometry_pinned` 0 → 1, nav chrome `NONE` →
`FRUTIGER_AERO`, headline `SEMIBOLD`.

**Recorded divergence:** the design pins corner endpoints
12/18 dp (`layout-variations.json`: "Glossy Frutiger Aero
layout with 12-18px curved corners"), while the trunk ships
`cornerSmall` 10 (large matches at 18). The merged row
carries trunk geometry; the design repo should pin/correct
the 12. The design pack's classification source is
`~/workspace/linkpoint-design-work/repo/docs/layout-variations.json`
(id `frutiger_aero`, navModel `TABS`, cornerProfile
`ROUNDED`, densityProfile `COMFORTABLE`, font `"Nunito Sans"`).

## Trunk-mapping rules for the 4 appended packs (D-C370-2)

`winamp`, `win95`, `psp_xmb`, `mac_aqua` have no design
entry, so only their geometry is trunk-verbatim; the design
classification is mapped by rule:

- nav model `TABS` for all four (all four are tabbed shells);
- corner `SHARP` iff max corner ≤ 4 dp, else `ROUNDED`;
- density `COMPACT` iff spacing ≤ 10 dp, else `STANDARD`;
- fonts `"Monospace"` / `"Sans Serif"` from the trunk's
  `FontFamily` class (`Monospace` for Winamp, `SansSerif`
  for the rest);
- headline weights: `winamp` / `win95` `BOLD`, `psp_xmb`
  `LIGHT`, `mac_aqua` `SEMIBOLD`;
- `geometry_pinned` = 1 (geometry pinned from the trunk;
  only the design classification is mapped).

## Families (D-C370-3)

`TERMINAL` 17 / `CONSOLE` 13 / `METAL` 13 / `DAYLIGHT` 13.
`winamp_classic` → TERMINAL (explicit trunk key),
`aero_aurora` → CONSOLE (explicit), `xmb_wave` → METAL
(else branch), `win95_classic` / `aqua_pinstripe` →
DAYLIGHT (light rule). `daylight ⟺ light` holds over all
56 palettes. Raw pri/bg ratios (WCAG): `winamp_classic`
14.49, `aero_aurora` 11.48, `xmb_wave` 11.43,
`win95_classic` 9.09, `aqua_pinstripe` 5.58 (weakest, still
AA). Token order: bg, surf, surf2, ink, ink2, pri, onpri,
priC, onpriC, sec, onsec, sec2, bdg, onbdg, info, outv, ok,
err, warn, sky1, sky2, gnd, gnd2. FNV-1a 64 over all 1288
token values: `0x9E31326531A9496B` (first 51 still hash to
the cycle-337 value `0x63492BFF2B08B4F0`, which validates
the parser).

## The navchrome-resolver gap (D-C370-8)

The 6 validity functions (`lp_nav_chrome_valid_c348` etc.,
bound `chrome <= COMPACT_DOCK` = 12) and all 33 `switch
(chrome)` sites are UNTOUCHED — all 33 switches have
default arms, but the per-chrome panel/border/header/chip
values live in `ThemedToolChrome.kt`, whose port is
design-gated; inventing values would fake the port. The
resolvers return `LP_INVALID_ARGUMENT` for chromes 13..17;
the pack table carries the chrome values as data only. The
new harness pins this gap explicitly
(`panel_shape`/`panel_container` reject the 5 new chromes;
`LIQUID_GLASS` is still accepted). When the design contract
lands, the resolvers extend to 17 chromes and this pin
flips.

## FEATURED_COMBOS (D-C370-7)

`LP_APPEARANCE_FEATURED_COMBO_COUNT` 6 → 12, in the trunk
head source order: `liquid_glass_light` (moved first),
`pipboy_3000`, `mojave_amber`, `metro_zune_hd`,
`winamp_classic_combo`, `win95_desktop`,
`frutiger_aero_glass`, `psp_xmb_wave`, `mac_aqua_gel`,
`stargate_atlantis`, `m3_expressive_dark`, `lcars_tng`.
The `LIQUID_GLASS` subtitle change is recorded here only —
no C symbol carries subtitles.

## What is NOT in this cycle

- `ClassicAppShells.kt`, `LiquidGlassShaders.kt`,
  `SkinNativeControls.kt` and every screen delta listed
  at the top — design-gated, no design contract.
- No forward/back dispatch touched (grep-confirmed: no
  movement symbols in the new/changed files).
- No base-seed change (U-67 in flight).
- No live leg: no Qt 6, no Filament, no `.so` link on
  this VM. Harness is a contract check against the
  labelled stub.

## Files changed

- `include/linkpoint_base.h` — counts 17/56/952; glass
  key/default defines; NavChrome +5 values (13–17);
  `lp_nav_chrome_supports_glass_effects` declaration;
  `LP_APPEARANCE_FEATURED_COMBO_COUNT` 6 → 12;
  `LP_PRESET_GROUP_COUNT_*` 16/12/12/11 → 17/13/13/13;
  cycle-370 extension paragraph (D-C370-1..D-C370-10).
- `tools/linkpoint_base_stub.cpp` — frutiger_aero merged
  (index 2); 4 layout rows + 5 palette-def rows + 5 token
  rows appended; glass predicate implemented; combos
  reordered + 6 new; FNV comment updated.
- `tools/c370_theme_harness.cpp` (NEW, 301 checks) —
  5 palettes × 23 tokens, 4 appended packs, frutiger
  merge, 12 combos, pri bars, group counts, daylight
  rule, glass predicate/key/default, resolver-gap pins.
- `tools/layout_theme_harness.cpp`,
  `tools/c337_theme_harness.cpp`,
  `tools/d206_palette_harness.cpp`,
  `tools/d220_palette_harness.cpp`,
  `tools/preset_groups_harness.cpp`,
  `tools/appearancepicker_harness.cpp` — count pins
  51 → 56, 13 → 17, 663 → 952; groups 17/13/13/13;
  combos 6 → 12 in head order.
- `CMakeLists.txt` — `c370_theme_harness` target.
- `docs/C370-THEME-PARAMETERS.md` (this file),
  `docs/VERIFICATION.md` (cycle-370 record),
  `README.md` (harness/check counts).
