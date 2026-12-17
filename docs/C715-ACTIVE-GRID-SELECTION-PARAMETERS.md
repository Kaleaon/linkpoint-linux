# C715 — Active grid selection + cache switching (Linux)

Mirror cycle 715. Newest Android `91aba3f4..66458bda` is
20 commits / 24 files (exact via PAT compare); the newest
genuine user-facing contract is `413e312b` "Centralize
active grid selection and cache switching in ViewerHost"
(PR #1572). PC `7150e879..f4878ce1` (localization/Collada/
audio/JRE) and Apple `3948d0a1..28aa26da` (51 commits)
queue behind it. Linux had no `selectActiveGrid` /
`retainedGrid` / `activeGridCache` at all (grep-verified).

- D-C715-1 resolution: effective grid = active local world
  session, else retained Linden grid while the session is
  active/reconnecting, else the persisted selection, else
  the default (`agni`). Keys trim/lowercase and must match
  `[a-z0-9._-]`; the cache namespace is the normalized key.
- D-C715-2 centralized select: picker, saved account,
  SLURL, and settings restore/reset/rollback all route
  through the one coordinator — persist the selection,
  sync effective grid + display label in memory, reload
  grid-scoped preferences, and clear until-relog snoozes
  when asked or when the cache namespace actually changes.
  Blank/unregistered keys are refused and counted.
- D-C715-3 cache switch: the disk/in-memory/WebEngine/
  sound namespace switch is a generation-stamped pending
  switch completed by the mount's worker; stale
  completions are dropped. A world namespace never
  updates the Linden session. Disconnect, logout, and
  leave-world re-sync to the persisted selection, so
  changing the picker while connected never yanks the
  live session's cache.
- D-C715-4 consumer: select/refused/sync/switch/stale/
  reload counters, status line, teardown.

Linux translation: Qt6 login-dialog + Preferences combo
box (keyboard navigable, AT-SPI name from the catalogue),
effective-grid label in the window title/status bar, cache
roots under the XDG cache home keyed by the sanitized
cache key, QSettings for the persisted selection — written
only by the coordinator. Qt6/moc mount + base .so grid
feed pending U-66 — contract only, not claimed. No
protocol invented; grid directory and login are owned
elsewhere.

Defects not copied: Android persists any string as the
selected key and silently falls back at resolve time
(Linux refuses blank/unregistered at select time), and
its async cache switch relies on mutex FIFO order alone
(Linux stamps generations). Android remainder queued:
Z-up fog default, session teardown race, RECONNECTING
current-socket guard. Stylus hover label hide remains
queued.
