# C631 — Typed profile notice (Linux parameters)

Mirror cycle 631. Origin this cycle: Apple
`dc926f6e..63b47380` is one test-only commit
(`63b47380`, HttpResponseCapPolicyTests declared-length
stubs now `finishLoading: true` because CFNetwork
coalesces the response until loading finishes; the
delegate must still reject on response delivery). No
mirror contract there — the Linux cap contract already
pins finish-before-cancel (c629) and headers-alone
rejection (c627). Fallback is the queued c630 follow-on.

Audit: the profile status notice was the last verbatim
text in the typed status owner. `SessionController`
emitted a preformatted English string (hardcoded
"Resident UUID is unresolved.", or `name + ": " + reason`),
`main.cpp` discarded `residentId` and `loadState`, and
`applyStatus()` rendered the arg verbatim — so a language
change left it stale, an empty display name rendered
": reason", and two residents sharing a name and state
suppressed each other in the equality guard.

## Decisions

- **D-C631-1 — typed state crosses the signal.**
  `residentProfileNotice(displayName, residentId,
  loadState, reasonKind)` carries data only;
  `ProfileNoticeState` order mirrors
  `socialprofile::LoadState`, `ProfileNoticeReason` is
  None / UnresolvedUuid / NotConnected /
  GridServiceNotConnected. No localized or preformatted
  text crosses.
- **D-C631-2 — one retranslating projection.**
  `applyStatus()` renders `"%1: %2"` in the social
  domain, the reason through its existing source string,
  and an empty/whitespace name as localized "Resident"
  (c626). `statusNoticeRetranslatable` is now true for
  every kind; catalogue entries ride the i18n pass
  (`lpTr` falls back to the English source until then).
- **D-C631-3 — identity in equality.** Resident id,
  state, and reason participate in `StatusNotice`
  equality, so a different resident or a state change is
  never suppressed as a duplicate; transient survival
  across redundant session NOTIFYs (c630) is unchanged.
- **D-C631-4 — exhaustive honest mapping.** Invalid UUID
  → Unavailable/UnresolvedUuid; logged out →
  Unavailable/NotConnected (beats any cached name,
  c626); otherwise PendingBaseVerb/
  GridServiceNotConnected — the pending gateway stays
  honest Unsupported, never a fabricated Loaded.
  `pendingOutcome`/`resolveLoad` still decide; the
  typed mapping is asserted against them.

Qt parameters: desktop `QStatusBar`, plain text, focus
never stolen, no persistence (presentation scope, c621).

## Pending (honest)

Qt6/moc build pending (no Qt 6 on this VM): `main.cpp` /
`SessionController` wiring is contract-verified only.
Base linux `.so` (U-66) pending: `lp_c631_profilenotice_*`
is a labelled stub contract, not a linked base export.
No protocol behaviour invented; #776 untouched.
