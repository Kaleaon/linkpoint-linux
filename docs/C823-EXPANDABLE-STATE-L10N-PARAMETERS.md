# C823 — Expandable state l10n parameters (Linux)

Origin: Android `19487cf3` "i18n(a11y): localize
expanded/collapsed TalkBack state defaults" (newest
`c2bf41dc..b4be5978` = 6c/7f; benchmark, GLES-scope and
cockpit-test facets queued; Apple `cf76c499..3a3c17b9` is the
c822 planet-viewport mirror, already landed here).
`ThemedDropdownSelector` defaulted its state labels to
hardcoded English "Expanded"/"Collapsed" and its only
production caller (BuyLandModal's group selector) passes no
labels; the inventory recents toggle likewise hit
`linkpointExpandableState`'s English defaults. Android now
defaults the selector to the existing
`a11y_state_expanded` / `a11y_state_collapsed` resources
(already x11, English byte-identical), requires explicit
labels on the non-composable modifier so no future trigger
can silently fall back to English, and passes the localized
resources from the recents toggle. English builders remain
pure-JVM test seams.

Linux gap was grep-verified: no `a11y_state_*` key in the
tree. Policy: `include/linkpoint_linux/ExpandableStateL10nPolicy.h`,
decisions D-C823-1..4 in its header.

## Linux parameters (translation, not copy)

- Qt6 desktop, mouse+keyboard, multi-window; Filament on
  Vulkan over the linkpoint-base linuxX64/linuxArm64 C ABI.
- AT-SPI expanded state carries the bool;
  `accessibleDescription` carries the localized text, under
  the caller's stable unlocalized objectName
  (`themed_dropdown_selector`, `inventory_quick_recents_toggle`).
  No TalkBack/Compose parameter is copied.
- Not a live region: the AT-SPI state-changed event is the
  announcement; no polite-announcement spam, no extra focus,
  no layout change.
- Selector-equivalent may default, but its default resolves
  `a11y_state_*` fresh per locale, never a literal. Plain
  trigger helper requires BOTH explicit labels; blank on
  either side, a `%`-bearing template, or identical labels
  for both states are invalid — never an English fallback.
- Catalogue: 2 existing keys, 0 new, x11 locales (en, ar, de,
  es, fr, it, ja, ko, pt-rBR, ru, zh-rCN), no conversions.
  Missing/blank locale shows the KEY itself, never English.

## Verification / pending

Light only (disk 56G, barely above the 55G floor): strict
`-Werror` ASan+UBSan policy replica and `g++ -fsyntax-only`
on the stub TU. Full ctest and the build-manifest/count bump
are deferred (README stays c797 328/76100; c798-c823 manifest
catch-up queued). Qt6/moc selector+recents mount + base `.so`
feed (U-66) pending; arm64 CI pending; #776 untouched.
Queued: AO per-slot 17x11, BoM skirt drain, plurals
call-site atomicity, voice-radar, Filament guard/GLES
translate (09535053 scope facet).
