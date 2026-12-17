# C710 Kicked disconnect banner parameters (Linux)

Mirror cycle 710. Android 9235d34d makes the
kicked disconnect banner acknowledge-only
(range 1d748ee8..9235d34d; a107f250 test-timeout
trivial). Apple 81e809e6..3a725b59 SwiftFormat +
biometric preference save seam queues next.
Linux c507 had kick ordering/reconnect-stop but
no banner-actions policy.

Linux parameters (Qt6 desktop, mouse+keyboard,
resizable window, AT-SPI): QFrame banner above
the login form, not modal; kicked shows one
full-width Acknowledge QPushButton
(objectName `login_disconnect_acknowledge`),
keyboard-focused, Enter/Space activate; Escape
never dismisses a kicked banner. Keys only.

- D-C710-1 actions: kicked = Acknowledge only
  (no Reconnect/dismiss/View Chat even with
  retained chat); dropped = Reconnect + dismiss
  + View Chat iff retained; notice kicked
  defaults false; title key switches kicked.
- D-C710-2 canReconnect = showReconnect &&
  !working && name non-blank && (password ||
  optional) && TOS; label region/generic keys.
- D-C710-3 routing: Acknowledge dismisses to
  login form; dismiss/Escape only non-kicked;
  reconnect/view-chat refused acknowledge-only.
- D-C710-4 consumer counters/status/teardown.

Pending: Qt6/moc mount + base .so disconnect
feed U-66 contract-only; arm64 full suite CI;
#776 untouched. Next: Apple biometric
preference save seam / queued hover-label +
health-badge policies.
