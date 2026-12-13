# C522 — BuyLand covenant timeout / retry / inline error (Linux)

Mirror cycle 522. Android PR #366, merge
`1b188f0068d1c536332b76c0c0b6f2d30a7efe79`, head
`705bb7a5456b58ac93de466dc0cce737665ed965`, base
`fea8865c9b9f31272fa3ee10196a6c05cac631ca`, 3 files +128/-29
(`BuyLandModal.kt` +85/-27, `strings_commerce.xml` +3,
`BuyLandAndCommerceUiTest.kt` +40/-2; exact via PAT `gh.py`
pulls/366+files, GH_LIMIT=1000000, uppercase). Shipped in
v2.0.0.433 (direct-tag lookup; tag target `aaf71c41`, compare
merge...target ahead 63 — merge is an ancestor).

Contract: `include/linkpoint_linux/BuyLandCovenantError.h`
(D-C522-1..6), harness `tools/buy_land_covenant_error_harness.cpp`,
C ABI `lp_c522_buyland_*` in `include/linkpoint_base.h` + stub.
No prior Linux BuyLand/estate-covenant contract existed; credits
c18 payment/group parameters, U63 i18n catalogue pattern, c510
focus/a11y. Camera-bookmark Linux leg still owed — noted, not
displacing this target.

## Semantics mirrored

- Covenant request moves into an effect keyed by
  covenantId + retryNonce: exactly one `requestEstateCovenant()`
  per generation when no covenant is loaded, none when an id is
  already present, cancellation never becomes an error state.
- 8,000 ms reply timeout (`COVENANT_REPLY_TIMEOUT_MS`, matching
  ViewerSession's 8 s pattern): still-null covenantId after the
  deadline → Failed with localized timeout string. A reply
  before the deadline cancels the timeout; a late reply after
  Failed recovers. A throwing request fails immediately with
  its non-blank message or the localized request-failed string
  (also replacing the hardcoded fetch-failure literal).
- Retry: full-width outlined button, 48 minimum height,
  `buy_land_covenant_retry_btn`, clears submission error and
  bumps the nonce so the effect re-issues the request — the
  discarded `runCatching` inline request is gone.
- Inline submission error banner above the bottom divider/action
  bar on Rejected/Disconnected, dual-delivered with the existing
  status callback; disconnected uses the new localized string
  nested in the rejected format. Cleared on ownership-mode edit,
  group pick, covenant-acceptance toggle, covenant retry, and
  successful (Sent) submission.
- Banner: theme tokens only (errorContainer 0.35 alpha, 1px
  error border 0.6 alpha, small shape, 12×10 padding, 8 spacing,
  18px decorative error icon, bodySmall error text), polite
  live-region semantics, `buy_land_submission_error`. Three new
  localized strings with exact English in the header.

## Linux translation

Qt6 QDialog (resizable desktop window, keyboard-first): Retry is
a full-width QPushButton, minimumHeight 48, objectName
`buy_land_covenant_retry_btn`, Tab-reachable with visible focus,
Enter/Space activation, AT-SPI accessible name from the localized
Retry string. Banner is a QFrame/QLabel pair above the dialog
button box, objectName `buy_land_submission_error`, polite
accessible announcement, never steals focus; colours from the
active theme/palette tokens, no hardcoded colours. Strings go
through the U63 `.ts` catalogue (`commerce.buy_land.*` keys).
No new persisted state — timeout/error are session-only, XDG
config untouched. Filament/Vulkan surface unaffected.

## Defects not copied

1. Raw exception message surfaced verbatim (unlocalized,
   unbounded) — sanitised here: control chars stripped, capped
   at 200 chars, blank → localized fallback.
2. Stale `submissionError` across parcel change / dialog reopen
   (unkeyed `remember{}`) and during an in-flight resubmit —
   cleared on submit start, parcel change, and reopen here.
3. Source-text regex contract tests with no behavioural
   timeout/retry coverage — this harness tests the state
   machine behaviourally (deadline boundary, late reply, stale
   generation, retry refusal while Loading/Ready).
4. Retry clearing an unrelated submission error — kept as
   specified behaviour, recorded.
5. Fixed 8 s timeout conflating slow grid with dead session —
   kept (ViewerSession pattern), recorded, not silently changed.

## Pending (honest)

Qt6 BuyLand dialog wiring (no BuyLand surface in `src/` yet),
base linux `.so` covenant/purchase session calls, live grid leg.
Contract + harness proof only; nothing here claims a live
purchase or covenant fetch.
