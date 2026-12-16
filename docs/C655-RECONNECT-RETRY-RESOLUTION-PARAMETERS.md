# C655 — reconnect-retry resolution (Linux parameters)

Mirror cycle 655, queued parity adjacent past c654
`ReconnectRetryTokenPolicy`. Before this cycle the base-verb
consumer's answer was a bare `releaseReconnectRetry(token)`:
no typed outcome was retained, so a desktop window opened
after a refusal could not read why Retry was enabled again, a
terminal refusal was indistinguishable from a retryable one
(the user could re-issue into the same refusing verb in a
loop for the same episode), `issue()` silently overwrote a
pending token minted for a different episode, and sequence
exhaustion was unguarded. `ReconnectRetryResolutionPolicy.h`
wraps the c654 latch with a typed, retained resolution in
Linux desktop Qt 6 parameters: Retry is the Session-menu
action, keyboard focus is never stolen, no modal.

- D-C655-1 Typed resolution, retained: `resolve()` takes
  `Accepted` / `RefusedRetryable` / `RefusedTerminal` for the
  exact pending token and retains (outcome, token) so a late
  window reads it instead of missing a one-shot signal.
  `Accepted` keeps the latch pending until `observe()` sees
  recovery leave Failed (no duplicate while the reconnect
  starts) and is terminal for resolution: a later resolve
  for that token is `AlreadyResolved`, never a release.
- D-C655-2 Refusal classes differ: `RefusedRetryable` clears
  the latch and the same episode may issue afresh (new token,
  never reused). `RefusedTerminal` clears the latch but
  blocks re-issue for that exact episode
  (`RefusedBlockedTerminal`) until `observe()` sees the
  episode change / recovery leave Failed+canRetry, or
  `cancel()` on login-begin/logout — no refusal loop.
- D-C655-3 Stale/invalid never mutate: a token that is not
  the pending token is `StaleToken`, resolve with nothing
  pending is `NoPending`, an outcome outside the enum
  (incl. `None`) is `InvalidOutcome`; none touch the latch,
  the block, or the retained outcome. `issue()` while ANY
  token is pending is `DuplicatePending` (a different
  episode no longer overwrites the outstanding token), and a
  sequence at its ceiling is `RefusedSequenceExhausted`,
  never overflow.
- D-C655-4 Qt consumer: `SessionController` owns the
  resolution state as `reconnectRetryBlocked` /
  `reconnectRetryOutcome` / `reconnectRetryOutcomeToken`
  Q_PROPERTYs beside the c654 pending/token pair, with
  per-field equality NOTIFY, a typed
  `reconnectRetryResolved(token, outcome, sourceKey)` signal
  only on `Resolved`, and main disables Retry while pending
  OR terminally blocked. The c654 `releaseReconnectRetry`
  slot stays as the `RefusedRetryable` spelling.

Qt6/moc compile + real base .so verb remain U-66 pending,
labelled — nothing here fabricates a reconnect. arm64
full-suite CI pending; #776 untouched.
