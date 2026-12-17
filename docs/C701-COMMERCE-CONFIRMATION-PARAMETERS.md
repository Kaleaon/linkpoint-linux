# C701 — Commerce confirmation shell (Linux parameters)

Mirror cycle 701. Newest deltas were trivial
(Android `896ee84b..084bb47d` CI-only; Apple
`73af03a0..3920a63f` localization conformance), so
this lands the queued #1474 remainder from the c700
audit: one shared commerce-confirmation shell for
buy land / sell land / pay / buy object. Policy:
`include/linkpoint_linux/CommerceConfirmationPolicy.h`,
decisions D-C701-1..4. Cockpit drag-drop/stylus
(#1252) stays queued.

## Behaviour mirrored

- Backdrop/outside click never dismisses, hard-coded
  in the shell, not caller-overridable. Escape,
  close button and Back dismiss only when
  `canDismiss`; while a submission is in flight
  `canDismiss` is false and the blocked attempt is
  reported (`onDismissBlocked` equivalent counter).
- Warning chrome: theme `warn` accent, 2px top
  warning border, decorative warning-icon chip
  (empty accessible name).
- Accessibility pane title defaults to the visible
  title; a flow may pass a more specific pane title
  (buy-object passes the object title).
- Adaptive width: viewport − 24 margin, min 280;
  narrow/tablet cap 440, desktop (≥840) cap 460.
  Max height 680, scrollable body beyond that.
- Itemized ledger card in every flow: Amount /
  Current Balance / Projected Balance rows with
  localized label keys, per-row error tinting,
  warning callout + trailing action on the balance
  row when the projection goes negative.
- Signed L$ formatting: negative renders `-L$ X`,
  never `L$ -X`, grouped integer.

## Linux parameters

- Qt6 desktop, mouse+keyboard, resizable
  multi-window: modal `QDialog`, no light dismiss;
  Escape and the window close button are the
  dismiss gestures. AT-SPI `accessibleName` is the
  pane title; the ledger card is one accessibility
  group reading amount/current/projected, never
  colour alone for the error tint.
- Status surface `objectName
  commerce_confirmation_status`, key
  `shell.commerce.confirmation_status`.
- Titles arrive as localized strings/keys from the
  caller; the shell hard-codes no English titles.

## Defects not copied

- Android guarded in-flight dismissal only on
  ObjectBuySheet; Linux derives
  `canDismiss = !submitting && caller` for all
  four flows.
- Android's narrow width branch had no cap
  (599 → 575, 600 → 440 discontinuity); Linux caps
  it at 440 so width is continuous at 600.
- Android's signed formatter overflowed on
  `Int.MIN_VALUE`; Linux formats via unsigned
  magnitude (INT64_MIN safe, pinned).
- Linden payment titles were hard-coded English;
  Linux carries localization keys only.

## Pending (honest labels)

Qt6/moc dialog mount + base .so commerce feed are
U-66 contract-only; arm64 full suite is CI pending;
#776 untouched. No protocol behaviour invented —
shell confirmation policy only; amounts/balances
come from the base feed when U-66 lands.
