# C768 — World overlay input gate (Linux)

Origin: Android 1597a3f7 "Fix WorldScreen.anyOverlayOpen
regression", in 9a2572b6..d413aeb6 (30c/130f; rest is
test-viewport/merges/plural-form/voice-race work).
Apple 6d4f54a8..6370ba86 is 2c/4f test-alignment only.
Supersedes the c582 ModalOverlayGating term list, which
lacked radial-profile / visual-lens / quick-buy targets.

- D-C768-1: 17 blocking terms (16 bool + modal-sheet
  tool): selectedPick, radialProfileTarget,
  sharedMediaTarget, visualLensTarget, quickBuyTarget,
  hudMenuOpen, hudEditLayoutMode, chatMiniFeedExpanded,
  showSnapshotPreview, capturing360,
  pendingTeleportPrompt, pendingChatCommandPrompt,
  groupInspector, parcelInspector, activeTeleport,
  activeError. Each alone gates locomotion. Linux:
  radial/visual-lens/quick-buy are modal QDialogs over
  the world window, never phone sheets.
- D-C768-2: excluded — docked-viewport tool,
  camControlsExpanded, buildStudioTarget,
  diagnosticPickMode never gate alone; the regressed
  any-tool/camera/build-studio rule is retired (kept
  only as legacyAnyOverlayOpen to prove the delta).
  Docked QDockWidget panes stay non-modal.
- D-C768-3: locomotion live iff worldActive &&
  viewportFocused && !textInputFocused &&
  !anyOverlayOpen; inactive world holds no gate;
  unknown tool index fails closed (modal).
- D-C768-4: Qt KEY-only status, polite AT-SPI, no
  focus steal, Esc order unchanged, counters/teardown,
  no XDG persistence of overlay state.

Defects not copied: source-substring assertions;
buildStudioTarget double-count; camera gating.

Pending: Qt6/moc world-window mount + base .so overlay
feed U-66; arm64 CI; #776 untouched.
