# C352 — MoreScreens More-hub rework 4-pack style branches (Linux parameters)

Mirror cycle 352 (Dec 9, 2026). Android source: `MoreScreens.kt`
in commit a60b1d1c ("feat(viewer): add new UI layout packs and
movement preferences", v2.0.0.106 "Linkpoint 2.0.4", LIVE; remote
Android main d7557524; parent cea65f1af32c09f2a428309244150adcc2b96224).
Head blob 4af3a13174960ac511ec1173c9be0203259113f9 (1294 lines,
63,386 B) vs parent blob 74613d7bafe38a77a1e54ac8d8372d81c9adc744
(897 lines, 43,455 B); diff +431/−34, computed locally from the
two SHA-1-verified blobs. Fourth bounded piece (R4) of the §1c
remainder (D348-18); R1 done cycle 349, R2 done cycle 350, R3
done cycle 351.

Scope: the More-hub rework ONLY. Every hunk of the diff is in
the imports, the `MoreSection` / `MoreScreen` enums, the More hub
list (head :228–:528) or the settings appearance panel's CRT args
(head :808–:817). The 17 destination screens themselves are
untouched by the diff and no symbol for their content is declared
here (D-C352-10). R4 consumes R1 (SettingsThemeStyle: listSpacing,
formatTitle, uppercaseHeaders, borderWidth), R2 (the
AppearanceSettingsPanel CRT args) and the cycle-343 presence
contract (presenceConfig status + labels).

## 1. What the diff adds (head-blob line numbers)

| Piece | Source | Linux contract |
|---|---|---|
| Imports | :6–:47 `BorderStroke`, shapes, icons, `NavChrome`, `ThemedSectionTitle` | No new symbol: the imports the new hub needs |
| MoreSection | :90–:94 | `LpMoreSection` — AVATAR_CREATION "Avatar & Creation", WORLD_SOCIAL "World & Social", VIEWER_SYSTEM "Viewer & System" |
| MoreScreen | :96–:186 | `LpMoreScreen` (17, source order) + `lp_more_screen_label / _short_title / _subtitle / _icon / _section / _is_quick_tile / _in_more_list / _test_tag`; quick tiles INVENTORY, OUTFITS, GROUPS, GRID_SEARCH |
| Hub reads | :231–:241 `cs`, `layout`, `navChrome`, `presence`, `quickTiles`, `hubSpacing` | No new symbol: navChrome comes from the layout (cycle 348), presence from cycle 343, `hubSpacing` is the R1 `lp_settings_list_spacing` coerced by `lp_more_hub_spacing` |
| Hub style tables | :242–:291 six `when (navChrome)` tables | `lp_more_hub_shape / _surface / _border` — see §2 |
| Profile card | :297–:386 presence dot, resident title, avatar box, chevron | `lp_more_hub_avatar`, `lp_more_presence_dot_role`, `lp_more_profile_title / _subtitle`, `lp_more_presence_display_label` |
| Quick tiles | :388–:456 2-column grid | `lp_more_hub_tile`; grid tag `LP_MORE_QUICK_TILES_TAG`, profile tag `LP_MORE_PROFILE_TAG` |
| Sections | :458–:528 one Surface per section | `lp_more_section_title / _screen_count / _screen_at`, `lp_more_hub_section_row` |
| Settings panel CRT | :808–:817 `crtEnabled`, `crtEffectsEnabled`, `onToggleCrtEffects` | No new symbol: the R2 `LpAppearanceCrtState` via `lp_appearance_crt_set / _is_enabled` (D-C352-4) |

## 2. Hub style tables (source order)

All six tables are `when (navChrome)` over PIP_BOY /
STARGATE_COMMAND / LIQUID_GLASS / M3_EXPRESSIVE, with the
`else` arm as the parent-blob anchor (D-C352-9).

**Corner radii** (`lp_more_hub_shape`): profile 3 / 4 / 26 / 24 dp,
tile 2 / 4 / 20 / 18 dp, section 3 / 4 / 22 / 20 dp; else the
Material theme shape (`shapes.large` profile, `shapes.medium`
tile and section — pinned as `is_theme_shape = 1`,
`radius_dp = LP_THEME_VALUE_UNPINNED`).

**Surfaces** (`lp_more_hub_surface`): profile BACKGROUND /
SURFACE_CONTAINER / SURFACE_CONTAINER_HIGH α 0.78 /
SURFACE_CONTAINER_HIGH; tile BACKGROUND / SURFACE_CONTAINER_LOW /
SURFACE_CONTAINER α 0.74 / SURFACE_CONTAINER; section BACKGROUND /
SURFACE_CONTAINER_LOW / SURFACE_CONTAINER_LOW α 0.72 /
SURFACE_CONTAINER_LOW; else SURFACE_CONTAINER_HIGH /
SURFACE_CONTAINER / SURFACE_CONTAINER_LOW, all α 1.0.

**Card border** (`lp_more_hub_border`): 1.25 dp PRIMARY α 0.70
(PIP_BOY), 1.25 dp PRIMARY α 0.48 (STARGATE_COMMAND), 1 dp
ON_SURFACE α 0.20 (LIQUID_GLASS), 1 dp OUTLINE_VARIANT α 0.7
(M3_EXPRESSIVE); else present iff `layout.borderWidth > 0`
(width = borderWidth, OUTLINE_VARIANT, α 1.0), absent otherwise.

**Profile card** (`lp_more_hub_avatar` + title/label helpers):
avatar box 44 dp, icon 28 dp; box corner 4 dp for PIP_BOY /
STARGATE_COMMAND, CircleShape otherwise; bg PRIMARY_CONTAINER;
icon tint PRIMARY for PIP_BOY else ON_PRIMARY_CONTAINER; title
colour PRIMARY for PIP_BOY else ON_SURFACE; chevron PRIMARY for
PIP_BOY / STARGATE_COMMAND else ON_SURFACE_VARIANT. Resident
title: PIP_BOY renders `"[ <label uppercased> ]"`, every other
chrome the label verbatim. Presence dot: ONLINE → PRIMARY, AWAY →
TERTIARY, BUSY → ERROR. Presence label: the cycle-343 status label,
uppercased iff `layout.uppercaseHeaders`. Subtitle (verbatim):
"My profile · Bio, picks, classifieds & notes".

**Quick tiles** (`lp_more_hub_tile`): minHeight 68 dp; icon box
36 dp, icon 20 dp; box corner 12 dp for LIQUID_GLASS /
M3_EXPRESSIVE, `shapes.small` otherwise; bg PRIMARY α 0.16 for
PIP_BOY else PRIMARY_CONTAINER α 0.72; icon tint PRIMARY for
PIP_BOY else ON_PRIMARY_CONTAINER. Titles go through R1
`formatTitle(shortTitle)`; subtitles are verbatim.

**Section rows** (`lp_more_hub_section_row`, chrome-independent):
minHeight 56 dp, icon 22 dp, chevron 20 dp (ON_SURFACE_VARIANT
α 0.7), divider OUTLINE_VARIANT α 0.55 starting at 48 dp. Hub
padding 12 dp; hub spacing = `max(listSpacing, 10 dp)`; tile-grid
spacing 8 dp; section-item spacing 6 dp.

## 3. Qt 6 consumption (Linux parameters)

- The hub is a resizable desktop window: the LazyColumn becomes a
  `QScrollArea` + `QVBoxLayout`; the 2-column quick-tile grid is a
  `QGridLayout` (2 columns); section Surfaces are `QFrame`s with
  the corner radius from `lp_more_hub_shape` (theme shape → the Qt
  style's large / medium radius, never a guessed number).
- Keyboard-first: Tab walks profile card → quick tiles → section
  rows; Enter opens the focused entry; Esc backs out of an open
  destination screen (the `BackHandler` equivalent). No mouse-only
  affordance: every clickable row is a focusable `QPushButton`-style
  row.
- dp converts by device-pixel-ratio (D-C352-2); all sizes in §2
  are floats the shell scales at draw time.
- Colours resolve through the cycle-337 `lp_theme_*` helpers from
  the `LpMoreColorRole` — never an ARGB literal (D-C352-1). The
  PIP_BOY bracket-uppercase title is ASCII-only uppercase
  (D-C343-2 class); the shell must not apply locale-aware
  uppercasing to it.
- Presence dot + label ride the cycle-343 presence contract; the
  resident title rides the cycle-341 saved-account label
  (`activeAccountLabel()`), which the shell already holds —
  no password is ever stored or re-read on this path
  (docs/LINUX-PARAMETERS.md).
- The settings appearance panel's CRT args are the R2 toggle
  state: the Qt settings page shows the CRT switch row exactly
  when `lp_appearance_crt_switch_visible` says so (PIP_BOY pack
  + a toggle handler), and the toggle writes through
  `lp_appearance_crt_set`. The stub still starts UNSET (−1);
  the host default-true is wired in R5 (D-C352-4).
- XDG config: nothing new is persisted by this piece. The hub
  reads layout / palette / CRT state the shell already persists
  under `~/.config/linkpoint/`; no new file is introduced.

## 4. CRT seam (D-C352-4)

R4 wires the existing R2 toggle into the settings appearance
panel call site — it does not change the seam, add a CRT-gated
branch to any hub table (none of the six `when` tables reads
`crtEnabled`), or pin a host default. The stub keeps CRT UNSET
(−1); `lp_appearance_crt_is_enabled` returns 0 for UNSET, exactly
as in R2/R3. The host default-true (Android's
`LocalCrtEffectsEnabled` default) is wired in R5 via
`lp_appearance_crt_set` / `is_enabled`. The harness re-pins the
R2 CRT behaviour (set round-trip, invalid values, switch
visibility) as non-regression.

## 5. Decisions (D-C352-1 – D-C352-11)

- D-C352-1 Colours are roles, never ARGB. R4 does NOT need the 10
  missing palettes (D-C350-8): all ten keys
  (`pipboy_green`, `pipboy_amber`, `pipboy_blue`, `pipboy_white`,
  `synthwave`, `cyber_ice`, `lcars_picard`, `stargate_destiny`,
  `pipboy_manual`, `liquid_sky`) grep zero hits in the diff, and
  no ARGB hex appears in the added lines.
- D-C352-2 dp converts by device-pixel-ratio; all dp values are
  pinned as floats.
- D-C352-3 Hub geometry is affine in the R1 list spacing: hub
  spacing = max(listSpacing, 10 dp); grid / column spacings and
  hub padding are constants.
- D-C352-4 CRT seam stays UNSET (−1) in the stub; R4 wires the
  R2 toggle into the settings panel only; host default-true is R5.
- D-C352-5 R4 adds NO style-change call site: setLayout /
  setPalette are pre-existing context; the only new host verb is
  the CRT toggle, which does not re-layout chrome — no NEUTRAL
  reset on this path. The rule stands: any style-change call site
  MUST reset the joystick to NEUTRAL via
  `lp_world_chrome_joystick_reset_for_style_change` first.
- D-C352-6 FORWARD/BACK untouched — asserted by grep: the diff
  contains no dispatch / movement / forward / joystick /
  setMovement reference; the single "Movement pad" hit is the
  CONTROLS subtitle string, a label, not a reference. fwd and
  turn stay SEPARATE parameters in `lp_movement_dispatch`.
- D-C352-7 V-910.1 stands, not touched — LCARS chat-bar input
  20/10/20/10 and feed 16/8/8/8 re-pinned as non-regression.
- D-C352-8 Fixed buffers are the ABI bound: every string helper
  returns LP_INVALID_ARGUMENT for a NULL / too-small buffer.
- D-C352-9 Pre-existing branches are anchors: the six `else`
  arms, the DEVELOPER_SETTINGS section-null mapping, and the
  setLayout / setPalette wires come from the parent blob.
- D-C352-10 The 17 destination screens are NOT in this diff:
  only the hub list, the enum metadata and the settings-panel
  CRT args changed.
- D-C352-11 Presence dot + label reuse the cycle-343 contract
  (dot role by status; label uppercased iff
  `layout.uppercaseHeaders`).

## 6. Traps (do not copy)

- The `else` arm of the shape tables is a Material theme shape,
  not a number — do not invent a dp value for it (it is pinned
  as `is_theme_shape`, radius UNPINNED).
- The `else` arm of the border table is layout-dependent
  (`borderWidth > 0`): the border helper takes borderWidth as
  an input for exactly that reason; do not pin a constant width
  for the other eight chromes.
- The quick-tile title goes through R1 `formatTitle(shortTitle)`
  — the short title is NOT the display title on its own (the
  PIP_BOY bracket/uppercase treatment rides formatTitle).
- The profile title brackets and uppercases ONLY for PIP_BOY;
  the presence label uppercases ONLY when `uppercaseHeaders`
  is set — the two uppercasings are independent flags.
- The CONTROLS subtitle mentions the movement pad, but the hub
  never dispatches movement — do not wire a dispatch symbol
  into the hub on the strength of a label string.
- `shortTitle` defaults to `label` in the enum, so the 13
  non-tile entries carry the label as their short title —
  the harness pins that, it is not a copy error.
- The DEVELOPER_SETTINGS entry has no subtitle ("") and no
  section (null) — it is reachable only by direct navigation,
  never from the hub list.

## 7. Deliberately NOT landed

DesignPackShells / Root 4-shell dispatch / CRT riders (R5
queued); palette values / family() sets (D-C350-8); any Qt
widget / colour / dispatch / movement / joystick symbol; any
Filament / renderer symbol; any destination-screen content
symbol (D-C352-10); any new CRT state symbol (D-C352-4).

## 8. Pending (honest, not faked)

Qt 6 build (no Qt 6 on VM); base .so link (no C ABI export yet —
this section is pure hub metadata + style tables plus the CRT
panel wiring, so nothing here waits on the export except the
eventual Qt More-hub widget consuming it and the host CRT session
verb, R5); live More-hub legs (hub rendering against the real
scheme + a live session, CRT toggle round-trip from the settings
panel, quick-tile / section navigation) wait on Qt 6 + the future
More UI. The §1c remainder after R4: DesignPackShells.kt + Root
4-shell dispatch + CRT riders (R5) — queued for the next cycle.
The palette-parity piece (10 new palettes + family() sets) is
queued alongside.
