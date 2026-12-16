# C661 — Docked-pane reopen lifecycle (Linux)

Mirror cycle 661. Queued parity, no new origin landing
(heads base `4fa5741c`, Android `b985a099`, pc
`6f4f6963`, Apple `7bb1d996`, mac `4022f785`, linux
`7bad407d`, design `3435f548`).

## Gap

c660 wired the reopen chip with a single retained
pane, an always-present toolbar, no keyboard path,
and no persistence. Collapsing both docks overwrote
the first collapse; the empty toolbar row ate space
whenever the chip hid; keyboard-first users had no
shortcut; restart forgot the collapsed layout.

## Decisions

- **D-C661-1 MRU collapse stack.** Only panes with a
  Linux dock descriptor enter (never a guessed pane).
  Most-recent collapse is the chip; reopening or
  clearing it reveals the next collapsed pane.
  Re-collapsing moves a pane to the top; clearing a
  non-top pane (View-menu reopen) removes just it.
  Bounded by the dock count (2).
- **D-C661-2 Toolbar + shortcut gating.** The toolbar
  row exists only while the chip is shown — no empty
  row. `Ctrl+Shift+O` (reOpen) binds via
  `QAction::setShortcut`, never embedded in a
  translated string, and is enabled exactly while
  the chip is shown so it can never fire stale.
- **D-C661-3 Persistence (XDG/QSettings).** Key
  `cockpit/reopen_collapsed_stack`, versioned strict
  encoding `v1:people,objects` (top first). Unknown
  tokens, duplicates, empty tokens, wrong version,
  or oversize decode empty with `ok=false` — a
  corrupt value never invents a collapse.
- **D-C661-4 Restore plan.** Persisted collapses hide
  their dock at startup and stay retained; missing/
  floating docks drop (counted, re-persisted). Restore
  hides are guarded so they do not re-enter collapse
  classification. Revealing the next chip after a
  reopen never steals focus from the reopened dock.

## Linux parameters

Resizable desktop window, keyboard-first
(`Ctrl+Shift+O`, StrongFocus chip), XDG config via
QSettings. Translation of c659/c660, not a copy.
Qt6/moc compile and the real base `.so` are U-66
pending, labelled; arm64 full suite CI pending;
#776 untouched.
