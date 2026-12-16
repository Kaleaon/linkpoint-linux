# C671 — UI audio cue volume (Linux parameters)

Mirror cycle 671. Origin: queued parity, next cue/snooze
consumer slice after c670 `GroupSnoozeLifecyclePolicy`
(63254014+d049204b); no new origin landing. Audit gap: no cue
volume existed anywhere — c667 settings are mute/ui/interaction
booleans only, the c668 sink `start()` carries no gain, no
slider/menu projection, no preview semantics, and a zero level
was indistinguishable from master mute. Policy:
`include/linkpoint_linux/UiAudioCueVolumePolicy.h`, wrapping
the c668 consumer (which gains a `volumeAudible` gate +
`SuppressedByVolume` verdict + `routeCue` verb; default
audible, c668 behaviour otherwise unchanged).

## Decisions

- **D-C671-1 volume model.** Percent 0..100 (QSlider int),
  default 80, keyboard step 5, linear gain permille
  (percent × 10) for the sink channel. Fractional levels
  convert by rounding; NaN/infinity is refused, never
  clamped into a guess. Zero percent is its own state, NOT
  master mute: c667 settings are untouched, unmuting never
  resurrects a zero level, cues at zero count
  suppressed-by-volume — distinct from settings suppression
  and sink-unavailable. Buckets zero/low/medium/high with
  catalogue keys `audio.cue_volume.*`.
- **D-C671-2 persistence.** Strict v1 `v1:vol=N` under its own
  XDG/QSettings key `audio/ui_cue_volume`; corrupt/foreign
  text (leading zeros, >100, trailing junk) decodes to no
  value and the caller keeps the default. The c668
  `audio/ui_cues` v1 value is not extended, so a build
  without volume still reads its settings exactly.
- **D-C671-3 gain application + preview.** The aggregate
  keeps the consumer's volume gate in sync, so every routed
  cue (dock visibility, plain action, toggle, selection,
  gate travel) is suppressed-by-volume at zero without
  touching settings or starting the sink. Adjusting previews
  exactly once per commit: drag intermediates never sound, a
  commit back at the starting level is silent, a keyboard
  step is its own commit (a step clamped at an end stays
  silent). The preview is a `SelectionTick` routed through
  the consumer, so settings suppression and sink
  unavailability stay honestly distinct. Cues already
  playing are named by the re-gain plan for in-place gain
  update; `None` never appears.
- **D-C671-4 slider projection.** Slider enabled iff UI
  sounds are on; master mute does NOT disable it (setting a
  level before unmuting is legitimate) but the projection
  reports the preview would not sound while muted. Step
  affordances disable at their end of the range. Object
  name `audio_cue_volume_slider`. Teardown silences the
  consumer and abandons any uncommitted drag; the committed
  (persisted) level is retained, never reset.

## Wiring (main.cpp)

`VolumeConsumer` replaces the bare c668 consumer (c668
construction pin moved; routing call sites unchanged, they
forward). Level restored from XDG at startup; Settings-menu
`QSlider` (via `QWidgetAction`) drags silently, release
commits + previews once + persists; projection sets
value/enabled under a signal blocker, never cueing.
QSoundEffect gain playback is U-66 pending — sink starts
Unavailable, previews counted unavailable, never faked.

## Pending (honest, not faked)

Qt6/moc compile; QSoundEffect/base .so audio-settings feed
(U-66, nothing sounds yet); arm64 full-suite CI; #776
untouched.
