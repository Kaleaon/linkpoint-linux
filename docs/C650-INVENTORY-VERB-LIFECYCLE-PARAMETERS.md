# C650 — Inventory-verb consumer lifecycle (Linux)

Mirror cycle 650. Queued parity: Qt/.so U-66 follow-on
after c649 `InventoryVerbConsumer`. Audit found four
genuine defects in the c649 consumer; this cycle fixes
them in desktop Qt parameters. Capability remains
honestly absent (no base `.so` inventory verb, U-66),
so nothing dispatches in production.

## Decisions

- **D-C650-1 Supersede** (`InventoryVerbConsumer.h`):
  the latest submit for a (verb, target) owns its
  lifecycle. Dispatch or a non-queueable plan
  (terminal / expire / capability-absent) drops any
  stale held twin — before, a held give survived a
  DispatchNow resubmit and a later confirm fired it a
  second time. Queueable replaces (c649). Empty
  `targetKey` is refused NotQueued and touches
  nothing (anonymous intents collided in one slot).
- **D-C650-2 Confirm/drain honesty**:
  `confirmOutcome` distinguishes Dispatched /
  KeptHeld (still queueable, new reason) /
  DroppedExpired (non-queueable regate: capability
  lost, logged out, rejected — before, the intent
  stayed held forever) / NotAwaiting / NotFound.
  `drainOnRecoveredGated(loggedIn, capability)`
  drains auto-retry reads only on proven logged-in +
  capability; otherwise the queue is untouched.
- **D-C650-3 Identity + equality NOTIFY**
  (`InventoryVerbLifecyclePolicy.h`): held state is
  (count, awaiting, oldest awaiting verb or -1, its
  target); `notifyPlan` emits exactly the changed
  fields (before, every replace/drain fired both
  NOTIFYs unconditionally). New Q_PROPERTYs
  `heldInventoryVerb` / `heldInventoryTarget`; the
  Inventory menu names verb label + target, so
  confirm/discard are never blind.
- **D-C650-4 Notice lifecycle**: dispatch, discard
  and logout clear the stale typed inventory notice;
  kept-held / dropped-expired confirms replace it
  with the new reason. Language change re-projects
  the named confirm action.

## Pending (labelled, not faked)

Qt6/moc compile and the real base `.so` inventory
verbs remain U-66 pending. arm64 full suite CI
pending; #776 untouched.
