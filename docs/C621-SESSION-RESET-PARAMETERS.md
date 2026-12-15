# C621 — Session-scoped reset, logout wiring, retranslation, Linux parameters

Mirror cycle 621. Origin Apple `c60fabbf..24b48f11` is a single
test-only commit (WorldTools test `agentId` String fix, 1 file
+1/-1) — trivial, no contract to mirror. This cycle probes the
same stale-state defect class as c615–c620 in the Linux shell.
Qt 6 / moc compile and the base linux `.so` remain U-66 pending —
contract + harness proof only, labelled as such.

## Genuine gaps found and fixed

1. **Logout was dead code.** Nothing in the shell called
   `SessionController::logout()` — no menu action, no button —
   while `main.cpp` promised a return-to-login path. The c620
   attempt-cancellation and busy/error reset were unreachable.
2. **WorldTools state survived the session.** Capabilities, area
   entries, search text and filters lived across logout and
   account switch; the dock was merely disabled, then re-enabled
   showing the prior session's entries with its caps still live —
   destructive verbs actionable against another account's data.
3. **Viewport surface survived the session.**
   `surfaceAvailable` stayed true past logout and could be set
   with no session at all, so the next login inherited a phantom
   live surface (detail line cleared, nothing rendered).
4. **Retranslation gaps.** `LoginDialog` had no `LanguageChange`
   handler (stale language on the post-logout re-show after a
   Settings → Language change), and the main menus/actions —
   which receive no `LanguageChange` — were never retitled.

## Contract D-C621-1..4 (ObservableMigration.h)

- **D-C621-1 scoped state:** install state (language,
  experimental opt-in, remembered grid/name/start, device id)
  survives; session state (caps, entries, filters, surface)
  resets on every `sessionEpoch` change — login, logout, account
  switch, renewal — before any new feed. Attempt state is c620.
  Reset is idempotent: a second reset notifies nothing.
  `WorldToolsPanel::resetSessionState()` (signal-blocked widget
  reset, one refresh, NOTIFY only for moved values) is driven
  from main's epoch refresh, once per epoch.
- **D-C621-2 surface belongs to a session:** available only
  while a session is active; ending the session clears it (even
  if already inactive — stale feed), and a logged-out feed is
  refused, never stored for the next login.
- **D-C621-3 logout reachable:** Session → Log out action
  (`session_logout`), enabled when logged in or an attempt is in
  flight (logout cancels the attempt, c620); disabled when idle
  with neither. Bound to `loggedIn`/`busy` NOTIFYs.
- **D-C621-4 retranslation preserves state:** dialog labels,
  title, placeholders, start items and button (busy-aware) plus
  all menu/action titles re-derive on language change;
  selections, entered text, busy and error are preserved
  exactly. Grid display names are proper names, stay literal;
  the error text is the owner's message, not rewritten.

Linux parameters: desktop mouse+keyboard, menu-bar logout,
resizable dialog/window unchanged; no other shell's code or
parameters copied. No protocol behaviour invented — login/logout
wire path untouched, caps/entries feeds remain U-66 pending.

## Verification

`observable_migration_harness` extended with D-C621 checks
(strict `-Werror` ASan+UBSan, stub plain `-O0`, established
pattern); full-suite counts recorded in `docs/VERIFICATION.md`.
Qt6/moc + base `.so` U-66 pending.
