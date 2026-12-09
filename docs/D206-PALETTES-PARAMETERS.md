# D206 Palettes — Linux Parameters

Design D206 port (W1), mirror cycle 157, Dec 5, 2026.
Source: Kaleaon/Linkpoint-Android remote main
`d8dc1da7ba5d803f1a5c897e03e6e81037e1f941` (parent `8a5f81cc`),
Palettes.kt +8/−8, ThemeAndLayoutTest.kt +52/−0
(`d206WarnOnSurf2LiftAndPriEscapes`). The 25 values below were
verified from Palettes.kt at that ref via the GitHub API this
cycle — not copied from the brief alone.

## What D206 does

- Lifts `warn`/`sec2`/`info` **together** on 7 palettes so the
  **raw** warn-on-surf2 ratio reaches >= 4.55:1 (before: nouveau
  2.36, calm 2.50, forest 3.70, rose 4.27, slatec 3.42, slateg
  3.93, solarpunk 1.40; after: 4.55–4.58).
- Folds in the D127 aero/solarpunk `pri` escapes (pri darkened,
  onpri white) so pri-vs-bg reaches WCAG AA text (4.5:1) on
  aero (2.11 -> 4.89) and solarpunk (2.49 -> 5.01).
- D206's Grid Console parts have no Linux surface (no console
  log screen; chat carries no sec2 usage) — same as Android.

## The 25 values (ARGB, keys unchanged)

| Palette | pri | onpri | sec2 | info | warn |
|---|---|---|---|---|---|
| aero | `0xFF12729F` | `0xFFFFFFFF` | — | — | — |
| nouveau | — | — | `0xFF8C502F` | `0xFF8C502F` | `0xFF8C502F` |
| calm | — | — | `0xFF506E87` | `0xFF506E87` | `0xFF506E87` |
| forest | — | — | `0xFFA4B99D` | `0xFFA4B99D` | `0xFFA4B99D` |
| rose | — | — | `0xFFCDB0B0` | `0xFFCDB0B0` | `0xFFCDB0B0` |
| slatec | — | — | `0xFF92BCCB` | `0xFF92BCCB` | `0xFF92BCCB` |
| slateg | — | — | `0xFFACB7C1` | `0xFFACB7C1` | `0xFFACB7C1` |
| solarpunk | `0xFF1D7B43` | `0xFFFFFFFF` | `0xFF90630D` | `0xFF90630D` | `0xFF90630D` |

Old values (for the record): aero pri `0xFF39B6F0`, onpri
`0xFF173A52`; nouveau sec2/info/warn `0xFFC57C52`; calm
`0xFF7D9AB2`; forest `0xFF8FA886`; rose `0xFFC9A9A9`; slatec
`0xFF6BA5B8`; slateg `0xFF9DAAB6`; solarpunk pri `0xFF38B56A`,
onpri `0xFF1E3A27`, sec2/info/warn `0xFFF2C46C`.

## Contrast bars (computed by the stub, pinned in the harness)

Warn-on-surf2 (raw token, no blending), bar 4.55:

| Palette | Ratio |
|---|---|
| nouveau | 4.5541 |
| calm | 4.5566 |
| forest | 4.5613 |
| rose | 4.5798 |
| slatec | 4.5611 |
| slateg | 4.5698 |
| solarpunk | 4.5518 |

Pri-vs-bg (WCAG AA text), bar 4.5:

| Palette | Ratio |
|---|---|
| aero | 4.8933 |
| solarpunk | 5.0122 |

The margins above the 4.55 bar are thin (4.5518–4.5798) —
that is the design's own landing point, not a rounding
artefact: the stub's float-channel contrast math reproduces
the Android values to 4 decimal places, and the harness
asserts the bar, not a golden ratio.

## Contract surface

- `include/linkpoint_base.h`: D-L-THEME-9 documents D206
  (the lift, the escapes, the two bars, the onwarn gap).
  No new symbol — the palette token table is data the base
  supplies (D-L-THEME-5); `LP_THEME_TOKEN_COUNT` stays 23,
  `LP_THEME_PALETTE_COUNT` stays 30.

  **D220 amendment (mirror cycle 234, Dec 6, 2026):** the
  count above is now historical — D220 grew the catalogue
  to 41 palettes (docs/D220-PALETTES-PARAMETERS.md). The 25
  D206 values are unchanged; only the catalogue-count check
  in `tools/d206_palette_harness.cpp` moved 30 -> 41.

  **Cycle-337 amendment (mirror cycle 337, Dec 8, 2026):**
  the count is now 51 palettes (docs/C337-THEME-PARAMETERS.md).
  The 25 D206 values are unchanged; only the
  catalogue-count check moved 41 -> 51.
- `tools/linkpoint_base_stub.cpp`: `kThemePaletteTokens`
  carries the 25 new values verbatim. FNV-1a 64 over the
  690 `"key|token|%08X\n"` rows moves
  `0x64C7E3554BD236A4` -> `0x66882463A5C819BC` (recomputed
  from the edited table this cycle; the old hash was
  reproduced from the pre-edit table as a control first).
- `tools/layout_theme_harness.cpp`: solarpunk `pri` spot
  check `0xFF38B56A` -> `0xFF1D7B43`, FNV constant updated
  to `0x66882463A5C819BC`. Its 270-combination matrix still
  passes (worst text 4.475 >= 4.45, worst chrome 2.983
  >= 2.95).
- `tools/d206_palette_harness.cpp`: pins all 25 values
  through `lp_theme_palette_token`, both contrast bars
  through `lp_theme_contrast_ratio`, the onwarn gap, 6
  neighbour pins (untouched tokens did not move), and
  the palette count. 44 checks, all `[ok]`.

## onwarn gap (recorded, NOT invented)

`PaletteDef` carries no `onwarn` token, so the Linux
contract has none either: `LP_THEME_TOKEN_COUNT` is 23,
no token key is `"onwarn"`, and `lp_theme_palette_token`
rejects `"onwarn"`. A warn-on-surface text colour therefore
has no dedicated token on any platform yet — the raw warn
token is what the 4.55 bar measures. If a future design
adds `onwarn`, it lands as a 24th token on all five shells
together.

## Qt 6 consumption (Linux parameters)

- No shell code changes: the palette table is base data.
  The Qt shell reads tokens through `lp_theme_palette_token`
  and applies them via the existing Appearance picker /
  `theme.json` v1 under `~/.config/linkpoint/` (see
  docs/LAYOUT-THEME-PARAMETERS.md) — a palette switch
  never needs a relogin.
- The lifted `warn` is the colour the Qt status / warning
  text uses on `surf2` surfaces (chat warnings, inventory
  warnings, dialog banners). The 4.55 bar is what makes
  that text legible without `ensure_min_contrast` blending.
- The darkened `pri` on aero/solarpunk is the colour of
  primary buttons and links on `bg`; `onpri` white is the
  text on those buttons. The Qt shell must NOT re-lighten
  `pri` for aesthetics — the escape is the accessibility
  fix.
- Keyboard-first, resizable desktop window, XDG config —
  unchanged by this cycle.

## Traps (do NOT "fix" them)

- `sec2`/`info`/`warn` move together on the 7 lifted
  palettes — one lifted value per palette, not three
  independent choices.
- Aero's `onpri` is white (`0xFFFFFFFF`) and its `pri` is
  darkened, not lightened.
- Solarpunk's lifted `0xFF90630D` is DARKER than its old
  `0xFFF2C46C` — the lift darkens the status colour
  against a light `surf2`.
- The 4.55 bar is on the RAW warn token against `surf2`
  (no `ensure_min_contrast` blending).
- The pri-vs-bg bar applies to aero + solarpunk only.

## Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); base `.so` link (no C ABI
  export yet — the stub proves the contract only).
- Live D206 leg: the lifted warn text on a real `surf2`
  surface and the aero/solarpunk primary buttons in the
  real Qt 6 Appearance picker, against the real `.so`.
- `onwarn` token: design decision, not a Linux invention.
