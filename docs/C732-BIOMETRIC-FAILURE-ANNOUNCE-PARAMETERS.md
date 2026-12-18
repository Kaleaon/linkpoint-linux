# C732 — Biometric localized failure reason + announce-once (Linux parameters)

Mirror cycle 732. Origin: Android `3c2d6b85`
biometric localized failure reason (contract in
the c730 Android spec) + `9924e50a` biometric
announce-once (c728 Android spec). Newest
Android range `74aa0cfc..ca35162c` heads noted
in STATE; this cycle advances the queued
biometric parity. Linux before: c709 dismissal
gate, c712 preference seam, c727 saved-account
unlock guard — no failure-category mapping, no
announce-once state (grep-verified).

## Contract mirrored

- **D-C732-1 category mapping.** Four banner
  categories exactly as Android: LOCKOUT
  (incl. permanent), TIMEOUT, HARDWARE
  (unavailable / not-present / no biometrics
  enrolled / no device credential /
  security-update required), else GENERIC
  (incl. unknown/none). Linux raw tokens from
  polkit / fprintd / PAM / Secret Service
  classify into the same kinds (cancellation
  first, then lockout, timeout, hardware);
  classification input is matched, never
  displayed.
- **D-C732-2 banner vs diagnostics.** The
  banner shows only the category's localization
  KEY. Vendor/OS text is diagnostics-only:
  control characters stripped, capped at 240,
  never rendered, never announced, never in
  the accessible name or window title.
  User/system cancellation shows no failure
  banner (counted suppressed), not dressed up
  as a GENERIC failure.
- **D-C732-3 announce-once.** One presentation
  state per account generation, shared by all
  windows. A new failure advances the token
  (saturating, never wrapping onto a consumed
  token) and announces politely exactly once;
  re-render of the same token is silent. A
  banner restored after window/session restore
  is visible but silent, token preserved. An
  identical repeat failure is a new failure —
  token advances, re-announces (no message-text
  dedupe). Dismiss clears; account switch
  clears wholesale.
- **D-C732-4 consumer / Qt plan, counters,
  status, teardown.** Retry enabled for
  TIMEOUT/GENERIC only (lockout/hardware
  cannot succeed immediately); manual entry
  always available with its help key; polite
  AT-SPI, never assertive, no focus steal;
  opaque `objectName`
  (`biometric_failure_status`).

## Linux parameters

Qt6 desktop, resizable multi-window,
mouse+keyboard-first: banner docked in the
login/payment dialog (not a modal), Esc
dismisses the banner only (c709 gate still
owns prompt dismissal), Tab order banner →
retry → manual entry. Strings are keys only —
base catalogue must gain
`shell.biometric.failure.*` in all locales
before the Qt mount ships (Android strings are
x11; do not ship English literals).

## Defects not copied

Raw vendor `errString` in the banner; English
category literals; restored banner
re-announcing on window re-creation; identical
repeat swallowed by text dedupe; wrapping
token; cancellation shown as failure.

## Pending / catch-up

Qt6/moc login/payment banner mount + AT-SPI
announce + base .so auth feed + base catalogue
keys U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Queued remainder:
localization guardrails, server-DM merge,
DM-merge hydration; newest Android
`74aa0cfc..ca35162c` remainder unaudited on
Linux.
