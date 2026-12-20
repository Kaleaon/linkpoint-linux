# C831 — Auto-Pilot announcement l10n (Linux parameters)

Origin: queued Android `c8457b5f` (in the `89689b88` range; localize
Auto-Pilot TalkBack announcements + waypoint-strip active text, 7 keys
×11; iOS `baffc1eb` landed it in c830). The newest c831 deltas carry no
Linux facet: Android `a1be594d..d3a5be0e` is a Kotlin placeholder-escape
fix, Apple `baffc1eb..855beeec` is the transcript facet landed in c830.
Linux gap: `SystemDialog` chipLabel hardcodes English Following/Walking,
with no announcement keys or transition tracker.

Linux translation: Qt 6 desktop minimap/waypoint strip (mouse + keyboard,
resizable multi-window), AT-SPI polite live announcement under the stable
unlocalized objectName `autopilot_status_banner`, Filament/Vulkan over
the base linuxX64/linuxArm64 C ABI. No TalkBack or Compose parameter is
copied.

- D-C831-1: Idle → key `autopilot:idle`, inactive, stopped label.
  Following(id,name) → key `autopilot:following:<id>`, active
  following-template, stopped label. WalkingTo(label,x,y) → key
  `autopilot:walking:<label>:<rx>:<ry>` (ties-to-even rounding, as
  Kotlin `roundToInt`), active walking-to template, stopped is the
  arrived template. Distance never enters the key, so 10 Hz distance
  updates cannot re-announce.
- D-C831-2: a present waypoint wins over the Auto-Pilot state;
  destination is the non-blank label verbatim, else `(<rx>, <ry>)`;
  key `waypoint:<dest>:<rx>:<ry>`, active walking-to-waypoint template,
  stopped is the waypoint-ended label. No waypoint falls back to the
  Auto-Pilot snapshot. Strip status with no step is the localized
  active label, never literal "Autopilot Active".
- D-C831-3: tracker announces only on transition-key change; same key
  is silent. Becoming active announces the active text and remembers
  the stopped kind+argument; becoming inactive after active announces
  that stopped text rendered with the labels current at stop time;
  first-seen idle announces nothing. Polite live region only.
- D-C831-4: 7 `world_minimap_autopilot_*` keys × 11 locales, KEY-only,
  sorted; arrived/following/walking templates carry exactly one
  `%1$s`, single-pass (a name containing `%1$s` stays verbatim), plain
  labels carry no conversion. Blank name/label or malformed template
  is invalid, never half-formatted. Missing locale shows the KEY,
  never English. Counters snapshots/announcements/refusals; teardown
  refuses further renders.

Defects not copied: English default labels in production, the tracker
seeding its stopped message with literal English and replaying a
stopped string rendered in a stale locale, blank target name rendering
"Following ", malformed templates throwing at format time, localized
objectNames.

Pending (honest): Qt 6/moc minimap-strip mount + base `.so` feed (U-66
contract-only), arm64 CI, c798–c831 manifest/full-suite catch-up.
