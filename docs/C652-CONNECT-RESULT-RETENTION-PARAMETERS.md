# C652 — Connect-result retention (Linux)

Mirror cycle 652, queued parity: connect-result retention,
Linux translation (desktop mouse+keyboard, multi-window
parameters). Heads at start: linux 343057d7, base 4fa5741c,
Apple bce6d88b, mac 1d0a0dbc. Disk 50 GB, below the 55 GB
floor — source-only, no downloads.

## Gap

The login/connect outcome existed only as one-shot
`loginSucceeded` / `loginFailed` Qt signals. c620 kept
`busy` + `loginError` as owner state, but no typed outcome:
a second desktop window opened after completion (or a
window recreated after it) could not tell succeeded from
failed from never-tried, and a superseded attempt dropped
past logout was indistinguishable from no attempt.

## Decisions

- D-C652-1 One retained result owned by SessionController:
  outcome (None/Pending/Succeeded/Failed), monotonic
  attempt generation, sanitised failure code, hasSession.
  `begin(attempt)` retains Pending and clears the prior
  outcome; begin at/below the retained generation refused.
- D-C652-2 `complete()` applies only to the exact Pending
  attempt it names; superseded/duplicate/nothing-pending
  completions are DroppedSuperseded and leave the retained
  result untouched. Success clears the code; failure keeps
  only a sanitised code (`[a-z0-9_.-]`, else
  `login_failed`) — never message, password, session ids,
  or seed capability.
- D-C652-3 Late-window delivery exactly-once per window:
  `deliveryFor(retained, seenAttempt)` = Deliver only for
  a terminal outcome newer than that window's watermark,
  Wait while Pending, Nothing for None/already-seen. Each
  window carries its own watermark.
- D-C652-4 Logout/new attempt clears to None at the new
  generation; per-field equality notifyPlan; catalogue
  source keys `connect.result.*`, never English text.
  SessionController exposes `lastConnectOutcome` /
  `lastConnectAttempt` Q_PROPERTYs beside the existing
  loginError/loginErrorCode owner state.

## Pending (labelled)

Qt6/moc compile + real base .so (U-66) contract-only;
arm64 full-suite CI pending; #776 untouched.
