# C472 — HUD slot coordinator / themed chrome (PR #238)

Target: Android PR #238 merge
`8741f096f50939599249590c0d18e82c3193a3e1`, feature
`c833b7a83753250b10ce6b96f1ab7d746be45be0`, base
`1878bf86046526e2c07fdd06578894fa37484ec4`, 8 files +700/-187,
read exact via PAT route (gh.py GET compare, GH_LIMIT=1000000,
uppercase).

Credits cycle-468 ShellChrome (17-chrome panel token table,
surface modifiers, elevations — reused via `panelStyle`, not
duplicated) and cycle-470 SystemDialog segmented chrome.

## Android contract (exact)

- Measured clearance: gutter 8dp, minimum top-bar height 58dp,
  `computeHudTopClearance = max(measured, 58) + 8`. Unmeasured
  or compact = 66dp; performance stack 178 → 186; performance +
  fallback banner 266 → 274. The top-start HUD column is
  measured (`onSizeChanged`); every floating drawer (was
  hardcoded 60/112dp tops), the mini-map/autopilot column (was
  64dp) and the MCP approval card (was 112dp, 68dp in Zen) now
  sit at the one measured clearance; Zen approval uses
  clearance(0) = 66dp.
- `WorldHudOverlayState`: activeTool (16 tools NONE..GESTURES),
  hasSelectedPick, camControlsExpanded, showHoverPopover,
  hudMenuOpen, hudEditLayoutMode, diagnosticPickMode.
  openTool(non-NONE)/openPick clear the other + camera + hover;
  openTool(NONE) clears only the tool; toggleTool same → NONE
  else openTool; expanding camera clears tool + pick (hover
  survives), collapsing clears hover; hover setter plain;
  zen reset = default. anyTransientOverlayOpen now includes
  camera controls. Back dismissal order: diagnostic pick >
  HUD edit-layout > hover popover > HUD menu > camera controls
  > (shared media, WorldScreen only) > pick sheet > tool
  drawer. MCP world-tool navigation now routes through openTool
  (case-insensitive tool-name match), so it inherits exclusivity.
- `ThemedHudSurface`: compact surface reusing panelChromeStyle
  tokens (shape, container, border, elevation, decorators), no
  header bar. Container/content/border overrides replace style
  values; top strip only when requested AND style topStrip > 0.
  Decorators: LIQUID_GLASS liquid glass (cornerLarge, alpha
  0.82, refraction 0.95) only without a container override,
  PIP_BOY corner brackets, WINAMP/WIN95 bevel frame (raised,
  2dp), FRUTIGER_AERO gloss (14dp, tint = override else
  surfaceContainerHigh). Elevated chrome tonal 6dp + shadow
  8dp, else 0/0.
- `hudSurfaceColors` WCAG 2.2 AA (≥4.5:1): reference background
  = container override (alpha 1) > LCARS black >
  BOTTOM_TERMINAL/PIP_BOY background > LIQUID_GLASS
  surfaceContainerHigh > style container (alpha 1); foreground
  = bestOnColor(refBg, preferred = content override else
  onSurface, alternate = onSurface, min 4.5). Holds for every
  palette × 17 layout packs, default and semantic
  (tertiary/error container) overrides alike.
- Persistent overlays adopt themed chrome: mini-map
  ThemedHudSurface width 196dp (was 176), top strip, close
  48×48dp icon 18dp (was 32/16), zoom/rotate ThemedHudChips
  min-height 48dp spacing 6dp (was 36/4), rotate label Cam/N↑,
  checked = !rotateWithCamera, state "Rotate with camera" /
  "North up"; autopilot strip max-width 196dp paired, tertiary
  container/content override, 1dp tertiary border, min-height
  48dp, stop 48×48dp (was 36). Performance monitor
  ThemedHudSurface 240..360dp, accent = fps colour, top strip
  (hudScrim/trackOutline retired). Camera panel 248..336dp top
  strip; hover popover 240..300dp no strip. MCP kill switch
  ThemedHudChip, accent error, labels "MCP Halted" /
  "Kill MCP (n)" / "Kill MCP", active = !engaged, state
  Halted/Active, descriptions "MCP Halted" / "MCP Emergency
  Kill Switch", min 48×48dp, click opens centre when engaged
  else kills. MCP approval ThemedHudSurface max 460dp, padding
  14dp, border 1.5dp + accent error at ≤10 s remaining else
  primary, top strip, assertive alert. Quick-touch open-sheet
  min-height 48dp (was 40). ThemedHudChip row centred, spacing
  6dp, padding 12×8dp.

## Linux desktop translation (never Android copy)

- D-C472-1: measured height is the top HUD widget's
  sizeHint/height in logical px (Qt applies devicePixelRatio;
  never raw device px), recomputed on resizeEvent. Drawers are
  QDockWidget/QFrame children of the viewport window, clamped
  inside the resizable window; mouse + keyboard focusable.
- D-C472-2: Esc (and a Close action) walks the exact dismissal
  order, shared-media inserted between camera and pick; focus
  returns to the viewport/invoker after the last dismissal.
  Overlay state is per-window in multi-window use.
- D-C472-3: one QFrame subclass paints ThemedHudSurface from
  QPalette roles + cycle-468 tokens; stylesheet geometry only,
  never hardcoded colours; decorators map to painted
  brackets/bevel/gloss/liquid-glass analogues.
- D-C472-4: same WCAG computation over QColor palette roles;
  black/white fallback guarantees ≥4.5 when neither preferred
  nor alternate reaches it. AT-SPI accessible name/state carry
  chip descriptions and Halted/Active, Rotate/North-up states.
- D-C472-5: 48 logical px retained as the accessibility floor
  (mouse targets may be larger, never smaller); objectName
  carries the test tags; tooltips = descriptions; widths are
  maxima inside resizable windows, mini-map 196 logical px.
- D-C472-6: contract-only honestly — see PENDING.

## PENDING (honest, not faked)

Qt6 build (absent on VM) + QMainWindow viewport HUD with
measured-clearance layout, QFrame ThemedHudSurface, chip
wiring, AT-SPI check, base .so link. No viewport/HUD Qt
surface exists in src/ yet, so no Qt build or native parity
is claimed. Base untouched (U-67).
