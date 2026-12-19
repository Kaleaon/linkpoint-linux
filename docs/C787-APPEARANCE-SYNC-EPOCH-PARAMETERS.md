# C787 — appearance sync epoch (Linux parameters)

Origin: Android `95c03b42` "immediate sync supersedes in-flight
mutation schedule (Publish #684 core)" — sole commit in
`45c37a6b..95c03b42`, 1c/1f exact via PAT compare. Apple
`554625d2..004edbc8` (3c/10f) is sheet-body decomposition, platform
split, queued. Queued, not duplicated: NoCapability cache-eviction,
cubemap GGX gate `526f6474`, MCP clipboard l10n, Notecard CRLF,
stale-swimming, PiP l10n, shape-persisted.

Android exact: `immediateLegacySyncCancelsPendingDebouncedLegacyBake`
flaked with an extra empty legacy call — mutation completion consumed
`pendingSyncNeeded`, an immediate `requestSync` dispatched the forced
sync and cancelled `bakeJob`, and the completion thread still
scheduled its debounced bake afterwards. Fix: a `syncEpoch` incremented
on every immediate legacy dispatch; mutation completions pass the epoch
captured at enqueue and `scheduleBake` drops the schedule when an
immediate sync superseded it.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window,
Filament Vulkan over linkpoint-base linuxX64/linuxArm64 C ABI; QTimer
debounce and AT-SPI status are shell concerns, the epoch gate is the
shared contract):

- D-C787-1 capture: all three serialized mutation entry points
  (enqueue, conditional enqueue, run-in-mutex) capture `syncEpoch`
  atomically with `pendingMutations++` (and, where the entry point
  takes `triggerSync`, with `pendingSyncNeeded=true` + bake cancel).
  Conditional enqueue captures without setting `pendingSyncNeeded` —
  only a true mutation result sets it at completion. Non-serialized
  early paths schedule with no expected epoch and are never
  epoch-dropped.
- D-C787-2 bump: `syncEpoch` increments ONLY on immediate legacy
  dispatch — `requestSync` with SSA disabled + immediate, and
  `requestLegacySyncIfNotSsa` dispatch — atomically with bake cancel +
  pending-state consumption. Deferred requests (mutations in flight,
  region pending, SSA enabled) and debounced/SSA `scheduleBake` never
  bump it, so a deferred sync cannot supersede the completion that
  will schedule it.
- D-C787-3 drop: `scheduleBake` with an expected epoch drops iff
  expected != current `syncEpoch`, checked under the schedule lock
  BEFORE merging `pendingRebake`/forced indices, so a dropped schedule
  consumes nothing. Disconnected returns before the epoch check (no
  drop, no schedule). Equal epoch schedules normally; no expected epoch
  always schedules. Completion only reaches `scheduleBake` when
  `pendingMutations` reaches 0 with `pendingSyncNeeded` set (consumed
  then).
- D-C787-4 consumer: Qt objectName `appearance_sync_epoch_status` +
  KEY `shell.appearance.sync_epoch_status` only; reason
  scheduled/superseded/deferred/disconnected/no-sync-needed; polite
  AT-SPI, no focus steal, no English literals; counters per reason;
  teardown clears counters and refuses scheduling until re-created.

Defects not copied: debounced bake after immediate dispatch (empty
legacy sync); epoch bump on deferred/SSA paths; drop consuming rebake
state; capture outside the lock; English literals.

Pending honestly: Qt6/moc appearance-pane mount + base .so
appearance feed U-66 contract-only; arm64 full suite CI pending;
#776 untouched.
