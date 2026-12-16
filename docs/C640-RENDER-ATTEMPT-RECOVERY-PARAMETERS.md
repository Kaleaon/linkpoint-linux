# C640 — Filament attempt crash-recovery (Linux parameters)

Origin: Android `22137145..448af79a` (4 commits, exact via PAT compare):
`53031753` friends #853 panel-width completion (already landed Linux
c638/c639 — 360 threshold, panel not window — not re-landed),
`ae980b03` merge #854, `fa32f3cc` #856 renderer auto-revert after
interrupted Filament start + staged-init fallback, `448af79a` spotless.

Linux gap: the experimental Filament opt-in persists in QSettings
(`linkpoint.experimentalFilamentEngine`, c614/c617) with no attempt
marker. A native crash during Filament Vulkan engine creation would
retry the identical configuration on every launch — a crash loop with
no in-app way back.

Translation (Linux desktop: C++ Qt6, QSettings, Filament Vulkan
experimental opt-in over linkpoint-base linux .so C ABI):

- D-C640-1: marker `linkpoint.renderAttemptInProgress` =
  `filament:vulkan`, written + `QSettings::sync()` before native
  engine creation, only when the experimental engine is selected
  (full tier + opt-in); cleared + synced once any engine is ready
  (success or fallback) or the opt-in is switched off.
- D-C640-2: valid leftover marker at startup with opt-in still on =
  previous attempt never finished: revert persisted opt-in off
  (proven engine), honest detail notice, user may re-enable manually.
  Any leftover marker is cleared exactly once; malformed or stale
  (already switched off) markers never revert.
- D-C640-3: staged-init failure (core preload / engine wiring outside
  the guarded constructor) falls back to proven/reduced + banner and
  clears the marker; proven-engine failure is unavailable, never a
  retry loop; cancellation is not a failure and keeps the marker.
- D-C640-4: one optional material failing to stage is skipped,
  staging continues, published engine renders without it;
  cancellation propagates.

Qt consumer: `src/main.cpp` startup recovery (before seeding the
viewport host opt-in) + marker clear on opt-in-off in the existing
NOTIFY persistence path. No Filament Vulkan surface or base .so
exists yet (U-66): engine creation itself is probe-pending, so
begin/complete call sites land with the surface; the recovery path
is live for any marker a future build writes. Labelled honestly —
Qt6/moc + base linux .so U-66 pending, arm64 CI pending, #776
untouched.
