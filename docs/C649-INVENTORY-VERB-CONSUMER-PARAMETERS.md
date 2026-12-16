# C649 — Qt consumer of inventory-verb policy (Linux)

Mirror cycle 649. Queued parity: Qt consumer of the c648
`InventoryVerbPolicy` gate / catalogue / base `.so` U-66
advance. The gate existed with no consumer: no
SessionController slot, no capability state, no held-intent
store, and the `inventory.verb.*` keys had no catalogue
source text.

## Decisions

- **D-C649-1 Held-intent queue** (`InventoryVerbConsumer.h`,
  pure/Qt-free): only AutoRetryOnRecovered /
  HoldForReconfirm / ManualRetry / VerifyBeforeRetry hold.
  Terminal (Rejected), ExpireIntent (logged out) and
  NoAutoRetry (capability absent, U-66) never queue. One
  held intent per (verb, target); repeat submit replaces.
- **D-C649-2 Recovery drain**: on Recovered, held
  auto-retry reads drain exactly once as typed dispatch
  requests; save/create/give stay held awaiting reconfirm;
  manual/verify never drain unattended. Confirm re-gates
  through c648 — only Dispatch releases. Discard drops.
  Logout / epoch change (account switch) expires all.
- **D-C649-3 Catalogue**: all seven `inventory.verb.*`
  source keys map to exactly one English source literal
  (unknown key → empty, never the raw key); every verb has
  a user label. Non-modal status-bar projection; inline
  Inventory-menu Confirm/Discard actions, enabled only
  while an intent awaits the user — never a modal dialog
  stealing focus from an editor window.
- **D-C649-4 Qt binding**: `SessionController`
  Q_PROPERTYs `inventoryVerbCapability` (false until the
  base `.so` probe proves the verb export, U-66),
  `heldInventoryVerbCount`, `inventoryVerbAwaitingUser`;
  slots `requestInventoryVerb` / `confirmHeldInventoryVerb`
  / `discardHeldInventoryVerb`; typed
  `inventoryVerbNotice(outcome, reason, disposition,
  sourceKey)` and `inventoryVerbDispatchRequested(verb,
  targetKey)` signals — no preformatted text crosses, so
  language change re-derives (c630). Submit enablement:
  logged-in + capability + not-Failed (recovering submits
  queue). main.cpp: Inventory menu + notice projection +
  language retitle.

## Pending (labelled, not faked)

Qt6/moc compile and the real base `.so` inventory verbs
remain U-66 pending: capability is honestly absent, so in
production the consumer answers
Unavailable/CapabilityAbsent and dispatches nothing.
arm64 full suite CI pending; #776 untouched.
