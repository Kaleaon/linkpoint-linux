# C351 — PeopleScreens RadarScreen 4-pack style branches (Linux parameters)

Mirror cycle 351 (Dec 9, 2026). Android source: `PeopleScreens.kt`
in commit a60b1d1c ("feat(viewer): add new UI layout packs and
movement preferences", v2.0.0.106 "Linkpoint 2.0.4", LIVE; remote
Android main d7557524; parent cea65f1af32c09f2a428309244150adcc2b96224).
Head blob 4f540701fcd24eb4fc0d0ec661bd0d05b0dad377 (1182 lines,
61,276 B) vs parent blob 324d91b7285338b8335e693861b36737de0ddcb1
(987 lines, 49,114 B); diff +208/−13, computed locally from the
two SHA-1-verified blobs. Third bounded piece (R3) of the §1c
remainder (D348-18); R1 done cycle 349, R2 done cycle 350.

Scope: the RadarScreen 4-pack style branches ONLY. Every hunk of
the diff is inside `RadarScreen` (head :462) / its `radarPlot`
lambda (:519). The friends list, nearby list and avatar actions
below head :878 are untouched by the diff and no symbol for them
is declared here (D-C351-10; avatar actions are the cycle-184
radar-parity contract).

## 1. What the diff adds (head-blob line numbers)

| Piece | Source | Linux contract |
|---|---|---|
| Reads | :469–:476 `layout`, `navChrome`, `crtEnabled`, `primaryContainer`, `onSurface` | No new symbol: the shell reads navChrome from the layout (`lp_layout_chrome_placement_for_nav_chrome` already maps pack → chrome); CRT state is `LpAppearanceCrtState` (cycle 350) |
| Scope shape | :539–:541 | `lp_radar_scope_shape` — MEDIUM for LIQUID_GLASS / M3_EXPRESSIVE, SMALL otherwise |
| Scope surface | :543–:548 | `lp_radar_scope_surface` — BACKGROUND (PIP_BOY / BOTTOM_TERMINAL), SURFACE_CONTAINER_LOW α 0.78 (LIQUID_GLASS), SURFACE_CONTAINER (M3_EXPRESSIVE), SURFACE_CONTAINER_LOW α 1 (else) |
| Scope border | :549–:558 | `lp_radar_scope_border` — 1.5 dp PRIMARY α 0.78 (PIP_BOY), 1.5 dp PRIMARY α 0.58 (STARGATE_COMMAND), 1 dp ON_SURFACE α 0.22 (LIQUID_GLASS), 1.25 dp PRIMARY α 0.45 (M3_EXPRESSIVE), 1 dp OUTLINE α 1 (else) |
| Scope test tag | :560 | `#define LP_RADAR_SCOPE_FRAME_TEST_TAG "radar_scope_frame"` |
| Scope backdrop | :577 | `lp_radar_scope_bg_black_alpha` — black α 0.54 (PIP_BOY), 0.42 (else) |
| Scope geometry | :616–:617 | `lp_radar_scope_geometry` — centre (0.5, 0.5), radius 0.46 × min(w, h), identical for every chrome |
| Canvas frame | :618–:625 | `lp_radar_scope_frame` — PRIMARY α 0.72 / 2.0 (PIP_BOY), PRIMARY α 0.52 / 2.0 (STARGATE_COMMAND), ON_SURFACE α 0.24 / 2.0 (LIQUID_GLASS), PRIMARY α 0.42 / 2.5 (M3_EXPRESSIVE), OUTLINE α 1 / 2.0 (else) |
| Crosshairs | :628–:645 | `lp_radar_scope_crosshair` — PRIMARY crt ? 0.42 : 0.30 (PIP_BOY), PRIMARY 0.34 (STARGATE_COMMAND), ON_SURFACE 0.20 (LIQUID_GLASS), OUTLINE 0.35 (else); stroke fixed 1f, not a symbol |
| Reticles | :647–:758 | `lp_radar_scope_reticle_op_count` + `lp_radar_scope_reticle_op` — 49 ops total (see §2) |
| Shout ring | :765–:776 | `lp_radar_scope_shout_ring` — TERTIARY, α 0.52 (PIP_BOY) / 0.42, stroke 2.0 (M3_EXPRESSIVE) / 1.5, dash 8/6 (pre-existing) |
| Say halo | :778–:786 | `lp_radar_scope_say_halo` — RING PRIMARY α 0.16 / 6.0 (LIQUID_GLASS), DISC PRIMARY_CONTAINER α 0.18 (M3_EXPRESSIVE), NONE (else) |
| Say ring | :787–:795 | `lp_radar_scope_say_ring` — PRIMARY, α 0.85 (PIP_BOY) / 0.65, stroke 2.4 (M3_EXPRESSIVE) / 1.75 |
| Cone alpha | :798–:805 | `lp_radar_scope_cone_alpha` — PIP_BOY crt ? 0.34 : 0.26, STARGATE_COMMAND 0.30, LIQUID_GLASS 0.22, M3_EXPRESSIVE 0.32, else 0.26 |
| Sweep rim + ray | :812–:831 | `lp_radar_scope_sweep` — has_rim iff PIP_BOY / STARGATE_COMMAND; rim α 0.82 / 1.75 px, ray α 0.90 / 1.75 px |

## 2. Reticle op tables (source order)

Op counts: PIP_BOY 29, STARGATE_COMMAND 16, LIQUID_GLASS 2,
M3_EXPRESSIVE 2, every other real chrome 0 (`else -> Unit`).

- **PIP_BOY** (29): op 0 — ring, PRIMARY, α crt ? 0.32 : 0.22,
  stroke 1.4 px, radius 1.0 × scopeRadius. Ops 1–16 — 16 radial
  ticks at i × 22.5°, inner = scopeRadius − tickLen, outer =
  scopeRadius; cardinal (i % 4 == 0): 9 px, α 0.72, width 2.0;
  minor: 4.5 px, α 0.38, width 1.2. Ops 17–28 — cross-ticks for
  steps 1, 2, 3, 5, 6, 7 (step 4 skipped), vertical tick then
  horizontal tick per step, at step/8 of w/h, ±4 px half-length,
  PRIMARY α 0.45, width 1.2.
- **STARGATE_COMMAND** (16): op 0 — ring, PRIMARY, α 0.36,
  stroke 1.75 px, radius 1.0 × scopeRadius. Ops 1–7 — 7 chevrons
  from −90° at 360/7 spacing, inner scopeRadius − 8 px, outer
  scopeRadius + 4 px; chevron 0 PRIMARY α 1.0 width 3.2, others
  SECONDARY α 0.85 width 2.2. Ops 8–15 — 4 corner brackets
  (top-left, top-right, bottom-left, bottom-right) × 2 legs,
  b = 14 px, PRIMARY α 0.85, width 2.5.
- **LIQUID_GLASS** (2): op 0 — halo ring, PRIMARY, α 0.14,
  stroke 5.0 px; op 1 — ring, ON_SURFACE, α 0.24, stroke 1.2 px.
- **M3_EXPRESSIVE** (2): op 0 — filled disc, PRIMARY_CONTAINER,
  α 0.14; op 1 — ring, PRIMARY, α 0.34, stroke 2.0 px.

Encoding (D-C351-3): radial lines carry px offsets from
scopeRadius (inner −tickLen / −8, outer 0 / +4); axis ticks
carry the step/8 fraction of w/h plus an absolute ±4 px
half-length; rings / discs carry a radius fraction of
scopeRadius (always 1.0 here — the field exists so the shape
stays general).

## 3. Qt 6 consumption (Linux parameters)

- The radar scope is a resizable desktop widget, not a phone
  Surface: the Qt shell reads `lp_radar_scope_shape` /
  `surface` / `border` for the scope frame, `lp_radar_scope_
  geometry` for the centre/radius fractions of the widget
  size, and `lp_radar_scope_frame` / `crosshair` /
  `reticle_op` / `shout_ring` / `say_halo` / `say_ring` /
  `cone_alpha` / `sweep` for the Canvas-equivalent draw
  calls (QPainter or the Filament 2D overlay, follow-up).
- Colours are roles (D-C351-1): the shell resolves each
  `LpRadarScopeColorRole` through the cycle-337 `lp_theme_*`
  helpers for the active pack × palette. No ARGB crosses
  the ABI; no palette value is needed — R3 does not need
  the 10 missing palettes (D-C350-8 stays queued).
- dp converts by device-pixel-ratio (D-C351-2); Canvas px
  values (stroke widths, tick lengths, bracket b = 14 px,
  ±4 px half-length, dash 8/6) are pinned as floats and
  scaled by the shell at draw time.
- Keyboard-first: the scope frame carries the test tag
  `radar_scope_frame` for UI automation; radar avatar
  actions keep the cycle-184 radar-parity contract
  (Teleport / Offer / Request / Follow).
- XDG config: nothing new — the pack choice lives in the
  cycle-337/349 layout config; the CRT toggle state lives
  in `LpAppearanceCrtState` (cycle 350).

## 4. CRT seam (D-C351-4)

The CRT-gated helpers (`lp_radar_scope_crosshair`,
`lp_radar_scope_reticle_op` for the PIP_BOY ring,
`lp_radar_scope_cone_alpha`) take an explicit `crt_enabled`
(−1 / 0 / 1). UNSET (−1) maps to the OFF branch, exactly as
`lp_appearance_crt_is_enabled` returns 0 for UNSET. The host
default-true (Android's `LocalCrtEffectsEnabled` default) is
NOT pinned here; R5 wires it through
`lp_appearance_crt_set` / `lp_appearance_crt_is_enabled` and
passes the result into these helpers. A `crt_enabled` outside
{−1, 0, 1} is `LP_INVALID_ARGUMENT` (LpStatus helpers) or
`LP_THEME_VALUE_UNPINNED` (float helpers).

## 5. Decisions (D-C351-1 – D-C351-10)

See the header section for the full text. In short: colours
are roles (D-C351-1); dp converts by device-pixel-ratio
(D-C351-2); reticle geometry is affine in scopeRadius
(D-C351-3); the CRT seam stays UNSET in the stub, host
default-true wired in R5 (D-C351-4); R3 adds NO style-change
call site — RadarScreen only reads navChrome, so the NEUTRAL
reset needs no call on this path (D-C351-5); forward/back
untouched — the diff contains no dispatch/movement/forward/
joystick/move reference (D-C351-6); V-910.1 held (D-C351-7);
fixed buffers are the ABI bound (D-C351-8); pre-existing
`else` arms are parent-blob anchors (D-C351-9); the People
screen itself is not in this diff (D-C351-10).

## 6. Traps (do not copy)

- The `else` arms are the parent values, not defaults to
  invent: small shape, surfaceContainerLow, 1 dp outline
  border, black 0.42, outline frame 2f, outline α 0.35
  crosshair, tertiary α 0.42 shout ring, primary α 0.65 say
  ring, cone 0.26, no reticle / halo / sweep.
- Chevron 0 is the ONLY primary chevron (width 3.2, α 1.0);
  chevrons 1–6 are secondary α 0.85 width 2.2. Do not
  paint all seven primary.
- The cross-tick loop skips step 4 — 6 steps, 12 ticks,
  not 7 steps / 14 ticks.
- The LIQUID_GLASS halo ring (α 0.14, stroke 5) is a
  separate draw call from the ring (α 0.24, stroke 1.2);
  the M3 disc is filled (no stroke), the M3 ring stroked.
- The cone geometry (50° sweep, 25° half-angle, coneRadius
  = sayRadius × 1.45 coerced to ≥ 24) is pre-existing and
  is NOT re-pinned here; only the cone alpha and the
  PIP_BOY/STARGATE rim + ray are new.
- The shout-ring dash 8/6 is pre-existing, unchanged.

## 7. Deliberately NOT landed

DesignPackShells / MoreScreens / Root dispatch / login
headers-containers (R4–R5 queued); palette values / family()
sets (D-C350-8, queued); any Qt widget / colour / dispatch /
movement / joystick symbol; any Filament / renderer symbol;
any friends-list / nearby-list / avatar-action symbol.

## 8. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM); the Qt radar widget consuming
  these helpers is follow-up work.
- Base .so link (no C ABI export yet — this section is pure
  style tables plus the CRT seam, so nothing here waits on
  the export except the eventual Qt radar widget and the
  host CRT session verb, R5).
- Live legs (scope rendering against the real scheme + a
  live session, CRT toggle round-trip, reticle rendering
  per pack) wait on Qt 6 + the future radar UI.
- The §1c remainder after R3: MoreScreens.kt (R4),
  DesignPackShells.kt + Root 4-shell dispatch + CRT riders
  (R5) — queued for later cycles. The palette-parity piece
  (10 new palettes + family() sets) is queued alongside.
