# C348 — 4-New-Packs NavChrome Parameters (Linux)

Mirror cycle 348 (Dec 9, 2026). Android source: remote commit
`a60b1d1c` ("feat(viewer): add new UI layout packs and movement
preferences", parent `cea65f1a`; remote Android main `d7557524`,
v2.0.0.106 "Linkpoint 2.0.4", LIVE). This is the LAST bounded
piece of the rest of `a60b1d1c`: the ThemedToolChrome /
WorldChatBar-geometry / AdaptiveSplitCockpit NavChrome branches.
NOT the WorldScreen rework (cycles 346–347 covered W1–W9).

## 1. Source of truth

The Android parity spec (`mirror-navchrome-parity-spec.md`) does
NOT exist. This doc is pinned from the `cea65f1a...a60b1d1c`
diff computed LOCALLY from six SHA-1-verified blobs fetched
fresh this cycle via the GitHub API (git blob sha recomputed
locally, all MATCH):

| File | Head blob (d7557524) | Parent blob (cea65f1a) |
|---|---|---|
| `ui/components/ThemedToolChrome.kt` | `f86fefbb` (43,596 B, 890 lines) | `73948cd1` (37,241 B) |
| `ui/WorldChatBar.kt` | `dabd1dbf` (31,681 B, 741 lines) | `8550bd0d` (30,748 B) |
| `ui/AdaptiveSplitCockpit.kt` | `d4f62ae9` (5,225 B) | `9235ad27` (5,096 B) |

Diffs saved in the Linux goal's
`hidden_files/scratch-c348-linux/` (`diff-ThemedToolChrome.txt`,
249 lines; `diff-WorldChatBar.txt`, 67 lines;
`diff-AdaptiveSplitCockpit.txt`, 14 lines). The NavChrome enum
order (12 values) was read from the decoded LayoutPacks.kt head
blob `3d6acd37` (14,455 B) and corroborated by every `when` in
the three verified blobs.

## 2. What Android landed (the delta only)

### 2.1 ThemedToolChrome.kt (+127 −17)

`panelHeaderColors`: PIP_BOY joins BOTTOM_TERMINAL (blend
background + accent 0.14, fg accent); STARGATE_COMMAND is new
(blend surfaceContainerLow + accent 0.14, fg accent);
LIQUID_GLASS joins ORBITAL_HUD (blend surfaceContainerHigh +
accent 0.10, fg onSurface); M3_EXPRESSIVE is new
(surfaceContainerHigh, NO blend, fg onSurface).

`ThemedToolPanel` shape: PIP_BOY joins BOTTOM_TERMINAL (2 dp);
STARGATE joins LEFT_RAIL (6 dp); ORBITAL / LIQUID / M3 join
BOTTOM_DOCK at `pack.cornerLarge`.

Container: PIP_BOY joins BOTTOM_TERMINAL (background 0.95);
STARGATE surfaceContainerLow 0.95; LIQUID surfaceContainerHigh
0.85; M3 surfaceContainerHigh 0.96.

Border: PIP_BOY 1.5 dp accent 0.85; STARGATE 1.25 dp accent
0.65; LIQUID 1 dp onSurface 0.24; M3 1 dp outlineVariant 0.5.

`elevatedChrome` is now a named val: BOTTOM_DOCK / ORBITAL_HUD /
LIQUID_GLASS / M3_EXPRESSIVE → tonal 6 dp, shadow 8 dp; else 0.

Panel bodies: BOTTOM_TERMINAL / PIP_BOY gains a 2 dp accent
strip at the top iff PIP_BOY; STARGATE_COMMAND gains its own
chevron header band (band padding 12/6/8/6 dp, 8 dp item
spacing, chevron 14×6 dp corner 2 dp, title labelLarge
letter-spacing 1.4 sp Bold uppercase, subtitle labelSmall
uppercase, divider 1.25 dp accent @ 0.55, band background
accent @ 0.14, content padding 12 dp spacing 8 dp, close 48 dp
min / 18 dp icon); BOTTOM_DOCK's sculpted card widens to
LIQUID_GLASS / M3_EXPRESSIVE, with a 4×22 dp accent bar
(corner 999 dp) + 10 dp spacer and a Bold title iff
M3_EXPRESSIVE.

`hudChipColors`: PIP_BOY joins BOTTOM_TERMINAL (fg accent on
background); STARGATE is new (fg onSurface on
surfaceContainerLow).

`ThemedHudChip` shape: LIQUID / M3 join the 999 dp pill group;
PIP_BOY joins BOTTOM_TERMINAL (2 dp); STARGATE joins LEFT_RAIL /
BOTTOM_EDITORIAL (4 dp).

Chip bg (inactive): PIP_BOY joins BOTTOM_TERMINAL (background
0.88); STARGATE surfaceContainerLow 0.88; LIQUID
surfaceContainerHigh 0.78.

Chip border: PIP_BOY 1.5 dp (active accent, inactive accent
0.55); STARGATE 1.25 dp (active accent, inactive
outlineVariant); LIQUID 1 dp (active accent, inactive
onSurface 0.22); M3 1 dp (active accent, inactive
outlineVariant).

### 2.2 WorldChatBar.kt (+19 −8)

Bar shape: PIP_BOY joins BOTTOM_TERMINAL / BOTTOM_EDITORIAL
(2 dp); STARGATE 4 dp; LIQUID joins ORBITAL_HUD (999 dp pill);
M3 joins BOTTOM_DOCK (`pack.cornerLarge`).

Feed shape: PIP_BOY joins BOTTOM_TERMINAL / BOTTOM_EDITORIAL
(2 dp); STARGATE 4 dp; LIQUID 24 dp; M3 20 dp.

Container: PIP_BOY joins BOTTOM_TERMINAL (background, alpha
0.90 → 0.92); STARGATE surfaceContainerLow 0.92; LIQUID
surfaceContainerHigh 0.80; ORBITAL / M3 surfaceContainerHigh
0.90.

Border: BOTTOM_TERMINAL / PIP_BOY 1.25 dp (was 1 dp; unfocused
primary alpha 0.55 → 0.65); STARGATE 1.25 dp (unfocused
primary 0.55); LIQUID 1 dp (unfocused onSurface 0.24); ORBITAL /
M3 1 dp (unfocused primary 0.45).

The `onMessageSent` param + `focusManager.clearFocus()` +
`onMessageSent()` on send is W9 — cycle 347, NOT this cycle
(D-C348-4).

### 2.3 AdaptiveSplitCockpit.kt (+3 −2)

`headerBg`: PIP_BOY joins BOTTOM_TERMINAL (background); LIQUID /
M3 join ORBITAL_HUD (surfaceContainerHigh); STARGATE
surfaceContainerLow.

## 3. The complete resolver tables

The header section declares 19 pure helpers (stub computes FOR
REAL; there are NO counted session verbs — NavChrome is pure
geometry, no base session call exists). Every table is complete
for all 12 chromes. Pack-relative corners take the pack's own
`cornerMedium` / `cornerLarge` dp (e.g. Polished 16/22,
Terminal 2/4, Metro 0/0).

### 3.1 ThemedToolPanel

| Chrome | Shape | Container | Border | Elevated |
|---|---|---|---|---|
| BOTTOM_DOCK | cornerLarge | high 0.92 | 1.0 outlineVariant 0.55 | 1 |
| BOTTOM_TERMINAL | 2 | background 0.95 | 1.0 accent 0.70 | 0 |
| LCARS_SPLIT_FRAME | 24/10/24/10 | black 0.94 | — (null) | 0 |
| TOP_PIVOT | Rectangle | surface 0.97 | — (null) | 0 |
| LEFT_RAIL | 6 | container 0.96 (else) | 1.0 outlineVariant 1.0 | 0 |
| BOTTOM_EDITORIAL | 2 | container 0.96 (else) | 1.0 outlineVariant 1.0 | 0 |
| ORBITAL_HUD | cornerLarge | high 0.89 | 1.0 accent 0.48 | 1 |
| COMPACT_DOCK | cornerMedium | container 0.94 | 0.75 outlineVariant 0.65 | 0 |
| PIP_BOY | 2 | background 0.95 | 1.5 accent 0.85 | 0 |
| STARGATE_COMMAND | 6 | low 0.95 | 1.25 accent 0.65 | 0 |
| LIQUID_GLASS | cornerLarge | high 0.85 | 1.0 onSurface 0.24 | 1 |
| M3_EXPRESSIVE | cornerLarge | high 0.96 | 1.0 outlineVariant 0.50 | 1 |

Elevated = tonal 6 dp, shadow 8 dp.

Header colours (`panelHeaderColors`):

| Chrome | Bg | Blend | Fg |
|---|---|---|---|
| LCARS_SPLIT_FRAME | accent, opaque | — | activeAccentForeground(bg) |
| BOTTOM_TERMINAL, PIP_BOY | background | 0.14 | accent |
| STARGATE_COMMAND | surfaceContainerLow | 0.14 | accent |
| ORBITAL_HUD, LIQUID_GLASS | surfaceContainerHigh | 0.10 | onSurface |
| M3_EXPRESSIVE | surfaceContainerHigh | — | onSurface |
| TOP_PIVOT | surface | — | onSurface |
| BOTTOM_DOCK | surfaceContainerHigh | — | onSurface |
| LEFT_RAIL, BOTTOM_EDITORIAL, COMPACT_DOCK | surfaceContainer | — | onSurface |

The shell turns a header result into colours with
`lp_theme_blend(bg_role, accent, blend)` +
`lp_theme_ensure_min_contrast(fg_role, bg, WCAG_AA_TEXT)`
(cycle 337). For LCARS the bg IS the accent at alpha 1 and
the fg is `activeAccentForeground(bg)` — the shell must NOT
run the ensure step against the accent there.

Panel bodies — 9 layouts, exhaustive over the 12 chromes:

| Layout | Chromes |
|---|---|
| LCARS_ELBOW (elbow spine + sweep bar) | LCARS_SPLIT_FRAME |
| TERMINAL_COLUMN (+ 2 dp strip iff PIP_BOY) | BOTTOM_TERMINAL, PIP_BOY |
| STARGATE_BAND (chevron header band) | STARGATE_COMMAND |
| DOCK_CARD (+ 4×22 dp bar + Bold title iff M3) | BOTTOM_DOCK, LIQUID_GLASS, M3_EXPRESSIVE |
| TOP_PIVOT | TOP_PIVOT |
| LEFT_RAIL | LEFT_RAIL |
| BOTTOM_EDITORIAL | BOTTOM_EDITORIAL |
| ORBITAL_HUD | ORBITAL_HUD |
| COMPACT_DOCK | COMPACT_DOCK |

The six pre-existing bodies (LCARS, TOP_PIVOT, LEFT_RAIL,
BOTTOM_EDITORIAL, ORBITAL_HUD, COMPACT_DOCK) are named as
variants only — their interior geometry is pre-existing
(parent blob, unchanged by `a60b1d1c`) and is NOT re-pinned
number-by-number (D-C348-9).

### 3.2 ThemedHudChip

Shape: TOP_PIVOT Rectangle; LCARS / ORBITAL / BOTTOM_DOCK /
LIQUID / M3 999 dp pill; BOTTOM_TERMINAL / PIP_BOY 2 dp;
LEFT_RAIL / BOTTOM_EDITORIAL / STARGATE 4 dp; COMPACT_DOCK
8 dp.

Colours (`hudChipColors`): active → bg accent opaque, fg
`activeAccentForeground`. Inactive: LCARS accent-on-black;
BOTTOM_TERMINAL / PIP_BOY accent-on-background; STARGATE
onSurface-on-low; else onSurface-on-high.

Bg (inactive): LCARS black 0.85; BOTTOM_TERMINAL / PIP_BOY
background 0.88; STARGATE low 0.88; LIQUID high 0.78;
ORBITAL high 0.82; else high 0.86. Active → the baseBg
role at alpha 1.0.

Border: TOP_PIVOT null; LCARS 1.5 accent always; LEFT_RAIL /
BOTTOM_EDITORIAL 1.0 outlineVariant always; BOTTOM_TERMINAL
1.0 (active accent, inactive outlineVariant); PIP_BOY 1.5
(active accent, inactive accent 0.55); STARGATE 1.25 (active
accent, inactive outlineVariant); ORBITAL 1.0 (active accent,
inactive outlineVariant); LIQUID 1.0 (active accent, inactive
onSurface 0.22); M3 1.0 (active accent, inactive
outlineVariant); COMPACT_DOCK 0.75 (active accent, inactive
outlineVariant); BOTTOM_DOCK 1.0 (active accent, inactive
outlineVariant).

### 3.3 WorldChatBar

Bar shape: TOP_PIVOT Rectangle; LCARS 20/10/20/10;
BOTTOM_TERMINAL / BOTTOM_EDITORIAL / PIP_BOY 2; STARGATE 4;
LEFT_RAIL 6; ORBITAL / LIQUID 999 pill; COMPACT_DOCK
cornerMedium; BOTTOM_DOCK / M3 cornerLarge.

Feed shape: TOP_PIVOT Rectangle; BOTTOM_TERMINAL /
BOTTOM_EDITORIAL / PIP_BOY 2; STARGATE 4; LCARS 16/8/8/8;
LIQUID 24; M3 20; else (LEFT_RAIL, ORBITAL, COMPACT_DOCK,
BOTTOM_DOCK) cornerMedium.

Container: LCARS black 0.88; BOTTOM_TERMINAL / PIP_BOY
background 0.92; STARGATE low 0.92; LIQUID high 0.80;
ORBITAL / M3 high 0.90; else container 0.90. Shared by the
bar Surface and the mini feed.

Border (unfocused alpha; focused is the full colour,
alpha 1.0): BOTTOM_TERMINAL / PIP_BOY 1.25 primary 0.65;
STARGATE 1.25 primary 0.55; LCARS 1.5 (focused primary,
unfocused secondary 0.7); LIQUID 1.0 (unfocused onSurface
0.24); ORBITAL / M3 1.0 primary 0.45; else 1.0
(unfocused outlineVariant 0.75).

Elevation: BOTTOM_DOCK / ORBITAL_HUD tonal 4 dp ONLY.
LIQUID_GLASS / M3_EXPRESSIVE are NOT elevated here
(D-C348-6) — they ARE elevated as panels (§3.1). Pinned
as-is, not "fixed".

Outer geometry (pre-existing, unchanged by `a60b1d1c`):
Column spacing 6 dp; input Row padding horizontal 4 /
vertical 2 dp, items spaced 2 dp.

### 3.4 AdaptiveSplitCockpitPane

`headerBg` role: LCARS surface; BOTTOM_TERMINAL / PIP_BOY
background; ORBITAL / LIQUID / M3 surfaceContainerHigh;
STARGATE low; else (TOP_PIVOT, LEFT_RAIL, BOTTOM_EDITORIAL,
COMPACT_DOCK, BOTTOM_DOCK) low. Header row padding
horizontal 8 / vertical 6 dp; pane tabs spaced 6 dp
(pre-existing, unchanged).

## 4. Decisions (D-C348-*)

- **D-C348-1 Enum completion.** Cycle 337's
  `LpLayoutNavChrome` omitted ORBITAL_HUD and COMPACT_DOCK
  because the trunk's `orbital` / `compact` PACKS stay out
  of the Linux pack catalogue (cycle-80 note, no design
  counterpart). The CHROME enum is a different list from
  the pack catalogue, and the three tables branch on all
  twelve chromes. Appended as 11 and 12; values 0..10
  keep their numbers; the pack catalogue is NOT changed.
- **D-C348-2 Colours travel as ROLES, not ARGB.** The stub
  has no palette and no Material colorScheme; every
  resolver returns a `LpNavChromeColorRole` (+ alpha) and
  the Qt shell resolves the role against the active
  scheme + accent. Blend / ensure steps ride the cycle-337
  `lp_theme_blend` / `lp_theme_ensure_min_contrast`
  helpers.
- **D-C348-3 dp geometry is Android layout;** Qt converts
  by device-pixel-ratio (D-C347-4 convention). sp values
  convert the same way.
- **D-C348-4 W9 NOT re-landed.** `onMessageSent`, the
  focus clear on send, and the message-sent call are
  cycle 347's `lp_world_chrome_message_sent`.
- **D-C348-5 NO 680 dp max width.** The cycle-347 note's
  parenthetical ("chat-bar max width / padding") does not
  exist in the source: grep for "680" finds NOTHING in
  either the parent or the head WorldChatBar.kt blob. No
  max-width symbol is declared, and none may be invented.
  The cycle-347 header note is corrected to point at the
  cycle-348 section.
- **D-C348-6 Chat-bar elevation divergence,** pinned
  as-is (see §3.3).
- **D-C348-7 The style-toggle NEUTRAL reset (D-C347-3)**
  is restated, not re-landed: no symbol here carries
  joystick state. Any future style-change path routing
  through these chrome resolvers must still reset the
  stick to NEUTRAL on EVERY path.
- **D-C348-8 Fixed buffers are the ABI bound:** no string
  crosses this section.
- **D-C348-9 Pre-existing bodies are named, not
  re-pinned** (see §3.1).

## 5. Qt 6 consumption (Linux parameters)

- The Qt shell resolves each `LpNavChromeColorRole`
  against the active `QPalette`/Material scheme + accent
  (D-C348-2). The panel, chip, chat bar, and split pane
  are Qt widgets (QWidget/QML); their corner radii come
  from the `LpNavChromeCorners` resolvers with the active
  pack's `cornerMedium` / `cornerLarge` dp, converted by
  device-pixel-ratio (D-C348-3).
- The STARGATE band, PIP_BOY strip, and M3 accent bar are
  pure layout geometry from the `#define`s — no new
  widgets beyond the panel/chip/bar the shell already
  owns.
- The split pane is the tablet/foldable (≥ 840 dp) docked
  pane beside the 3D viewport; on Linux that is a
  resizable docked panel, keyboard-first Tab/Enter/Esc,
  with the same five tabs (Chat, Radar, Search, Outfits,
  Voice) as `ThemedHudChip` tabs.
- Per-account layout-pack choice persists in `theme.json`
  v1 under `~/.config/linkpoint/` (cycle 337); the chrome
  follows the pack, never the other way round.
- No forward/back behaviour changes: NavChrome is
  chrome/geometry; fwd and turn stay SEPARATE parameters
  in `lp_movement_dispatch` (cycle 346).

## 6. Test vectors (harness)

`tools/navchrome_harness.cpp` — 469 checks, all 12 chromes
across every table (shape / container / border / elevation /
layout / header / chip shape-colours-bg-border / chat
shape-feed-container-border-elevation / split role), the
geometry `#define`s, and the invalid-input rules (NULL out,
NONE chrome, chrome 99, negative/NaN corners → 
`LP_INVALID_ARGUMENT`; int helpers return the Android
`else`/zero value for unknown chrome). Pure companions are
computed FOR REAL by the stub; there are no session verbs
to fail.

## 7. Traps (do not copy)

- The panel `else` for container is surfaceContainer 0.96
  — it covers LEFT_RAIL and BOTTOM_EDITORIAL only (every
  other chrome has an explicit branch, including
  COMPACT_DOCK at 0.94). Do not merge it with the chat
  container `else` (0.90) or the chip bg `else` (0.86).
- The chat bar and the panel disagree on elevation for
  LIQUID_GLASS / M3_EXPRESSIVE on purpose (D-C348-6).
  Do not "fix" one to match the other.
- The focused chat border is the FULL colour (alpha 1.0)
  for every chrome — including LCARS, whose focused colour
  is PRIMARY, not SECONDARY (secondary is the UNFOCUSED
  colour only).
- PIP_BOY's panel border (1.5 dp accent 0.85) is NOT the
  BOTTOM_TERMINAL border (1.0 dp accent 0.70) even though
  the two share the shape, container, header, and body.
  Same split for the chip border (PIP_BOY inactive accent
  0.55 vs TERMINAL inactive outlineVariant).
- M3's title is Bold but its header bg has NO blend —
  the two facts live in different tables; do not infer a
  blend from the boldness.
- STARGATE's title letter-spacing is 1.4 sp; the pack's
  own `headerLetterSpacing` is also 1.4f for the stargate
  pack (cycle 337) — the same number twice, from two
  sources, not one rule. The LCARS sweep header is 1.6 sp
  and is NOT this cycle's value.
- The chat feed shape `else` (cornerMedium) covers
  LEFT_RAIL, ORBITAL_HUD, COMPACT_DOCK, and BOTTOM_DOCK —
  ORBITAL's feed is NOT a 999 pill even though its bar is.
- `LP_NAV_CHROME_NONE` is not a chrome: every struct
  resolver rejects it. Only the split-header role helper
  returns the Kotlin `else` (low) for NONE/unknown, because
  that is literally what the Kotlin `when ... else` does.

## 8. Pending (honest, not faked)

Qt 6 build (no Qt 6 on VM); base `.so` link (no C ABI
export yet — this section is pure geometry, so nothing
here waits on the export except the eventual Qt widgets
consuming it); live legs (panel/chip/bar/split rendering
against the real scheme + a live session) wait on Qt 6 +
the future world viewport. The `a60b1d1c` rest is now
fully mirrored on Linux (cycles 337–348).
