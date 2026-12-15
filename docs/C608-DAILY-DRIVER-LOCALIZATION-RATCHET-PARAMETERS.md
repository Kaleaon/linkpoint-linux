# C608 — Daily-driver localization ratchet (Apple PR #187)

Newest Apple landing 3654c92f..7cb45eae was a trivial
SwiftPM test-compile fix (2f +6/-4, UNVERIFIED-ON-APPLE),
so fallback PR #187 was mirrored: merge b55a251c (head
6b287404, base 14d840cc, 17f +9747/-1478). Daily-driver
views migrated to AppLocalization.string/plural, 263 new
dotted keys (393 typed), 5 plural keys, en/fr/ja parity,
ratcheting guardrail over 9 SwiftUI constructs. c457
catalog + c458 call-sites credited, not re-landed.

Linux translation (C++ Qt6 desktop, keyboard/mouse,
multi-window docked panels, XDG ui/locale preference,
AT-SPI names scanned as user-visible, X11+Wayland):
16-surface registry (local-chat, messages, friends,
inventory, outfits, voice-mixer, minimap, world-map,
grid-search, design-pack-shells, docked-session,
app-shell, login, language-settings, notice-banner,
login-pack-chrome) with QTranslator contexts; localized
calls lpTr/lpTrPlural/translate/QT_TR_NOOP/tr; per-surface
coverage + named offenders (surface/line/sink/literal);
ratchet baseline never rises, migrated surfaces stay at
zero; catalog parity en/fr/ja with %n numerus plurals.
Defects not copied: claimed-but-unmigrated LocalChat/
Friends (keys added, views absent from PR files and the
14-file guard list while 16 claimed — registry records
claimed vs guarded and claimAudit names the gap),
markers inside string literals/comments credited as
coverage (here comments and literal/raw-string bodies
are masked before marker search), sink-adjacent-only
literal scan missing wrapped/ternary/concatenated forms
(here every non-exempt literal in a sink's first
argument is an offender; item data after the first
top-level comma is never judged). Contract:
include/linkpoint_linux/DailyDriverLocalizationRatchet.h
(D-C608-1..7), harness
tools/daily_driver_localization_ratchet_harness.cpp.
Qt6/QTranslator/lupdate + base linux .so proof pending
U-66 — contract-only labelled.
C609 verification repair: a literal is exempt only
inside a localized call's span (mixed tr()+hardcoded
concat/ternary previously escaped); sinks must be whole
identifiers (resetText is not setText); catalog parity
checks %1/%n placeholder sets per locale and %% is an
escaped percent, not a numerus. Harness 117 -> 130.
