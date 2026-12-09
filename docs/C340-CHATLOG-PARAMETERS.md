# C340 ChatLogStore — Linux parameters

SPDX-License-Identifier: MIT

Mirror cycle 340 (Dec 8, 2026). Android side landed in
Kaleaon/Linkpoint-Android remote commit a60b1d1c ("feat(viewer):
add new UI layout packs and movement preferences", v2.0.0.106
"Linkpoint 2.0.4", remote main d7557524), file
`app/src/main/kotlin/app/linkpoint/viewer/data/ChatLogStore.kt` —
ADDED in a60b1d1c, +168 lines, blob
5e2ffc127fba47783de2d6144c3b14450d3e5b0a (6,392 B), fetched fresh
via the GitHub API and SHA-verified this cycle. The C ABI contract
is `include/linkpoint_base.h` ("C340 ChatLogStore"); the check is
`tools/chatlog_harness.cpp` (129 checks, all green against the
stub). This doc is the Linux shell-side remainder: the Qt 6
consumption of the store — file layout, channel picker + search
UI, Save-dialog export.

## 1. What the core gives the shell

- **One record, six fields.** `ChatLogRecord(timestampMs,
  channelKey, channelLabel, senderName, message, outgoing)` —
  a single persisted local-chat, direct-IM, or group-chat
  transcript line. The store holds three verbs: `append`
  (skip blank messages, trim, UTF-8 append one line),
  `loadAll` (missing file or any read error loads as empty),
  `clear` (delete the file when it exists).
- **Retention is constants, not prefs.** The transcript file is
  trimmed after every append when it exceeds 4 MiB, keeping
  the last 8,000 lines. There is no retention setting to wire
  and no per-message delete/edit — the store has append /
  loadAll / clear only.
- **Pure companions, no session needed.** `sanitizeKey`,
  `encodeRecord` / `decodeRecord` (tab-delimited 6 fields,
  `\` → `\\`, TAB → `\t`, LF → `\n`, CR stripped),
  `channels()` (ordered distinct list, "All" first),
  `filter()` (case-insensitive substring over message /
  sender / channel label + exact channel match), and
  `formatPlainTextExport()` (the `# Linkpoint Chat Log — <account>
  (<channel>)` header + `[yyyy-MM-dd HH:mm:ss] [<channel>]
  <You|sender>: <msg>` lines, local timezone). All six are
  computed FOR REAL by the stub and pinned by the harness.
- **Zero-permission, app-private, per-account.** On Android
  the store lives under `filesDir/chat_logs/<sanitized account
  key>/transcript.log` and needs no storage permission. The
  channel constants are `CHANNEL_ALL = "all"` and
  `CHANNEL_LOCAL = "local"`.

## 2. Linux file layout (XDG-persisted)

- The shell passes `~/.config/linkpoint/chat_logs` as
  `root_dir`, so the on-disk layout is
  `~/.config/linkpoint/chat_logs/<sanitized account key>/transcript.log`
  — the same `<root>/<safe>/transcript.log` shape as Android's
  `filesDir/chat_logs/<safe>/transcript.log`. The directory
  already holds the D261 `ao.conf` and the camera presets file
  one level up (`~/.config/linkpoint/`), so the chat log sits
  beside them, not in a new location.
- The account key is sanitized by the SAME `sanitizeKey` the
  D261 AO profile store uses (`ao_profile_<safe>` — see the
  D261 section of the header): trim, lowercase, `[^a-z0-9._-]`
  → `_`, blank → `default`. One rule, two consumers; a key
  that sanitizes differently on Linux than on Android would
  split one account's transcript from its AO profile, so the
  harness pins the multi-byte rule (`Jürgen` → `j_rgen` —
  one `_` per Unicode character, not per UTF-8 byte).
- The transcript file is plain UTF-8 text, one record per
  line, tab-delimited. A user may read it directly; the shell
  never writes anything else into the `chat_logs/` tree.
- **Not the U-54 archive.** U-54 cross-device history lives
  under `~/.config/linkpoint/chat_service_<resident>.csv`
  (server-side rows fetched via caps). The chat log is the
  LOCAL transcript and never merges with it; the two files
  have different formats, different prefixes, and different
  lifetimes. Do not point the chat-log UI at the U-54 CSV.

## 3. Qt 6 consumption

- **Transcript window.** A resizable child window (same
  window class as the AO drawer and the camera floater):
  channel picker at the top (the `channels()` list — "All"
  first, then each distinct channel in first-seen order),
  a search field beside it, and the transcript list below
  (oldest first, the `loadAll` order). Keyboard-first:
  Tab walks picker → search → list → export button,
  Enter activates, Esc closes the window. The list renders
  `[yyyy-MM-dd HH:mm:ss] [<channel>] <sender>: <msg>` —
  the export line shape, without the `#` header.
- **Search + filter.** Typing in the search field runs
  `lp_chatlog_filter` over the loaded records with the
  picked channel key (`"all"` for the "All" entry); the
  query is trimmed and case-folded by the helper, so the
  UI passes the raw field text through unchanged. An empty
  query shows every record in the picked channel. The
  filter is a pure function over loaded records — no
  re-read of the file per keystroke.
- **Export.** An "Export…" button runs
  `lp_chatlog_format_plain_text_export` over the CURRENTLY
  FILTERED records (not the whole log) with the account
  label and the picked channel's display label ("All
  Channels" for the "All" entry), then offers the text
  through a Qt Save dialog (default name
  `linkpoint-chat-log-<account>.txt`). Android exports
  through Share / SAF `CreateDocument`; Linux has no SAF,
  so the Save dialog IS the translation — same text, same
  header, platform-native destination. No ViewerNotice
  equivalent is claimed: the export is a file, not a
  notice, and the drawer shows no toast on success.
- **Clear.** A "Clear log" action in the window menu calls
  `lp_chatlog_clear` for the current account (deletes
  `transcript.log`). No confirmation dialog is specified
  yet — the Android side has no confirm step either; if
  the shell adds one, that is shell UI, not a contract
  change.
- **Wiring (specified, not built).** The ChatScreen /
  WorldChatBar side of a60b1d1c (ChatScreen.kt +107/−12,
  WorldChatBar.kt +19/−8, Prefs.kt +66/−1) is the Android
  UI/wiring surface for this store; the Linux equivalents
  (chat bar hook that appends each incoming/outgoing line,
  transcript window launch point) are Qt 6 shell work that
  waits on the `.so` link — this cycle declares the
  contract only. The store appends the TRIMMED message and
  skips blank messages, so the chat bar passes the raw
  line and never pre-filters.

## 4. Test vectors (from the harness)

- **V1 — sanitize:** `Test User` → `test_user`;
  `  Alice@Example.COM  ` → `alice_example.com`; `` →
  `default`; `a/b\c:d` → `a_b_c_d`; `Jürgen` → `j_rgen`;
  `a€b` → `a_b`; emoji (4-byte) → one `_`.
- **V2 — encode/decode:** `1712345678901 local "Local Chat"
  "Alice Example" 0 "Hello, world!"` round-trips exactly;
  a tab in the message encodes as `\t` and decodes back;
  backslash doubles, LF becomes `\n`, CR is stripped on
  encode and never returns; encode does NOT trim (leading
  spaces survive — append trims, encode does not).
- **V3 — decode drops:** blank line, 5 fields, bad
  timestamp (`abc`, empty, `9999999999999999999999`
  overflow, ` 100` with a leading space); `>6` fields
  decode with the message = field 6; outgoing is
  `(field 5 == "1")` only (`2`, `yes`, `` all decode
  false); `\q` unescapes to `q` (backslash dropped),
  a trailing lone backslash is kept.
- **V4 — channels:** `[local, group-abc, local, local]` →
  `[("all","All"), ("local","Local Chat"),
  ("group-abc","Builders Group")]`; empty label falls back
  to the key; blank keys skipped; a record with channelKey
  `"all"` renames the first entry's label (faithful quirk).
- **V5 — filter:** `hello` matches the message, `  ALICE  `
  matches the sender (trimmed + folded), `local` matches
  the channel label (3 of 4 records), `build` in
  `group-abc` matches 1, in `local` matches 0.
- **V6 — export:** two records export byte-exact
  (em-dash U+2014 in the header, local-timezone timestamps,
  outgoing renders `You`, blank sender renders `Unknown`,
  the raw message — including an embedded newline — is
  written verbatim); zero records export the header only.

## 5. Traps (do not re-introduce)

- **Encode does not trim; append does.** A record built
  for `lp_chatlog_encode_record` keeps its spaces; only
  the append verb trims. Do not "fix" the harness's
  leading-spaces expectation.
- **A raw tab in a stored line truncates the message.**
  Decode takes field 6 and ignores the rest — a
  hand-edited line with an unescaped tab loses everything
  after it. That is the Kotlin behaviour, not a bug.
- **The 4 MiB / 8,000 trim runs after EVERY append**,
  not on a timer and not on load. A shell that appends
  in a loop must not re-implement the trim itself.
- **The export timestamp is LOCAL time**, not UTC.
  A transcript exported in another timezone shows
  different hours for the same records — same as Android.
- **"All" is a channel key AND the first entry.** A
  record whose channelKey is literally `"all"` renames
  the "All" entry's label. Do not special-case it away.
- **D-C340-1 (named deviation):** the C filter folds
  ASCII case only — a non-ASCII query matches exact-case
  in C where Kotlin would fold `É` → `é`. SanitizeKey
  is code-point exact except for a handful of exotic
  characters whose full Unicode lowercase yields an
  ASCII letter (U+212A KELVIN SIGN → `k`); no
  avatar-name character in practice is affected.

## 6. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM): the transcript window,
  channel picker, search field, Save-dialog export, and
  chat-bar append hook are specified here, not built.
- Base `.so` link (no C ABI export yet): `lp_chatlog_append`
  / `lp_chatlog_load_all` / `lp_chatlog_clear` return
  `LP_NOT_LINKED` until the export lands; the live legs
  (append-then-load round-trip, 4 MiB trim at 8,000 lines,
  export of a filtered live log, clear) wait on the `.so`.
- The rest of a60b1d1c is queued for cycles 341+:
  SavedAccountProfiles, InventoryShoppingToolsUi,
  PresenceAndLogsUi, QuickPrefsDrawer, login changes,
  WorldScreen rework, core ViewerSession changes.
  Presence (Away/Busy auto-reply) and NotecardEncoder live
  in the same Android Kotlin file as the D261 AO surface
  but are NOT in this contract — queued follow-ups, no
  symbols declared. D243 is NOT landed anywhere.
