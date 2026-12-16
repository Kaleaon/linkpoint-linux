# C653 — connect-failure typed notice consumer (Linux parameters)

Mirror cycle 653, queued parity: the next typed consumer after
c652 `ConnectResultRetentionPolicy`. The retained Failed outcome
(c652) and the recovery Failed snapshot (c647) had no unified
typed notice — `loginFailed` still carried raw message text, a
recovery failure rendered only through the status plan, and no
notice-layer gate dropped a presentation for a superseded
attempt. `ConnectFailureNoticePolicy.h` is the single typed
consumer both terminal sources feed, in Linux desktop Qt 6
parameters: non-modal status-bar projection through the c630
single owner, Retry is the Session-menu action, keyboard focus
is never stolen.

- D-C653-1 Sanitised code only: machine code via
  `connectresult::sanitiseCode` (else `login_failed`; recovery
  uses fixed `recovery_failed`) plus a catalogue source key
  (`connect.failure.failed`, `session.recovery.failed`,
  `session.recovery.exhausted`). Never the raw message,
  password, session ids or seed capability. Source text is
  catalogue source, localised by main at render time.
- D-C653-2 Terminal only: retained connect Failed renders
  `ConnectFailed`; recovery Failed renders `RecoveryExhausted`
  when the bounded budget is spent (attempts >= maxRetries > 0)
  else `RecoveryFailed`. None/Pending/Succeeded and non-Failed
  recovery are Hidden. Recovery terminal outranks a retained
  connect failure (later lifecycle).
- D-C653-3 Retry iff canRetry: `retryVisible` only for a
  recovery-terminal notice whose sanitised snapshot canRetry
  is true (c647 sanitize strips canRetry outside Failed). An
  initial connect failure never shows Retry reconnect — it is
  not a recovery episode; re-submit belongs to the login dialog.
- D-C653-4 Superseded dropped: a notice presented for an
  attempt other than the retained attempt is
  `DroppedSuperseded`; a connect-failure notice at/below the
  window seen watermark, or an already-seen recovery notice,
  is likewise dropped. Per-field equality NOTIFY plan.
  `SessionController` owns the notice as
  `connectFailureNoticeKind` / `connectFailureCode` /
  `connectFailureRetryVisible` Q_PROPERTYs plus the typed
  `connectFailureNotice` signal, refreshed on connect
  completion, recovery-state apply, login begin and logout;
  main projects the source key through the one status owner
  and gates the Retry action on the same verdict.

Qt6/moc compile + real base .so feed remain U-66 pending,
labelled — nothing here fabricates a failure or a reconnect.
arm64 full-suite CI pending; #776 untouched.
