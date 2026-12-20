# C814 — Local region start failure l10n (Linux parameters)

Origin: Android `11bfb72d` "i18n(login): localize
local region start failure messages"
(`fbb3a12e..11bfb72d` 1c/12f; Apple
`9def0052..0d9381e8` cache-operation clear labels,
already mirrored c813). Local-region start failures
in ViewerHost were hardcoded English while the login
UI is localized; the fix adds 3 `login_local_region_*`
keys x11 locales and injects resolved messages into
`ensureLocalGridReady` /
`startLocalGridForegroundService`, whose English
defaults remain only as internal fallbacks. Linux gap
grep-verified: none of the keys existed.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. Login is a Qt dialog; the
KEY contract is shared, no Compose/Android
foreground-service parameter is copied. "Background"
maps to the desktop session/window not being
active/foreground when a start is requested;
"foreground service" maps to the local simulator
helper process launch. A missing locale shows the KEY.

## Decisions

- D-C814-1 catalogue: 3 keys, sorted, KEY-only, x11;
  `login_local_region_background_start` and
  `login_local_region_foreground_service_failed` take
  no conversion, `login_local_region_start_timeout`
  takes `%1$d` exactly once; templates missing,
  duplicating, or adding a conversion are invalid.
- D-C814-2 ensure/start decision: already Hosting
  returns hosting untouched (no start, no failure);
  Stopped/Failed with foreground start not allowed
  fails with background_start and never starts;
  Stopped/Failed allowed starts then waits; any other
  (starting) state waits only. A wait that expires
  fails with start_timeout, seconds =
  timeoutMs/1000 integer-truncated exactly as Android
  (negative timeout invalid).
- D-C814-3 helper-launch failure: launch not allowed
  (Android ForegroundServiceStartNotAllowed /
  shouldStart gate) fails with background_start and
  restores the prior enabled flag; any other launch
  failure clears enabled and prefers the exception
  message verbatim exactly where Android did (present
  even if empty), falling back to
  foreground_service_failed only when no exception
  message exists.
- D-C814-4 consumer: missing locale shows the KEY
  itself, never English; stable Qt objectNames never
  localized; assertive AT-SPI announcement is the
  failure text alone; counters per surface plus
  unknown-key; teardown clears and refuses.

Defects not copied: hardcoded English, English
masking, background/timeout/helper-failure swap,
starting while background-refused, seconds rounded
or raw-ms substituted, exception message dropped for
the fallback (or fallback used despite a message),
enabled-flag restore/clear swap, arg drop/dup,
localized objectNames.

Pending: Qt6/moc login-dialog mount and base .so
feed are U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Verification light only
this cycle (disk 49 GB, below the 55 GB floor):
strict ASan+UBSan policy replica + stub syntax;
full ctest and build_manifest/count catch-up
deferred above floor (c798-c814).
