# C641 — Render-attempt durability (Linux parameters)

Origin: Android `448af79a..15918e72` (1 commit, exact via PAT
compare): `15918e72` suppresses the ApplySharedPref lint on the
render-attempt marker setter (#856) — synchronous `commit()` is
deliberate so the marker survives a native Filament crash.
Annotation only (+2/-0, `Prefs.kt`), no behaviour change; the
behaviour itself landed Linux c640.

Translation (Linux desktop: C++ Qt6, QSettings, Filament Vulkan
over linkpoint-base linux .so C ABI): Qt has no ApplySharedPref
lint, so the leg is the durability audit the annotation names.
Two genuine gaps in the c640 Qt consumer, both fixed:

- D-C641-1: startup recovery removed a stale/malformed marker
  without `QSettings::sync()` when it did not also revert the
  opt-in. A crash before Qt flushed would resurrect the marker;
  a stale valid marker resurrecting after re-enabling would
  falsely auto-revert. Now any startup mutation (clear, revert,
  or both) syncs exactly once; a clean launch writes nothing.
- D-C641-2: the opt-in toggle persisted unsynced whenever no
  marker was present to clear, so switching off (or on) could
  be lost to the very crash the marker guards against. Now
  every toggle syncs; switching off clears any marker in the
  same sync.
- D-C641-3: begin-attempt (with the Vulkan surface, U-66)
  writes + syncs the marker before native creation and
  proceeds only if durable — sync failure falls back to the
  proven engine with a banner, never an unmarked attempt.
- D-C641-4: startup/toggle/complete sync failure keeps the
  in-memory decision for this launch and surfaces via
  `qWarning` + `QSettings::status()`; the next launch
  re-derives from whatever actually persisted.

Qt consumer: `src/main.cpp` startup + toggle paths now consume
`RenderAttemptDurabilityPolicy.h` plans (single sync point
each). No Filament Vulkan surface or base .so exists yet
(U-66): begin/complete call sites land with the surface,
gated on D-C641-3. Qt6/moc + base linux .so U-66 pending,
arm64 CI pending, #776 untouched.
