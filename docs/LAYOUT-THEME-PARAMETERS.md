# Layout packs + theme support — Linux parameters

Mirror cycle 35 (Dec 1, 2026): layout packs + theme support,
LANDED in Kaleaon/Linkpoint-Android remote main `4c7ea6f7`
(11:56 CST, +2988/−312, 19 files; commit sha
`4c7ea6f73a94d781532fb3c6ffbe5cf1c49133b4`, read in full via
the GitHub API route this cycle). C ABI contract:
`include/linkpoint_base.h`, "Layout packs + theme support"
section. Harness: `tools/layout_theme_harness.cpp`.

Catalogue authority is linkpoint-design, design §7
("Geometry ⊥ colour"): 9 selectable layout packs pair
orthogonally with the Ktheme palettes at runtime, with no
per-screen hex overrides; WCAG enforcement is automatic
(≥ 4.5:1 text, ≥ 3.0:1 chrome, hue-preserving, against
both `bg` and `surf`). Canonical pack ids + profiles:
`docs/layout-variations.json` (read this cycle);
palettes: Android `Palettes.kt` at `4c7ea6f7` (ported from
React `src/theme/palettes.js`).

**Cycle-337 amendment (Dec 8, 2026, Android `a60b1d1c`):**
the catalogue is now **13 layout packs × 51 palettes =
663 combinations** — 10 new palettes + 4 new layout packs
(pipboy, stargate, liquid_glass, m3_expressive). Full
record: `docs/C337-THEME-PARAMETERS.md`. Only pipboy of
the four new packs has a design entry; the other three
are trunk-mapped (D-L-THEME-11), not design-canonical.

## 1. What the core gives the shell (pinned, read-only)

- **13 layout packs** (`lp_theme_layout_by_index`,
  design order): metro (TILES/SHARP/COMFORTABLE), lcars
  (SWEEP/PILLED/COMPACT), frutiger_aero (TABS/ROUNDED/
  COMFORTABLE), art_deco (RAIL/SHARP/COMPACT), terminal
  (TABS/SHARP/COMPACT), modern_glass (TABS/ROUNDED/
  STANDARD), material3 (TABS/ROUNDED/STANDARD), cyberpunk
  (RAIL/SHARP/COMPACT), press (TABS/SHARP/COMFORTABLE),
  then the 4 cycle-337 trunk packs in trunk order:
  pipboy (TABS/SHARP/COMFORTABLE, design-pinned),
  stargate (TABS/ROUNDED/COMPACT, trunk-mapped),
  liquid_glass (TABS/ROUNDED/STANDARD, trunk-mapped),
  m3_expressive (TABS/ROUNDED/STANDARD, trunk-mapped).
  Each pack carries: nav model, corner profile, density,
  nav chrome, font classes + font names, corner radii
  (dp), border width (dp), void flag, uppercase-headers
  flag, spacing unit (dp), header letter-spacing,
  headline weight, geometry_pinned flag.
- **51 palettes** (`lp_theme_palette_by_index`, trunk
  order): ink, lcars, metro, aero, navy, paper, deco,
  noir, emerald, amber, crimson, nouveau, aurora,
  burgundy, calm, charcoal, deep, forest, rose, royalb,
  royals, slatec, slateg, solarpunk, cyberv, phosphor,
  obsidian_copper, celestial, frost, parchment, cobalt,
  gold, lcars_tng, metro_cyan, metro_zune,
  stargate_atlantis, stargate_sg1, material_design,
  material_design_dark, liquid_glass, liquid_glass_dark
  (the last 11 are design D220, mirror cycle 234 —
  docs/D220-PALETTES-PARAMETERS.md), pipboy_green,
  pipboy_amber, pipboy_blue, pipboy_white, synthwave,
  cyber_ice, lcars_picard, stargate_destiny,
  pipboy_manual, liquid_sky (the last 10 are cycle 337,
  Android `a60b1d1c` — docs/C337-THEME-PARAMETERS.md).
  Each
  carries: key, name, light flag, family, provenance
  note. Token values (23 tokens × 51 palettes) travel
  through `lp_theme_palette_token`.
- **23 tokens** (`lp_theme_token_key`, in order): bg,
  surf, surf2, ink, ink2, pri, onpri, priC, onpriC, sec,
  onsec, sec2, bdg, onbdg, info, outv, ok, err, warn,
  sky1, sky2, gnd, gnd2. (Count corrected this cycle: the
  Android test's required-token list has 23 entries, and
  every `Palettes.kt` entry carries exactly those 23 —
  the "24 tokens" in the first draft of this cycle was a
  miscount, caught by the harness segfaulting on index
  23; see §9.)
- **Contrast math, pure** (`lp_theme_relative_luminance`,
  `lp_theme_contrast_ratio`, `lp_theme_blend`,
  `lp_theme_ensure_min_contrast`,
  `lp_theme_ensure_min_contrast_against_both`,
  `lp_theme_best_on_color`): WCAG 2.1, ported from
  `ColorContrast.kt` — 16-step binary search toward
  white/black, prefer-light threshold 0.35 on background
  luminance, fallback to the maximum-contrast extreme.
- **Palette families** (`lp_theme_palette_family`):
  light → DAYLIGHT (11: aero, paper, nouveau, calm,
  solarpunk, frost, parchment, material_design,
  liquid_glass, liquid_sky, pipboy_manual); ink/metro/noir/aurora/slatec/cyberv/
  phosphor/metro_cyan/metro_zune/material_design_dark/
  liquid_glass_dark/pipboy_green/pipboy_blue/
  pipboy_white/synthwave/cyber_ice → TERMINAL_NEON (16); lcars/amber/
  crimson/obsidian_copper/forest/royalb/lcars_tng/
  stargate_atlantis/stargate_sg1/pipboy_amber/
  lcars_picard/stargate_destiny → CONSOLE_AMBER (12);
  the other 12 → METAL_JEWEL. Families follow the design
  FAMILIES table (D-L-THEME-10) as extended by the trunk's
  full 51-key table (D-L-THEME-11), not the computed rule —
  the old rule mis-familied 5 of the 11 D220 keys and 3
  pre-existing keys (forest, royalb, slateg; s500).
- **Selection verbs** (`lp_theme_layout_get/set`,
  `lp_theme_palette_get/set`, `lp_theme_selection_json`,
  `lp_theme_reset_defaults`): per-install selection,
  not per-account — the shell's look, applied before
  login (the login screen is themed too). Unknown key
  falls back at READ time (modern_glass / ink), exactly
  as Android's `byKey`; setters accept any non-empty
  key (D-L-THEME-2).
- **Defaults**: layout `modern_glass` (Android Prefs
  default `"polished"`), palette `ink`. Prefs keys are
  `"layout"` / `"palette"` (`LP_THEME_PREFS_*`).

## 2. Android parity gap — recorded, not faked

The Android trunk implements only **6 of the 9** design
packs, under renamed keys: polished (= modern_glass),
terminal, lcars, metro, rule_rail (= art_deco), press.
The three design packs Android has NOT landed —
**frutiger_aero, material3, cyberpunk** — are in the
Linux contract with design-canonical identity but
`geometry_pinned == 0` and `LP_THEME_VALUE_UNPINNED`
(-1.0) in every geometry field the design doc does not
pin (frutiger_aero pins only its corner endpoints,
12/18 dp, from "12-18px curved corners"). No shell may
present them as landed, and no geometry value for them
is invented here. Their picker entries must be marked
"coming soon" (or hidden) until a shell lands them —
never rendered with made-up radii.

Android's renamed keys (`polished`, `rule_rail`) are NOT
design keys: `lp_theme_layout_by_key("polished")` falls
back to modern_glass. Cross-platform readers must map
through the design ids.

**Cycle-80 extension (Android 9caf359c):** the trunk
added two layout packs after 1440e2c4 — `orbital`
(Orbital HUD) and `compact` (Compact Dock). They are
Android-only packs with NO design counterpart (design
§7 defines exactly 9 packs), so they have no
design-canonical identity for this contract's
design-order table and are NOT landed here — adding
them would require inventing design nav-model / corner
/ density / font-stack values, or restructuring the
table. Recorded as catch-up for a later cycle (a
design decision), not faked as landed.

**1440e2c4 enforcement trio — LANDED in cycle 81 (mirror cycle
81, Dec 2, 2026):** commit 1440e2c4 (in the trunk, ancestor
of 9caf359c) changed NO palette values but adds (a)
the `onColorFor` matched on-colour mapping, (b)
status-token enforcement against the third surface
`surf2` / `surfaceContainerHigh` at 3.0, and (c) the
V4 test vectors. The Linux contract now carries all three:
`lp_theme_on_color_for` (enum slot → matched on-colour,
primary/custom → onPrimary) + `lp_theme_status_token`
(the exact `statusToken` chain: ensure-against-both then
ensure vs surf2) in `include/linkpoint_base.h`, the V4
vectors + PR #7 logo-lockup matrix in the theme harness
(13350 pair checks over 270 combinations, 0 failures;
worst text 4.475 / worst chrome 2.983), and the pure
helpers checked in `tools/pr7_a11y_harness.cpp` (152/152).
Raw palette values STAND — except the D206 pri escapes:
design D206 edited the table itself (aero pri now 4.89 /
solarpunk pri 5.01 vs bg, mirror cycle 157), so the builder
no longer adjusts those two; the table is otherwise never
edited to fix a ratio. Full Qt 6
consumption: `docs/PR7-A11Y-PARAMETERS.md` §4.

## 3. Palette count — corrected this cycle

The brief's "37 colour packs" is the **Ktheme registry**
count (37 JSON files under
`Ktheme/themes/examples/`), but the Android trunk ships
**51 palettes** (24 at 4c7ea6f7, +6 in the cycle-80
extension: cyberv, phosphor, obsidian_copper,
celestial, frost, parchment — Android 9caf359c; +11
design D220 in mirror cycle 234: cobalt, gold, lcars_tng,
metro_cyan, metro_zune, stargate_atlantis, stargate_sg1,
material_design, material_design_dark, liquid_glass,
liquid_glass_dark — Android 9e8e10e9; +10 in mirror
cycle 337: pipboy_green, pipboy_amber, pipboy_blue,
pipboy_white, synthwave, cyber_ice, lcars_picard,
stargate_destiny, pipboy_manual, liquid_sky — Android
a60b1d1c).
This contract pins the 51 trunk-shipped palettes and
their token values verbatim. Registry packs the trunk
has not ported arrive via the Ktheme sync pipeline
(design §7), never invented here. Verified
combinations are **13 × 51 = 663**; 333 (= 9 × 37)
is the registry-wide figure, not the shipped figure.
CORRECTION (cycle 337): the cycle-234 "next palette
queue" guess (pipboy, pipboy_amber, vaporwave, retro_os,
cassette, bauhaus, midcentury, vaulttec, lcars_blue,
metro_magenta) was WRONG — only pipboy_amber matches
the actual landing keys; the trunk now ships all 51
keys in its FAMILIES table (see D-L-THEME-11).
(The cycle-35 text named 13 unported registry packs;
that list is not re-asserted here — the count of
unported registry packs was not re-inventoried this
cycle, and the 6 new palettes are not among those
13 names.)

## 4. Qt 6 consumption — the Appearance picker

- **Where**: Settings → Appearance (new section; the
  login screen is themed from launch, before any
  Settings visit — the selection applies at startup).
- **Picker UI**: two lists — layout packs (13 rows: name
  + subtitle + nav-chrome glyph; the 3 unlanded packs
  marked "coming soon", §2) and palettes (51 rows,
  grouped by family: Terminal & Neon, Console & Amber,
  Metal & Jewel, Daylight; each row shows its `pri` as a
  swatch). Both lists are keyboard-first: Tab moves
  between the lists, arrow keys move within a list,
  Enter applies, Esc closes without applying (the
  Esc-cancel semantics pinned by the camera-floater
  cycle). Live preview: applying a pack/palette
  re-themes the current window immediately (no restart);
  the selection persists on apply.
- **Layout pack → Qt**: corner radii map to QSS
  `border-radius` (small/medium/large dp → px at the
  window's device pixel ratio); border width to QSS
  `border-width`; spacing unit to layout margins /
  spacing (`spacingUnit` dp); header letter-spacing to
  `QFont::setLetterSpacing(QFont::PercentageSpacing,
  tracking * 100)`; uppercase headers to
  `QString::toUpper()` at the view layer (never in the
  data); fonts resolve through `QFontDatabase` with the
  font-class (sans/serif/mono) as fallback when the
  named family is absent (e.g. "SF Pro" and "Antonio"
  are not Linux system fonts — fall back to the system
  sans, never fail the theme); headline weight maps to
  `QFont::Light` / `QFont::DemiBold` / `QFont::Bold`.
  Nav chrome maps to Qt navigation, not to Compose:
  BOTTOM_DOCK → bottom `QTabBar` in a floating dock
  (swaps to a left rail when the window is wide, per
  Android's wide-screen rule); BOTTOM_TERMINAL →
  bottom command bar; LCARS_SPLIT_FRAME → the Sweep
  Console split-frame elbow rail (see §7);
  TOP_PIVOT → top pivot bar; LEFT_RAIL → persistent
  left rail; BOTTOM_EDITORIAL → bottom index strip.
  Unlanded packs have `LP_NAV_CHROME_NONE` — the shell
  must not invent chrome for them.
- **Palette → Qt**: the 32 M3 slots of
  `buildLinkpointColorScheme` / `buildLinkpointExtraColors`
  (Theme.kt) map to `QPalette` roles + extra tokens —
  see §5. There is NO M3 builder symbol in the C ABI
  (D-L-THEME-4): the Qt shell reproduces the builder
  from the pinned blend fractions
  (`LP_THEME_BLEND_*`) and the pure contrast verbs.
- **22 screens**: every screen in the design mockup
  (Login, Chat, Friends, Radar, Map, 3D View, Inventory,
  Profile, Groups, Notices, Teleport, Outfits, Objects,
  Parcel, Transactions, Mute List, Settings, Cache,
  Diagnostics, Offline Grid, Grid Console, Search)
  consumes tokens only — no per-screen hex overrides
  (design §7). The login screen is the first surface
  re-themed (it is the first surface a new user sees);
  the 3D view's sky/ground tokens (`sky1`, `sky2`,
  `gnd`, `gnd2`) feed the renderer, not the chrome.

## 5. QPalette mapping (Theme.kt builder, Qt expression)

The builder's slot computation, in order, using the
pure verbs (all ratios enforced by the builder itself;
the shell only reads the results):

- `background` = `bg` (or pure black under void);
  `surface` = `surf` (void `0xFF0E0E14`); `surfaceVariant`
  = `surf2` (void `0xFF1A1A24`).
- `onBackground` / `onSurface` = `ink` ensured to 4.5
  against BOTH bg and surf; `onSurfaceVariant` = `ink2`
  ensured the same way. Under void with a light palette,
  ink/ink2 are overridden first (`0xFFF4F6FA` /
  `0xFFC2C9D6`).
- `primary` = `pri` ensured to 3.0 against both bg and
  surf; `onPrimary` = best-on `pri` from `onpri`, else
  `ink`; `primaryContainer` = `priC` (under void with a
  light palette: `blend(pri, bg, 0.72)`); `onPrimaryContainer`
  = best-on `priC` from `onpriC`, else `ink`.
- `secondary` = `sec` ensured to 3.0 against both;
  `onSecondary` = best-on from `onsec`, else `ink`;
  `secondaryContainer` = `blend(sec, surf, 0.76)` when
  light, `blend(sec, surf2, 0.65)` when dark;
  `onSecondaryContainer` = best-on from `ink`, else `bg`.
- `tertiary` = `sec2` ensured to 3.0 against both;
  `onTertiary` = best-on from `bg`, else `ink`;
  `tertiaryContainer` = `blend(tert, surf, 0.78)` /
  `blend(tert, surf2, 0.68)`; `onTertiaryContainer` =
  best-on from `ink`, else `bg`.
- `error` = `err` ensured to 4.5 against both;
  `onError` = best-on from white (light) / `bg` (dark),
  else `ink`; `errorContainer` = `blend(err, white,
  0.84)` / `blend(err, bg, 0.72)`; `onErrorContainer` =
  best-on from `ink`, else `err`.
- `outline` = `ink2`; `outlineVariant` = `outv` (under
  void: `blend(pri, surf2, 0.55)`); `scrim` = black;
  `inverseSurface` = `ink`; `inverseOnSurface` =
  best-on `ink` from `bg`, else `surf`; `inversePrimary`
  = `pri` ensured to 3.0 against `ink`.
- Surface-container levels (Qt: `QPalette::AlternateBase`
  and custom roles): lowest = white (light) / `bg`
  (dark); low = `blend(bg, surf, 0.55)`; default = `surf`;
  high = `surf2`; highest = `blend(surf2, ink, 0.08)` /
  `blend(surf2, ink, 0.10)`; dim = `blend(bg, ink, 0.06)`
  (light) / `bg` (dark); bright = white (light) /
  highest (dark).
- Extra tokens: `ok` / `warn` / `info` = ensured to 3.0
  against both; `badge` = `bdg` ensured the same way;
  `onBadge` = best-on from `onbdg`, else `ink`; `onOk` /
  `onWarn` / `onInfo` = best-on from `bg`, else `ink`;
  `sky1` / `sky2` / `gnd` / `gnd2` pass through
  untouched (renderer tokens); `isLight` = palette
  light AND NOT void.

The harness replays this builder as a labelled local
model over all 663 combinations and asserts the
Android test's matrix (19 text pairs ≥ 4.45, 8 chrome
pairs ≥ 2.95, void rule, no M3 default-purple bleed
except the two deliberate M3 baselines).

## 6. Persistence

Per-install file `~/.config/linkpoint/theme.json`,
version 1 (`LP_THEME_CONFIG_FILENAME` /
`LP_THEME_CONFIG_VERSION`):
`{"layout": "<key>", "palette": "<key>"}`. Written on
apply, read at startup before the first window shows.
Missing file → defaults (modern_glass / ink).
Malformed file → defaults (and the shell rewrites it
on the next apply; it never crashes on a bad theme
file). Unknown keys in the file → the read-time
fallback (D-L-THEME-2) applies; the file itself is
left alone until the next apply. No file-write C
symbol exists: the shell owns the file; the session
verbs are the selection surface. This is the XDG
equivalent of Android's `SharedPreferences`
(`"linkpoint"`, keys `"layout"` / `"palette"`).

## 7. LCARS void — structural, never recoloured cards

Design §7: "LCARS is built as real split-frame geometry
on a pure-black void — never as recoloured cards." The
Qt shell honours this: under the lcars pack the window
background is pure black (`0xFF000000`), the elbow rail
is real split-frame geometry (a `QWidget` with a custom
`paintEvent` drawing the elbow spine, not a recoloured
card), `isLight` is forced false, and a light palette's
ink is overridden (`0xFFF4F6FA` / `0xFFC2C9D6`) before
any contrast enforcement. The void colours are pinned
constants (`LP_THEME_VOID_*`).

## 8. Test vectors (from the Android trunk)

- `ThemeAndLayoutTest`: 51 palettes have
  unique keys + all 23 tokens; 12 layout packs have unique
  keys + distinct chrome (Android counts 12; Linux carries
  13 — the 9 design packs + the 4 cycle-337 trunk packs);
  every palette × layout
  combination meets WCAG contrast and completes all M3
  slots (no default-purple bleed, carving out the two
  deliberate M3 baselines; LCARS void rule);
  palette families partition all palettes (daylight ⟺
  light). The Linux harness replays all four tests: the
  catalogue checks (13 packs / 51 palettes), the token
  table (FNV-1a 64 over all 1173 values), and the matrix
  (663 combinations, 19 text + 8 chrome pairs each).
- `ColorContrast.kt` vectors, replayed in the harness
  against Python float64 goldens: luminance of black /
  white / ink pri / ink bg / lcars pri / metro pri /
  navy pri; contrast ratios incl. black/white = 21.0;
  blend incl. the void priC blend (0.72) and clamping;
  ensure vectors incl. dark-sec lightened on ink bg,
  light-ink2 darkened on aero bg, mid-grey on itself →
  maximum-contrast black; best-on-color vectors incl.
  preferred-passes, alternate-passes, neither-passes.

## 9. Traps found this cycle (do not "fix" them)

- **The token count is 23, not 24.** The first draft
  of this cycle wrote `LP_THEME_TOKEN_COUNT 24`; the
  harness segfaulted on index 23 because
  `kThemeTokenKeys[23]` was NULL — the 24-element array
  had only 23 initialisers. The Android test's
  required-token list has 23 entries and every
  `Palettes.kt` entry carries exactly those 23. Fixed by
  correcting the count to 23 (header, harness, docs);
  the token table itself was always right (mechanically
  generated). Lesson carried forward: count the list,
  never trust the round number.
- **The palette count is 30, not 37.** §3.
- **Ensure results can land a hair under the enforced
  ratio.** The binary search converges to the boundary
  in float; rounding to 8-bit channels can drop the
  result just under 4.5 (e.g. the moved ink sec). The
  Android test asserts 4.45 for exactly this reason —
  the harness's property checks use 4.45, not 4.5.
  Do NOT "fix" this by tightening the search; the
  0.05 is the test's float tolerance (D-L-THEME-7).
- **Ink `sec` does not meet 3.0 chrome raw.** Its
  ratio against ink bg is 2.23 — the builder MOVES it
  (to `0xFF586673` at 3.0). A harness expectation that
  `sec` passes chrome unchanged was wrong, not the
  stub. Any shell-side assumption that a raw token
  meets its threshold is wrong: always read the
  builder's output, never the raw token.
- **Colour goldens compare within 1 LSB per channel.**
  The Python reference rounds in float64, the stub in
  float (Kotlin Float) — a last-bit wobble is expected
  and is not a failure.

## 10. Live legs (not claimed)

- L1: picker applies a pack + palette to the login
  screen on a Qt 6 build (waits on Qt 6 + the .so).
- L2: selection persists across restarts via
  `theme.json` v1 (waits on the .so + Qt 6).
- L3: all 22 screens re-themed with no per-screen hex
  override (waits on the .so + Qt 6 + screens).
- L4: LCARS void renders as real split-frame geometry
  on pure black (waits on the .so + Qt 6 + Filament).
- L5: the 3 unlanded packs land (frutiger_aero,
  material3, cyberpunk) once a shell pins their
  geometry — design-side work first, then the base,
  then this contract's `geometry_pinned` flips to 1.
