# Chat modernisation — Linux parameters (mirror cycle 139)

Source: linkpoint-pc remote main `be19cf5b` ("Modernization pass 2",
local twin `c257520` in pc-seed), `ChatModern.kt` (190 lines) +
`SelfTest.kt` `runPass2Checks` chat vectors. ONLY slice 2 of the
be19cf5b bundle is mirrored here — O7-a slice 1 landed in cycle 138;
inventory favourites, minimap, adaptive quality, font scaling and
O4 panels are queued for later cycles. The PC slice is bridge-side
and pure where it matters: mention detection runs over the core's
existing `ChatEntry` fields, snooze is a bridge notification
preference (the base pushes no notifications of its own), and the
torn-off registry is window bookkeeping. No base change was needed
on the PC, and none is claimed here — the symbols below are the
Linux shell-side contract the real `.so` must satisfy.

## The three behaviours

### 1. @mentions (official viewer 26.5 / Firestorm)

`MentionDetector.findMentions(text, fullName)` returns every span
`[start, endExclusive)` where the text addresses the signed-in
resident, in order, non-overlapping. Name forms
(`MentionDetector.nameForms`): the full name, the first name, and
the last name when it is not the generic `"Resident"`
(case-insensitive) — in that order, de-duplicated. Each form is
tried bare and `@`-prefixed, longest first, so `"@Kaleaon Resident"`
wins over `"@Kaleaon"`. A match may only start at a token boundary
(start of text, or the previous byte is not a word character) and
must end at a token boundary too. A word character is a letter, a
digit, `_` or `.`.

`MentionDetector.isMentionFor(entry, fullName)` surfaces a line as a
mention only when it is live and incoming: never our own words
(`outgoing`), never a history row (`history`), never a system line
from the resident themself (`fromName == fullName`,
case-insensitive) — and the text must mention them.

### 2. Group snooze (Catznip pattern)

`GroupSnooze`: while a group is snoozed its chat still renders in
the transcript, but it does not raise unread / notification
surfaces. Durations: 1 hour (`3_600_000` ms), 8 hours (`28_800_000`
ms), or indefinite (`Long.MAX_VALUE` = until turned back on).
State is a `groupId -> expiry epoch ms` map, persisted per account
in a properties file (the `AccessibilityStore` pattern: fail-open
load, atomic save). Serialisation is the v1 format:

```
# linkpoint-group-snooze v1
<uuid>=<until-ms>
```

one line per entry, sorted by group-id string. Parsing skips blank
lines, `#` comments, lines without `=`, unparseable UUIDs and
unparseable expiries; a duplicate group id keeps its first position
and takes the LAST value. `pruneExpired` drops timed snoozes whose
expiry has passed and keeps indefinite ones. A snooze is live while
`now < until` and dead AT the expiry instant.

### 3. Torn-off IM conversations (Firestorm pattern)

`TornOffConversations` is pure set bookkeeping: the set of partners
whose conversation currently lives in its own window. `detach`
adds, `reattach` removes, `isDetached` tests, `prune` keeps only
partners that still have a conversation (prune on rebuild). The PC's
`Main.kt` owns the actual frames and renders the same transcript
content into them.

## Linux parameters (translation, never a copy of the PC shell)

- **Resizable desktop window.** A torn-off IM is a separate Qt
  top-level window (`QWidget` with `Qt::Window`), resizable like
  every other Linux window — not a Swing `JFrame`, not a docked
  panel. Its geometry follows the saved-viewport contract from
  cycle 138 (`lp_viewport_save_geometry` /
  `lp_viewport_restore_geometry`).
- **Keyboard-first Tab/Enter/Esc.** The chat input keeps focus
  discipline: Tab moves between transcript, input and the mention
  completion popup; Enter sends; Esc closes the popup first, then
  the torn-off window (never the session). The completion popup is
  a Qt widget over `lp_chat_find_mentions` — it is shell-side list
  filtering over known resident names, not a C-ABI symbol.
- **XDG config `~/.config/linkpoint/`.** Snooze state persists per
  account as `linkpoint-group-snooze-<safe>.properties` under the
  XDG config dir (`$XDG_CONFIG_HOME/linkpoint/`, else
  `~/.config/linkpoint/`), where `<safe>` is
  `(gridKey + "-" + username)` with every byte outside
  `[A-Za-z0-9_.-]` replaced by `_`. The PC writes the same file
  next to its working directory; the Linux path is the XDG form.
  Saves are atomic (`lp_layout_save_atomic`: temp file in the same
  directory + fsync + rename(2)); a missing file loads as an empty
  map (fail-open), never an error.
- **Password never stored.** Nothing in this slice touches
  credentials — the snooze file holds group UUIDs and expiries
  only.
- **Per-install device id hashed by base.** Unchanged by this
  slice; no device identity crosses the chat-modernisation
  symbols.

## C ABI contract (this cycle)

In `include/linkpoint_base.h`, section "Chat modernisation
(be19cf5b slice 2)":

- `LpMentionMatch` `{start, end_exclusive, token[256]}`.
- `lp_chat_mention_name_forms(full_name, forms, cap, out_count)` —
  the name forms above; a form longer than 127 bytes is skipped
  (never written, never counted); blank full name is
  `LP_INVALID_ARGUMENT`.
- `lp_chat_find_mentions(text, full_name, out, cap, out_count)` —
  the spans above; blank text/full name matches nothing
  (`LP_OK`, count 0); `out_count` may exceed `cap`. A name form
  longer than 255 bytes never matches (the token bound).
- `lp_chat_is_mention_for(entry, history, full_name)` — 1/0, or
  -1 for NULL args. `history` is a separate parameter because
  `LpChatEntry` carries no history flag (the base model has
  none).
- `LP_CHAT_SNOOZE_ONE_HOUR_MS` (3600000), `LP_CHAT_SNOOZE_EIGHT_HOURS_MS`
  (28800000), `LP_CHAT_SNOOZE_INDEFINITE` (`INT64_MAX`).
- `LpChatSnoozeEntry` `{group_id[37], until_ms}`.
- `lp_chat_snooze_is_snoozed(until_ms, now_ms)` — 1 while
  `until == INDEFINITE || now < until`.
- `lp_chat_snooze_until(now_ms, duration_ms)` — `now + duration`,
  `INDEFINITE` for an indefinite duration, saturating at
  `INT64_MAX`.
- `lp_chat_snooze_serialize(entries, count, out, cap, out_len)` —
  the v1 text, sorted by group id; short buffer is
  `LP_INVALID_ARGUMENT` with the full length in `out_len`.
- `lp_chat_snooze_parse(text, out, cap, out_count)` — the parse
  rules above; NULL/empty text is an empty map.
- `lp_chat_snooze_prune_expired(entries, count, now_ms, out, cap, out_count)`.
- `lp_chat_snooze_file_path(grid_key, username, out, cap, out_len)` —
  the XDG path above.
- `lp_chat_snooze_save(path, entries, count)` — serialize + atomic
  write; `LP_ILLEGAL_STATE` when the file cannot be written.
- `lp_chat_snooze_load(path, out, cap, out_count)` — fail-open:
  a missing/unreadable file loads as an empty map with `LP_OK`.
- `lp_chat_torn_off_is_detached(detached, count, partner)` — 1/0,
  -1 for NULL args.
- `lp_chat_torn_off_detach / reattach / prune` — the set logic
  above, order preserved, `out_count` may exceed `cap`.

The pure helpers are computed for real by the stub; the snooze
save/load verbs are local filesystem operations and run for real
too. No session verb is declared: the base is still not linked,
and the mention/snooze/torn-off state lives behind these
`lp_chat_*` symbols, not behind a live session.

Deliberately NOT declared: no completion-popup symbol (Qt widget),
no send/chat verb, no notification symbol, no mention-highlight
rendering symbol, no IM-window symbol (Qt top-level), no
snooze-setter session verb (the shell owns the map; the base
pushes no notifications to suppress).

## Vectors (tools/chat_modernisation_harness.cpp, 74 checks)

- **V-CM-1** — `@full name`, `@first name` and bare first name all
  match with word boundaries (spans 0..17, 4..12, 0..7); `"Kaleaons"`,
  `"Resident evil fan here"` and unrelated text never match.
- **V-CM-2** — longest form wins (`"@Kaleaon Resident"` is one span
  0..17; bare full name one span 0..16); `'@'` after a word char is
  not a mention start, but the bare name after it still matches
  (`"x@kaleaon"` → span 2..9, token `"kaleaon"` — `'@'` is not a word
  character); `'.'` is a word character (`"@kaleaon."` does not
  match, `"@kaleaon!"` does); case-insensitive with the token's case
  preserved; two mentions are two ordered spans; blank text matches
  nothing; NULL args are `LP_INVALID_ARGUMENT`; `out_count` may
  exceed `cap`.
- **V-CM-3** — name forms: `"Kaleaon Resident"` → full + first only;
  `"Lyra Sunspire"` → full + first + last; single name → itself;
  extra whitespace collapses; blank/NULL full name is
  `LP_INVALID_ARGUMENT`.
- **V-CM-4** — `isMentionFor` excludes outgoing, history and self
  lines; NULL args are -1.
- **V-CM-5** — snooze durations; one-hour expiry is `now + 3600000`;
  live before expiry, dead AT the expiry instant and after;
  indefinite never expires; `until` saturates at `INT64_MAX`.
- **V-CM-6** — serialize writes the v1 header + sorted lines;
  parse round-trips; junk lines skipped, duplicate takes the last
  value; NULL/empty text parses empty; prune drops expired timed
  snoozes and keeps indefinite; short serialize buffer reports the
  full length.
- **V-CM-7** — snooze file path is the XDG file with the username
  sanitised (`"Test Resident"` → `"Test_Resident"`);
  `XDG_CONFIG_HOME` honoured; save/load round-trips in a temp dir;
  no temp file remains after save; missing file loads empty;
  save into a missing dir is `LP_ILLEGAL_STATE`.
- **V-CM-8** — torn-off detach/reattach/prune set logic (the PC
  vector verbatim, plus idempotent detach and absent-partner
  reattach no-ops).

## Traps pinned (do NOT "fix" them)

- A substring inside a longer word never counts.
- The generic last name `"Resident"` is never a name form.
- `'.'` IS a word character; `'@'` is NOT — so `"@kaleaon."` does
  not match, `"@kaleaon!"` does, and `"x@kaleaon"` matches the bare
  name at 2..9.
- The token keeps the text's case (`"@KALEAON"` stays `"@KALEAON"`).
- A snooze is dead AT its expiry instant, not one ms after.
- A duplicate group id in a snooze file keeps its first position
  and takes the LAST value.
- A missing snooze file loads as an empty map, never an error.
- The stub's case folding and word-character test are ASCII
  (`isalnum`); the Kotlin rule is Unicode — the real `.so`
  follows Kotlin, and a non-ASCII name or text is the one place
  the stub and the `.so` may disagree.

## Live legs (wait on the base .so + Qt 6 + a live session)

- **L-CM-1** — mention detection against a live local-chat line
  (incoming `@<name>` highlights; outgoing/history/self never
  surface).
- **L-CM-2** — mention completion popup in the Qt chat input
  (keyboard-first: type `@`, arrow through names, Enter completes).
- **L-CM-3** — group snooze round-trip: snooze 1h/8h/indefinite
  from the group menu, restart the shell, snooze still holds;
  expiry lifts it; the transcript still shows the snoozed
  group's lines with no unread badge.
- **L-CM-4** — torn-off IM: detach a conversation to its own
  resizable Qt window, send/receive there, reattach, no message
  lost; prune on rebuild drops partners with no conversation.
- **L-CM-5** — snooze file survives a crash mid-save (atomic
  write: previous file byte-identical, no temp remains).

## Gaps

- **G-CM-1** — the mention completion popup's name source (which
  residents are offered) is Qt-side and unpinned: the PC offers
  names from the session; the Linux list source (nearby avatars?
  friends? recent speakers?) is a follow-up decision.
- **G-CM-2** — mention highlight rendering (colour/weight in the
  Qt transcript) is Qt-side and unpinned; no C-ABI symbol.
- **G-CM-3** — the snooze durations are the Catznip three only;
  a custom duration has no UI and no symbol.
- **G-CM-4** — torn-off window geometry persistence reuses the
  cycle-138 saved-viewport contract; per-partner geometry is not
  specified yet.
