# C337 Theme Extension — 10 New Palettes + 4 New Layout Packs

Mirror cycle 337 (Dec 8, 2026): theme data from Linkpoint-Android
remote commit `a60b1d1c` "feat(viewer): add new UI layout packs and
movement preferences" (parent `cea65f1a`; remote Android main now
`d7557524`, a docs-only README commit for release v2.0.0.106
"Linkpoint 2.0.4", LIVE). **THEME DATA ONLY** — the rest of
`a60b1d1c` (movement preferences, VirtualTouchJoystick, AO/presence,
ChatLogStore, SavedAccountProfiles, shopping tools,
QuickPrefsDrawer, login changes, WorldScreen rework, core
ViewerSession changes) is NOT mirrored here; queued follow-ups for
cycles 338+.

Source of truth: `Palettes.kt` + `LayoutPacks.kt` at `a60b1d1c`,
fetched via the GitHub contents API this cycle (saved in goal
`hidden_files/scratch-c337-linux/` alongside the `cea65f1a`
predecessors). The Palettes.kt diff has **zero removed lines** —
the old 41 palettes are unchanged. The LayoutPacks.kt diff is
additions only (4 packs, FEATURED_COMBOS, typographyFor entries,
family() sets) — no existing pack value changed.

## 1. The 10 new palettes (trunk indices 41..50)

| key | name | light | family | raw pri/bg |
|---|---|---|---|---|
| `pipboy_green` | Pip-Boy 3000 Green | dark | TERMINAL_NEON | 14.62:1 |
| `pipboy_amber` | Pip-Boy Mojave Amber | dark | CONSOLE_AMBER | 11.27:1 |
| `pipboy_blue` | Pip-Boy Vault Blue | dark | TERMINAL_NEON | 12.56:1 |
| `pipboy_white` | Pip-Boy Monochrome | dark | TERMINAL_NEON | 17.47:1 |
| `synthwave` | Synthwave Arcade | dark | TERMINAL_NEON | 6.99:1 |
| `cyber_ice` | Cyber Ice | dark | TERMINAL_NEON | 14.10:1 |
| `lcars_picard` | LCARS — Picard | dark | CONSOLE_AMBER | 10.15:1 |
| `stargate_destiny` | Stargate Destiny | dark | CONSOLE_AMBER | 10.05:1 |
| `pipboy_manual` | Pip-Boy Field Manual | **light** | DAYLIGHT | 5.85:1 |
| `liquid_sky` | Liquid Sky Daylight | **light** | DAYLIGHT | 5.04:1 |

Token values: all 230 verbatim from `Palettes.kt` at `a60b1d1c`
(mechanically transcribed into `tools/linkpoint_base_stub.cpp`,
never hand-typed; FNV-1a 64 over the 1173 values is
`0x63492BFF2B08B4F0`). All 10 raw pri values clear WCAG AA text
(4.5:1) against their own bg — weakest is `liquid_sky` at 5.04:1.

Families follow the trunk's full 51-key FAMILIES table in
`LayoutPacks.kt` at `a60b1d1c` (TERMINAL 16 / CONSOLE 12 /
METAL 12 / DAYLIGHT 11). `liquid_sky` and `pipboy_manual` are
the only new light palettes and both land in DAYLIGHT, so the
**daylight ⟺ light** rule holds over all 51. METAL_JEWEL gains
nothing and stays 12.

Group counts after this landing: TERMINAL_NEON **16**,
CONSOLE_AMBER **12**, METAL_JEWEL **12**, DAYLIGHT **11**,
ALL **51** (`LP_PRESET_GROUP_COUNT_*` in
`include/linkpoint_base.h`).

**CORRECTION:** the cycle-234 "remaining palette queue" guess
(`pipboy`, `pipboy_amber`, `vaporwave`, `retro_os`, `cassette`,
`bauhaus`, `midcentury`, `vaulttec`, `lcars_blue`,
`metro_magenta`) was **WRONG** — only `pipboy_amber` matches
the actual landing keys. (`pipboy` is a layout-pack key, not a
palette.) The trunk now ships all 51 keys in its FAMILIES
table; no further palette keys are queued from the trunk side.

**D243 NOT landed:** no D243 marker in either fetched file —
D243 values are still absent from the new `Palettes.kt`.

## 2. The 4 new layout packs (catalogue indices 9..12)

| key | name | chrome | corners (dp) | border | void | upper | spacing | tracking | headline | geometry |
|---|---|---|---|---|---|---|---|---|---|---|
| `pipboy` | Pip-Boy | PIP_BOY | 2 / 3 / 4 | 1.5 | no | yes | 8 | 1.30 | Bold | pinned |
| `stargate` | Stargate Command | STARGATE_COMMAND | 4 / 6 / 10 | 1.25 | no | yes | 10 | 1.40 | Bold | pinned |
| `liquid_glass` | Liquid Glass | LIQUID_GLASS | 16 / 22 / 28 | 1.0 | no | no | 12 | 0.15 | SemiBold | pinned |
| `m3_expressive` | Material 3 Expressive | M3_EXPRESSIVE | 12 / 20 / 28 | 1.0 | no | no | 12 | 0.10 | Bold | pinned |

Fonts: `pipboy` is Monospace/Monospace ("Share Tech Mono");
the other three are SansSerif/SansSerif (`stargate` "Sans Serif",
`liquid_glass` "SF Pro", `m3_expressive` "Roboto"). Headline
weights follow `LayoutPacks.typographyFor` at `a60b1d1c`
(PIP_BOY, STARGATE_COMMAND, M3_EXPRESSIVE → Bold;
LIQUID_GLASS → SemiBold). `NavChrome` gains the four new
values (`LP_NAV_CHROME_PIP_BOY`,
`LP_NAV_CHROME_STARGATE_COMMAND`,
`LP_NAV_CHROME_LIQUID_GLASS`, `LP_NAV_CHROME_M3_EXPRESSIVE`).

**Design status — read this before treating the rows as
design-canonical:** only `pipboy` has a design entry
(`layout-variations.json`: TABS / SHARP / COMFORTABLE,
"Share Tech Mono", "JetBrains Mono", monospace — D208
Pip-Boy layout rework). `stargate`, `liquid_glass` and
`m3_expressive` have **NO design entry yet**, so their
nav-model / corner-profile / density / font-name fields are
**TRUNK-MAPPED** from the pack's own geometry and its closest
sibling pack, marked as such in the header (`D-L-THEME-11`)
and here — the design repo should pin or correct them, and no
value here is presented as design-canonical:

- `stargate`: TABS / ROUNDED / COMPACT, "Sans Serif" — chevron
  telemetry strip reads as a top strip (TABS); 4/6/10 dp
  corners read rounded; 10 dp spacing matches art_deco's
  10 dp COMPACT; no specific family is pinned by either
  source, so the name is the class-generic "Sans Serif".
- `liquid_glass`: TABS / ROUNDED / STANDARD, "SF Pro" —
  modern_glass's sibling (floating capsule dock, 16/22/28 dp
  corners, 12 dp spacing).
- `m3_expressive`: TABS / ROUNDED / STANDARD, "Roboto" —
  material3's sibling (M3 Expressive geometry, 12/20/28 dp
  corners, 12 dp spacing).

Their `geometry_pinned` is 1: the geometry IS pinned (from
the trunk), only the design classification is mapped. The 3
design-only unlanded packs (frutiger_aero, material3,
cyberpunk) stay unpinned, as before.

**Combination counts:** Android counts 12 packs × 51 palettes
= **612** combinations. Linux counts 13 × 51 = **663** — the
trunk's `orbital` / `compact` packs stay out of this contract
(cycle-80 note, no design counterpart), while the 9 design
packs stay in. `LP_THEME_COMBINATION_COUNT` is 663.

## 3. FEATURED_COMBOS (Appearance Studio curated pairings)

`LayoutPacks.kt` at `a60b1d1c` adds six curated layout ×
palette pairings. No C symbol carries them (picker data, like
the picker UI itself); the c337 harness pins that every
referenced key resolves in the catalogue:

| id | label | layout | palette |
|---|---|---|---|
| `pipboy_3000` | Pip-Boy 3000 | `pipboy` | `pipboy_green` |
| `mojave_amber` | Mojave Amber | `pipboy` | `pipboy_amber` |
| `stargate_atlantis` | Stargate Atlantis | `stargate` | `stargate_atlantis` |
| `liquid_glass_light` | Liquid Glass | `liquid_glass` | `liquid_glass` |
| `m3_expressive_dark` | M3 Expressive | `m3_expressive` | `material_design_dark` |
| `lcars_tng` | LCARS TNG | `lcars` | `lcars_tng` |

## 4. Qt 6 consumption (Linux parameters)

Same shape as D220: the picker groups by family (16 / 12 / 12 /
11), the pack list gains four entries (pipboy first among the
new, in trunk order after press), and `theme.json` v1 under
`~/.config/linkpoint/` accepts the new keys (setters accept any
non-empty key; unknown keys fall back at read time to
modern_glass / ink). Qt specifics for the new packs:

- `pipboy`: monospace throughout (QFontDatabase "Share Tech
  Mono" with "JetBrains Mono" fallback), 2/3/4 dp corner radii
  map to QSS border-radius, uppercase headers, 1.5 dp border.
  The CRT scanline option from `a60b1d1c` is a separate
  Android feature, NOT mirrored here — queued with the rest
  of the commit.
- `stargate`: angular framing is a Qt stylesheet concern, not
  a C value; 4/6/10 dp radii, 1.25 dp border, uppercase
  headers, 1.4 tracking.
- `liquid_glass`: 16/22/28 dp radii (the largest in the
  catalogue), 1 dp hairline border, no uppercase headers.
- `m3_expressive`: 12/20/28 dp radii, bold headline weight,
  0.1 tracking.

The 663-combination matrix (19 text + 8 chrome pairs each,
plus the V4 vectors and the PR #7 logo lockup) still passes
at the Android test thresholds (worst text 4.475, worst
chrome 2.981 — identical floors to cycle 234; the new
palettes do not worsen them). The M3-purple leak check still
guards the other 49 palettes (the two deliberate M3 baselines
remain carved out).

## 5. Verification

`tools/c337_theme_harness.cpp` (400 checks, 0 failures):
230 token values + 10 palette identities + 4 pack geometries
+ 6 featured combos resolving + 10 pri bars + group counts +
daylight ⟺ light over 51 + catalogue shape + fallbacks.
`tools/layout_theme_harness.cpp` (33476 checks, 0 failures):
663-combination matrix, 32691 pair checks, 0 failures.
`tools/d220_palette_harness.cpp` (341 checks, 0 failures) and
`tools/preset_groups_harness.cpp` (0 failures) updated to the
new counts. Full suite: see `docs/VERIFICATION.md`
cycle-337 record.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link (no C ABI export yet); live leg (picker
grouping, theme.json round-trip, the four new packs on a
resizable desktop window, pipboy monospace rendering) waits
on the .so + Qt 6. The rest of `a60b1d1c` is queued for
cycles 338+.
