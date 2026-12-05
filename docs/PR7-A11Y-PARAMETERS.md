# PR #7 map tile grid / radar spatial summary / logo & crystal accessibility — Linux parameters (Qt 6 consumption)

Mirror cycle 81 (Dec 2, 2026). Contract: `include/linkpoint_base.h`,
"PR #7 map tile grid / radar spatial summary / logo & crystal
accessibility + 1440e2c4 enforcement trio" section. This doc is the
Qt 6 consumption of that contract: how the Linux shell renders and
announces the map grid, the radar summary, and the logo/crystal
brand marks, and how the 1440e2c4 trio lands in the Qt theme
object. It is a parameters doc, not a claim — the base half is NOT
landed (the base .so C ABI export does not exist yet), no Qt 6 is
installed on this VM, and no live leg is claimed.

Sources (read-only, fetched via the GitHub API PAT route):
Linkpoint-Android remote main, merge `ccfab4bf` (PR #7,
2026-12-02T20:41:23Z, branch head `e7139666`): `MapScreen.kt`
(+82/-2), `PeopleScreens.kt` (+105/-3), `CrystalLoader.kt`
(+62/-21), `LinkpointCrystal.kt` (+27/-12),
`TeleportCrystalHero.kt` (+25/-8), `LinkpointLogo.kt`
(+209/-57), `MapRadarLogoAccessibilityTest.kt` (+278, new test);
`core/tools/MapTiles.kt` at the same tree; commit `1440e2c4`
("Theme compliance for Dec features", 2026-12-02T20:36:13Z):
`Theme.kt` (+14/-4), `ThemedToolChrome.kt` (+24/-3),
`ThemeAndLayoutTest.kt` (+57, V4 vectors). Local reference:
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/mirror80-android-spec.md`
(§4 onColorFor + status tokens, §6 V4 vectors, §8 1440e2c4 verdict).

## 1. Map tile grid — Qt 6 consumption

The world map is a 5x5 fixed grid of `MapTiles.around(gridX,
gridY, 2)` — north at the top (row 0), centre tile flagged, tiles
with x < 0 or y < 0 filtered out. The contract carries the grid
as pure helpers: `lp_map_grid_description` (the one accessible
description) and `lp_map_grid_tiles` (25 tiles, row-major).

| Android (Compose) | Linux (Qt 6) |
|---|---|
| `LazyVerticalGrid(columns = GridCells.Fixed(5))`, `userScrollEnabled = false` | `QGridLayout` 5x5 in a `QWidget`, no scrolling; the grid fills the map pane of the resizable desktop window |
| `clearAndSetSemantics { role = Role.Image; contentDescription = "5 by 5 region map centered on current region <label>" }` | One `QAccessibleInterface` on the grid widget: role `QAccessible::Graphic`, description from `lp_map_grid_description`. The grid exposes exactly ONE accessible stop |
| Tile `AsyncImage(..., contentDescription = null)` | Tiles are plain `QLabel`/`QWidget` cells with NO accessible name (`QAccessible::NoRole` / no description) — the screen reader never traverses 25 stops |
| Centre reticle (Canvas ring + 4 ticks, `map_center_reticle`) + "YOU" badge (`map_center_badge`, primaryContainer / onPrimaryContainer, 1dp border) | Centre cell draws the reticle in `paintEvent` (halo + ink ring, 22% radius, 4 ticks) and a "YOU" badge label in the cell's bottom-centre; badge colours from the resolved theme tokens |
| Search field, `ImeAction.Go`, label "Teleport to region or SLurl" | `QLineEdit` with `QValidator`-free text + Return key (Go); placeholder/label "Teleport to region or SLurl" |
| Tiles from `MapTiles.tileUrl(x, y)` = `https://map.secondlife.com/map-1-<x>-<y>-objects.jpg` | Shell-side fetch with the U-79 §6.3 rules (disk cache, cached tile shown while its refresh is in flight, vector fallback on OpenSim — water colour + border + name label, status line "vector grid — no map tiles on this grid"); never a broken-image icon |
| Keyboard: grid is not focusable per-tile on Android | Keyboard-first (Linux rule): Tab reaches the grid as ONE stop, arrow keys move a focus cell within the grid, Enter teleports to the focused region, Esc returns focus to the search field |

## 2. Radar spatial summary — Qt 6 consumption

The radar canvas is `Role.Image` + a one-line summary; the
contract carries it as pure helpers: `lp_radar_compass_bearing`
(full words) and `lp_radar_summarize`.

| Android (Compose) | Linux (Qt 6) |
|---|---|
| `Canvas(... .semantics { role = Role.Image; contentDescription = summary })` | Radar `QWidget` with role `QAccessible::Graphic`, description from `lp_radar_summarize`; announced via `QAccessible::updateAccessibility` on the live region when the nearby list changes (announcement, not a focus stop) |
| `summarizeRadar(nearby, selfPosition)` | Same string, built by `lp_radar_summarize` from the `lp_nearby_json` snapshot + the self position: "Region radar: 0 other avatars nearby" / "Region radar: N avatar(s) nearby, nearest M meter(s) <bearing>" / "... at current position" |
| 8-point compass, full words ("North-East") | `lp_radar_compass_bearing` — same sector math as the minimap's `lp_minimap_direction_word`, but FULL words; the minimap keeps its abbreviations ("NE"). Do not unify the two surfaces |
| Clickable resident rows `role = Role.Button` (exactly 2 in PeopleScreens.kt — Friends + Radar) | Resident rows are real `QPushButton`-style rows (accessible role `QAccessible::Button`); Enter/Space opens the IM target, same as the Android click |

Rules the Qt side must not break: never invent a bearing when
the self position is unknown (the summary then ends at the
distance, or at the count when no distance is known either);
never invent a distance; the nearest is by effective distance
(the avatar's own distance when finite and >= 0, else computed
from the self position, 3D when the self z is finite); distances
round half away from zero (Kotlin `roundToInt` on non-negative
values); same-position avatars read "at current position".

## 3. Logo & crystal — Qt 6 consumption

The Full lockup renders title/subtitle as real text nodes (Qt
`QLabel`s), not painted canvas text, so system font scaling to
200% scales linearly. The contract carries the pure math:
`lp_logo_lockup_font_sizes_sp` (title = clamp(w*0.074, 14, 28)
sp, subtitle = clamp(w*0.043, 11, 16) sp from the container
width in dp, WITHOUT dividing by fontScale; non-finite /
non-positive width falls back to 256 dp),
`lp_logo_scaled_text_px` (sizeSp * density * fontScale),
`lp_logo_lockup_text_colours` (ink / ink2 enforced to WCAG AA
4.5:1 against BOTH bg and surf).

| Android (Compose) | Linux (Qt 6) |
|---|---|
| `Text("LINKPOINT", fontSize = titleSp.sp, letterSpacing = 0.14.em, lineHeight = titleSp * 1.2)` + subtitle at 0.12 em / 1.25x | Two centred `QLabel`s under the mark canvas; point sizes from `lp_logo_lockup_font_sizes_sp` via the Qt font (1 sp ≈ 1 pt at 96 dpi scaled by the Qt font scaling); letter spacing via `QFont::setLetterSpacing(QFont::PercentageSpacing, 114 / 112)`; line height via layout spacing |
| `shouldAnimate(animated, animatorDurationScale) = animated && scale > 0` | The shell reads its desktop reduced-motion setting (XDG / GNOME `gtk-interface` / KDE — the C side only gates on the scale) and passes the scale in; scale <= 0 means static — the logo/crystal do not animate, the loader renders its converged frame (progress 1.0), the teleport hero sets values instantly instead of animating |
| CrystalLoader 2600 ms cycle keyframes (0@0, 0@312, 1@1040, 1@1612, 0@2288, 0@2600 ms, FastOutSlowInEasing) | Keyframe table from `lp_crystal_loader_keyframe`; the easing between keyframes is the Qt animation's easing curve (`QEasingCurve::InOutCubic` is the closest Qt analogue — the exact FastOutSlowInEasing curve is shell-side, never re-derived in C) |
| TeleportCrystalHero: 300 ms tween, `snap()` under reduced motion; `MAX_GAP = 256f / 3f` | `QPropertyAnimation` 300 ms under motion, instant `setValue` under reduced motion; `LP_TELEPORT_HERO_MAX_GAP` |
| Default descriptions: logo "Linkpoint logo" (Full: "Linkpoint, SecondLife Communicator"), crystal "Linkpoint crystal logo", loader "Loading", hero "Teleport transition progress"; NULL = decorative (clears semantics) | `lp_logo_resolve_content_description` (NULL in → empty out = decorative, no accessible name); the crystal/loader/hero defaults are the constants; a decorative logo beside a "Linkpoint" heading carries NO accessible name, so there is no duplicate stop |
| Lockup contrast test across every palette x layout combination (>= 4.45 vs bg and surf) | Runs in the theme harness matrix (270 combinations) via `lp_logo_lockup_text_colours` — the Qt side reuses the same enforced colours, never its own |

Font scaling proof (the old bug, do not reintroduce it): the
pre-PR #7 code DIVIDED the logical size by fontScale, cancelling
system scaling. The contract never divides; the harness pins
`px(200%) == 2 * px(100%)` exactly. Qt side: never divide a point
size by the Qt font scale factor — pass the sp value through and
let Qt scale it.

## 4. The 1440e2c4 trio — Qt 6 consumption

### (a) onColorFor — matched on-colour

`lp_theme_on_color_for(accent_kind, on_colours)` resolves the
label colour for an accent: secondary → onSecondary, tertiary →
onTertiary, error → onError, ok → onOk, warn → onWarn, info →
onInfo, badge → onBadge; primary / custom / unknown → onPrimary.
Qt side: HUD-chip active labels and LCARS tool-panel titles /
close icons call it with the slot they used as the accent —
never `onPrimary` over a non-primary accent (the pre-fix worst
case was 1.73:1, onPrimary vs tertiary@0.9; post-fix worst is
3.92:1 at 90% alpha, ≥4.5:1 solid). The C form takes the slot
as an enum, not a colour value — Android matches by value
equality against the scheme slots, which has no clean C form.

### (b) Status tokens — three surfaces

`lp_theme_status_token(raw, bg, surf, surf2)` = the exact
`statusToken` chain from `Theme.kt`: `ensureMinContrast(
ensureMinContrastAgainstBoth(raw, bg, surf, 3.0), surf2, 3.0)`.
The Qt theme object enforces ok/warn/info/badge through it —
against bg, surf, AND the elevated panel container surf2 (==
`surfaceContainerHigh`). Pre-fix worst was 1.97:1 (ok, forest
x polished, measured on the panel container); post-fix worst
vs the real per-pack panel container is 3.05:1. Raw palette
values STAND — except the D206 pri escapes: design D206
edited the table itself (aero pri now 4.89 / solarpunk pri
5.01 vs bg, mirror cycle 157), so the builder no longer
adjusts those two; the table is otherwise never edited.

### (c) V4 vectors — what the Qt side must hold

Run in the theme harness matrix (270 combinations, 13350 pair
checks, 0 failures this cycle): secondary/tertiary vs bg+surf
≥ 2.95; ok/warn/info/badge vs surf2 ≥ 2.95; chip pairings at
90% alpha over the dock (onSecondary/onTertiary/onError/onWarn
vs `lerp(surf2, accent, 0.90)`) ≥ 2.95; translucent-surface text
≥ 4.45 (HUD telemetry strip: surface 78% over bg; picker
selected tile: primaryContainer 35% over surface; buy drawer:
secondaryContainer 60% over surface; incident strip:
errorContainer 35% over surface); under void, primary /
secondary / tertiary / error vs pure black ≥ 2.95. Alphas are
pinned in the header (`LP_THEME_CHIP_ALPHA` 0.90,
`LP_THEME_HUD_TELEMETRY_ALPHA` 0.78,
`LP_THEME_PICKER_TILE_ALPHA` 0.35, `LP_THEME_BUY_DRAWER_ALPHA`
0.60, `LP_THEME_INCIDENT_STRIP_ALPHA` 0.35). Test thresholds
4.45 / 2.95 are the Android test's float tolerance, not weaker
floors (D-L-THEME-7).

## 5. Persistence & entry points (Linux parameters)

- The map grid / radar / logo pieces need no new persistence:
  the map centre follows the live region; the radar summary
  follows the live nearby snapshot; the logo variant follows
  the screen that hosts it.
- Reduced motion is a DESKTOP setting, not a Linkpoint pref:
  read the desktop setting at startup (XDG / GNOME / KDE),
  pass the scale to `lp_logo_should_animate` /
  `lp_crystal_is_reduced_motion`. There is no per-account
  reduced-motion file; the U-74 ACCESSIBILITY pane's "Reduce
  motion" row (Qt-side, live in M2) is the manual override and
  writes the same scale 0.
- Config files (XDG, `~/.config/linkpoint/`): no new file for
  this cycle. Theme selection stays `theme.json` v1
  (`layout` / `palette` keys).

## 6. Live legs (owed, not claimed)

- L-PR7-1: map grid vs the local OpenSim — 5x5 tiles around the
  live region, centre reticle + "YOU" badge on the live cell,
  one accessible description, vector fallback on the OpenSim
  grid (no tiles advertised).
- L-PR7-2: radar summary vs the local OpenSim — nearby list
  changes announce the new summary; bearing flips across all 8
  sectors as avatars move; unknown-self case never invents a
  bearing.
- L-PR7-3: logo at 200% Qt font scaling — title/subtitle scale
  linearly, layout holds (no clipping, wraps cleanly); reduced
  motion on → static logo / converged loader / snapped hero.
- L-PR7-4: trio live — chip/panel labels use the matched
  on-colour on every palette x layout combination; status
  tokens hold 3.0 on panel containers in the running shell.
- All four wait on the base .so link (+ Qt 6, + a live session).

## 7. Traps NOT to copy

- Per-tile accessible names (the 25-stop TalkBack traversal PR
  #7 removed) — the grid has ONE description, tiles have none.
- Abbreviated compass words on the radar ("NE") — the radar
  uses full words; the minimap keeps its abbreviations.
- Dividing by fontScale anywhere in the lockup path — the
  pre-PR #7 bug.
- `onPrimary` over a non-primary accent — the pre-1440e2c4 bug.
- Enforcing status tokens against bg/surf only — the
  pre-1440e2c4 defect (worst 1.97:1 on the panel container).
- Editing palette values to "fix" a ratio — the raw values
  stand and the builder adjusts them; the sole exception is
  design D206 itself, which edited aero/solarpunk pri in the
  table (4.89 / 5.01 vs bg, mirror cycle 157).
- Inventing design values for the deferred orbital / compact
  packs (cycle 80: design decision owed — untouched).
