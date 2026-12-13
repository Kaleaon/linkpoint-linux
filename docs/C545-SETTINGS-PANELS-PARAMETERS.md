# C545 — Split Notifications / Connection settings panels + drawer shortcut (Linux)

Mirror cycle 545, Android PR #383 "Split Notifications and
Connection panels with drawer shortcut" (merge e6185205, head
412b42fd, base 28352ca3, 3 commits, 10 files +538/-249).
Contract: `include/linkpoint_linux/SettingsPanels.h`, harness
`tools/settings_panels_harness.cpp`, C545 ABI in
`include/linkpoint_base.h` + labelled stub. Credits c512/c536
BackgroundNotifications (four channels), c507 DisconnectOrdering
(auto-reconnect), c539 overlay/drawer, c544 LookPrimitives,
c510 focus ring.

## Decisions

- D-C545-1 Panel split: the seven non-graphics controls leave
  Graphics (which keeps `settings_keep_world_background_toggle`)
  for top-level Notifications (`settings_notifications_panel`)
  then Connection & Background (`settings_connection_panel`)
  panels, inserted in that order before graphics. All prior
  tags preserved.
- D-C545-2 Notifications: four category rows (Private IM, Group
  Chat, Local Chat, World Alerts), switch + channel-settings
  button each; channels/categories ensured registered before
  opening system settings, launch failure changes no state.
  Live subtitle "N of 4 channel(s) active".
- D-C545-3 Connection: auto-reconnect, keep-wifi and battery
  rows; subtitle "Auto-reconnect on/off · Battery
  Unrestricted/Optimized"; battery row opens the general power
  settings list, never a direct exemption request.
- D-C545-4 Power state read at creation, re-read on
  resume/window activation, unsubscribed on close; read failure
  is Unknown, distinct from Optimized.
- D-C545-5 Roles NOTIFICATIONS/CONNECTIVITY insert between
  APPEARANCE and GRAPHICS; accents exact per palette family
  (notifications extra.info, daylight/all tertiary;
  connectivity secondary, console-amber ok, daylight/all info).
  Icon + title always accompany colour.
- D-C545-6 Drawer gear (`notification_drawer_settings`, CD
  "Notification settings", ≥48 logical px, left of Close);
  tap closes drawer, sets the notifications scroll target,
  requests Settings, switches destination. A menu/keyboard path
  exists even without the gear handler.
- D-C545-7 One-shot scroll target resolved from the ordered
  panel-key list (never a hardcoded index), unknown key = no
  scroll, always consumed exactly once, generation-bound to its
  own Settings-open request.
- D-C545-8 Defects not copied (8): plural quantity = total so
  the singular form is unreachable; hardcoded scroll indices
  3/4; ungenerationed target scrolling a later manual open;
  gear silently absent with no fallback; channel/battery launch
  failures swallowed silently; battery read failure conflated
  with restricted; source-string contract tests; "distinct"
  accents shared with CONTROLS plus hardcoded English close CD.

## Linux parameters

Qt6 settings window (QScrollArea, ensureVisible on the target
panel), QToolButton gear, mouse + keyboard (Tab gear-before-
close, Enter/Space), AT-SPI roles/announcements, freedesktop
notification categories + desktop notification settings in place
of Android channels, UPower/logind power state in place of
battery optimisation, NetworkManager wakefulness for keep-wifi,
scroll target in memory only (never XDG). Contract-only: Qt6
wiring, base linux .so and live desktop leg pending U-66;
panel-ownership/scroll-target are base candidates, U-67 note
only.
