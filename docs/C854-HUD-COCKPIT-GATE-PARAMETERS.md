# C854 — HUD cockpit gate + restore chip (Linux parameters)

Mirror cycle 854. Origin: Apple `86cf037f` s1686
"live HUD cockpit gate wiring + restore chip"
(gate policy iOS c853, settings c850 `8bffcf9c`,
Android `2679861b` origin). The QuickPrefs
HUD-visibility toggles (c852 labels on Linux)
changed nothing live; this closes that gap as a
policy seam. Newest Android `96b394e3..eb3506e4`
(source pins, phototools/gestures density,
benchmark sampling) has no bounded Linux facet
here — queued, not guessed. Linux gap
grep-verified: c852 labels only, no
`HudCockpitGate` / `restore_chip` / `hud_show_*`
settings in this tree.

Policy: `include/linkpoint_linux/HudCockpitGatePolicy.h`,
decisions D-C854-1..4. ABI+stub
`lp_c854_hudcockpitgate_*`.

## Linux translation

Qt6 desktop (mouse+keyboard): settings persisted
via QSettings under the origin key names
verbatim; the gate plan drives
`QWidget::setVisible` on the cluster mounts
(top essentials bar, movement pad, action
cluster, bottom chat bar, performance overlay).
Restore chip is a focusable `QPushButton` in the
top row — Tab-reachable, Enter/Space activates,
32 logical-px height floor (pointer+keyboard
target, not the iOS 44 pt touch floor) —
objectName `world_hud_restore_chip`, AT-SPI name
is the c852 show-all label. Base
linuxX64/linuxArm64 C ABI. No SwiftUI surface
copied; widget mount is the Qt shell's (U-66).
Hidden clusters never shrink window chrome.

## Decisions

- D-C854-1 settings: 8 flags; primaries default
  visible, opt-ins (Mini-Map, performance
  monitor, render stats, lag meter) default
  hidden. Keys verbatim: `hud_show_*` (4 new) +
  legacy `minimap_visible`,
  `performance_monitor_enabled`,
  `show_render_stats`, `show_lag_meter`. Decode:
  missing key → default, stored false honoured.
  Performance overlays = monitor || stats || lag;
  enabling the toggle turns render stats on only
  when none is on, disabling clears all three.
- D-C854-2 gate plan (zen-first): zen hides every
  cluster and the chip, `hiddenPrimaryCount`
  still reported. Outside zen each cluster
  follows its flag; a pick suppresses only the
  bottom chat bar and never counts as a hidden
  primary. MiniMap/performance plan values pass
  through (no live minimap mount to gate yet —
  disclosed origin gap kept).
- D-C854-3 restore chip: visible iff a primary is
  flag-hidden outside zen and not
  snapshot-suppressed. Label is the c852
  `hud_visibility_show_all_button` string, no new
  catalog keys. Restore == Show All: primaries
  back, opt-ins preserved. Drawers, Landmark bar,
  seated Stand band stay zen-gated only and never
  raise the chip.
- D-C854-4 consumer: `Policy` counts
  plans/zen-plans/chip-shown/restores; teardown
  refuses plan/restore.

## Verification

Light only (disk 60G, no downloads): strict
`-Werror` ASan+UBSan policy replica; `g++
-fsyntax-only` stub TU. No full ctest/heavy
build (deferred); build_manifest + counts
deferred (README stays c797, c798-c854 manifest
catch-up queued). Qt6/moc cockpit mount + base
.so feed U-66 pending; arm64 CI pending; #776
untouched; parked D774+ untouched.
