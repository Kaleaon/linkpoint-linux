# C777 — Ground-sit teleport queue (Linux parameters)

Mirror cycle 777. Newest deltas trivial: Android
`04652e17..3eef3a51` 4c/2f build verification-metadata /
keyring only; Apple `e81a7139..f6e63b02` 1c/6f
localization-lint bearing-badge key + SwiftPM test-import
guards. Queued parity lands: Android `af0bbf05` "queue
ground sit requested during a teleport for arrival"
(Publish #646). A sit asked during a teleport returned
true, then the destination handoff reset
(`resetNavigationAndSitState(clearSeatedState=true)`)
silently dropped it. Android exact:
`sendTeleportRequest` clears a still-unconfirmed pending
GROUND sit (arrival is standing), so a pending GROUND
surviving to arrival can only be during-teleport; arrival
reset converts it to `pendingGroundSitAfterStand`;
`followOwnAvatar` re-sits once no destination handoff is
in flight; session reset clears the queue; while queued,
manual teleport/lure and stand/re-press treat it as
seated under `@unsit=n`, scripted force teleport still
executes. MockGrid arrival-standing is a test fixture,
not mirrored. Linux gap grep-verified: c724 arm, c591
locks, SitPause latches existed; no queue. Translated:
Qt6 desktop, mouse + keyboard, resizable windows, over
base linuxX64/linuxArm64 C ABI (`lp_c777_groundsittp_*`);
no protocol behaviour invented. Qt6/moc sit-control mount
+ base .so session feed U-66 pending; arm64 CI pending;
#776 untouched. Queued: stale-swimming `11fbea72`, PiP
l10n `6313d525`, Apple bearing-badge `f6e63b02`.

## Decisions

- **D-C777-1 pre-teleport.** Teleport request clears
  pending GROUND target + deadline + ground latch only;
  object pending distinct/untouched. Cancelled teleport
  with no session sends and clears nothing.
- **D-C777-2 arrival.** Reset queues iff
  `clearSeatedState && pending == GROUND` (assignment,
  never OR); pending request/latches clear, arrival
  standing. Session reset clears queue — not an arrival,
  no cross-session leak.
- **D-C777-3 queued-as-seated.** Manual teleport/lure
  and stand/re-press block iff
  `(seated || parented || queued) && !canUnsit`; force
  teleport executes; re-press while queued never toggles.
- **D-C777-4 re-sit + consumer.** Fire iff queued &&
  !simSeated && no handoff in flight, exactly once;
  handoff retains, sim-seated consumes silently. Qt
  KEY-only polite AT-SPI, counters, teardown clears
  queue and refuses.

Defects not copied: during-teleport sit lost after true;
pre-teleport sit carried across; cross-session leak;
manual teleport/lure escaping `@unsit=n`; re-press
standing; re-sit into in-flight handoff; force blocked;
English literals.
