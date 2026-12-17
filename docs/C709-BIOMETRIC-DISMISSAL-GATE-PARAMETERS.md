# C709 Biometric dismissal gate parameters (Linux)

Mirror cycle 709. Queued Android 10b9dccd gates
Linden payment dismissal during biometric
authentication (c708 catch-up). Newest ranges
Android 10b9dccd..1d748ee8 (stylus hover label
hidden from TalkBack) and Apple
32f10124..09a704a1 (teleport destination health
badge) queue next, not folded in. Linux c701
shared commerce shell had the submitting dismiss
guard but no biometric in-flight gate, generation
guard, Escape-routing predicate, or blocked
feedback.

Linux parameters (Qt6 desktop, mouse+keyboard,
resizable multi-window, AT-SPI): modal QDialog
closeEvent ignored while locked; Escape key-press
routed to the dismiss handler so blocked feedback
fires; Back/Cancel buttons disabled while
authenticating, window close + Escape stay routed
gestures reporting blocked; feedback in the polite
AT-SPI confirm-error live region, no focus theft.
No new strings (localization keys only).

- D-C709-1 generation guard: begin supersedes,
  invalidate (dismissal/disposal) permanent, stale
  callbacks dropped counted; int64 saturates
  instead of Android's wrapping Int.
- D-C709-2 Linden gate: canDismiss =
  !authenticating (composed with c701 submitting
  guard), Back/Cancel disabled, blocked feedback
  = existing biometric notice with effective
  amount ?: 0; only current callback clears the
  flag; success/not-available transmits, cancelled
  / failed surface existing keys.
- D-C709-3 Escape routing predicate verbatim
  (key-down Escape + (dismissOnBackPress ||
  !canDismiss)); locked dialog: no outside/Back
  dismissal; ObjectBuy blocked = Processing key.
- D-C709-4 consumer counters/status/teardown
  (dispose first, no callback outlives window).

Pending: Qt6/moc mount + polkit/fprintd
authenticator + base .so payment feed U-66
contract-only; arm64 full suite CI; #776
untouched. Next: Android 1d748ee8 stylus hover
TalkBack / Apple 09a704a1 health badge.
