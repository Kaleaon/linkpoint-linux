# C569 — Docked viewport parameters (Linux)

Mirror cycle 569. Target: Android PR #531 merge
`4f85235d83c64093a18c471a0380b25972631563`, head
`8f94556717af99379c4c2a4afe1b1e57a92d8e8e`, base
`e00c5c5b5cd744d1fb92a841f964a781e8c071d5` (23 files
+1273/-777, read exact via PAT `gh.py pulls/531+files`;
WorldScreen patch omitted by API size — body, tests and
coordinator detent math read). Contract:
`include/linkpoint_linux/DockedViewport.h` (D-C569-1..8),
harness `tools/docked_viewport_harness.cpp`.
Qt6 wiring + base linux .so (U-66) pending — contract-only,
labelled, never faked. Supersedes c534 routing for
QUICK_PREFS/Camera.

## What Android shipped

QuickPrefs moved MODAL_SHEET -> DOCKED_VIEWPORT and Camera
Controls left its separate ModalBottomSheet for the same
non-modal docked host (no scrim, upper 3D viewport stays
interactive). Three detents PEEK (112dp header) / COMPACT
(36%) / EXPANDED (56%) with `DockedViewportDetentMath`
(height, velocity snap at 600px/s, tap cycle, peek toggle),
48dp interactive drag handle with 3 dots and TalkBack
name/state, header collapse chevrons synchronized to PEEK
via `collapsedOverride` across live-preview panels,
ExpandLess/ExpandMore replacing Visibility icons in EEP,
Camera/Places wrapped in ThemedToolPanel embedded chrome,
and a viewport-proportional WorldActionSheet height cap
(56%, floor 240). Modal set kept: TOOLS_MENU, AO,
VOICE_MIXER, RLVA_AUDIT, LOVENSE_CONTROL.

## Linux translation (parameters, not copy)

- Bottom `QDockWidget`/`QSplitter` pane in the resizable
  `QMainWindow` (tear-off to its own window allowed, detent
  state follows), modal tools as `QDialog`s — never a
  bottom sheet. Mouse drag on the splitter handle,
  keyboard-first detent control (Up/Down step, Home/End,
  Enter/Space cycle), AT-SPI slider role with value text,
  desktop handle height 24 + focus ring instead of 48dp.
- Detent heights exact at 800 (112/288/448) but clamped to
  the actual window; invalid size means not laid out.
  Velocity in Qt logical px/s throughout. One PeekSync
  source of truth (detent + lastNonPeek) for drag, click,
  chevron and keyboard so header and host cannot desync.
- Detent persisted per tool in XDG QSettings, restored
  clamped to the current window; Esc order docked ->
  modal -> zen-exit; focus returns to the invoking control.

## Defects not copied

Height floors (240/180) exceeding tiny viewports and
420/280 fallbacks for unknown height covering the scene;
NaN height/velocity falling through comparisons to
EXPANDED; px/s fling velocity mixed with dp heights
(density-dependent snap); action-sheet 240 floor / 420
fallback exceeding the window; AO collapse toggle adopted
while AO remains modal (peek inside a modal); stale
lastNonPeek if header and host state diverge.

## Catch-up

Qt6 dock/splitter + AT-SPI proof, base linux .so live leg
(U-66). Camera-bookmark and Linux #549 (c557) still owed
separately.
