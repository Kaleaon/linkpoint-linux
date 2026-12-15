# C620 — State ownership (design D693 Appendix C.42), Linux parameters

Mirror cycle 620. Qt 6 / moc compile and the base linux `.so` remain
U-66 pending — contract + harness proof only, labelled as such.

## Audit against C.42

Already sound, pinned by earlier cycles: derived values recomputed,
never stored (c617 engineKind, c618 voice projection); equal values
suppress NOTIFY/rebuild (c615–c618 equality guards, identical-refresh
suppression); ignored-but-UI-read state named stale/unread and audited
(c616 binding audit — an unbound Q_PROPERTY fails); no stale login
snapshot past logout for title/status/dock/viewport (c616/c618
property bindings, session cleared + epoch bumped on logout).

Genuine gaps found and fixed this cycle:

1. **Split ownership of busy/error.** They lived in `LoginDialog`
   (presentation) and were reset by three separate handlers in
   `main.cpp`; the attempt owner, `SessionController`, had neither.
   Error existed only as a one-shot `loginFailed` signal plus the
   dialog's copy — a stopped/hidden listener missed it entirely.
2. **No attempt guard.** `SessionController::login()` spawned a
   concurrent attempt on every call; completions raced and a slower
   stale attempt could overwrite a newer session.
3. **Resurrection past logout.** `logout()` early-returned when not
   logged in, so an in-flight attempt completing after logout set a
   fresh session. Error was also never cleared on logout, so a stale
   error greeted the re-shown dialog.

## Contract D-C620-1..4 (ObservableMigration.h)

- **D-C620-1 single owner:** `busy`/`loginError` are observed
  Q_PROPERTYs on `SessionController`, equality-guarded, reset on
  success and on logout. Start only when not busy (refused start is
  a no-op). Every start/logout advances an attempt generation; a
  completion is accepted only for the current generation — a
  superseded/cancelled completion is dropped, never applied (the
  named one-shot loss). The dialog is a bound projection
  (`projectAttempt()` in main, seeded from the owner's latest);
  it no longer writes busy/error on click, and error presentation
  no longer mutates busy.
- **D-C620-2 lifecycle-gated collection:** stopped = silent (no
  delivery, no queue); restart replays the latest value only,
  re-derived from the owner — never a backlog. One-shot events
  emitted while stopped are lost, and that loss is named:
  anything the UI must not miss lives in observed state, with
  one-shots only as wake-ups. Qt form: disconnect on hide,
  reconnect + re-derive on show.
- **D-C620-3 presentation not masked by focus:** an observed
  presentation change is delivered with or without an accompanying
  imperative focus request; focus may follow presentation, never
  suppress it, and a focus request alone presents nothing.
- **D-C620-4 inventory:** 14 + busy + loginError = 16 properties,
  claimed == actual, all bound (binding audit).

Linux parameters: desktop mouse+keyboard, resizable dialog,
keyboard-first Tab/Enter/Esc unchanged; no other shell's code or
parameters copied. No protocol behaviour invented — login wire path
untouched.

## Verification

`observable_migration_harness` 436/436 (+101), strict `-Werror`
ASan+UBSan (stub plain `-O0`, established pattern); cumulative
58662 checks / 327 harnesses. Full suite re-run recorded in
`docs/VERIFICATION.md`. Qt6/moc + base `.so` U-66 pending.
