# C498 — FlowRow reflow / overflow / single-axis scroll (Linux parameters)

Mirror cycle 498. Origin: Android PR #257, merge `4b59010c`
(head `8994a33d`, base `d92d55df`, 23 files +1149/−649) —
"Implement FlowRow reflow, overflow menus, and single-axis
scrollable panels", WCAG 2.2 SC 1.4.4 (Resize Text) + SC 1.4.10
(Reflow) at 320×640, fontScale 1.0 and 2.0. Contract:
`include/linkpoint_linux/FlowReflow.h` (Qt-free), harness
`tools/flow_reflow_harness.cpp`. Qt wiring is PENDING (no Qt 6 on
this VM) — contract-only, labelled as such. Camera-bookmark Linux
leg remains owed from an earlier cycle; not in this chunk.

## Origin semantics (Android)

- `ThemedFlowActionRow`: `FlowRow` wrapper, `fillMaxWidth`,
  horizontal spacing 8dp, vertical 6dp — chip/action bars wrap
  instead of horizontal-scrolling.
- `ThemedOverflowActionMenu` + `OverflowMenuAction(label, onClick,
  icon?, enabled=true, destructive=false, testTag?)`: empty list
  renders nothing; 48dp trigger and 48dp items; disabled colour
  (onSurface 38%) beats destructive (error); menu closes before
  the action runs; testTags preserved.
- `shouldCollapseHeaderActions(widthDp, fontScale)` =
  `width < 420 || fontScale > 1.3` (420 and 1.3 exactly stay
  expanded). Balance pill always inline; Notifications, Theme &
  Layout, Account Hub, Teleport Back/Forward (history-gated) move
  into the overflow menu when collapsed.
- `ThemedToolPanel(scrollableBody=false)`: opt-in
  `weight(1f, fill=false).verticalScroll(...)`; panel title wraps
  to 2 lines. Nested `LazyColumn`/`verticalScroll`/
  `horizontalScroll` traps removed (voice, error recovery, bug
  report, diagnostics flattened to one list, grid splash tabs,
  people rows); bug-report stack/scene previews capped at 6 lines
  with 48dp detail buttons.
- Wrap caps: titles/headings/names 2, radio summary 3, teleport
  status 4, previews 6. LCARS top bar `heightIn(min=58dp)` +
  intrinsic height (never fixed 58). Milestone labels use
  scalable `labelSmall` (hardcoded 10sp removed). Palette swatch
  visual compacted to 15dp / 2dp spacing.
- Surfaces: header, account hub, LCARS shell, presence settings,
  friends, radar, map, voice, teleport sheet, error recovery,
  crash dialog, bug report, diagnostics, grid splash, palette,
  radio rows (16 catalogued in the header).

## Linux translation (desktop parameters, not a copy)

- Collapse measures **available toolbar width** in logical px
  (resizable multi-window, docked panels), font scale = effective
  theme font ratio; invalid inputs collapse fail-safe.
- Flow = custom `QLayout` (Widgets has no FlowLayout): greedy
  wrap, oversize item clamped to its own row, tab/AT-SPI order ==
  visual order, RTL mirrors x only.
- Overflow = `QMenu` / QToolBar extension button; `objectName`
  carries the Android testTag; Esc returns focus to the trigger
  (c497 focus rules); labels from the i18n catalogue.
- Scroll = exactly one vertical `QScrollArea` per panel,
  horizontal scrollbar `AlwaysOff`, inner lists plain layouts;
  >200 rows keep a virtualized `QListView`/model.
- Ellipsis only after the line cap, full text in `toolTip` +
  `accessibleName`; no hardcoded point sizes; swatch hit area
  stays 48px though the visual is 15px. Keyboard: menu arrows,
  Home/End, type-ahead via QMenu; AT-SPI roles menu/menu-item.

## Defects recorded, not copied

a. Collapse keys off whole-window width, not header-available
   width — a docked panel can clip the header at wide windows.
b. Hardcoded English overflow labels ("More actions",
   "Notifications (n)", "Theme & Layout", "Account Hub (status)")
   bypass the string catalogue.
c. Collapsed header loses the unread badge and presence dot as
   visuals (text-only in menu labels).
d. `LazyColumn` → `Column` swaps lose virtualization; long
   speaker/diagnostic lists now compose every row.
e. Ellipsis at 2–4 lines silently drops text with no full-text
   affordance.
f. 15dp palette swatches sit below the 48dp target floor if they
   are the hit area.
g. Font scale alone collapses the header even on ultrawide
   windows (840dp @ 2.0 in Android's own test) — kept for parity
   of the pinned rule, flagged for a width-aware revisit.
h. Android tests are source-string contracts, not measured
   layout at 320dp/200% — no clipping is actually proven there;
   Linux harness pins the decision/layout maths instead, and
   real Qt layout proof waits on a Qt 6 machine.
