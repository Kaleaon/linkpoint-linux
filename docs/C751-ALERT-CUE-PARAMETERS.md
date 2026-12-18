# C751 — Alert cue (Linux parameters)

Mirror cycle 751. Origin: Apple `a11b8a61`
(session 1509, alert cue), queued since c745 as the
next cue seam after the c750 keyword cue. The
`alert` effect itself landed on Linux at c740; this
chunk is the missing shell decision for one
alert-feedback request. Translated, not copied:
Qt6 desktop, mouse+keyboard, multi-window panes
over the base linuxX64/linuxArm64 C ABI. No
protocol behaviour invented; alert requests and
mute/gate state arrive from base/settings.

## Decisions

- **D-C751-1 decision + master mute.** An
  alert-feedback request cues the `alert` effect
  unless master-muted. The mute check lives in
  this decision because the c740 player gate
  deliberately excludes master mute (interaction
  cues); a master-muted user hears no alert cue
  and no fallback.
- **D-C751-2 replace, never layer.** The plan is
  exactly one of silent or the alert effect. The
  desktop system bell / freedesktop alert sound is
  never played, alone or under the effect;
  gated-off or muted is simply silent. The visual
  alert surface is unchanged either way (desktop
  analogue of Apple's unchanged haptic).
- **D-C751-3 downstream gate intact.** The
  decision does not bypass the c740 gate: UI
  sounds off, UI gain below 0.001 (NaN included),
  or cooldown still running each keep it silent;
  a refused cue stamps no cooldown.
- **D-C751-4 consumer.** Qt objectName +
  localization KEY only (`alert_cue_status` /
  `shell.sound.alert_cue_status`), polite AT-SPI,
  no focus steal; counters cued/muted/gated;
  teardown refuses.

## Defects not copied

System bell layered under or substituted for the
effect; master mute ignored because the player
gate excludes it; decision bypassing
UI-sounds/gain/cooldown; visual alert coupled to
the cue; English literals.

## Pending (U-66)

Qt6/moc alert-surface mount, base .so alert-feed
and catalogue keys are contract-only until the
base C ABI exports them. arm64 full suite CI
pending. #776 untouched.
