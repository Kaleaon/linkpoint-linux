# C633 — Typed loginError notice (Linux parameters)

Mirror cycle 633. Queued parity, no new origin
landing; fallback is the remaining preformatted
notice after c630 (typed status owner), c631
(typed profile), and c632 (typed teleport).

Audit: `loginError` was a bare QString message.
The LoginFailure code was discarded from the owner
property (only the `loginFailed` signal carried
it, `Q_UNUSED` in main), same-message /
different-code failures suppressed each other in
the equality guard, the canonical English froze
across a language change (dialog `retranslate()`
explicitly never rewrote the error), and an empty
message for a known code showed blank.

## Decisions

- **D-C633-1 — typed state, code identity.**
  `(code, message)` on the SessionController owner
  (`loginError` + new `loginErrorCode` Q_PROPERTY);
  a code change re-notifies even when the message
  text is identical.
- **D-C633-2 — one retranslating projection.**
  Known codes (9: mfa_required, bad_credentials,
  already_logged_in, terms, update_required,
  critical_message, account_disabled, mfa_failed,
  login_failed) render their canonical English
  source — verbatim from `LpLoginFailure` /
  Login.kt `describeFailure` — through
  `lpTr(login)` at render time in the dialog, so a
  LanguageChange re-derives it. Known codes never
  render the raw token. Catalogue entries for
  these sources are pending (`.ts` files are
  generated from the base inventory, never
  hand-edited); until they land, the English
  source renders — labelled, not faked.
- **D-C633-3 — unknown prose verbatim.** An
  unknown/empty code shows the grid/base message
  word-for-word, untranslated, in every language;
  an empty message falls back to the documented
  "Login failed". `critical_message` keeps its
  grid suffix verbatim after the retranslated
  label; a critical message without the canonical
  label is shown verbatim whole.
- **D-C633-4 — resets clear both.** Start /
  success / logout clear code+message together
  (c620 single owner unchanged); `loginFailed`
  still carries `(message, code)`.

Qt parameters: desktop login dialog, plain-text
error label, word wrap, focus never stolen, no
persistence of the error.

## Pending (honest)

Qt6/moc build pending (no Qt 6 on this VM):
main/dialog/controller wiring is
contract-verified only. Base linux `.so` (U-66)
pending: `lp_c633_loginerror_*` is a labelled
stub contract, not a linked base export. Login
catalogue entries for the 9 canonical sources
pending base inventory. No protocol behaviour
invented; #776 untouched.
