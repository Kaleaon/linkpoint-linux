# C674 — Precision slider + studio undo/redo (Linux parameters)

Mirror cycle 674. Origin: Linkpoint-Android
`d70978d5..1038eb43` (106 commits / 196 files, exact via PAT
compare); genuine delta `b02a3d8987` "feat(ui): add precision
slider controls and 50-step studio undo/redo".

## What Android landed

- `AccessibleControls`: precision sliders get flanking 48dp
  `-`/`+` micro-steppers, a tappable value pill opening a
  numeric-entry dialog, and double-tap reset to default.
  `stepPrecisionSliderValue` clamps, then snaps to the step
  grid anchored at the range start. Stepper enablement uses
  a 1e-5 bound epsilon. Numeric entry carries a display
  scale (fraction as percent), 0 decimals when scale>=100 or
  display span>=20 else 2, comma decimal accepted, parsed
  value divided by scale and clamped.
- `EditHistoryStack<T>`: DEFAULT_CAPACITY 50 undo
  transitions, capacity+1 snapshots including baseline,
  oldest evicted past capacity, redo branch truncated on
  push, consecutive duplicates ignored,
  `recordTransition(before, after)` seeds the baseline.
  Wired into BodyShape, Build and Poser studios with
  undo/redo header actions.

## Linux translation (not a copy)

Desktop keyboard/mouse, Qt 6 + Vulkan over the base
linuxX64/linuxArm64 C ABI (`PrecisionSliderPolicy.h`,
D-C674-1..4):

- D1 step/clamp/snap + stepper enablement (48px steppers,
  Left/Right micro-step, PgUp/PgDn coarse in the Qt shell).
- D2 numeric entry for the QDoubleSpinBox value pill:
  scale/decimals/comma/clamp-reported; invalid text refused,
  never silently 0.
- D3 `EditHistory`: Android stack semantics exactly for
  scalar studio values; capacity <1 refused inertly instead
  of crashing the shell.
- D4 `PrecisionSlider` consumer: discrete edits record a
  transition, a drag records ONE transition on release,
  reset-to-default is undoable and a no-op at default,
  undo/redo projection feeds Ctrl+Z / Ctrl+Shift+Z
  (Ctrl+Y alias) header actions.

## Pending, labelled

Qt6/moc compile, the Qt studio panels, and the base .so
studio feed are U-66 pending — this is policy/contract, no
live parity claimed. arm64 full-suite CI pending. #776
untouched. Disk below the 55 GB floor: source-only, no
downloads.
