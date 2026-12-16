# C660 — Docked-pane reopen consumer (Linux)

Mirror cycle 660. Queued parity, no new origin landing
(heads base `4fa5741c`, Android `b985a099`, pc
`6f4f6963`, Apple `59f47d78`, mac `175a7029`, linux
`63aca5dc`, design `3435f548`). Typed profile notice
already landed in c631; the next queued item is the
c659 reopen-chip consumer follow-up.

## Gap

c659 landed `DockedPaneReopenPolicy` contract-only:
no Qt call site consumed it, so a collapsed dock
still had no way back except the View menu.

## Decisions

- **D-C660-1 Dock descriptors.** Only the two docks
  `main.cpp` creates are reopenable:
  `world_tools_dock` → `Pane::Objects`,
  `friends_dock` → `Pane::People`. The chip label is
  the dock title the user saw ("World tools" /
  "Friends", in their catalogue domains), not the
  canonical c659 pane label ("Objects" / "People").
  Unknown object names/panes resolve to nothing —
  never a default pane.
- **D-C660-2 Collapse classification.**
  `visibilityChanged(false)` retains the pane only
  when the main window is visible and no tabified
  sibling is showing (tab-hidden and window-hidden
  are not collapses). A visibility gain clears the
  retained pane only for the same pane (View-menu
  reopen), so no stale chip survives.
- **D-C660-3 Facts derivation.** `cockpitDocked` is
  the collapsed dock's own docked state (not
  floating); with nothing collapsed it is "any
  reopenable dock docked", keeping the verdict
  `HiddenNoCollapsedPane`. Handler is the reopen
  action's existence. No zen owner exists in this
  shell yet, so zen is fed `false` explicitly —
  never inferred from fullscreen/minimized.
- **D-C660-4 Activation.** Only `Shown` + descriptor
  + currently-hidden dock activates: consume exactly
  once, then show + raise + move keyboard focus into
  the dock. An already-visible dock clears stale
  retention without stealing focus. Presentation
  follows c659 (48px, `world_cockpit_reopen_button`,
  hidden carries no stale name) with per-field
  notify; language change force-reprojects label and
  accessibility name.

## Linux parameters

`QToolBar` (`world_cockpit_reopen_toolbar`, immovable)
+ `QAction`/`QToolButton` in the main window,
keyboard-focusable (`StrongFocus`), AT-SPI name =
"Reopen <dock title> pane" via `lpTr`. Desktop
mouse/keyboard translation of c659, not a copy.
Qt6/moc compile and the real base `.so` are U-66
pending, labelled; arm64 full suite CI pending;
#776 untouched.
