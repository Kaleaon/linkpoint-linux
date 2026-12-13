# C534 — World tool host split (Linux parameters)

Mirror cycle 534. Origin: Android PR #370, merge
`f342236a2f2bed6162186dde506cda40664b8666`, head
`8cf88b1053f19635770ddf3263af9c4db66faa25`, base
`5486102b2ab66db7e2cfcf6103d881f7788db06b`, 17 files
+1056/-769 (exact via PAT `gh.py` pulls/370+files,
GH_LIMIT=1000000, uppercase). Contract only: Qt6 wiring,
base linux `.so`, and live grid are U-66/U-67 pending.
Base untouched; no WORK-QUEUE claim. Shared-core candidate
(routing table only) noted for U-67, not claimed.

## Origin semantics

- `WorldToolPresentationMode {NONE, DOCKED_VIEWPORT,
  MODAL_SHEET}`; `ActiveWorldTool.presentationMode` routes
  live visual editors (BODY_SHAPE, PHOTOTOOLS, EEP_EDITOR,
  POSER, BUILD_STUDIO) to docked, utility drawers
  (TOOLS_MENU, QUICK_PREFS, AO, VOICE_MIXER, RLVA_AUDIT,
  LOVENSE_CONTROL) to modal. 12 tools accounted for.
- Docked host: non-modal, no scrim, bottom overlay, width
  cap 560 (vs 480 HUD), bottom pad 12 (vs 72), max height
  `max(240, 0.56*viewport)`, top corners only, one 36x4
  drag pill, navigation-bar + IME padding. Upper viewport
  gestures pass to the renderer. Chat bar hidden docked.
- Both hosts gated: not zen, no pick, no snapshot preview.
- `ThemedToolPanel(embeddedInSheet)`: flat — no outer
  Surface/border/shadow/outer padding; keeps paneTitle,
  header/divider, focus requester, scrollableBody; close
  description override.
- Six drawers (QuickPrefs 440, AO 430, Phototools 440,
  Poser 460, BuildStudio 420, EepEditor 420) drop fixed
  caps, `scrollableBody=true`, accept `embeddedInSheet`.
  Collapse toggles (48dp) added Phototools/Poser/Build;
  BodyShape keeps `shape_sheet_toggle`, standalone height
  0.55 viewport, embedded host-bounded, single chrome.
- Embedded forwarding: Voice, RlvaAudit, Lovense,
  ToolsMenu, SharedMedia (+ all docked drawers).
- IME/nav padding: docked, modal, camera sheet, shared
  media; IME only: Places, system dialog. System dialog
  max height `max(240, 0.65*window)`, 480 if unknown.

## Linux translation (D-C534-1..7)

1. Exhaustive routing table; unknown ABI index fails
   closed to NONE (no host), never modal-by-default.
2. Single gate function for both hosts; exactly one host.
3. Geometry clamped to viewport; NaN/inf/<=0 viewport
   yields no layout instead of origin's 240 floor.
4. Embedded = exactly one chrome layer; blank close
   description falls back (origin keeps blank override).
5. Drawer registry pins former caps as removed, scrollable
   + embedded mandatory, toggle tags/target 48.
6. Insets recorded as Android facts; Linux equivalent is
   dock/dialog geometry vs panels + Qt input method —
   not faked. Expanded state is session-only; no new
   XDG key invented.
7. Docked = non-modal bottom `QDockWidget`, splitter
   resize, viewport above interactive, keyboard focus in
   dock, Esc returns focus to viewport, AT-SPI pane
   title. Modal = `QDialog`. Resizable desktop, keyboard-
   first; no bottom-sheet drag gesture copied.

## Defects / bundled work not copied

- 240 floor exceeding tiny viewports (dock + system
  dialog); NaN viewport behaviour undefined in origin.
- Blank `closeContentDescription` override leaves an
  unnamed close button (`?:` only catches null).
- Source-string contract tests (substring asserts) are
  brittle and prove no height/focus/expanded behaviour;
  Linux harness tests the pure decisions instead.
- SharedMediaSheet +489/-512 is mostly reformat churn
  bundled with the header change, obscuring review; only
  its embedded/IME semantics are mirrored here.
- Drag pill is decorative on desktop; splitter + toggle
  replace it. SnapshotPreview test-string update is
  Android-test-only, no Linux surface.

## Remainder / catch-up

Qt6 QDockWidget/QDialog wiring for the 11 tools, focus
restore, AT-SPI titles, splitter persistence decision,
base linux `.so`, live-grid leg — U-66/U-67 pending,
contract-only labelled. No PR #370 remainder beyond
live wiring.
