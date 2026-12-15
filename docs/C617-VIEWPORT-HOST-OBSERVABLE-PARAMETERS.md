# C617 — ViewportHost observable state (Linux parameters)

Mirror cycle 617. Origin range Apple
`0dd62dbd..646982e5` is one test-compile fix commit
(`646982e5`, 2 files +11/-4): `MinimapMarker` call
reordered with `altitudeMark: .none, isLeader: false`,
`RadarActionKind.profile/.mute` qualified, and
`ResidentProfile.groupNames` added as a computed
`groups.map(\.name)`. Trivial/test-only, so per the
mirror brief this cycle advances the queued Linux
parity item from c616: ViewportHost observable state.
Qt6/moc compile + base linux `.so` U-66 pending —
contract + source wiring only, labelled.

## Origin contract (the part that generalises)

- Derived values are computed projections, never stored
  duplicates: `groupNames` derives from `groups` in
  order; there is no second list to diverge (the
  duplicate-store defect the iOS c616 leg had just fixed
  for the asset blacklist). Linux already derives
  `ProfileDetails` group names the same way, with one
  recorded divergence: blank names are filtered, where
  the origin maps verbatim (duplicates preserved both
  sides).
- Explicit defaults at the call site (`altitudeMark`
  none, `isLeader` false) and explicit enum qualification
  — no inferred state. Linux marker/radar contracts
  already pin these; nothing to copy.

## Audit findings (all real, all fixed)

1. **Computed then discarded.** `main.cpp` resolved
   `selectEngine(...)` into `viewportSelection` and
   `Q_UNUSED`d it; the comment claimed the engine was
   named in the detail line — it never was.
2. **Three writable copies of the opt-in.** A `const`
   snapshot, QSettings, and the menu action's checked
   state; toggling wrote settings but never recomputed
   the selection or detail (stale until restart, and
   even then unnamed).
3. **Plain `QWidget`, no observed state.** Title, detail
   and accessible name were set once and never
   retranslated on language change; nothing bound the
   host to the session, so pre-login it blamed the
   system ("could not start") for a surface nobody had
   asked for yet, with the graphics button live.

## Landed

- `ViewportHostWidget` (real Qt entry, central widget):
  `experimentalOptIn` (ReadWrite — the Settings action
  writes it), `sessionActive`, `surfaceAvailable`
  Q_PROPERTYs, equality-guarded setters, one `refresh()`
  deriving every visible string from the state;
  `engineKind` computed from the opt-in through the c614
  `selectEngine` (D-C617-1, never stored);
  `changeEvent(LanguageChange)` retranslates title,
  detail, button and accessible name.
- `main.cpp`: persisted opt-in seeds the widget once;
  action `toggled` writes the property; the property's
  NOTIFY persists + syncs the action (guarded, no loop)
  + status message; `loggedInChanged` binds
  `sessionActive`; graphics button emits
  `graphicsSettingsRequested`.
- Detail state machine (D-C617-3): pre-login "Log in to
  enter the world." with the graphics affordance
  disabled; in-session without a surface, the c614
  unavailable copy naming the selected engine; surface
  live clears the unavailable copy. `surfaceAvailable`
  stays false until the Filament Vulkan surface lands
  (U-66) — no fake 3D view.
- Contract D-C617-1..3 in `ObservableMigration.h`:
  derived-not-stored audit, single-owner rule, inventory
  12 claimed == actual with every property bound
  (`bindingAuditOk`), host detail machine. C617 ABI +
  stub; checks in `observable_migration_harness`.

## Catch-up

Qt6/moc compile proof and base `.so` link (U-66);
Filament Vulkan surface behind `surfaceAvailable`;
graphics-settings dialog behind
`graphicsSettingsRequested`.
