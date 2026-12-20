# C798 — Chat composer assist parameters (Linux)

Origin: Android `31748b7a` "Add shared chat input history recall and
@mention autocomplete" (10 files, read exact via PAT). Linux gap
grep-verified: no `ComposerAssist` / `social_chat_history` /
`social_chat_mention` contract in the tree before this cycle.

Linux translation: Qt6 desktop, mouse+keyboard, multi-window chat
composers (QPlainTextEdit-class; plain Up/Down single-line,
Ctrl+Up/Down multiline; QListWidget-class mention popup), Filament
Vulkan over base linuxX64/linuxArm64 C ABI. Buffer/matcher/key
contract is shared; rendering is shell. Resident ids are opaque
strings here (UUID in base). Qt6/moc mount + base .so feed remain
U-66 contract-only; arm64 full suite CI pending.

## D-C798-1 History buffer
Max 50 lines default (positive required); blank ignored;
consecutive duplicates suppressed, non-consecutive kept; oldest
evicted past cap. Recall previous saves the active draft on entry
and steps older; recall next steps newer and past-newest restores
the saved draft and exits recall. Record/cancel/clear exit recall.

## D-C798-2 Per-thread store
Max 64 threads default; recording re-orders the thread newest and
evicts the oldest thread past cap; blank record is a no-op.
`bindAccount` trims, blank ignored, same account preserves,
different account clears all. `clear(key)` / `clearAll` (unbinds).

## D-C798-3 Mention matcher
Query only for a collapsed selection, `@` at a whitespace/start
boundary on the current line, query ≤48 chars, no leading/double
space; email-embedded `@` never triggers. Match dedupes by id
keeping the closest, trims names, drops blank/placeholder names,
sanitizes distance to finite ≥0 else unknown. Rank: full-name
prefix 0, word-boundary prefix 1 (separators space `.` `_` `-`),
else no match. Sort distance ascending (unknown last), then rank,
then lowercase name; cap 8 default. Apply replaces with
`@<name>` plus one trailing space unless one already follows;
cursor lands after that space.

## D-C798-4 Keys / consumer
Exactly 6 keys (`social_chat_history_next_cd`,
`social_chat_history_prev_cd`, `social_chat_history_recalling`,
`social_chat_mention_chip_cd` (1 arg),
`social_chat_mention_chip_distance_cd` (2 args),
`social_chat_mention_distance_short` (1 arg); history keys 0 args),
KEY-only; the Android commit added them to `values` only, so no
x11-locale claim is made here. Missing locale shows the KEY
itself, never English. Qt objectName + KEY only, polite AT-SPI,
no focus steal, draft/mention text never in the announcement;
counters; teardown clears/refuses.

Defects not copied: unbounded history, consecutive duplicates,
draft lost on recall, history leaking across accounts, email `@`
triggering, farther duplicate winning, unknown distance sorting
first, substring matches, double trailing space, plain Up
hijacked in multiline, hardcoded English, English masking.
