# U-54 Cross-device chat history — Linux parameters

SPDX-License-Identifier: MIT

Mirror cycle 55. Core side landed in linkpoint-base main `e014f7cc`
(Nov 30, 2026; suite 986 → 1004; live leg green vs the local
OpenSim); this doc is the Linux shell-side remainder: the history
view, the per-resident CSV archive under XDG config, the
caps-absent empty state, and the muted/consent gating. The C ABI
contract is `include/linkpoint_base.h` ("Cross-device chat history
(U-54)"); the harness is `tools/u54_chat_history_harness.cpp`.
Source of truth for the behaviour: official viewer 26.5.1
(`llchatservicehistory` + `llchatservicehistorycore` @ cf58687),
design §14 U-54, and `im/ChatHistory.kt` /
`im/ChatHistoryClient.kt` / `ViewerSession.kt` (history surface)
in base remote main `f251ca87` — read via the GitHub API, never
from the stale local base-seed clone.

## 1. What the core gives the shell

- **Two caps, or nothing.** `PersistentChatConversationsRequest`
  (GET, no body) lists the resident's direct conversations; the
  list is an LLSD array (≤ 10000) of maps. `PersistentChatHistoryRequest`
  (POST `{conversation_id, limit: 100, before_msg_id?}`) serves one
  conversation's pages: the map echoes the conversation id exactly,
  `limit` == 100 (an LLSD integer — a real or a string `"100"`
  invalidates the page), `messages` is an array of ≤ 100 rows,
  strictly descending by UUIDv1 key. A region that offers neither
  cap — the local OpenSim among them — simply has no server
  history: the store stays empty, the stitched view stays empty,
  an explicit `lp_chat_history_request` is a no-op, and zero
  `PersistentChat` URLs are requested. There is no UDP path for
  history and no fallback fetch.
- **Conversation id.** `lp_chat_history_conversation_id`:
  min-UUID + `"_"` + max-UUID, lexicographic on the canonical
  lowercase strings. The shell never builds this id itself —
  it calls the helper (or reads it back from a row).
- **Row shape.** `LpChatHistoryRow`: `msg_id` (UUIDv1 — the
  60-bit timestamp is the sort key, NOT `created_at`), `from_id`,
  `from_name` ≤ 256 bytes, `message` ≤ 1024 bytes, `dialog` in
  {0, 3, 4, 20, 22, 26, 38} (dialog 21 is NOT persisted),
  `created_at` normalized to `YYYY-MM-DDTHH:MM:SSZ` (second
  precision, UTC; offset-less means UTC, fractions dropped).
  Whole-page invalidation: ANY bad row invalidates the whole
  page. Rows at or below the deletion cutoff are suppressed
  from the page and end the pass.
- **Dedup / merge / interleave — core-internal, never
  re-implemented by the shell.** `sameOccurrence` windows:
  receipt delay in [−5 s, +60 s], local skew within ±59 s
  with the after-key exclusion, sent exact to the second.
  `filterDuplicates` is priority-ordered one-for-one (SENT,
  then RECEIPT, then LOCAL; a service row is consumed at most
  once). `mergeHistoryRows` is the service-id union (loaded
  rows win identity; newest-first by key). `interleaveHistory`
  orders by timestamp, service rows first on a tie. The shell
  reads the already-stitched view via `lp_chat_history_entries`
  and displays it — it never runs any of these itself.
- **Transport discipline (named constants in the header).**
  2.1 s between requests, 30 s HTTP timeout, one retry after
  5 s for retryable statuses (no status, 408, ≥ 500), a 429
  gates the client for 120 s, the list refreshes hourly, a
  quiet refresh re-arms 15 s after the last direct-message
  activity, a pass is bounded at 50000 rows / 64 MB.
- **Gates.** `lp_chat_history_set_consent` /
  `lp_chat_history_consent` (transcript consent,
  `KeepConversationLogTranscripts > 1` — the shell's
  `saveChatHistory` preference, default true),
  `lp_chat_history_set_suppressed` (while a deletion or unsafe
  state is in flight), `lp_chat_history_set_cutoff` (the
  account-wide deletion cutoff in TimeUuid ticks, 0 = none,
  from the shell's `chat_service_state.xml`). Muted residents
  never sync, and an unloaded mute list fails closed.
- **Stitched view.** `lp_chat_history_entries(resident, limit)`
  returns the CSV text of the stitched conversation: service
  rows the live flow does not already cover, interleaved with
  this login's live 1:1 messages by timestamp, oldest first.
  Service lines carry their `msg_id` and dialog; live lines
  carry an empty `msg_id` and dialog 0. Service lines are
  history — they are not unread and never notify.
- **Store state.** `lp_chat_history_needs_sync` (the advertised
  token moved past what is held), `lp_chat_history_latest_key`
  (the latest service key — the after-key for our next send;
  the empty string when none is known),
  `lp_chat_history_rows` (stored service rows, newest-first,
  as CSV text).
- **Archive format — core owns it, shell owns the file.**
  `lp_chat_history_row_to_csv` / `lp_chat_history_csv_quote` /
  `lp_chat_history_csv_header` / `lp_chat_history_archive_name`
  (`chat_service_<uuid>.csv`); `lp_chat_history_archive_text`
  serializes the held rows oldest-first + header (the WRITE
  form); `lp_chat_history_apply_csv` loads whole archive text
  back into the store after login (a torn tail is dropped, a
  bad record is dropped, the rest still load; loading marks
  the newest row held as covered). Only archive TEXT crosses
  the ABI — never a file handle or a path. Same split as the
  U-51 asset blacklist.

## 2. Qt 6 consumption (Linux parameters)

### 2.1 The history view (IM floater)

- History lives in the 1:1 IM conversation view — no separate
  "history" window. When a conversation is opened the shell
  calls `lp_chat_history_request(resident)` (prioritized sync —
  the newest rows arrive without waiting for the hourly list
  refresh) and renders `lp_chat_history_entries(resident, 200)`.
- History lines render in the same transcript as live lines,
  oldest first, with a subtle visual distinction the theme
  owns (e.g. a dimmer timestamp — the Ktheme/history token
  decision, not a second colour invented here). A history line
  is NEVER bold, NEVER badged unread, and NEVER raises a
  notification or a sound — `ChatEntry.history` is set, and
  the shell must honour it. A history line's sender name is
  the stored `from_name`; the shell does not re-resolve it
  through the name cache for display (the stored name IS the
  record).
- **Keyboard-first:** the conversation list and the transcript
  are Tab-reachable; Up/Down moves between conversations,
  Enter opens, Esc closes the floater and returns focus to the
  main window. No mouse-only affordance: the "load older"
  action (explicit `lp_chat_history_request` + re-render) is a
  button AND a keyboard command (`Ctrl+Up` / a menu item —
  the exact binding is the floater's, pinned here as
  keyboard-reachable, never mouse-only).
- **Language:** a history line keeps the language it arrived
  in — history lines are resident text, never re-translated
  (the LANGUAGE-SECTION scope guard: translate only what the
  viewer writes). The floater chrome (labels, "load older",
  empty-state text) renders from `.qm` like the rest of the
  shell.

### 2.2 The archive files (XDG config, shell-owned)

- Per-resident archive:
  `~/.config/linkpoint/chat_service_<uuid>.csv` — header +
  records oldest-first, as the viewer writes them. Written
  from `lp_chat_history_archive_text` after a pass completes
  (and on clean logout, best-effort — a crash mid-write leaves
  a torn tail, which the core's incremental reader drops on
  the next load; the shell never truncates-then-writes, it
  writes to a temp file and renames).
- Index: `~/.config/linkpoint/chat_service_index.csv`
  (header `filename,agent_id,agent_name,display_name`) —
  maintained by the shell, listing the archives it holds.
  The core never reads the index; it exists so the shell can
  enumerate residents with history without scanning the
  directory.
- State: `~/.config/linkpoint/chat_service_state.xml` —
  holds the account-wide deletion cutoff (TimeUuid ticks).
  The shell reads it at login and hands the ticks to the core
  via `lp_chat_history_set_cutoff` BEFORE the first sync
  pass; the shell writes it when the user deletes history.
  Deleting history sets `historySuppressed` first (via
  `lp_chat_history_set_suppressed(1)`), rewrites the state
  file and the affected archives, then clears suppression —
  the store never presents rows from a half-deleted archive.
- **Per-account, per-install.** The archives live under the
  XDG config dir, keyed by the account (the same layout as
  the U-51 blacklist and the U-52 AO set file). The password
  is never stored; the device id is the base-hashed
  per-install id (see `docs/LINUX-PARAMETERS.md`). Archives
  are the user's own chat log — they are never uploaded,
  never synced to another device by the shell, and never
  included in a bug report (the diagnostics redactor strips
  them; see `docs/DIAGNOSTICS-PARAMETERS.md`).
- **Load order at login:** read `chat_service_state.xml` →
  `lp_chat_history_set_cutoff` → read each archive →
  `lp_chat_history_apply_csv` per resident → apply the
  `saveChatHistory` preference via `lp_chat_history_set_consent`.
  The store is cleared on each new login (the core's rule);
  the archives are the durable half, and this load is what
  restores them.

### 2.3 The consent toggle (saveChatHistory)

- One checkbox in the chat-history home (the IM / Privacy
  section of Preferences — NOT the U-67 recording section):
  "Save chat history" (`saveChatHistory`, default ON). It
  drives `transcriptConsent` via `lp_chat_history_set_consent`.
  Turning it OFF gates presentation AND sync (the core's
  `historyAllowed()` rule) — it does not delete the archives;
  deletion is a separate, explicit action that also sets the
  cutoff. Turning it back ON resumes sync from the advertised
  tokens (rows already held stay held; the pass fetches what
  is newer).
- **Not the U-67 toggle (K-U67-9):** `saveChatHistory` drives
  `transcriptConsent` (default true, syncs history); the U-67
  toggle drives `recording_consent` (governs recordings).
  Different consent, different store, different default
  framing — never merge them into one "privacy" switch. The
  U-43 privacy-notice link joins the PRIVACY section when
  U-43 lands; the U-54 toggle stays in its current home.

### 2.4 The caps-absent empty state

- When the region offers neither history cap, the history
  view is EMPTY — not an error, not a spinner, not a
  "retry" button. The empty state reads (from `.qm`):
  "No chat history available from this grid." The shell
  must not poll, must not show a failure, and must not
  treat the empty store as a sync error — the core's live
  leg proved exactly this against the local OpenSim (0
  `PersistentChat` URLs, store empty after 25 s).
- The same empty state applies when a resident simply has
  no history (a new conversation): "No messages yet."
  The two states are distinct strings — a grid with no caps
  is not a resident with no messages.

### 2.5 Muted residents

- A muted resident's conversation shows live messages only
  (the mute already suppresses them at the IM layer) and
  NEVER syncs history: the core refuses the pass, and the
  shell must not call `lp_chat_history_request` for a muted
  resident at all. Unmuting re-arms the normal flow (the
  next list refresh advertises the token; the pass runs
  then — the shell does not force an immediate catch-up
  sync on unmute, to avoid a burst of paged fetches).

## 3. Rules the shell must not break (pinned)

- Do NOT present history when consent is off or the store is
  suppressed — the gates are the presentation rule.
- Do NOT sync a muted resident, and do NOT sync before the
  mute list loads — the pass fails closed.
- Do NOT invent a group history — group/adhoc rows validate
  and are ignored by the core; a shell that displays them is
  displaying non-history. The history view is 1:1 only.
- Do NOT page past the deletion cutoff — rows at or below it
  end the pass and are suppressed, not shown with a marker.
- Do NOT re-sort by `created_at` — the order key is the
  UUIDv1 TimeUuidKey. Two rows can share a `created_at`
  second; the key still orders them.
- Do NOT round-trip `created_at` with fractions — the stored
  form is second precision, and dedup compares whole seconds.
- Do NOT treat dialog 21 as persisted — it is
  ConsoleAndChatHistory, never stored.
- Do NOT assume the list's `last_msg_id` is a row the store
  holds — it is the advertised token; the pass proves
  coverage.
- Do NOT write the archive in place — temp file + rename,
  so a crash leaves a torn tail the reader drops instead of
  a half-written archive the reader must guess at.
- Do NOT include archives in bug reports or diagnostics —
  they are the user's own chat log.
- Do NOT merge the U-54 toggle with the U-67 recording
  toggle (K-U67-9).

## 4. Follow-up (NOT this chunk)

- The Qt 6 history view itself (floater + transcript +
  "load older" + empty states) — specified here, not built.
- The archive write on logout + the temp-file/rename writer.
- The index/state-file maintenance (load order is specified;
  the writer is not built).
- A live fetch against a grid that offers the caps (Agni) —
  unproven anywhere; the server half rests on the protocol
  tests + the scripted-socket session test.
- Plaintext-log reconciliation (the viewer reconciles legacy
  plaintext conversation logs) — the core has no plaintext
  log, so that half is out of scope by design.
- Group/adhoc history — not included even by Linden.
- History search (searching the archives) — a later chunk;
  it reads the same CSV files, never a second store.

## 5. Vectors (base vectors, adapted to the shell)

From `ChatHistoryTest` (base `e014f7cc`) and
`ChatHistorySessionTest`; the harness pins the pure-helper
subset (T1–T5), the rest are live-leg vectors for the
`.so` + Qt 6 build.

- **T1 — Conversation id.** Agent `Uuid(11, 22)`
  (`00000000-000b-0000-0000-000000000016`), friend
  `Uuid(55, 66)` (`00000000-0037-0000-0000-000000000042`):
  the id is `00000000-000b-…-000000000016_00000000-0037-…-000000000042`,
  identical with the arguments swapped. (Harness.)
- **T2 — UUIDv1 ordering.** newest
  `b3062000-ebbf-11f1-8000-000000000001` (2026-11-30T11:00:00Z)
  > middle `b26d8980-ebbf-11f1-8000-000000000001` (10:59:59Z)
  > older `b1d4f300-ebbf-11f1-8000-000000000001` (10:59:58Z);
  same ticks with tail `…000000` < `…000001` < `…000002`;
  the zero key formats as `""`; uppercase, version-4, and
  short forms do not parse. (Core; the shell passes the
  strings through and never parses them.)
- **T3 — created_at.** `2026-11-30T12:00:00Z` normalizes to
  itself (unix 1796040000); `+02:00` → `10:00:00Z`;
  offset-less → UTC; `.500` → second precision;
  `2026-02-29` (non-leap), year 0, `25:00:00`, `+25:00`,
  and a space instead of `T` all reject. (Core; the stub's
  row validator pins the non-leap February 29 and the
  fractional form.)
- **T4 — CSV round-trip.** The tricky row (name `Bud,dy`,
  message `hello, "world"\nsecond line`) serializes to
  `…,"Bud,dy","hello, ""world""` + newline + `second line",0,…`
  and parses back to the same row; a header line is not a
  row; a torn tail (unterminated quote) reports torn and
  drops the record; dialog `01` is not a dialog. (Harness
  pins the serialisation; the core pins the parse.)
- **T5 — Persisted dialogs.** {0, 3, 4, 20, 22, 26, 38}
  persist; 21, 1, 2 do not. (Harness.)
- **T6 — Page validation.** A head page with 2 rows returns
  `nextCursor` = the last row's `msg_id`; a continuation
  echoes the cursor; an empty page is terminal with a null
  cursor; a wrong `conversation_id` echo, a real/string
  `limit`, a string `dialog`, dialog 21, a row above the
  cursor, a wrong `from_id`, or a 1025-byte message each
  invalidate the whole page. (Core.)
- **T7 — Deletion cutoff.** A page whose middle row reaches
  the cutoff keeps only the newer rows, is terminal, and has
  a null cursor. (Core.)
- **T8 — Dedup windows.** Service 2026-11-30T12:00:00Z:
  receipt matches at delay [−5, +60] and not at −6/+61;
  sent matches exact to the second only; local matches
  within ±59 with the after-key exclusion (a row at/below
  the after-key cannot be a local echo). A different body,
  sender, or an untimed live message never matches. (Core.)
- **T9 — Filter/merge/interleave.** Two identical live
  receipts cover two service rows one-for-one; one live
  message leaves the other row; a receipt claims a contested
  row before a local echo; merge keeps the loaded row's text
  on an id collision; interleave puts service rows before
  the live entry at the same timestamp, history-flagged.
  (Core.)
- **T10 — Store sync state.** `needsSync` is false, then
  true after `updateList`, then false after a terminal
  `applyPage` covering the advertised token;
  `latestServiceKey` is the advertised token; consent off
  → `historyAllowed()` false. (Core.)
- **T11 — List parsing.** Direct rows parse, group/adhoc
  rows validate and are ignored; a duplicate resident, a
  self entry, a bad `last_msg_id`, an unknown
  `conversation_type`, or > 10000 rows invalidate the list.
  (Core.)
- **T12 — Archive load.** `apply_csv` with the header +
  records loads the rows oldest-first into newest-first
  store order and marks the newest held as covered; a torn
  tail and a bad record are dropped without failing the
  load. (Shell-side, once the `.so` lands.)

## 6. Live legs (not claimed)

- **L1 — Caps-absent (local OpenSim).** Login as Linkpoint
  Tester against `http://127.0.0.1:9000/`; after 25 s the
  store is empty, the stitched view is empty, an explicit
  `lp_chat_history_request` is a no-op, and 0 `PersistentChat`
  URLs were requested. (Proved by the core's live leg; the
  shell leg re-proves it through the C ABI once the `.so`
  lands.)
- **L2 — Archive round-trip.** After a caps-absent login,
  `lp_chat_history_archive_text` is the header-only form;
  after a scripted caps-present session (or a seeded
  archive), the file under `~/.config/linkpoint/` matches
  the text byte-for-byte, survives a relog via
  `lp_chat_history_apply_csv`, and a torn tail drops cleanly.
- **L3 — Consent + mute gating.** With `saveChatHistory` off,
  opening a conversation shows live lines only and issues
  no history request; with a resident muted, no request is
  issued at all; unmuting re-arms the normal hourly flow.
- **L4 — Stitched view.** With seeded rows + live lines, the
  transcript interleaves by timestamp (service first on a
  tie), history lines carry no unread badge and raise no
  notification, and "load older" pages the cursor.

## 7. Decisions + gaps (this chunk)

- The C ABI contract declares 11 counted session verbs +
  6 pure helpers (freeze 274 → 285 standalone /
  284 → 295 standing order, PROPOSED-ONLY until the U-54
  C-ABI claim freezes them). No TimeUuidKey, dedup, merge,
  interleave, fetch, CSV-parse, plaintext-log, group, send,
  or UI symbol — each is core-internal, out of scope, or
  shell-side specified-not-built (see the header's
  "Deliberately NOT declared").
- The stitched-entries text form is a Linux-shell choice,
  not a core shape: CSV records in display order (oldest
  first), live lines with an empty `msg_id` and dialog 0.
  If the C-ABI claim prefers a JSON form for entries, this
  doc and the header change together — the CSV form is the
  proposal, not the freeze.
- The `saveChatHistory` toggle lives in the IM / Privacy
  section, NOT the U-67 recording section (K-U67-9).
- The archive writer (temp file + rename) and the
  index/state-file maintenance are specified, not built.
- Gaps carried forward: Qt 6 build (no Qt 6 on VM); base
  `.so` link (no C ABI export yet); live legs L1–L4 wait on
  the `.so` + a live session; a live fetch against a grid
  that offers the caps is unproven anywhere.
- animesh_harness.cpp still has NO CMake target
  (pre-existing since cycle 2, not fixed here).
