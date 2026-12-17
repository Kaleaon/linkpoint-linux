# C712 — Biometric preference seam (Linux)

Mirror cycle 712. Newest Android `b8da91cc..0b99ce42` is the
destination health badge — Linux c711 already landed it from
Apple `09a704a1` (layout spacing/key aliases there are
Android-shell trivia). Queued parity advanced: Apple
`3a725b59` biometric preference save seam (session 1448) on
top of the c709 dismissal gate. Linux had no preference,
evaluate decision, or load/save seam.

- D-C712-1 threshold: default L$100, clamped 0..100000,
  presets 0/50/100/250/500/1000; custom values kept
  (clamped), never snapped to a preset.
- D-C712-2 evaluate: disabled or below-threshold allows
  directly (threshold 0 gates every payment); active +
  capable requires prompt; active + incapable falls back
  cleanly carrying the capability — never dead-ended.
- D-C712-3 load/save seam: unwritten keys keep opt-in-off
  defaults; threshold clamps on write AND read so the
  picker can never persist an out-of-range value; corrupt
  values fail safe to defaults, never to enabled.
- D-C712-4 consumer: toggle/picker are the only writers;
  counters/status/teardown.

Qt6 translation: QSettings (IniFormat, XDG
`~/.config/linkpoint/`) keys
`commerce/biometricPaymentConfirmEnabled` /
`commerce/biometricPaymentThresholdLinden`; settings toggle
(`biometric_payment_confirm_toggle`) + threshold picker
(`biometric_payment_threshold_picker`), keyboard-first,
AT-SPI labelled. Capability is polkit/fprintd-shaped, not
Face ID copy. Gate defaults off — behaviour unchanged until
the toggle lands. Qt6/moc mount + polkit/fprintd
authenticator + base .so payment feed pending U-66 —
contract only. No protocol invented.
