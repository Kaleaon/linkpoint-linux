# C468 — ShellChromeState + single-skeleton ThemedToolPanel (PR #122), Linux parameters

Mirror cycle 468. Android PR #122 "Extract shared
ShellChromeState, shell composable slots, and single-skeleton
ThemedToolPanel": merge
`34ca9f657e12c16ea4b6c12e98e3ae0d9ef0a3cf`, head
`6e7104717337a0f3e78217bec73da70e23eae13c`, 9 files
+2249/-2702, read exact via PAT route (gh.py GET,
GH_LIMIT=1000000, uppercase) at head form: Root.kt,
DesignPackShells.kt, ClassicAppShells.kt, ThemedToolChrome.kt,
ThemedToolPanelStyleTest.kt. Credits cycle-348/370 Linux
NavChrome enum (chrome ids 1..17 unchanged; the c370
design-gated panel values for chromes 13..17 are now pinned
exactly by the token table) and cycle-458 localization call
sites. No Android Compose is copied here.

## Android semantics (exact)

- `ShellChromeState` is one `@Immutable` value: title,
  subtitle, balance, selectedTab (Chat/People/Radar/Map/
  World/More), isWide (`maxWidth >= 680.dp`), snack host,
  viewer host, and 5 callbacks (onSelectTab, onOpenBalance,
  onOpenMyProfile, onOpenAppearance, onLogout). Main builds
  one state + one `shellContent` lambda and dispatches all
  17 NavChrome branches as `(shellState, shellContent)`;
  `movableContentOf` keeps the live WorldScreen/engine and
  per-screen state across shell switches. Balance callback
  refreshes the balance then shows the payments dialog;
  profile/logout delegate to the host; appearance shows the
  sheet.
- Shared slots: `ShellScaffoldFrame` (SnackbarHost, IME-aware
  bottomBar — shown iff present and not wide-hidden and IME
  hidden, keyboard-safe body, optional ErrorRecoveryBanner;
  16/17 shells, LCARS excepted), `ShellHeaderRow` (leading,
  heading title 1-line ellipsis, non-blank subtitle, trailing
  HeaderActionIcons default; 14/17 — PolishedGlass,
  M3Expressive, Win95Classic custom), `NavTabItem` (48dp
  minimum, Role.Tab, `nav_tab_<tab>` tag; 16/17 — M3Expressive
  excepted), `HeaderActionIcons(state)` delegating balance
  pill (`topbar_balance_pill`), notification bell iff host,
  appearance (`topbar_appearance_button`), account hub with
  presence dot (`topbar_account_hub_button`,
  `account_hub_sheet`).
- `ThemedToolPanel` keeps its public signature and renders
  through ONE Surface + Column skeleton (left-spine Row iff
  spine set): optional top strip, header (leading badge,
  heading title, in-/below-header subtitle, header actions,
  single `ToolPanelCloseButton` with `tool_panel_close` tag
  and "Close <title>" description, 48dp minimum), divider
  rule, body column. `panelChromeStyle` resolves per-chrome
  tokens (shape, container, border, elevation, spine, badge,
  header, title/subtitle typography + formatters, divider,
  close style/size, body padding/spacing) — full table in
  `include/linkpoint_linux/ShellChrome.h`.
- Test matrix 56 palettes × 17 layouts = 952: beveled-square
  close only Winamp/Win95 (13dp icon, 22dp bevel box), 18dp
  close icon for LCARS/BottomTerminal/PipBoy/LeftRail/
  CompactDock/Stargate/MacAqua, Material default (null→24dp)
  elsewhere; spine only LCARS elbow / LeftRail deco rule;
  double divider only BottomEditorial, none for
  LCARS/TopPivot/Win95; badges only
  Orbital/Stargate/Winamp/MacAqua/M3/PSP; top strip TopPivot
  4dp, PipBoy 2dp; below-header subtitle only
  LCARS/BottomTerminal/PipBoy/Winamp. Elevated chrome
  (BottomDock/Orbital/Frutiger/MacAqua/M3) = tonal 6dp +
  shadow 8dp. Surface modifiers: LiquidGlass glass
  (alpha 0.82, refraction 0.95), PipBoy brackets,
  Winamp/Win95 bevel 2dp, Frutiger gloss 14dp.

## Linux desktop translation (D-C468-1..6)

- D-C468-1 state: one value struct for the QMainWindow shell;
  content page reparented, never recreated, on chrome switch
  (Filament viewport survives); snack → QStatusBar +
  freedesktop notification; host is an opaque session handle.
- D-C468-2 slots: menu bar + toolbar carry header actions
  (freedesktop conventions, shortcuts, tooltips = content
  descriptions); no IME, so the bottom-bar rule maps to
  dock/toolbar visibility with imeVisible=false; objectName
  carries the test tags; QAccessible PageTab/heading; 48
  logical px minimum hit area, scaled by devicePixelRatio.
- D-C468-3 panel: one QDockWidget/QFrame skeleton for every
  tool panel — detachable, multi-window, resizable, Esc
  closes with focus return; tokens drive QPalette roles and
  geometry, never hardcoded colours.
- D-C468-4 tokens: exact 17-chrome table in ShellChrome.h;
  formatters identity/upper/lower/"[ UPPER ]"/diamond-upper/
  "// " (QString Unicode case mapping in the Qt shell).
- D-C468-5 decorations: spine/badge/divider geometry exact
  (LCARS spine 14dp weights 1.4/0.6/0.8 r20, deco rule 3dp,
  badge sizes, double-divider 1.5dp+2dp+0.5dp).
- D-C468-6 contract-only honestly: `src/` has only
  LoginDialog/SessionController/main — no shell/tab/panel Qt
  surface, no Qt6 on this VM, no Qt build claimed.

## Catch-up

QMainWindow shell + 17 chrome layouts, QDockWidget tool
panels, menu/toolbar wiring, AT-SPI accessibility check,
base .so link. Base untouched (U-67).
