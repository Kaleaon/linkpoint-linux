# C478 — Design-token catalogue contract (PR #235)

Mirror cycle 478 (Linux). Target: Android PR #235
`feat(theme): build-time design token codegen and explicit M3
surface tokens`, merge `5de466d5ae702ff5bda145c8d09c8c7206f090e1`,
head `911dadaeda1e1fd9d143e9eb5b7f8816a0917072`, 20 files
+5739/-543, read exact via PAT `gh.py` (GET pulls/235 + files).

## Android semantics mirrored

- Canonical `linkpoint-design` snapshot (`canonical-tokens.json`,
  schemaVersion 1) is the authority; `generateDesignTokens` /
  `verifyDesignTokensParity` Gradle tasks (wired into `check` +
  CI) generate immutable catalogues and fail on drift, listing
  drifted files. Hex tokens: exactly 6 uppercase hex digits.
- Catalogue: 13 canonical + 8 Android-extension layout packs =
  21; 43 canonical + 19 Android-extension palettes = 62;
  21 × 62 = 1302 combinations. Canonical palettes carry 23 colour
  tokens + 7 explicit tonal surface tokens (dim, container
  lowest/low/container/high/highest, bright).
- New canonical palettes: vaporwave, retro_os, cassette, bauhaus,
  midcentury, vaulttec. Drift reconciled: lcars, metro,
  pipboy_green, paper. Families canonical 13/10/9/11
  (TERMINAL_NEON/CONSOLE_AMBER/DAYLIGHT/METAL_JEWEL), totals
  20/14/15/13.
- Aliases: art_deco→rule_rail, modern_glass→liquid_glass,
  material3→m3_expressive, sweep→lcars, tiles→metro,
  glass→frutiger_aero, rules→rule_rail, pipboy→pipboy_green.
- New NavChrome SWISS_GRID/BRUTALIST/SKEUOMORPH/CYBERPUNK,
  placement LEFT_RAIL/BOTTOM_TERMINAL/BOTTOM_DOCK/LEFT_RAIL.
  RULE_RAIL corners 0; PRESS body font Serif.
- Explicit surface tokens win only when not void (LCARS void
  overrides); otherwise blend fallbacks (bg/surf 0.55, surf,
  surf2 = explicit-high ?: surf2, surf2/ink 0.08 light / 0.10
  dark, bg/ink 0.06 light, white/highest bright).
- Contrast tint/shade interpolates in sRGB (16-step binary
  search, alpha opaque), preserving HSV hue of chromatic accents
  (retro_os `#000080` → hue 240°) under WCAG AA clamping.

Credits: cycle-337/370 theme cycles, cycle-468 ShellChrome
(56×17=952, counts superseded by 62×21), cycle-472 themed HUD
surface/WCAG, cycle-477 badge contrast — not duplicated.

## Linux parameters (translation, never Compose/M3)

- Qt-free contract `include/linkpoint_linux/DesignTokens.h`
  (D-C478-1..6) + C478 C ABI in `include/linkpoint_base.h` +
  stub. Shells consume the catalogue; Linux does not check in a
  generated copy as a second source of truth — any generated
  QSS/QPalette table is regenerated from the design snapshot and
  parity-checked, never hand-edited.
- QPalette roles / generated QSS at runtime; QFont generic
  families (SansSerif/Serif/Monospace); logical px 1:1 from dp,
  scaled by devicePixelRatio; one pack app-wide across
  multi-window desktop, palette switch repaints all windows;
  keyboard pack/palette picker, AT-SPI names; mouse+keyboard.
- Defects not copied: Android-extension skins (win95/mac_aqua/
  psp_xmb…) are counted, not adopted as Linux shells; surface
  token luminance order is not monotonic (metro) — never sort;
  `light` is data, not inferred from bg (retro_os); explicit
  tokens ignored under void is intended; dp/M3/Compose names
  never leak into Qt UI.

## Verification / pending

`tools/design_tokens_harness.cpp`: 129 checks [ok]. Full suite
and push record in `docs/VERIFICATION.md`. PENDING (honest):
Qt6 build (absent on VM), QPalette/QSS picker wiring (no theme
surface in `src/` yet — contract-only), base .so link. Queued:
PR #292 BoM/ARC cache, PR #304 SSA shapes, PR #259 AISv3 batch.
