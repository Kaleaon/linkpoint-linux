# C656 — Reconnect-retry refusal budget (Linux parameters)

Mirror cycle 656. Apple `ab67fe33..06db7c8b` was one
SwiftFormat indent commit (+51/-51, one file), semantics
unchanged — nothing to mirror. This is queued Qt/.so
U-66 parity adjacent past c655
(`ReconnectRetryResolutionPolicy`).

## Gap

A `RefusedRetryable` resolution re-enabled Retry with
no bound: the user, or two desktop windows alternating,
could re-issue into the same refusing base verb for the
same terminal episode forever, minting a fresh token
each time. Only a terminal refusal blocked. The c655
outcome source keys also had no catalogue source text
and no remaining-count surface, so a late window could
read the outcome enum but not render it or tell how
many manual retries the episode had left.

## Decisions

- D-C656-1 Per-episode refusal budget: at most 3
  `RefusedRetryable` resolutions per exact terminal
  episode, count + episode retained. Once spent,
  `issue()` is `RefusedBudgetExhausted` — no token
  minted, sequence not consumed, latch/block/retained
  outcome untouched. Accepted and terminal never
  consume budget.
- D-C656-2 Reset only on a real boundary: episode
  change or leaving Failed+canRetry in `observe()`, or
  `cancel()` on login-begin/logout. Stale, invalid,
  no-pending and already-resolved resolutions and
  duplicate-pending issues never consume budget; a
  refusal minted for a different episode starts that
  episode's count at one.
- D-C656-3 Catalogue source text for
  `session.recovery.retry_accepted` / `retry_refused` /
  `retry_blocked` / `retry_budget_exhausted` in one
  table; unknown keys render empty, never invented.
- D-C656-4 Qt consumer: `reconnectRetryBudgetRemaining`
  / `reconnectRetryBudgetExhausted` Q_PROPERTYs beside
  the c654/c655 pair, per-field equality NOTIFY, main
  disables Retry while the budget is exhausted. All
  c654/c655 verdict values unchanged; the budget
  verdict is the one new value (6).

## Pending (labelled)

Qt6/moc compile and the real base `.so` verb that
resolves a retry token remain U-66 pending; arm64 full
suite CI pending; #776 untouched. Nothing here fakes a
reconnect: with no base verb, no resolution arrives and
the budget simply never spends.
