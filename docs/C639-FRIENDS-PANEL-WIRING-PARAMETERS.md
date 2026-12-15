# C639 — Friends panel wiring (Linux parameters)

Mirror cycle 639, queued parity (no new landing past
Android 22137145 / Apple f2f979a1 / mac 042952d3 /
linux c8049ed1). C638 landed `FriendsNarrowPanelPolicy`
(stacked own-name header, segmented scroll on panel
width < 360) but nothing consumed it: the Linux shell
had no Friends panel widget or dock, while Android
(#853), iOS (c638 ViewThatFits picker) and macOS
(MacFriendsHeader638) all render one. This cycle is
the wiring remainder, in Linux parameters — a
resizable Qt 6 dock, keyboard-first, never a copy of
the Android/iOS/macOS shells.

## Landed

- `include/linkpoint_linux/FriendsPanelPolicy.h` —
  Qt-free single-owner state (D-C639-1..4): self name,
  pre-sorted entries (c613 merger order preserved,
  panel only filters), All/Online/Offline filter,
  probe-pending, panel-width segmented plan from
  c638. Equal-value setters suppressed; resize churn
  inside one scroll mode suppressed, only flips
  notify; `resetSessionState()` idempotent (c621
  session-scope rule); header actions enabled only
  with probe answered + non-blank self name.
- `include/linkpoint_linux/FriendsPanel.h` +
  `src/FriendsPanel.cpp` — real Qt 6 widget: stacked
  name label (`friends_self_name_header`, single
  line, elide-right, tooltip/accessible name whole),
  Conference / My Profile actions flowing underneath
  (requests only, no protocol verb), checkable
  filter buttons in a horizontal scroll area (whole
  labels min 64x48 unweighted in scroll mode, equal
  weight in fill mode, selected tab brought into
  view), rows with localized presence, probe-pending
  status. `Q_PROPERTY` probePending/filterIndex/
  resultCount/scrollMode with NOTIFY; LanguageChange
  retranslate; resizeEvent measures the panel, never
  the window.
- `src/main.cpp` — `friends_dock` tabified with the
  world-tools dock, View-menu toggle, dock/action
  retitle on language change. Starts probe-pending
  with no entries until the base .so session feed
  exists.
- CMake app sources +3; C639 ABI + stub;
  build_manifest behavioural checks.

## Pending (labelled, not claimed)

- Qt 6 / moc compile + AT-SPI proof: no Qt on this
  VM, disk below the 55 GB floor, no downloads.
- Base linuxX64/linuxArm64 `.so` (U-66): entries,
  self name and probe answer have no live feed yet;
  panel honestly renders probe-pending, actions off.
- arm64 full suite proven only when CI runs it.
- #776 untouched.
