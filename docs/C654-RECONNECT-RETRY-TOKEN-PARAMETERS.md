# C654 — reconnect-retry token latch (Linux parameters)

Mirror cycle 654, queued parity: the reconnect-token follow-on
after c653 `ConnectFailureNoticePolicy`. Before this cycle
`SessionController::retryRecovery()` emitted
`recoveryRetryRequested` on every invocation while the snapshot
was Failed+canRetry — no token, no pending latch, the
Session-menu Retry action stayed enabled, so a double-click or
two desktop windows issued duplicate reconnect requests into
the pending base verb, a consumer refusal could not be
correlated with the request it refused, and logout/login-begin
had no retained request to cancel. `ReconnectRetryTokenPolicy.h`
is the single token latch, in Linux desktop Qt 6 parameters:
one outstanding manual-retry request per terminal recovery
episode, Retry is the Session-menu action, keyboard focus is
never stolen.

- D-C654-1 Exactly once per episode: `issue()` mints a token
  only for a recovery-terminal notice (c653) whose sanitised
  snapshot is Failed+canRetry; a second issue for the same
  episode (same connect attempt, attempts, maxRetries,
  exhausted kind) while one is pending is `DuplicatePending`
  and mints nothing. Tokens are monotonic from 1 and never
  reused, even after release/cancel.
- D-C654-2 Stale/refused never mint: a presented attempt other
  than the notice attempt, or a notice kind that no longer
  matches the snapshot's exhausted verdict, is
  `RefusedStaleNotice`; a connect-failure notice, a hidden
  notice, or a snapshot that is not Failed+canRetry is
  `RefusedNotRetryable` (initial connect failure still never
  retries reconnect, D-C653-3). No verdict but `Issued`
  mutates the latch.
- D-C654-3 Resolution is state-driven: `observe()` clears the
  pending token when recovery leaves Failed, canRetry is
  withdrawn, or the episode identity changes (a new Failed
  episode may then issue afresh); an unchanged Failed episode
  keeps the latch. `release(token)` clears only on an exact
  token match (consumer refusal); a stale token is ignored.
  `cancel()` clears pending (logout/login-begin) but keeps the
  sequence, so a cancelled token can never be re-minted.
- D-C654-4 Qt consumer: `SessionController` owns the latch as
  `reconnectRetryPending` / `reconnectRetryToken` Q_PROPERTYs
  with per-field equality NOTIFY, emits
  `recoveryRetryRequested(token)` only on `Issued`, observes
  every recovery apply, cancels on login-begin/logout, and
  main disables the Retry action while a request is pending.

Qt6/moc compile + real base .so verb remain U-66 pending,
labelled — nothing here fabricates a reconnect. arm64
full-suite CI pending; #776 untouched.
