# C618 — Account-switch observable refresh (Linux parameters)

Mirror cycle 618. Origin range Apple
`66a36b7e..5d7076b1` is one test-compile fix commit
(`5d7076b1`, 1 file +6/-6): `VoiceParityWiringTests`
asserted `reconnectShellSurface.enabled` (no such
member; canonical is `reconnectEnabled`) and expected
`announceOncePerEpisode == true` at idle, where the
policy announces only while a restart is in flight in
the active scene. Trivial/test-only, so per the mirror
brief this cycle probes the named defect classes
(stale ignored UI-read, duplicated stores/single-owner,
account-switch refresh, derived projection) in the
Linux observable contract. Qt6/moc compile + base
linux `.so` U-66 pending — contract + source wiring
only, labelled.

## Origin contract (the part that generalises)

- Voice reconnect enablement is a derived projection,
  never stored: enabled iff connected, no ICE restart
  in flight, and the scene/window is active;
  announce-once only while a restart is in flight in
  the active scene; idle is disabled and silent.
  Linux desktop form is the Voice menu item (mouse +
  keyboard, no 48pt touch target): the c546
  `shellSurface` already implements exactly this
  (connected && !inFlight, announce inFlight &&
  owner window) — probe-pinned in the harness against
  the origin's corrected expectations, no change
  needed. No voice session store is wired in the Qt
  shell yet, so no menu item is faked (U-66).

## Audit finding (real, fixed)

**Account-switch refresh.** `SessionController::
setSession` while already logged in emitted nothing
when the display name was unchanged: a same-name
different agent, or the same agent with a new
session/region/seed capability, silently replaced the
raw `SessionInfo` while `loggedIn` stayed true and
`displayName` stayed equal — so the title, status
bar, world dock and viewport host bound in c616/c617
never refreshed and kept showing the previous
account's projections.

## Landed

- `SessionController`: `agentId` and `sessionEpoch`
  Q_PROPERTYs (PrivateSet, equality-guarded by
  construction). Identity is `agentId`; `sessionEpoch`
  is a monotonic generation that never resets —
  first login, account switch, session renewal and
  logout are each a new generation (no ABA), an
  identical refresh (same identity/session/region/
  seed/inventory/name) suppresses every NOTIFY.
  Epoch NOTIFY is emitted last, after the fine-grained
  properties, so its readers re-derive from final
  state. Logout clears agentId/displayName and bumps
  the epoch before `loggedOut`.
- `main.cpp`: one idempotent `refreshSessionUi()`
  deriving title/status/dock/viewport from current
  controller state, bound to `loggedInChanged`,
  `agentIdChanged` and `sessionEpochChanged` — a
  same-name switch now refreshes even though neither
  `loggedIn` nor `displayName` fired.
- Contract D-C618-1..3 in `ObservableMigration.h`:
  transition classification (FirstLogin / AccountSwitch
  / SessionRenewal / IdenticalRefresh / Logout /
  NoSession), notify plan, monotonic epoch, voice
  reconnect derived projection, inventory 14 claimed
  == actual with every property bound. C618 ABI +
  stub; checks in `observable_migration_harness`.

Probed, no defect: `selectedTag` single-owner (main
owns the persisted value, the dialog is a transient
seeded editor whose activation writes back through
the signal); viewport opt-in single-owner (c617);
derived `engineKind`/`groupNames` (c617).

## Catch-up

Qt6/moc compile proof and base `.so` link (U-66);
voice session store + Voice menu wiring behind the
c546 surface once the base voice feed exists.
