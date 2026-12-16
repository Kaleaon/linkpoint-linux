# C667 — UI audio cue semantics (Linux parameters)

Mirror cycle 667. Origin: Android `57b49fe2..228613a3`
(3 commits / 9 files, exact via PAT compare) —
`f7185b45` "Fix drawer close, mute, and control UI audio
cues" (PR #1083) plus merges. Linux had no UI audio cue
policy or performer at all; this lands the contract in
Qt desktop parameters. Header:
`include/linkpoint_linux/UiAudioCuePolicy.h`.

## Decisions

- **D-C667-1 semantic cues + toggle direction.** One cue
  per user action, named by meaning (`button_tap`,
  `selection_tick`, `tab_switch`, `toggle_on`,
  `toggle_off`, `drawer_open`, `drawer_close`), not by
  widget. Toggle direction follows the next state,
  inverted for mute-like controls: muting falls
  (`toggle_off`), unmuting rises (`toggle_on`); DND/zen
  follow their next state. Plain command affordances
  (notification bell, drawer settings) emit one
  `button_tap`. Keyboard activation carries the same
  semantic cue as a mouse click; desktop has no haptics.
- **D-C667-2 exactly-once surface cues.** A drawer/dock/
  modal close affordance is not a button tap — the host
  emits the single semantic `drawer_close` (Android:
  `playCloseSound=false` on the button, zero `BUTTON_TAP`
  double). `SurfaceCueGate` per surface makes open/close
  exactly-once: duplicate requests (double click, Esc +
  close button, Qt visibility churn) are silent and
  transition nothing; teardown `reset()` emits nothing.
- **D-C667-3 selection only on change.** Filters emit
  `selection_tick`, tabs `tab_switch`, only when the
  selection actually changes; re-selecting is silent.
  The action is still delivered — only the cue is
  suppressed.
- **D-C667-4 settings + performer.** The
  interaction-cues switch is enabled iff the UI sound
  path is effective (Android: `uiSoundsOn` off disables
  it; Linux also treats master mute as ineffective).
  `Performer` suppresses and counts cues while gated
  off; `None` is never performed or counted. Gate
  toggles are audible in the direction of travel
  (falling cue while the path is still open, rising cue
  once open; mute falls, unmute rises). `src/main.cpp`
  constructs the performer.

## Pending (labelled, not faked)

Qt6/moc compile of the main.cpp wiring; QSoundEffect
playback of the planned cues and the real base .so
audio-settings feed (U-66 contract-only — the performer
is an injected sink, nothing sounds yet, no live parity
claimed); arm64 full-suite CI. #776 untouched.
