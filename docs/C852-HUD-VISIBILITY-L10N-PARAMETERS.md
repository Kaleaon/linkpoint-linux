# C852 — HUD visibility catalog l10n (Linux parameters)

Mirror cycle 852. Origin: Apple `a62d8259` s1682
"HUD visibility catalog x11 + localized labels"
(Android `2679861b` origin): 14 `hud_visibility_*`
keys x11 verbatim, typed keys,
`HudClusterVisibilityLabels.localized(in:)` with
per-field English degradation, QuickPrefs binds
the labels. Linux gap grep-verified: no
`hud_visibility_*` key in this tree. Newest
Android `81be326f..ac80038d` / Apple
`a62d8259..37661d65` origin deltas belong to the
origin legs; nothing guessed here.

Policy: `include/linkpoint_linux/HudVisibilityL10nPolicy.h`,
decisions D-C852-1..4. ABI+stub
`lp_c852_hudvisibility_*`.

## Linux translation

Qt6 desktop Quick Prefs `QGroupBox` of `QCheckBox`
cluster rows (mouse+keyboard; Tab order = fixed
cluster order), stable unlocalized objectNames,
AT-SPI title+summary per row, base
linuxX64/linuxArm64 C ABI. No SwiftUI surface
copied; widget mount is the Qt shell's (U-66).
Cluster visibility state itself stays with the
visibility-settings policy; this chunk is labels
only, and Show All's primary-only action
semantics are not re-owned here.

## Decisions

- D-C852-1 catalog: 14 keys x11, sorted KEY-only
  in `kKeys`; fields section, top-bar,
  movement-pad, action-cluster, bottom-chat-bar,
  minimap, performance (title+summary each) +
  show-all button. English seams byte-identical
  to the Android/Apple defaults ("2D HUD
  Visibility" … "Show All HUD").
- D-C852-2 per-field degradation: a
  caller-resolved value is trimmed; blank, the
  raw KEY itself, `%`-bearing, or control-bearing
  falls back to that field's English seam only —
  other fields keep localized values. Unknown
  locale degrades every field to English (the
  origin's missing-key path), never shows a raw
  key to the user.
- D-C852-3 row order: fixed cluster enum order
  (top, movement, action, bottom, minimap,
  performance), never sorted by localized title
  text (c851 defect class). Row objectName is
  unlocalized `hud_visibility_<cluster>` so
  AT-SPI/automation survive locale switches.
- D-C852-4 consumer: `resolveAll` counts
  resolves / degraded-fields / unknown-locale;
  teardown refuses.

## Verification

LIGHT only: strict `-Werror` ASan+UBSan policy
replica, `g++ -fsyntax-only` stub TU. No full
ctest/heavy build (deferred explicitly);
build_manifest + counts deferred (README stays
c797 328/76100; c798-c852 manifest catch-up
queued). Qt6/moc Quick Prefs mount + base .so
feed U-66 pending; arm64 CI pending; #776
untouched; parked D774+ untouched.

## Queued

HUD editor/cockpit gating, declutter,
BuildStudio/sale chips, AutoBugReporter/
clipboard, mic shell, caps onPollElapsed,
EEP/typed-reasons, object-detail, NoCapability,
GGX, MCP modal, minimap halos, gesture hotkeys,
voice-radar, chat-translation.
