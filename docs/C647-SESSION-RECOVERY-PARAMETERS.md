# C647 — Session-recovery consumer (Linux parameters)

Mirror cycle 647, Dec 15, 2026. Cycle 646's Linux chunk
(base artifact ELF/arch gate) was verified already landed
at c656319c and not re-landed. Base 4d4101fc..4fa5741c is
one commit of inventory verbs in commonMain
(task-inventory / notecard / give); its shell surface
arrives through the future base C ABI (U-66), so this
cycle lands the genuine missing parity from c645: the
base #33 session-recovery contract, which iOS/macOS
consumed in c645 and Linux had not.

## Decisions

- D-C647-1 Phase/budget/backoff identity: `Phase`
  mirrors base `RecoveryPhase` order
  (Idle/Detecting/Reconnecting/Recovered/Failed);
  budgets 3 (event queue) / 3 (caps) / 2 (circuit);
  backoff 1s doubling capped 4s; invalid phase ints
  refused at the boundary, never cast blindly.
- D-C647-2 Sanitised snapshot: attempts/maxRetries clamp
  non-negative, attempts never exceeds a positive
  maxRetries, `canRetry` survives only in Failed, Idle
  zeroes the budget; equality on the sanitised snapshot
  suppresses duplicate-emission NOTIFYs.
- D-C647-3 Pure presentation plan: Idle hidden;
  Detecting/Reconnecting -> `session.reconnecting`
  (attempt form only with attempts>0 and maxRetries>0);
  offline -> `session.recovery.waiting_network` with
  attempts frozen (offline pause burns no budget);
  Recovered -> `session.recovered`, auto-dismiss;
  Failed -> `session.recovery.failed`, retry visible iff
  canRetry. Never modal, never focus-stealing.
- D-C647-4 Qt consumer in desktop parameters:
  SessionController owns the snapshot as per-property
  Q_PROPERTYs (c615 pattern); `applyRecoveryState`
  refuses invalid phase and non-Idle while logged out;
  logout resets to Idle; `retryRecovery()` accepts only
  Failed+canRetry and emits the typed
  `recoveryRetryRequested` for the pending base verb —
  no fabricated reconnect. main.cpp projects the plan
  into the status bar and enables the Session-menu
  "Retry reconnect" action only when retry is honest;
  re-derived on NOTIFY and language change.

## Pending (labelled, not claimed)

Qt6/moc compile and the real base .so recovery feed /
retry verb are U-66 pending; arm64 full suite CI
pending; #776 untouched. Nothing calls
`applyRecoveryState` yet because no base feed exists —
arming it from invented state would fake recovery.
