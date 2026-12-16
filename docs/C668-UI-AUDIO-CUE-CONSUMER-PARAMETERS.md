# C668 — UI audio cue consumer (Linux parameters)

Mirror cycle 668. Origin: Apple `39597f27..08918c75` is one
commit (s1385, ungate dispatcher/chat apply verbs from UIKit
to `!SWIFT_PACKAGE`) — a build-system gate only, no genuine
contract to mirror. Queued parity instead: the consumer for
the c667 `UiAudioCuePolicy`, whose performer sat
`[[maybe_unused]]` in `main.cpp` with no routing, no settings
surface, and no sink distinction. Policy:
`include/linkpoint_linux/UiAudioCueConsumerPolicy.h`.

## Decisions

- **D-C668-1 event routing.** `QDockWidget::visibilityChanged`
  owns the drawer cue: close button, View-menu `toggleViewAction`
  and the c660 reopen chip all funnel through visibility, so one
  gesture sounds exactly once and the causing action's own
  button_tap is suppressed (`routeSurfaceAction`). Tab-hidden /
  window-hidden losses are churn — neither cue nor gate sync,
  the pane is still logically open (c660 classification).
  Programmatic/restore/teardown visibility syncs the gate
  silently. Only `world_tools_dock` / `friends_dock` are known
  surfaces; unknown object names never default. Plain actions
  route `button_tap`; toggles route by next state (mute
  inverted, c667); tab/filter selections cue only on an actual
  user change, seeded/programmatic sets are silent, and the
  action is always delivered. Keyboard activation carries the
  same semantic cue as a mouse click (desktop, no haptics).
- **D-C668-2 settings persistence.** Strict v1 encoding
  `v1:m=<0|1>,u=<0|1>,i=<0|1>` under QSettings key
  `audio/ui_cues` (XDG config). Corrupt/foreign text decodes
  to no value and defaults stand — never a partial guess.
  Settings-menu checkable actions `audio_master_mute`,
  `audio_ui_sounds`, `audio_ui_interaction_sounds`; the
  interaction action is enabled iff `effectiveUiOn` (c667).
  User `triggered(bool)` only — programmatic `setChecked`
  projection never cues.
- **D-C668-3 sink lifecycle.** One channel per audible cue
  (`:/linkpoint/ui/<cue>.wav` resource names): same-cue
  retrigger restarts and counts, different cues overlap.
  Load completion is generation-guarded; `markUnavailable`
  invalidates a stale ready and clears playing state. Until
  a real QSoundEffect sink marks ready (U-66), requests count
  **unavailable** — distinct from settings suppression and
  never counted performed. Nothing sounds yet, labelled.
- **D-C668-4 consumer aggregate.** Owns the c667 performer,
  per-dock gates (seeded silently at startup/restore; the
  tabified friends dock seeds open), tab/filter memory, sink,
  and routed/unavailable/silent counters (suppression counted
  by the performer). Gate-travel settings cues keep c667
  semantics through the sink check. Teardown resets gates and
  selection and drops the sink, cueing nothing.

## Wiring (main.cpp)

Consumer constructed after QSettings, settings restored;
dock visibility connected after the c661 restore (gates seeded
from the reopen stack, restore hides never cue); language
action routes `button_tap`; experimental-engine user toggle
routes toggle_on/off; Settings actions created with the
settings menu, projected and persisted on every change,
retitled on language change.

## Pending (honest, not faked)

Qt6/moc compile of the wiring; QSoundEffect playback + cue
assets and the base .so audio-settings feed (U-66) — sink
starts Unavailable; arm64 full-suite CI; #776 untouched.
