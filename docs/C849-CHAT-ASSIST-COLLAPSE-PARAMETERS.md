# C849 — Idle chat-assist strip collapse + inline recall (Linux parameters)

Origin: Apple `543ba699` s1679 "collapse idle chat assist
strip, inline recall trigger (Android `86f23a98`)", the
sole commit in Apple dfd0d972..543ba699 (4f). Android
d609245e..382c0ad3 is spotless-format only (7f), no
product contract. iOS previously showed the history row
whenever recall was possible — whenever any sent history
existed.

Linux gap was grep-verified: c798
`ChatComposerAssistPolicy` carries the history buffer,
per-thread store, mention matcher and key handling, but
no idle collapse, inline recall trigger, or `hasHistory`.
This policy sits alongside c798; c798 is untouched.

Policy: `include/linkpoint_linux/ChatAssistCollapsePolicy.h`,
`linkpoint::chatassistcollapse`, decisions D-C849-1..4.
ABI + stub: `lp_c849_chatassistcollapse_*`.

## D-C849-1 — Strip collapse

History strip shows iff actively recalling. Assist strip
shows iff @mention suggestions are present or recall is
active; idle collapses to zero height, never a reserved
empty row. Mere recall-possibility (history exists) never
shows the strip.

## D-C849-2 — Inline recall trigger

`hasHistory` = c798 buffer entry count > 0 (negative
refused). The inline trigger beside Send shows iff
hasHistory, not already recalling, and the draft is
exactly empty (a whitespace draft is non-empty, matching
upstream `text.isEmpty`). Stable objectName
`chat_composer_history_recall`; label reuses c798
`social_chat_history_prev_cd` — 0 new keys.

## D-C849-3 — Mention commit

A valid mention selection commits in the same event; an
active input-method composing/preedit span never defers
it. No selection = no commit. Hardware Up/Down recall
stays c798's rule, unchanged.

## D-C849-4 — Label / counters

Qt6 desktop composer (mouse+keyboard, resizable
multi-window); inline keyboard-focusable recall button,
AT-SPI label from the reused key. Caller-resolved label
blank/%-bearing or unknown locale shows the KEY, never
English. Counters strip-shown/collapsed/triggers/commits/
key-shown/refusals; teardown refuses further work. No
SwiftUI/Compose surface, 44pt target, or chevron glyph
copied — layout is the Qt mount's.

## Pending

Qt6/moc composer mount and base .so feed (U-66) remain
contract-only; arm64 CI pending; #776 untouched; parked
D774+ design chain untouched. Full ctest / build_manifest
deferred (c798-c849 manifest catch-up queued) — light
verification only.
