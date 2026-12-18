# C727 — Saved-account unlock fail-closed (Linux parameters)

Mirror cycle 727. Android `e4d53fec..e0eab023`: three commits
are CI/compile/format only (Publish jq pipe, SharedMediaSheet
compile + Spotless, redundant `val`); the genuine contract is
`e0eab023` "Fail closed on unavailable biometric saved-account
unlock". Apple `3940ed13..8a0db652` (@recvim/@sendim host
consumption, sessions 1475/1476) is queued next — Linux
`RlvaEngine` already has `canReceiveIm`/`canSendIm`
predicates; host consumption is the remaining gap and is not
folded into this bounded chunk.

## What changed upstream

`LoginScreen` pre-filled the saved password whenever the gate
decision was not `RequirePrompt`. `FallbackUnavailable` (gate
enabled, credential stored, but no biometric/device credential
enrolled or no hardware) therefore silently released the
credential: removing every fingerprint and the screen lock
downgraded the unlock gate to nothing. The fix adds
`GateDecision.blocksCredentialRelease` — true unless
`AllowDirectly` (gate disabled / nothing stored). Payment
callers keep `shouldProceedWithoutPrompt` and fall back
cleanly (Linux c712); saved-credential callers fail closed.

The same commit adds `BiometricUnlockAttemptGuard`: one prompt
in flight (a double-tap cannot launch a second), and a
callback is accepted only for the current generation while
the form still shows the attempt's account key (`grid|name`),
so a stale prompt can never write another account's password
or feedback. A superseded generation's completion is refused
without clearing the current attempt.

Linux c709 (payment dismissal gate) and c712 (payment
preference, fallback-clean) do not cover saved-account release
or the account-keyed attempt guard (grep-verified).

## Linux translation (Qt 6 desktop parameters)

- Capability is polkit/fprintd-shaped (available /
  none-enrolled / no-hardware / security-update-required /
  unavailable), never Face ID/Touch ID copy.
- The login `QDialog` pre-fills the saved password only on
  `AllowDirectly`. `RequirePrompt` offers the unlock prompt;
  `FallbackUnavailable` leaves the field empty with a polite
  AT-SPI notice, manual password entry still available —
  fail-closed blocks the saved credential, never dead-ends
  login. The stored credential and the opt-in toggle are
  untouched, so re-enrolling an authenticator restores
  unlock.
- One unlock attempt at a time across windows: a second
  window's request is refused while a prompt is in flight,
  and a callback landing after the form switched grid or
  account is dropped whole (no password write, no feedback
  write). Completion is exactly-once and counted.
- Qt6/moc mount, the real polkit/fprintd authenticator, the
  Secret Service credential store, and the base `.so`
  session feed are pending U-66 — contract only, not
  claimed. No protocol behaviour invented (release decision
  only; base owns the login wire).

## Decisions

- D-C727-1 saved-account evaluate + fail-closed release
  (`blocksCredentialRelease` vs payment
  `shouldProceedWithoutPrompt`).
- D-C727-2 account-keyed attempt guard (one in flight,
  generation + account match, exactly-once completion).
- D-C727-3 login form release plan (pre-fill only on
  `AllowDirectly`, unavailable notice + manual entry, stale
  callback drops whole).
- D-C727-4 consumer/counters/status/teardown.

## Defects not copied

- Android's `Int` generation wraps; Linux uses int64 and
  saturates into refusal rather than reusing an attempt id.
- Upstream `begin("")` is accepted; Linux refuses an empty
  account key (both grid and name halves required).
- Upstream wires `complete()` into both `onOutcome` and
  `onUnlocked`, so a second callback silently fails; Linux
  completion is explicitly exactly-once and counted as
  stale-dropped.
