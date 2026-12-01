# U-65 Omnifilter + CmdLine — Linux parameters

Mirror cycle 30, 2026-12-01. The U-65 Linux C ABI contract + parameters +
harness: Firestorm 7.2.5's client-side message rules (Omnifilter) and the
chat bar as a command line (CmdLine), translated to Linux (C++ + Qt 6,
Filament on Vulkan) parameters. The core is LANDED in linkpoint-base
remote main `679aebeb` (local base-seed `aeda00d`, tree `d71b5b92`; suite
1306 → 1362, +56 @Test; LIVE-LEG-OK vs the local OpenSim). The C ABI
contract lives in `include/linkpoint_base.h` (U-65 section, after the
U-63 C-ABI block); the harness is `tools/omnifilter_harness.cpp`
(214 checks). The C-ABI claim itself is NOT landed by this header — it
is pre-staged in `u65-cabi-claim-prestage.md` (Windows loop session 189),
which is the C-ABI authority this cycle; the WinUI 3 shell spec is
`u65-omnifilter-spec.md` §§0–12 (session 176, its §9 counts SUPERSEDED
by the session-189 pre-stage).

## §0 What U-65 is (core pins, re-read live this cycle)

- **The model.** One rule = one "needle" in a named rule set. First
  ENABLED rule in user order wins, one match per message. A needle
  matches sender (exact / substring / regex — sender regex is a FULL
  match), content (same three — content regex is a PARTIAL/search match;
  the asymmetry is in Firestorm's code and is kept deliberately),
  region (exact), owner UUID (exact), and one of 13 source types.
  Empty content matches anything; empty sender matches any sender;
  empty type set = ANY type. Case-insensitive matching lowercases both
  sides for Exact/Substring; for Regex it uses the icase flag on the
  ORIGINALS. An invalid regex never matches. New-rule defaults =
  Firestorm's `newNeedle` (core struct: enabled false — the editor
  creates rules enabled; case-insensitive substring on both fields).
- **The 13 source types** (`MessageSourceType`, Firestorm `eType`
  ordinals): local_chat 0, group_chat 1, notice 2, invite 3, im 4,
  obj_chat 5, object_im 6, dialog 8, friendship 9, offer 10,
  tp_lure 11, tp_request 12, load_url 13. Ordinal 7 (ScriptError) is
  DROPPED (D65.2) — no enum entry, `error` is NOT a valid source
  string; debug chat arrives as LOCAL_CHAT / OBJECT_CHAT by source
  type. `tp_request` is valid but never fires until the D65.4 hook
  lands (dialog 26 is dropped silently today).
- **Actions, by hook** (the landed three reply fields — NO single
  `action` field, D-U65-C6): on chat/IM paths only `chatReplace` acts —
  empty means DROP, non-empty rewrites as
  `Omnifilter Replacement: [REPLACEMENT]`; on notification paths
  (dialogs/offers) only `buttonReply` / `textBoxReply` act. A present
  `textBoxReply` (even `""`) submits a textbox reply (blank submits
  blank, carried as boolean `true`); absent means no textbox reply. A
  button label that matches no button answers nothing and the offer
  surfaces normally (D65.7). Reply delay 0..3 s in 0.1 s steps; a
  delayed reply re-checks the offer is still pending before sending.
- **The hooks** (`ViewerSession.kt`, pins re-read live this cycle at
  base-seed HEAD `2b73cdf`): `filterInboundChat` :5335 (replace-or-drop,
  D65.3); `logFilter` :5306 (200-row cap, `takeLast(200)`);
  `maybeAutoAnswerOffer` / `ScriptDialog` / `LoadUrl` / `GroupNotice`
  :~5380–5440; group notices are attachment-only (D65.6 — the notice
  itself always lands in the store); ScriptPermissions are NEVER
  auto-answered (D65.5); the RLVa gate is `check("omnifilter-reply")`
  beside the match (:5311–5320, D65.8 — vacuous until U-42/W12d lands);
  mute first, filter second (a muted line never fires a rule and never
  appears in the log). `sendChatLine` :5547 is the CmdLine interceptor
  (D65.15 — channel != 0 bypasses CmdLine entirely; a consumed line
  reports via the local `system()` line, D65.13; a malformed command is
  consumed with a usage report, never sent as chat); `runChatCommand`
  :5574 dispatches the 20 v1 words. Ships OFF Omnifilter / ON CmdLine.
- **The 20 v1 words** (`CmdLine.kt`, exact / case-sensitive match):
  `gtp` `gth` `flr` `tph` `mapto` `dd` `key2name` `offertp` `calc`
  `cpcampos` `pstcampos` `rolld` `bw` `cao` `clrchat` `tp2cam` `tp2`
  `/touch` `/siton` `/standup`. `tp2` is live in-core
  (`findNearbyByPartialName` + `teleportHere`) — the shell never calls it
  directly (D-U65-C4). `rolld` defaults 1d6, dice 1..100, faces 2..1000.
  `calc` is the small core evaluator (numbers, `+ - * /`, parens, unary
  minus; NO functions, variables or `%` — that limit is recorded).
  Camera spec is `pos|focus|roll` (roll recorded, never applied — U-61
  has no roll). `dd` clamps 16..1024 m (AgentUpdate, D65.10); `bw`
  clamps 50..3000 KBPS (AgentThrottle, D65.11). Deferred (D65.14):
  take/package family, `/media`, `/music`, `rezplat`, `/zoffset*`,
  `trkpos`.
- **The store** (`OmnifilterSettings.kt`): LLSD v4 text, header
  `linkpoint-omnifilter`, version 1; `Default` always exists, cannot be
  removed; tolerant parse fails safe to OFF. The notecard
  (`OmnifilterNotecard.kt`): header `omnifilter_rule_set`, version 4
  (v1–v3 parse; v4 adds `reply_delay`); owner always read (D65.12 —
  Firestorm's `has("enabled")` import quirk is NOT reproduced);
  duplicate names rejected by the session's import verb. The shell
  NEVER writes LLSD itself — one implementation, the core's (D-U65-C8).
  `CmdLineSettings` line format is `# linkpoint-cmdline v1` +
  `enabled=` + one `word.<COMMAND_NAME>=<word>` per command; an empty
  word disables that command.

## §1 Qt 6 consumption

The shell UI is specified here, not built — no Qt 6 exists on this VM.
Every control below is a Qt 6 widget; nothing is a WinUI 3 copy.

### §1.1 Editor floater (MESSAGE RULES · OMNIFILTER)

- A modeless `QDialog`, same shape as the U-61 camera floater: title
  `MESSAGE RULES · OMNIFILTER`, reference size 720×560, resizable,
  remembers its last size/position per machine via `QSettings`
  (D-U65-L2). Esc closes it (a child window must never trap the user).
- Opened from a FILTER `QPushButton` in the chat panel header, beside
  the mode tabs (LOCAL / IM / GROUP) (D-U65-L4). Enabled whenever a
  live session exists; disabled with the honest line "Message rules
  arrive with the U-65 core." until the claim lands — never hidden,
  never opening an empty editor. No badge, no count: the filter log is
  the evidence, not a header number.
- **Master toggle** (`QCheckBox` OMNIFILTER, header row): ships OFF —
  OFF on first run and OFF whenever no rule file exists. OFF means the
  matcher never runs. The toggle is the same store as the Settings
  mirror row (§1.3) — one source of truth, the file (§2). Toggling
  writes the file (5 s dirty timer, §2) and pushes the document to the
  core (`lp_omnifilter_set_rules`).
- **Rule-set selector** (`QComboBox`): named rule sets; `Default` is
  always present and cannot be removed. ADD SET / RENAME SET / DELETE
  SET buttons beside it; deleting the selected set falls back to
  `Default`. A set with zero rules is a valid, empty set.
- **Rule list** (`QListWidget`, user order): one row per rule — enable
  checkbox, needle summary (`sender / content` truncated at 48 chars),
  source-type chip, action chip (REPLACE / REPLY / TEXT REPLY). First
  enabled rule in user order wins — the list IS the priority order.
  Reorder via UP / DOWN buttons on the selected row (drag-and-drop is a
  follow-up). No rule is ever reordered by the shell on load.
- **ADD RULE** (`QPushButton`): appends a new rule at the end of the
  selected set, enabled, with the survey defaults (case-insensitive
  substring on both fields, empty content, no action yet) — the editor
  opens on it immediately so an actionless rule is never saved by
  accident.
- **DELETE RULE** (`QPushButton`, confirm dialog "Delete rule
  '<name>'?"). No undo in this floater (the file is the undo; no
  previous file version is kept — G-U65-16).
- **Rule editor pane** (below the list): Name (`QLineEdit`, free text;
  empty renders as "Untitled rule"); Enabled (`QCheckBox`); Sender
  (`QLineEdit` + match-type `QComboBox` Exact / Substring / Regex + Aa
  `QCheckBox` — checked means CASE SENSITIVE, K-U65-3; hint "Regex
  matches the whole sender name."); Content (same controls; hint
  "Regex matches anywhere in the message."); Region (`QLineEdit`,
  exact only; empty = any region); Owner UUID (`QLineEdit`, exact UUID
  only — invalid on save is refused with "Owner must be a UUID or
  empty."; matches the dialog/offer's `ownerId`, never `fromId`,
  K-U65-7); Source types (13 checkboxes, in the survey's order, WITHOUT
  Error — D-U65-8; at least one must be checked); Action (`QComboBox`:
  Chat Replace / Button Reply / Text Box Reply — exactly one action per
  rule): Chat Replace shows a Replacement `QLineEdit` ("Empty
  replacement drops the message."); Button Reply shows a Button label
  `QLineEdit` (hint "Matches a dialog button label."); Text Box Reply
  shows a multi-line `QPlainTextEdit` (hint "Empty submits blank (not
  Ignore)."); Reply Delay (`QSlider` 0–3 s in 0.1 s steps, 31 values,
  shown only for Button / Text Box Reply, default 0, value shown as
  "0.0 s"–"3.0 s"). A rule with both sender and content empty matches
  every message of its source types — the editor warns on save: "This
  rule matches everything."
- **Save semantics:** the editor writes through to the in-memory
  document on every field change (no per-field SAVE button); the file
  is written on the 5 s dirty timer + on close (§2). An invalid rule
  (bad owner UUID, no source type, actionless) cannot be left: leaving
  the editor pane with an invalid rule keeps the floater open on that
  rule with the error line shown — the shell never pushes an invalid
  document to the core (`lp_omnifilter_set_rules` returns
  `LP_INVALID_ARGUMENT` on a bad document, and the floater surfaces it
  as the same error line).
- **IMPORT / EXPORT** (`QPushButton`s, footer): rule sets export/import
  as inventory notecards named `[Omnifilter] <name>` (§1.4). Disabled
  with the honest line "Rule-set notecards arrive with the U-65 core."
  until the follow-up import claim lands (D-U65-C10). The shipped
  export-description string misspells "Omnifiler" — the shell does NOT
  reproduce the typo (K-U65-5).
- **FILTER LOG tab** (§1.2) and CLOSE (`QPushButton`; closing writes
  the file).

### §1.2 The filter log

- A `QTabWidget` tab in the editor floater (not a separate window, not
  the Grid Console). One row per rule action: Time (local `HH:mm:ss`),
  Rule (name or "Untitled rule"), Type (source type), Action (the
  core's sentence verbatim — DROPPED / REPLACED / REPLIED / TEXT REPLY
  (blank) are the shell's rendering of it), Detail (replacement text
  truncated at 80 chars, button label, or region/owner — never the full
  message body). At most 200 rows (newest last, auto-scrolls while the
  tab is open); CLEAR LOG empties the view only (the log is not
  persisted; it is session-scoped, cleared on logout).
- The log is polled, not pushed: while the floater is open the shell
  polls `lp_omnifilter_log_json` on a 1 s timer (diagnostics D1
  precedent — no 1 Hz event flood, no new event kind). When the floater
  is closed nothing polls. A dropped line appears in the log even
  though it never reaches `lp_chat_json` and never reaches chat history
  (D-U65-10 — the log is the audit trail for drops; the history
  question itself stays open, O-U65-3).

### §1.3 Settings rows (SETTINGS · 4030, chat behaviours)

- **Message rules (Omnifilter)** — `QCheckBox` row, mirroring the
  floater's master toggle (§1.1) — one store, the file (§2). In M2 the
  row is visible and disabled with the honest line "Message rules
  arrive with the U-65 core." Live when the U-65 claim lands. The row
  never shows a rule count.
- **Chat commands (CmdLine)** — `QCheckBox` row, the `FSCmdLine`
  master toggle, shipped ON. In M2 the row is visible and disabled with
  the honest line "Chat commands arrive with the U-65 core." Live when
  the U-65 claim lands. OFF means the composer skips the CmdLine step
  entirely: every line goes to chat (the `/lua` check still runs — U-59
  is independent of this toggle).
- **K-U65-1 (correction):** the mockup's `chatCmds` row is NOT the
  CmdLine toggle — it is chat-channel command shortcuts ("/1 gestures,
  /me, /shout mapped to compose-bar shortcuts"). The CmdLine row above
  is a separate row with its own key (`cmdline`).
- **CmdLine settings UI** (D-U65-L5): the word table is shown read-only
  in Settings (20 rows, `COMMAND_NAME` → word) until the rename UI
  follow-up lands (O-U65-C6 — needs `lp_cmdline_set_word`, not in this
  claim). A renamed word is never written by the shell directly — the
  shell writes the settings file only through the core's format
  (D-U65-C9).

### §1.4 Notecard import/export (inventory path, not the file)

- Rule sets export/import as inventory notecards named
  `[Omnifilter] <name>` (header + version ≤ 4 validated on import;
  duplicate names rejected with "A rule set named '<name>' already
  exists."). Export writes the notecard into the user's inventory
  (AIS3 create path); import reads the selected notecard from the
  inventory. The notecard picker is the inventory picker, not a file
  dialog — the format lives in-world, not on disk. The inventory write
  itself is shell work; the body build/parse is the core's
  (`OmnifilterNotecard`). Import/export is DEFERRED to a follow-up
  claim (D-U65-C10) — the buttons stay disabled until it lands.

### §1.5 CmdLine — the chat bar as a command line

- The local composer (`QLineEdit` + SAY) runs the Firestorm pipeline
  on Enter, in order: (1) Trim. (2) `/lua` prefix (U-59) — a macro line,
  never chat, never a CmdLine word. (3) Chat-type triggers (`/me`,
  `/shout`, `/1` gestures) — before CmdLine (G-U65-13). (4) Gesture
  expansion (reserved step; none exists yet). (5) CmdLine word match —
  the first word (up to the first space) is looked up in the
  command-word table; a match consumes the line (never sent). (6) Send
  as chat (Say on channel 0).
- Results report as local chat lines (`ChatKind.SYSTEM` rows from
  `lp_chat_json`, the core's `system()` path) — never a toast, never a
  dialog. A failed word (bad arguments, no target, gate unlanded-but-
  matched) reports its failure the same way ("gtp needs three
  numbers.") — the line is consumed either way; a failed word never
  falls through to chat as a literal line. Optionally echoed to script
  channel 362395 — the echo is a shell setting, default OWED (G-U65-14);
  until it is pinned the shell does not echo.
- **Word groups** (spec §6.2): Group A wires at the U-65 shell
  milestone (`gtp`/`gth`/`flr`/`tph`/`mapto`/`tp2cam`/`tp2`/
  `offertp`/`dd`/`bw`/`cao`/`cpcampos`/`pstcampos`/`key2name`/`calc`/
  `rolld`/`clrchat`/`/touch`/`/siton`/`/standup`); Group B is
  later-if-at-all (`/media`, `/music`, `/zoffset*`, `rezplat`, the
  take/package family); Group C is an open decision (camera bookmarks —
  `FSCmdLineCamBookmark` has NO shipped default, K-U65-9). A word whose
  gate has not landed falls through to chat (D-U65-4) — the composer
  never blocks a line, never shows "not wired yet" for a typed word.
- **Auto-answer behaviour:** an auto-reply fires ONLY on the user's own
  explicit rules, never by default (ships OFF, D-U65-2). One reply per
  incoming message, first match only. Delay caps at 3 s. The RLVa gate
  sits beside the match in the core, never in the UI (D-U65-7). A lure
  auto-accepted by a rule teleports the avatar: the rule editor warns
  on any rule whose action is Button Reply and whose source types
  include TP Lure — "This rule can teleport you." Bulk / rate limits
  apply (the core enforces them; the per-minute cap number is owed,
  G-U65-12).

## §2 Linux parameters (files, keyboard, window)

- **Files (D-U65-L1):** per-machine under `~/.config/linkpoint/`
  (XDG config, Firestorm parity — spec §8): `omnifilter.xml` (the LLSD
  v4 settings text, via `lp_omnifilter_settings_text` for the write and
  `lp_omnifilter_load_text` for the read) and `cmdline.conf` (the
  `# linkpoint-cmdline v1` settings text). Per-machine vs per-account
  is OPEN (O-U65-C5 / spec O-U65-6 — the U-62 voice-processing file is
  per-account); if Joe/design picks per-account, both files move to
  `~/.config/linkpoint/<account>/` with no format change.
- **Writes:** saved on a 5 s dirty timer + on close (floater close or
  logout flushes immediately). The push to the core
  (`lp_omnifilter_set_rules`) rides the same timer — one push per dirty
  window, never per keystroke.
- **Reads:** the shell loads the file at login (before the first
  `lp_omnifilter_set_rules` push) and on floater open; a corrupt or
  unreadable file falls back to the empty document (master OFF,
  `Default` set, zero rules) with the status line "Message rules could
  not be read — starting empty." — the corrupt file is left on disk,
  never deleted, never silently repaired (rules are user-authored, not
  defaults).
- **No password, no credential, no account name** is ever written to
  either file. Rule text may contain anything the user typed, including
  names — that is the file's content, not a secret, and it is never
  logged.
- **Keyboard-first (D-U65-L3):** Tab order follows the editor field
  order (Name → Enabled → Sender → Content → Region → Owner → Source
  types → Action → Delay); Enter in the composer dispatches CmdLine;
  Enter on a focused list row opens it in the editor pane; Esc closes
  the floater; UP / DOWN buttons reorder (no drag-and-drop in M1). No
  mouse-only affordance anywhere in the floater.
- **Window (D-U65-L2):** resizable desktop window, remembers last
  size/position per machine; never full-screen; the floater is a child
  window of the session window, not a screen (no LCARS screen code —
  a floater, not a screen, D-U65-3).

## §3 Test vectors T1–T20 (transliterated; harness status)

All computed live in the spec via python3 (`re.fullmatch` /
`re.search` / substring); the harness reproduces them against the
stub's pure functions. "Live" means the check runs against the stub
now; "model" means the behaviour is the core's/session's and the
harness checks the stub-side half only (the drop / rewrite / answer
itself is a live leg, §7).

| Vector | What it pins | Harness |
|---|---|---|
| T1 | Sender exact: `Bob` matches `Bob`, not `Bobby`, not `bob` | Live (3) |
| T2 | Sender substring: insensitive matches `Bobby`/`bobby`/`xxBobxx`; sensitive `Bobby` only | Live (5) |
| T3 | Sender regex FULL: `Bob` does NOT match `Bobby`; `Bo.*` does | Live (3) |
| T4 | Content regex SEARCH: `free` matches `free money here`; `^free` does not match `a free lunch` | Live (2) |
| T5 | Empty content matches anything, including empty messages | Live (2) |
| T6 | Case default: insensitive `bob` in `bobby`; sensitive `BOB` not in `bobby` | Live (2) |
| T7 | First-enabled-rule-wins: R1 fires, R2 never sees it; R1 disabled → R2 fires | Live (3) |
| T8 | Region exact: `Haven` matches `Haven`, not `Havenwood`, not `haven` | Live (3) |
| T9 | Owner UUID exact: matches `ownerId`, not a different UUID, never an unknown owner | Live (3) |
| T10 | Source types: Local Chat rule fires on LOCAL only; Dialog rule on DIALOG only; empty types = any | Live (5) |
| T11 | Chat Replace format: replacement `hello` → `Omnifilter Replacement: hello` (verbatim) | Pinned string (1) |
| T12 | Button Reply by label: dialog buttons [`Pay`, `Ignore`], label `Ignore` → answers index 1 (never button 0 by default) | Live (3) |
| T13 | Text Box Reply empty submits boolean `true`; log row "TEXT REPLY (blank)" | Model (2) |
| T14 | Reply Delay: 31 values 0.0–3.0 in 0.1 s steps; 3.0 accepted, 3.1 clamps | Live (5) |
| T15 | Empty replace drops: the message never reaches `lp_chat_json`; the filter log shows a DROPPED row | Model (1) |
| T16 | Dialog haystack button lines: `"Pay L$100 to enter\nbutton_name=Pay\nbutton_name=Ignore"`; rule matching `Pay` matches on its button line | Live (2) |
| T17 | Offer region parse: SLURL `secondlife://Haven/128/128/30` → `Haven` (full description, 7 tokens, region = token -4); OpenSim `located at Test Region <128, 128, 30>` → `Test Region` | Live (6) |
| T18 | CmdLine `gtp`: `gtp 128 128 30` consumed, teleports to (128, 128, 30); `gtp 128` → failure line "gtp needs three numbers.", consumed either way | Live (5) |
| T19 | CmdLine unknown word: `frobnicate x` NOT consumed — sent as chat verbatim | Live (2) |
| T20 | `/lua` precedence: `/lua say("hi")` → macro path (U-59), never CmdLine, never chat | Live (2) |

## §4 The core's 56 tests as harness models

The landing suite (+56 @Test: `OmnifilterTest` 27, `CmdLineTest` 11,
`OmnifilterSessionTest` 18) is the oracle; the harness reproduces the
pure-function half and labels the session/LLSD half as models. LLSD
parsing/serializing is core-owned — the stub has no LLSD parser, so
`settingsRoundTrip` / `settingsParseIsTolerantAndFailsSafeOff` /
`notecardRoundTrip` / `notecardParseRejectsBadHeaderAndNewVersion` /
`notecardOwnerIsReadEvenWithoutEnabledKey` are covered by the pinned
constants (header, version, filter, `Default`) + the documented
fail-safe, not by a re-parse. The session tests (hooks, auto-answer,
RLVa gate, mute order) are live legs (§7), not stub checks.

| Core test | Harness coverage |
|---|---|
| newRuleDefaultsMatchFirestormNewNeedle | Model: defaults rule matches any chat line / dialog once enabled |
| exactSenderMatches / exactSenderCaseSensitiveFlag | Live (T1 + model) |
| substringSenderMatches | Live (T2 + model) |
| senderRegexIsAFullMatch | Live (T3 + model) |
| contentRegexIsAPartialMatch | Live (T4 + model) |
| contentRegexCaseInsensitiveUsesIcaseOnOriginalStrings | Live (model) |
| invalidRegexNeverMatches | Live (model) |
| emptyContentMatchesAnything / emptySenderMatchesAnything / emptyRuleMatchesEverything | Live (T5 + model) |
| disabledRuleNeverMatches | Live (T7 + model) |
| typeGateNarrowsAndEmptyTypesMatchAny | Live (T10) |
| allThirteenTypesAreDistinctOrdinals | Live (ordinals) |
| regionGateIsExact / ownerGateIsExact | Live (T8 / T9) |
| firstEnabledRuleInUserOrderWins | Live (T7) |
| dialogHaystackCarriesButtonNameLines | Live (T12 / T16) |
| parseOfferRegionFromSlurlAndLocatedAt | Live (T17) |
| replyDelaySecondsRoundTrips | Live (T14) |
| settingsRoundTrip / settingsParseIsTolerantAndFailsSafeOff / settingsSelectedFallsBackToDefault / defaultSetCannotBeRemoved | Constants + documented fail-safe (model) |
| notecardRoundTrip / notecardParseRejectsBadHeaderAndNewVersion / notecardOwnerIsReadEvenWithoutEnabledKey | Constants (model) |
| firstWordAndArgs / parsePosition / parseDice / calcEvaluatesArithmetic / calcRejectsBadInput / formatNumberPrintsIntegralsPlainly / cameraSpecRoundTrip / shippedDefaultsAreFirestormWords / settingsRoundTrip / settingsParseIsTolerant / everyCommandHasAWord | Live (CmdLine extras) |
| OmnifilterSessionTest (18) | Live legs L1–L5 (§7) |

## §5 Decisions

Carried from the pre-stage (session 189, §6.1) — the claim's decisions,
recorded here because the Linux contract implements them:

- **D-U65-C1 Home STANDALONE.** The scan's RIDES verdict is overturned:
  the rules engine is core-side and the C++ shell needs the boundary.
  (The verdict stays true for the Kotlin bridge, which calls the core
  directly.)
- **D-U65-C2 Scope = U-65 rules + log + CmdLine-toggle surface only.**
  No new U-entry.
- **D-U65-C3 A capabilities getter EXISTS.** Unlike U-63 (no
  capabilities getter), U-65's capabilities vary per word-group gate,
  so the 11-key getter is the flip mechanism (B5 owns the table).
- **D-U65-C4 `lp_teleport_to_person` DROPPED.** `tp2` is live in the
  core; the shell never calls it directly. Never frozen, never counted.
- **D-U65-C5 Freeze reconciliation.** Standalone 152 → 160; standing
  order 166 → 174 (B8.12 4-action form; 164 → 172 if 2-action).
- **D-U65-C6 Rule-object schema = the landed three reply fields.** No
  `action` enum; `chat_replace` "" = DROP on chat/IM paths;
  `button_reply` = label; `text_box_reply` present (even `""`) =
  submit; array order is user order (`order` = index); source strings
  = the 13 names (`error` dropped); `delay` seconds 0..3, clamped.
- **D-U65-C7 Log entry gains `type` + `detail`; `action` stays the
  core's sentence.** Never the full message body in `detail`.
- **D-U65-C8 File round-trip names added.** `lp_omnifilter_settings_text`
  (write) + `lp_omnifilter_load_text` (read, strict parse). The shell
  never writes LLSD itself.
- **D-U65-C9 CmdLine toggle pair added.** `lp_cmdline_json` (read) +
  `lp_cmdline_set_enabled` (write, toggle only). No word setter in this
  claim.
- **D-U65-C10 Import/export DEFERRED to a follow-up claim.**
  `import_export` stays `false` here.
- **D-U65-C11 0 events.** Log polled, chat effects ride
  `LP_EVENT_CHAT` kind 1.
- **D-U65-C12 Refusals narrowed.** `LP_INVALID_ARGUMENT` only on bad
  owner UUID / unknown source-type or match-kind string / malformed
  JSON. "Actionless" + "no source type" stay editor-side UX guards only.

Linux decisions made this cycle:

- **D-U65-L1 Files per-machine under `~/.config/linkpoint/`**
  (`omnifilter.xml`, `cmdline.conf`) until O-U65-C5 settles (spec §8
  Firestorm parity). If per-account wins, both files move to
  `~/.config/linkpoint/<account>/` with no format change.
- **D-U65-L2 The editor floater is a modeless `QDialog`** (720×560
  reference, resizable, size/position in `QSettings`); Esc closes.
- **D-U65-L3 Keyboard-first:** Tab order follows the editor field
  order; Enter dispatches CmdLine in the composer; Esc closes the
  floater; no mouse-only affordance.
- **D-U65-L4 FILTER button in the chat panel header** (beside the mode
  tabs), disabled with the honest line until the claim lands.
- **D-U65-L5 CmdLine word table shown read-only in Settings** until the
  rename UI follow-up (O-U65-C6) lands with `lp_cmdline_set_word`.
- **D-U65-L6 C-ABI signatures adapt to this header's session-global
  convention** (no session handle, like `lp_streaming_json` /
  `lp_lod_json`); the pre-stage's `(session, out, capacity, required)`
  is the Windows claim's canonical form of the same surface.
- **D-U65-L7 Header placement:** the U-65 section sits after the U-63
  C-ABI block; the pre-stage's "before U-68 C-ABI" is claim standing
  order, not this file's physical order (U-68 motion sits earlier in
  the header); no section is moved.

## §6 Gaps + open items

Carried from the spec (§11.2 G-U65-1–G-U65-20) and the pre-stage (§6.2
O-U65-C1–O-U65-C12), as they touch Linux:

- **G-U65-2** Firestorm wiki docs unread (HTTP 403) — landing chunk
  re-checks from a capable host.
- **G-U65-3** ScriptDialogs have no rendering surface in M2 (the
  session-window Offers table lists friend requests + teleport lures
  only); the auto-answer path must not depend on an Offers-tab
  rendering that does not exist.
- **G-U65-4** The 362395 echo default is owed.
- **G-U65-5** `/music` has no chunk home; **G-U65-6** `rezplat` needs a
  rez surface with no claim home; **G-U65-7** `/siton` / `/touch` need
  a shell selection surface (none exists in M2); `/zoffset*` has no
  base surface at all.
- **G-U65-8** `pstcampos` needs a camera-apply call (no C-ABI action —
  it rides `runChatCommand` in-core; the shell never calls it).
- **G-U65-10** `dd` range for CmdLine vs the LOD UI's 16–512 m — owed
  (the core clamps 16..1024; the LOD UI's range is the narrower one).
- **G-U65-12** The per-minute auto-reply cap number — the survey gives
  none; the claim pins it from the Firestorm source.
- **G-U65-13** Chat-type triggers (`/me`, `/shout`, `/1` gestures) are
  the session-window spec's §2 gap — the CmdLine pipeline preserves
  their order but the triggers themselves are still gapped.
- **G-U65-14** Region match case behaviour — the survey pins exact, not
  its case behaviour (T8).
- **G-U65-17** Source-type mapping pins (Obj. Chat vs Object IM; Notice
  vs group notice) — claim-time.
- **G-U65-18** The delayed-reply re-check (offer still pending before
  sending) is a claim-time rule.
- **O-U65-C1** Corrupt-vs-empty for `lp_omnifilter_load_text`
  (`parseStrict`: header+version only, or shell compares against the
  canonical empty-document text).
- **O-U65-C2** `tp_request` hook (D65.4) — a separate core chunk.
- **O-U65-C3** `error` source: never wired, no enum entry.
- **O-U65-C4** Import claim shape (`lp_omnifilter_import_rules` return
  convention) + the export-of-one-set path.
- **O-U65-C5** Per-machine vs per-account file (D-U65-L1 carries the
  Linux default: per-machine until settled).
- **O-U65-C6** Rename UI follow-up: word setter + editor surface.
- **O-U65-C7** The U-68 C-ABI claim pre-stage is still unwritten.
- **O-U65-C9** `cmdline_camera` flip timing: the core arms are live,
  but the key flips when the SHELL surface lands.
- **O-U65-C10** `cmdline_teleport` flip is gated on W6a.
- **O-U65-C12** The bridge piece (mirror cycle 30) may surface
  CmdLine/Omnifilter drift the C-ABI claim must absorb.

Stub divergences, recorded not hidden:

- The stub's regex is std::regex ECMAScript; the core's is Kotlin
  Regex. Vectors use only constructs valid in both.
- The stub's lowercasing is ASCII-only; the core's `lowercase()` is
  Unicode-aware. Vectors are ASCII.
- The stub's camera-spec formatting is `%.9g` (integral floats print
  plainly, the way `formatFloat` drops ".0"); exotic exponents differ
  in letter case from Kotlin's `Float.toString`. Not a vector case.
- The stub truncates overlong `LpOmnifilterRule` fields on copy; the
  real export's truncation-vs-rejection rule is the claim's pin.
- The stub does not validate JSON shape for `lp_omnifilter_set_rules`
  (no JSON parser here); `LP_INVALID_ARGUMENT` for malformed JSON is
  the real export's behaviour, recorded not probed.

## §7 Live legs L1–L5 (wait on the .so + Filament 3D view)

- **L1 Rule leg:** one rule per path against the local OpenSim —
  drop (empty `chat_replace`), replace (rewritten line arrives as
  `Omnifilter Replacement: …`), button reply by label on a scripted
  dialog, textbox reply (blank submits blank). A dropped line appears
  in the log and never reaches chat history.
- **L2 Log leg:** the filter log polls at 1 s while the floater is
  open; 200-row cap, newest last; a dropped line is logged; the log
  clears on logout and is never persisted.
- **L3 File leg:** settings round-trip through `omnifilter.xml`
  (write via `lp_omnifilter_settings_text`, read via
  `lp_omnifilter_load_text`); corrupt file falls back to the empty
  document with the "could not be read" line and the file left on disk.
- **L4 CmdLine leg:** `calc` offline, `rolld` default 1d6, `gtp`
  live teleport, `tph` home, `dd`/`bw` clamps live, unknown word sent
  as chat, `/lua` precedence, channel-!=0 bypass.
- **L5 Qt 6 leg:** the editor floater + filter log + Settings rows
  build and run on a machine with Qt 6; keyboard-first flow (Tab /
  Enter / Esc) verified by hand.

## §8 Deliberately not declared

No `lp_teleport_to_person` (D-U65-C4); no import/export symbol
(D-U65-C10); no word setter (O-U65-C6); no Lua symbol (U-59); no
per-word action symbol (words execute inside `sendChatLine`); no mute
symbol (the mute hook precedes the filter hook); no RLVa symbol (the
gate is core-side); no notecard-asset symbol (the inventory write is
shell-side via AIS3); no gesture symbol (U-60 is playback, not
expansion); no event kind (0 events). The login screen,
start-location control, and all prior contracts are untouched except by
extension.
