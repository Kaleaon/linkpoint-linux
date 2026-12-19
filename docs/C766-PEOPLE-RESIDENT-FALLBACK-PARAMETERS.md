# C766 — People resident fallback + friend action l10n (Linux)

Origin: Android c719f72a (8cc982d4..c719f72a = 19c/55f; rest
merge/CI/test-viewport/Compose-decompose/source-scraping,
no other genuine contract). Apple 94444976..93a1133f =
1c/3f test-import guard, platform-trivial.

- D-C766-1: exact KEYs social_people_a_resident_fallback,
  social_people_resident_fallback, social_people_unfriend;
  Add Friend reuses social_profile_extras_add_friend.
  Entity-kind arg of every People formatEntityActionLabel
  site is the resident KEY, never English "resident".
- D-C766-2: hideNames -> a_resident (known name never
  leaks); shown known name verbatim; shown missing/blank
  -> resident. Fallbacks never conflated.
- D-C766-3: object owner / walk-to label / remove-friend
  confirm take known name else resident KEY, resolved
  once per card/row for Qt signal lambdas.
- D-C766-4: friend action unfriend/person-remove vs
  add-friend/person-add, enabled only when connected;
  Qt KEY-only, polite AT-SPI, no focus steal, keyboard-
  first, counters/teardown.

Pending: Qt6/moc People/radar mount + base .so people
feed + catalogue values U-66; arm64 CI; #776 untouched.
