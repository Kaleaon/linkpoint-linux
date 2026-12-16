# C673 — Places switch rows (Linux parameters)

Mirror cycle 673. Origin: Linkpoint-Android
`57444d6d..d70978d5` (37 commits / 102 files, exact via PAT
compare). The Places-drawer delta (`788d323f`, shared audio
controls adoption) replaced PlacesDrawer's two hand-rolled
switch rows with the shared `ThemedSwitchRow`:

- favorites-bar visibility toggle
  (`places_favorites_bar_switch`, host-owned
  `showFavoritesBar`, label
  `world_places_favorites_bar_toggle`);
- create-landmark pin-to-favorites toggle
  (`places_create_landmark_pin_switch`, dialog-local draft
  `createPinToFavorites`, label
  `world_map_bookmark_pin_to_favorites`).

Each was previously a `Row.toggleable(role = Role.Switch)`
wrapping a `ThemedSwitch(onCheckedChange = null)` — the null
existed so the row and the switch could not both toggle.
Base `4e6fe177` is a rigging/bounds helper extraction with
no shell contract; nothing mirrors from it.

Linux gap was real: no Places switch-row policy and no
shared switch-row owner existed, so a Qt Places panel would
hand-roll both rows again.

## Decisions

- **D-C673-1 descriptors.** Both rows are instances of one
  shared row: 48px minimum height (Android's 48dp),
  AT-SPI switch role, same activation semantics. Only
  object name, label key
  (`world.places.favorites_bar_toggle`,
  `world.map.bookmark_pin_to_favorites`), and ownership
  (host-owned vs draft-local) differ. Unknown row kinds
  never default to a real row; presentation is empty.
  Favorites-bar visibility keeps Android's rule verbatim:
  `!zen && pref && (!rlva || canTeleportLandmark)` — it
  gates the bar, not the toggle row.
- **D-C673-2 single activation owner.** Row click, switch
  click, Space, and Enter funnel through one toggle path.
  Events carrying the same gesture token as the last
  accepted gesture are one physical gesture seen by two
  widgets and are suppressed — a click on the switch inside
  the row toggles exactly once. Programmatic sync never
  toggles and never cues, even on a disabled row; disabled
  rows refuse user activation. Cue direction follows c667:
  on = ToggleOn, off = ToggleOff, exactly once.
- **D-C673-3 pin draft lifecycle.** Opening the
  create-landmark dialog resets the draft to the caller's
  pin default (Android assigns `pinDefault` on every open);
  toggling edits only the draft and emits no host intent;
  create consumes the draft once, cancel discards it, and
  the next open resets again. Toggling while the dialog is
  closed is refused.
- **D-C673-4 consumer aggregate.** `PlacesSwitchRows` owns
  both rows: favorites toggles emit host intent (persisted
  pref), pin edits stay local, counters feed the status
  line (`world.places.switch_rows_status`), teardown
  silences both rows.

## Qt consumption (pending, U-66)

A Qt Places panel builds both rows from
`presentationFor()` (object name, label key, 48px height,
checked/enabled), routes `QCheckBox`/row mouse and
keyboard activation through `activate()` with a per-gesture
token, applies host state via `sync()`, and forwards
`intentEmitted` favorites changes to the persisted pref.
Qt6/moc compile, the Qt Places panel, QSoundEffect cue
playback, and the base .so landmark feed are U-66 pending,
labelled — no call site is faked. Arm64 full-suite CI
pending. #776 untouched.
