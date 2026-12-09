# D220 Palettes — Linux Parameters

Design D220 port (W11), mirror cycle 234, Dec 6, 2026.
Source: Kaleaon/Linkpoint-Android remote main
`9e8e10e94083f69acdfa7492323126b3b82ef909` ("feat(theme): mint
the 11 D220 palette presets (41 Ktheme palettes)", 17:36 CST;
Publish #105 + CI #95 green; v2.0.0.105 "Linkpoint 2.0.3"
live). Design source: palettes.js mkPal at design main
`06aa2863` — token values verified verbatim from
`s469-d220-tokens.json` (re-verified identical by s556), not
copied from the brief alone. Family assignments per the
design FAMILIES table (s500 correction).

## What D220 does

Mints the 11 remaining palette JSON presets as trunk
palettes 31..41, in mkPal order:

| Key | Display name | Light | Family | Note (verbatim) |
|---|---|---|---|---|
| cobalt | Linkpoint Cobalt | dark | METAL & JEWEL | linkpoint-cobalt, deep cobalt blue metallic on near-black |
| gold | Linkpoint Gold | dark | METAL & JEWEL | linkpoint-gold, metallic gold on deep navy obsidian |
| lcars_tng | LCARS — TNG | dark | CONSOLE & AMBER | lcars-tng, canonical TNG Okuda palette on pure black |
| metro_cyan | Metro Cyan | dark | TERMINAL & NEON | metro-cyan, vivid cyan tiles on black |
| metro_zune | Metro Zune Orange | dark | TERMINAL & NEON | metro-zune, published WP7 Metro orange on black with neutral greys |
| stargate_atlantis | Stargate Atlantis | dark | CONSOLE & AMBER | stargate-atlantis, Atlantean blue glass and bronze |
| stargate_sg1 | Stargate SG-1 | dark | CONSOLE & AMBER | stargate-sg1, iris-bronze and event-horizon teal |
| material_design | Material Design 3 | LIGHT | DAYLIGHT | material-design, M3 baseline light scheme, seed #6750A4 |
| material_design_dark | Material Design 3 Dark | dark | TERMINAL & NEON | material-design-dark, M3 baseline dark scheme, seed #6750A4 |
| liquid_glass | Liquid Glass | LIGHT | DAYLIGHT | liquid-glass, Apple Liquid Glass light, HIG system colours |
| liquid_glass_dark | Liquid Glass Dark | dark | TERMINAL & NEON | liquid-glass-dark, Apple Liquid Glass dark, HIG system colours |

Group counts after D220: TERMINAL 11 / CONSOLE 9 / METAL 12 /
DAYLIGHT 9 (41 palettes; verified combinations 9 × 41 = 369).

## The 253 values (ARGB, verbatim from mkPal)

Token order: bg, surf, surf2, ink, ink2, pri, onpri, priC,
onpriC, sec, onsec, sec2, bdg, onbdg, info, outv, ok, err,
warn, sky1, sky2, gnd, gnd2. Full table in
`tools/linkpoint_base_stub.cpp` (`kThemePaletteTokens`, rows
31..41) and pinned value-for-value in
`tools/d220_palette_harness.cpp`. Headline rows:

- cobalt: bg `0xFF030712`, pri `0xFF38BDF8`, sec2/info/warn
  `0xFFF43F5E`, sky1 `0xFF123A6B`.
- gold: bg `0xFF0A0D14`, pri `0xFFD4AF37`, sec2/info
  `0xFF38BDF8`.
- lcars_tng: bg/surf `0xFF000000` (pure black), ink/ink2
  `0xFFFFCC99`, pri `0xFFFF9900`, sec2/info `0xFFCC6699`.
- metro_cyan: bg `0xFF000000`, pri `0xFF00AEEF`, sec2/info
  `0xFF00CC6A` — a NEW key; the existing `metro` palette
  (bg `0xFF001A33`, surf2 `0xFF3D4854`) is untouched.
- metro_zune: bg/surf `0xFF000000`, ink `0xFFFFFFFF`, pri
  `0xFFF09609`, sec2/info/warn `0xFF999999` / `0xFFCCCCCC` /
  `0xFFF0A30A`.
- stargate_atlantis: bg `0xFF0B1B2E`, pri `0xFFC7A56A`,
  sec `0xFF6FCFE8`, sec2/info `0xFFE8D7A3`.
- stargate_sg1: bg `0xFF04141C`, pri `0xFFFFC15A`, sec
  `0xFF4FE0FF`, sec2/info `0xFFBE68FF`.
- material_design: bg/surf `0xFFFEF7FF`, pri `0xFF6750A4`
  (the M3 seed — deliberate, see below), onpri
  `0xFFFFFFFF`, sec2/info `0xFF7D5260`.
- material_design_dark: bg/surf `0xFF141218`, pri
  `0xFFD0BCFF` (the M3 dark seed — deliberate), onpri
  `0xFF381E72`, sec2/info `0xFFEFB8C8`.
- liquid_glass: bg/surf `0xFFFFFFFF`, ink `0xFF000000`, pri
  `0xFF0E64F3`, sec2/info `0xFF008198`.
- liquid_glass_dark: bg/surf `0xFF000000`, ink
  `0xFFFFFFFF`, pri `0xFF0091FF`, sec2/info `0xFF00D2E0`.

## Decisions carried from the Android landing

- **M3-purple leak, decision B (carve-out, test-only).**
  The two M3 baselines ARE the M3 baseline by design, so an
  exact match is intended, not a leak. `material_design`
  raw pri IS #6750A4 (6.12:1 vs bg/surf — passes through
  `ensureMinContrastAgainstBoth` unchanged) and
  `material_design_dark` raw pri IS #D0BCFF (10.91:1).
  The leak assert in the theme harness matrix skips exactly
  those two keys; it still guards the other 39 palettes.
  Design values are untouched. Without the carve-out the
  matrix fails on both keys on every layout (Android's
  landing session confirmed the same failure shape).
- **Metro Cyan collision, decision 2 (rename).** The
  existing `metro` palette is renamed "Windows Phone
  Metro" (its design JSON id name); its key and token
  values are unchanged. The new "Metro Cyan" is the only
  entry with that display name.
- **Family corrections (s500 finding, same landing).**
  Three pre-existing keys were mis-familied under the old
  computed rule and are corrected: forest + royalb ->
  CONSOLE_AMBER, slateg -> METAL_JEWEL (the two slate keys
  had been confused — `slatec` belongs in TERMINAL, `slateg`
  in METAL). Without them the counts would read 8 / 13
  for CONSOLE / METAL instead of 9 / 12.

## Contrast bars (computed by the stub, pinned in the harness)

Raw pri vs bg (WCAG AA text, 4.5:1) — all five spot-checked
newcomers clear it as raw values, so the scheme builder
passes them through unchanged:

| Palette | Ratio |
|---|---|
| material_design | 6.1230 |
| material_design_dark | 10.9073 |
| liquid_glass | 5.0777 |
| lcars_tng | 9.8085 |
| metro_cyan | 8.3008 |

The full 369-combination matrix (19 text + 8 chrome pairs
per combination, 18,245 pair checks) passes with 0 failures
in `tools/layout_theme_harness.cpp` (worst text 4.475 >=
4.45, worst chrome 2.981 >= 2.95).

**Cycle-337 amendment (Dec 8, 2026, Android `a60b1d1c`):**
10 more palettes + 4 more layout packs land after D220 —
the matrix is now 663 combinations (32,691 pair checks,
0 failures; worst text 4.475, worst chrome 2.981, the same
floors). Group counts move 11/9/12/9 -> 16/12/12/11 and
the FNV-1a 64 over the 1173 values is `0x63492BFF2B08B4F0`.
Full record: `docs/C337-THEME-PARAMETERS.md`. The
cycle-234 "remaining palette queue" guess was WRONG (only
`pipboy_amber` matched); D243 is still not landed.

## Contract surface

- `include/linkpoint_base.h`: D-L-THEME-10 documents D220
  (the 11 presets, the FAMILIES-table families, the M3
  carve-out, the metro rename, the three family
  corrections, the shell-side-data note). No new symbol —
  the palette token table is data the base supplies
  (D-L-THEME-5); `LP_THEME_TOKEN_COUNT` stays 23,
  `LP_THEME_PALETTE_COUNT` moves 30 -> 41,
  `LP_THEME_COMBINATION_COUNT` moves 270 -> 369.
- `tools/linkpoint_base_stub.cpp`: `kThemePalettes` gains
  the 11 rows (mkPal order) + the metro rename + the three
  family corrections; `kThemePaletteTokens` gains the 11
  rows verbatim. FNV-1a 64 over the 943
  `"key|token|%08X\n"` rows moves `0x66882463A5C819BC` ->
  `0xBC0721A7588D15D7` (recomputed from the edited table
  this cycle; the old hash was reproduced from the
  pre-edit table as a control first).
- `tools/layout_theme_harness.cpp`: expected catalogue
  gains the 11 entries (metro rename + family corrections
  applied there too), constants 41 / 369, FNV constant
  updated, matrix leak check carves out the two M3
  baselines. Its 369-combination matrix still passes
  (worst text 4.475, worst chrome 2.981).
- `tools/d206_palette_harness.cpp`: only its catalogue
  count check moves 30 -> 41 (D220 grew the catalogue;
  the 25 D206 values are unchanged and still pinned).
- `tools/d220_palette_harness.cpp`: pins all 253 values
  through `lp_theme_palette_token`, catalogue shape (count
  41, mkPal order at indices 30..40, names / light flags /
  families), the two M3 seeds, the five pri bars above,
  group counts 11/9/12/9, daylight ⟺ light over all 41,
  the Metro rename (exactly one "Metro Cyan"), the three
  family corrections, and the fallbacks.
- `CMakeLists.txt`: `d220_palette_harness` target.

## Qt 6 consumption (Linux parameters)

- **Picker**: Settings → Appearance lists 41 palettes
  (was 30), grouped by family in the FAMILIES-table order
  TERMINAL & NEON (11) / CONSOLE & AMBER (9) / METAL &
  JEWEL (12) / DAYLIGHT (9) — the same group counts the
  harness pins. The picker reads its entries from
  `lp_theme_palette_by_index` / `lp_theme_palette_family`,
  never a hardcoded list, so a future design-side
  regrouping is a data edit, not a picker rewrite.
- **Metro rename**: the existing entry now reads "Windows
  Phone Metro"; the new entry reads "Metro Cyan". Both
  keys (`metro`, `metro_cyan`) persist in `theme.json` v1
  under the `"palette"` key — a stored `"metro"` selection
  still resolves to the same palette, only its display
  name changed.
- **M3 baselines**: `material_design` / `material_design_dark`
  are the M3 baseline schemes. The Qt shell applies them
  exactly as the other palettes (same QPalette roles +
  extra tokens, docs/LAYOUT-THEME-PARAMETERS.md §4); no
  special-casing in the shell — the carve-out lives only
  in the harness matrix's leak assert.
- **LCARS void**: `lcars_tng` is a second LCARS-family
  palette (CONSOLE & AMBER, pure-black bg/surf). Under a
  void pack (LCARS layout) the Theme.kt forceVoid overrides
  apply to it exactly as to every palette (bg pure black,
  surf `0xFF0E0E14`, light ink overridden) — the matrix
  already covers it (9 layouts × 41 palettes).
- **Sky tokens**: sky1/sky2/gnd/gnd2 ride as palette tokens
  for the renderer to read (no new symbol). The two
  Stargate palettes carry teal/blue sky tokens
  (`stargate_sg1` sky1 `0xFF143A52`); `liquid_glass` sky1
  `0xFFE4EEFE` is the lightest sky in the catalogue.

## Traps (do NOT "fix" them)

- material_design pri EXACTLY equals the M3 default purple
  (0xFF6750A4) and material_design_dark pri EXACTLY the M3
  dark purple (0xFFD0BCFF) — deliberate baselines, not a
  leak. Never nudge them off the seeds (option A was
  rejected: the palettes would no longer BE the M3
  baseline).
- metro_cyan is a NEW key, not a rename of `metro` — the
  two palettes have different token rows (metro_cyan bg
  `0xFF000000` / surf `0xFF0F0F0F`; metro bg `0xFF001A33` /
  surf `0xFF002448`). Do not merge them.
- Families come from the design FAMILIES table, not the
  computed `light -> DAYLIGHT / else METAL_JEWEL` rule —
  the old rule mis-families 5 of the 11 D220 keys (s500).
  retro_os + cassette (both light, both non-DAYLIGHT by
  the table) are NOT in this landing; they will break the
  daylight ⟺ light assertion when they land (D221/D222),
  and that landing must carve the assertion.
- D243 frost/parchment sec2 values (`0xFF4C7C9E` /
  `0xFF8C6A32`) are already in the table and are untouched
  by this landing — D243 is a separate sync, not folded
  in here.

## Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM) — the picker grouping
  above is specified, not built; the harness is a LINK
  CHECK ONLY.
- Base .so link (no C ABI export yet — standing blocker) —
  the real .so must reproduce the 253 values; the vectors
  are its conformance suite.
- Live leg (palette picker on a Linux desktop, theme.json
  round-trip, void-pack rendering of lcars_tng) waits on
  the .so + Qt 6.
- Remaining palette queue (design main, 10 keys): pipboy,
  pipboy_amber, vaporwave, retro_os, cassette, bauhaus,
  midcentury, vaulttec, lcars_blue, metro_magenta
  (likely D221/D222).
