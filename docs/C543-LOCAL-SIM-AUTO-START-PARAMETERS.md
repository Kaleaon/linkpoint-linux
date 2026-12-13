# C543 — Passwordless local-simulator auto-start (Linux parameters)

Mirror cycle 543. Android PR #363 "Enable passwordless local simulator
auto-start", merge `bbf7a101eb8aafb9d606f55a641667fac1604440` (parents
`b78a58fb…` + `0abf714d…`), head
`0abf714ddb3b23e877e54fe02bd78ee88f2e7241`, base
`bfc2a50d3709cd1995047a3cbf16829ca5e51e1e`, 1 commit, 4 files +148/-10,
read exact via PAT `gh.py` GET pulls/363+files+commits; `ViewerHost.kt` /
`LoginScreen.kt` at merge read for ensure/submit semantics. Brief Android
head `aaf71c41` is remote main, not the PR head.
Contract: `include/linkpoint_linux/LocalSimAutoStart.h` (Qt-free),
harness `tools/local_sim_auto_start_harness.cpp`.
Credits c507 DisconnectOrdering (retained local secret blank,
hasLocalSecret auto-reconnect), the local-region C ABI, c542
SimulatorGate, c418 MFA hardening — extended, not duplicated.

## Contract (D-C543-1..8)

1. Password optional iff grid key is exactly `local`, in every simulator
   state (Stopped / Starting / Hosting / Failed — was Hosting only).
   External/custom grids never optional. Label
   `shell_login_password_optional` / "Password (optional)" vs
   `shell_login_password` / "Password". Local never requires ToS
   (`requiresTermsAcceptance` is the exact complement).
2. Submit blocker, Android order exact: Working ("Signing in…") →
   blank name + required empty password → blank name → required empty
   password → custom start without destination → NeedsMfa with empty
   sanitized token → unaccepted required ToS (grid-label form) → none.
   Local + name + blank password + no ToS submits in one tap.
3. Disconnect-notice reconnect: `!working && name non-blank &&
   (password non-empty || passwordOptional) && effectiveTosAccepted`.
4. Ensure-ready before resolve: Hosting returns without starting;
   Stopped/Failed start exactly once then wait; Starting waits only;
   10000 ms timeout → Failed "Local region simulator did not start
   within 10 seconds." Failed aborts with no login request and no
   persistence writes. Resolution runs strictly after ready.
5. `resolveLocalLoginTarget`: external grids never rewritten; local +
   Hosting takes the hosting login URL and the active secret, falling
   back to the entered password (LAN invite) when no secret. Hardened:
   empty secret also falls back, local non-Hosting is NotReady (no
   stale-URL login), URL/secret generation mismatch is StaleGeneration.
6. `retainedSecret` is `""` for local always; saved-password save/clear
   both skipped for local (external: save iff savePassword && remember,
   else clear); other prefs still recorded; a stale pre-PR saved local
   password is purged once.
7. Ordering: submit → retained cleared → Working → ensure → resolve →
   login request with effective target → persistence only after a
   result. Login entry single-flight (Working / not-Disconnected
   rejects a second attempt, multi-window included).
8. Linux translation: Qt6 password field keeps echo mode + focus across
   the label switch, Enter submits, aria-describedby hint that an
   entered invite code is fallback-only; simulator start single-flight
   across windows, one AT-SPI polite announcement each for Starting and
   Failed; active secret memory-only, wiped on stop, never in XDG
   config/QSettings; no new XDG keys.

## Defects in the Android original, not copied

1. `activeSecret() == ""` beats the entered invite code (`?:` catches
   null only). 2. Resolve with non-Hosting silently returns preset grid
   + entered password. 3. URL/secret read separately, no generation
   binding. 4. Skipping clear leaves a pre-PR saved local password on
   disk forever. 5. Entered invite silently overridden when a hosting
   secret exists, no hint. 6. Whitespace-only password counts as present
   while name uses isBlank. 7. Pure-logic tests only — no login
   integration, retention, persistence, reconnect or label coverage.
8. New string English-only; NeedsMfa still gates local login.

## Pending (honest, contract-only)

Qt6 login-dialog wiring (label/hint/focus, single-flight start,
AT-SPI announcements), base linuxX64/linuxArm64 `.so` link, live local
simulator leg (U-66). Password-optional predicate + resolver are base
candidates (U-67 note only; base untouched this cycle).
