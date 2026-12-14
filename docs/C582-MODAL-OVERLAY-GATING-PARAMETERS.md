# C582 — Modal overlay gating (mirror cycle 582)

Target: Android PR #645, merge
`906752ac59808d556857972eed1b54d83dc83da7`, head
`f96e0097ce5ba29f343bb80caf41631d01c61a1d`, base
`e0929e22a441adff029bda546979da04e0205bbb`, 4 files
+133/−4, read exact via PAT `gh.py` pulls/645+files and
`WorldScreen.kt` at the merge. The range
`e63c6fe3..906752ac` also carries PR #619 (login draft) —
queued separately, not mirrored here. Not shipped: latest
Android release v2.0.0.574 targets `ae322363`, predating
#645.

Contract: `include/linkpoint_linux/ModalOverlayGating.h`
(D-C582-1..8), harness `modal_overlay_gating_harness`
(218 checks). Qt6 wiring + base linux .so live wiring
pending (U-66), contract-only, labelled.

## Semantics

- Tool table exact: modal sheet (5) TOOLS_MENU,
  VOICE_MIXER, RLVA_AUDIT, LOVENSE_CONTROL,
  AVATAR_HEALTH; docked viewport (7) QUICK_PREFS, AO,
  PHOTOTOOLS, EEP_EDITOR, POSER, BODY_SHAPE,
  BUILD_STUDIO. AVATAR_HEALTH is new to Linux (c569's
  table had 4 modal tools and no AvatarHealth).
- `anyOverlayOpen` = 13 blocking terms (selectedPick,
  sharedMedia, hudMenu, hudEditLayout, chatMiniFeed,
  snapshotPreview, capturing360, pendingTeleportPrompt,
  pendingChatCommandPrompt, groupInspector,
  parcelInspector, activeTeleport, activeError) OR a
  modal-sheet tool. Docked tools, Camera Controls
  (`camControlsExpanded`), diagnostic pick mode and the
  hover popover are excluded — the retired rule (any tool
  open or camera expanded) froze locomotion behind
  non-modal panels.
- Propagation: `overlayOpen = isActive ? anyOverlayOpen
  : false`; an inactive world never holds the gate.
- Hardware locomotion (keyboard W/A/S/D/E/C, F fly,
  Shift+Ctrl+S sit, gamepad stick/A) lives iff
  worldActive && viewportFocused && !textInputFocused &&
  !overlayOpen. Docked/Camera panels alone change
  nothing. Gate closing clears held axes; clicking the
  viewport restores focus with the panel still open.
- Viewport unfocused: Tab/Shift+Tab/Enter/Space/Escape/
  arrows pass to the focused panel. Text-field focus
  suppresses keyboard and gamepad world bindings.
- Esc dismissal order unchanged (diagnostic, hud-edit,
  hover, hud-menu, camera, shared-media, pick, tool):
  non-gating panels are still dismissible, focus returns
  to the invoker.

## Linux parameters

Modal tools are `QDialog`s; docked tools and Camera
Controls are non-modal `QDockWidget`/`QSplitter` panes
(no scrim, viewport interactive, tear-off allowed) —
never a bottom sheet. Viewport widget `StrongFocus` +
click-to-focus; panels keep their own Tab order; AT-SPI
roles unchanged; overlay state is session-only, nothing
persisted to XDG config.

## Defects not copied

Android locks the rule with source-substring assertions
(brittle to formatting/renaming); Linux pins the semantic
table and gate. Unknown tool index fails closed (modal)
instead of silently non-modal. Non-finite axes sanitize
to 0. Gate transitions clear axes once, not per frame.
