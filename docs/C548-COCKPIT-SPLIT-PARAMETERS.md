# C548 — Split cockpit routing, badges, voice status, shell chrome (Linux)

Mirror cycle 548, Android PR #353 "Fix split cockpit routing,
badges, voice status, and shell chrome" (merge 685a4ab4, head
bc7d1fff, base bfc2a50d, 9 files +280/-15). Contract:
`include/linkpoint_linux/CockpitSplit.h`, harness
`tools/cockpit_split_harness.cpp`, C548 ABI in
`include/linkpoint_base.h` + labelled stub. Credits c434 badge
cap, c348 navchrome, c346/c347 worldscreen, c526/c546 voice.

## Decisions

- D-C548-1 Constants exact: wide breakpoint 840dp, reopen min
  48x48dp / 8dp padding, badge min 16dp / padding 4x1dp /
  9sp on 11sp, pane padding 10dp, voice button min 48dp /
  22dp icon / 1dp border / 2dp end padding, sheet padding
  12dp horizontal / 24dp bottom; tags `split_cockpit_expand`,
  `topbar_voice_status_button`, `topbar_voice_status_menu_item`,
  `topbar_voice_controls_sheet`, `shell_pipboy_telemetry_bar`;
  strings "Cockpit", "Open split-screen cockpit",
  "Voice controls", "Voice (%1$s)".
- D-C548-2 Routing: SEARCH -> GridSearchScreen, OBJECTS ->
  AreaSearchPanel (padded), PEOPLE/INVENTORY/MAP/OUTFITS/
  VOICE/PARCEL/SOUND unchanged. World area-search chip opens
  OBJECTS when docked with a callback, else `AREA_SEARCH`.
- D-C548-3 Badges: CHAT/PEOPLE map from tab badges, others and
  missing are 0, negatives clamp to 0. Label hidden at 0,
  capped `99+`; plural unread state description only above 0;
  selected primary tone vs primary-container; badge pill is
  decorative, the tab carries the AT-SPI description.
  ThemedHudChip trailing slot is optional and after the label.
- D-C548-4 Reopen: shown only when not zen, width >= 840dp and
  cockpit disabled; themed chip with label + a11y name, click
  enables. Linux: QDockWidget toggleViewAction in View menu +
  toolbar, QSplitter-resizable cockpit beside the viewport.
- D-C548-5 Voice label precedence: idle/closed, joining,
  leaving, error; connected: active call label (non-blank) >
  moderator-muted > listen-only > PTT-inactive > live speaker
  count > muted > live. Icon: connecting GraphicEq, connected
  MicOff when any mute fact holds, else Call with a call label,
  else Mic, otherwise RecordVoiceOver. Live tone only when
  connected and unmuted (PTT active if enabled); failed tone
  on FAILED; neutral otherwise.
- D-C548-6 Header placement: no host means no button, menu
  entry or sheet. Expanded header shows the inline button only;
  collapsed header shows the overflow "Voice (%1$s)" entry
  only — never both. Either opens voice controls; dismiss or
  host loss closes them.
- D-C548-7 Shell chrome: PipBoy telemetry bar survives wide
  windows (`hideBottomBarOnWide=false`), hiding only for input
  overlay/zen. Win95 menu text flexes (weight 1) and
  ellipsizes on one line; header actions keep their width.
  Linux: QMenuBar/QToolBar stretch with elided menu label.
- D-C548-8 Linux shell: dock tabs with badge pills, header
  QToolBar voice action + overflow QMenu, voice controls as
  dockable panel/dialog, keyboard focus order through tabs and
  header, one AT-SPI announcement from the owner window.

## Defects not copied (8)

Negative badge counts flowing into plural formatting; active
call label masking mic/listen/mod/PTT mute in both label and
icon; overflow voice entry duplicated beside the visible inline
button; voice sheet state surviving host loss / process death
via rememberSaveable; badge label capped at 99+ while the
state description speaks the raw count with no reconciliation
note; trailing badge slot with no spacing/overflow guard in a
narrow dock tab strip; SEARCH losing the 10dp pane padding its
sibling panes keep, with no stated reason; telemetry bar forced
visible on wide screens even in zen/fullscreen.

## Pending

Qt6 wiring (QDockWidget/QSplitter/QTabBar/QToolBar/AT-SPI),
base linuxX64/linuxArm64 .so and live grid proof are U-66
pending; this is a labelled contract only. Cockpit/badge/voice
policy is a base candidate (U-67 note only, base untouched).
