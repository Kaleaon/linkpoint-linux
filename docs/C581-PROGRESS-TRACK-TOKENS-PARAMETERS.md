# C581 — Progress track tokens + ThemedCard migration (Linux parameters)

Mirror cycle 581. Origin: Android PR #640, merge `e63c6fe3`
"Add progress track tokens to LookResolver and migrate shared
kits to ThemedCard" (8 files, +246/-95; head `0219763a`, base
`e0929e22`). Newest substantive landing in `b576dba4..e63c6fe3`;
#625/#590/#638/#639 remain queued, not folded. Not shipped:
latest Android release v2.0.0.574 targets `ae322363`, before
#640. Contract: `include/linkpoint_linux/ProgressTrackTokens.h`
(D-C581-1..8), harness `tools/progress_track_tokens_harness.cpp`.
Qt6 wiring + base linux `.so` (U-66) pending — contract-only,
labelled. ThemedCard itself is the c544 contract, credited.

## Origin semantics

- `ResolvedLook.progressTrackShape = trackShapeFor(layout)`:
  FLAT → Rectangle; CAP/TONAL → Rounded(999); CHAMFER →
  CutCorner(max(cornerSmall, 4)); BOX/RULE/QUIET → Rectangle
  if cornerSmall == 0 else Rounded(cornerSmall); SOFT →
  Rounded(999) if cornerSmall >= 10 else
  Rounded(max(cornerSmall, 6)). Sharp packs
  (metro/swiss/brutalist/rule_rail/win95/winamp) Rectangle,
  chamfer packs (cyberpunk/stargate) CutCorner, rest Rounded;
  `controlBorderWidth >= 1` across 62 palettes × 21 packs.
- `ThemedLinearTrack` (h 6) / `ThemedStackedTrack` (h 16,
  min segment 3): `shape: Shape? = null` defaults to
  `look.progressTrackShape`; border width is
  `look.controlBorderWidth`, not fixed 1dp. Cache stacked
  (16), cache bucket (6) and teleport (6) tracks drop their
  `MaterialTheme.shapes.*` overrides.
- StatePrimitives → ThemedCard: error container alpha 0.28,
  border error alpha 0.45 at control width only when the pack
  has a card border, `useDefaultBorder = kind != ERROR`,
  accent bar error/warn/none (empty/loading), max width 520,
  icon box 44/icon 24/badgeShape/tint alpha 0.14, diagnostic
  box tileShape + control-width outline; SkeletonBar clips to
  progressTrackShape (fraction [0.05, 1]); skeleton list
  (count >= 1, avatar 36 badgeShape) and detail (tiles 28
  tileShape, second alpha ×0.85) are ThemedCards.
- Async failure / inline banner → ThemedCard with error or
  primary container/content/accent trio, border alpha 0.45 at
  control width when the pack has a card border,
  `useDefaultBorder = false`.
- DestinationScreens: 6 bordered Surface cards → ThemedCard
  (transactions summary, inflow with ok accent, outflow,
  receipt at tileShape, offline reset, grid console
  background/ok); compact padding start 8 with accent bar
  else 12, end 12, vertical 8; inflow/outflow label + amount
  single-line ellipsis; 3 grid-console severity counters use
  badgeShape. Only StatePrimitives/AsyncStateView reach zero
  raw Surface; DestinationScreens keeps unbordered badge
  Surfaces — not over-claimed.

## Linux expression

- Qt6: QFrame ThemedCard, QPainter tracks with paint radius
  clamped to height/2 (999 pill never reaches the painter),
  no generic QStyle radius override; keyboard-focusable
  clickable cards, AT-SPI progressbar value + polite state
  announce, pack key in XDG config, logical px ×
  devicePixelRatio, resizable-window ellipsis.

## Defects not copied

NaN/negative cornerSmall emitting NaN/negative radius shapes;
NaN progress passthrough; stacked minimums painting past the
track clip; fixed 1dp track border ignoring the look;
generic-shape overrides at call sites; claiming zero raw
Surface in DestinationScreens.
