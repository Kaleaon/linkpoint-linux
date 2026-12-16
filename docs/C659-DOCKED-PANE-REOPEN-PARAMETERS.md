# C659 — Docked-pane reopen parameters (Linux)

Mirror cycle 659. Target: Apple `780fb054..9634949a`
(2 commits / 2 files, exact via PAT compare).

## What Apple landed

- s1371: the reopen-pane call site called
  `SplitCockpitHeaderPolicy.reopenPlan(cockpitDocked:collapsed:)`,
  which does not exist — that policy is the split-cockpit
  **expand chip** (`isZen/availableWidth/cockpitEnabled`).
  The button reopens a collapsed docked pane, so it now
  gates on the host's own props:
  `!zen && cockpitDocked && reopenPane != nil && handler`.
  Label is the pane's own label, accessibility label
  `Reopen <label> pane`, min target 48pt, identifier
  `world_cockpit_reopen_button`, and activation passes
  the collapsed pane itself (the old `reopenPane ?? .chat`
  default is gone).
- s1372: language/lod store cluster gated on
  `!SWIFT_PACKAGE` — Apple build-system only, nothing
  to mirror.

## Linux gap

c548 landed only the expand chip
(`reopenShown(!zen && width>=840 && !cockpitEnabled)`);
no collapsed-docked-pane reopen contract existed.

## Decisions

- **D-C659-1** Pane labels + catalogue source text:
  label is the pane's own label; accessibility label
  via `cockpit.reopen.accessibility_format`
  ("Reopen %1 pane"); unknown keys render empty.
- **D-C659-2** Typed gating verdict in Apple `&&`
  order: `Shown / HiddenZen / HiddenNotDocked /
  HiddenNoCollapsedPane / HiddenNoHandler`. A missing
  collapsed pane is never defaulted to Chat. Expand
  chip and docked reopen are mutually exclusive.
- **D-C659-3** Retained state: collapse retains the
  pane across zen/dock/handler loss; only a `Shown`
  activation consumes it, exactly once, returning the
  pane itself. Re-collapsing replaces.
- **D-C659-4** Presentation + notify plan: label/a11y
  empty unless `Shown` (no stale pane name in AT-SPI);
  48px min target; per-field notify only.

## Linux parameters

Desktop mouse/keyboard translation, not a copy:
`QAction` + toolbar button in the main window,
keyboard-focusable in tab order, AT-SPI name =
accessibility label, activation shows/raises the
`QDockWidget` and moves focus into it. Contract only:
Qt6/moc compile and the real base `.so` are U-66
pending, labelled; arm64 full suite CI pending;
#776 untouched.
