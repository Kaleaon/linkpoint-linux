# C587 — Buy L$ shortfall actions (Android PR #697, Linux parameters)

Android PR #697 (merge `3fc17cbb`, head `763fd845`, 4 files
+250/-15) wires the active grid's validated `buyCurrencyUrl`
into `ObjectBuySheet` and `LindenPaymentModal`: an inline
outlined **Buy L$** button appears exactly in balance-
shortfall states, matching `BuyLandModal` and
`BalanceAndPaymentsDialog`. Not shipped in a release yet
(direct tag `v2.0.0.575` predates it; 576–578 absent).

Linux expression (Qt 6, contract-only; Qt build and base
linux `.so` proof U-66 pending), in
`include/linkpoint_linux/BuyLindenShortfall.h`, crediting
c463 `ShoppingSheets.h`, the payment-modal contract, c469
`EndpointPolicy.h` and c522 BuyLand — none duplicated:

- The URL comes from the **active grid** and is validated
  as https-only (no userinfo, sane host/port) inside the
  offer predicate and again at click; a grid-key or
  custom-grid change invalidates the cached URL, and an
  unknown grid offers nothing. (Origin defect not copied:
  its predicate trusted a caller-validated non-blank
  string, so a raw `http://` value would offer.)
- Object buy: offer iff unaffordable (price > 0, known
  balance < price) or a late `InsufficientBalance` result;
  Confirm stays disabled while unaffordable; exactly one
  button — inside the shortfall card when unaffordable,
  below the feedback error otherwise
  (`object_buy_buy_l_button`).
- Payment: offer iff validation is `InsufficientBalance`,
  on both entry (`payment_entry_buy_l_button`) and confirm
  (`payment_confirm_buy_l_button`) steps, including a late
  rejected submission; all other validation kinds offer
  nothing.
- Late-error state clears on submit start, amount edit and
  review advance, and when the shortfall actually resolves
  — not merely because the balance value changed while
  still short (origin behaviour hardened). An unknown
  balance alone is never a shortfall; free purchases never
  offer.
- Launch is the external browser only
  (`QDesktopServices::openUrl`), revalidated at click,
  failure is a plain false, and the checkout dialog stays
  open with state intact — no in-app web view.
- Qt presentation: outlined `QPushButton`, minimum height
  48, external-link icon, Tab order error → Buy L$ →
  confirm, AT-SPI label from the reused
  `commerce_linden_payment_modal_buy_l` string (no new
  strings) with an "opens external browser" description,
  theme tokens only.

Catch-up, not faked: wiring into the Qt object-buy and
payment dialogs, the live grid `buyCurrencyUrl` feed, and
Qt6/`.so` proof (U-66) remain owed.
