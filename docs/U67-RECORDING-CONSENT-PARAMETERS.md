# U-67 — Recording-consent privacy flag: Linux parameters

**Mirror cycle 22, 2026-12-01 ~03:30 CST.** Land code: the U-67 C ABI
contract + parameters + harness in linkpoint-linux only. The target is
design §14 U-67, mirroring Windows loop session 178's WinUI 3 shell
spec (`~/workspace/goals/linkpoint-viewer-for-windows-continual-
development/hidden_files/u67-recording-consent-spec.md`, 660 lines,
§§0–14 — read in full this cycle) translated to Linux parameters.
Design §14 U-67 (`NEW-VERSION-DESIGN.md:2276` + the session-339 survey
passage `:3056–3110`) re-read this cycle; every pin below traces to
one of those two sources.

## 0. What U-67 is (do not re-decide it)

WolfViewer's "Don't include me in other people's recordings" (7.2.5.113
"Space Dragon", published 2026-11-25): a privacy preference; other
viewers that honour it show a grey shape instead of the resident, name
tag hidden; the recorder is told how many nearby people opted out (a
count, never names); your own screen still shows everyone. The design
entry (design §14 :2276) reads: "Shell preference + a presence flag on
the session. Quick. Fits the clean record (§15 R-11)." Games extension
(Nov 30, 2026): built-in video capture is U-73 and honours this flag —
opted-out avatars render as grey shapes in the capture, the same rule
as WolfViewer. Re-rate (spec §0, Apple session 308 survey): Quick
(local) + blocked (interop) until a distribution channel exists — the
local half (own preference, persisted locally, honoured by our own
recorder for the flags it can know) is Quick and is what this contract
ships. Cross-viewer honouring is out of v1 pending a standard
(O-U67-1, Joe's call — NOT decided here, and not decided by this
chunk).

Landing shape: (1) own preference in core beside `transcriptConsent`,
default false in opt-out terms (= consent true), in Preferences >
Privacy AND the capture UI's Privacy section; (2) per-avatar
`recordingOptedOut` presence attribute, carrier per the open decision
(the B8.17 claim — `lp_nearby_json` ride-home, self row only on SL);
(3) capture-mode override → SILHOUETTE + grey + name tag suppressed,
live view untouched; (4) recorder UI shows the nearby opted-out count
and carries the honest-limit sentence verbatim; voice consent stays a
separate ask. Scope guards: never hides an avatar from the live view,
never blocks recording, never names who opted out, never travels to
the grid as anything but the user's own choice (in v1 it does not
travel at all). Enforcement points: U-73 capture, U-66 Director
recording, U-72 replay export; replay viewing is not a capture.

## 1. The Linux contract (what landed this cycle)

In `include/linkpoint_base.h` (U-67 section), `tools/
u67_recording_consent_harness.cpp` + stub extension, this doc, and a
`docs/VERIFICATION.md` cycle-22 record:

- **Action** — `LpStatus lp_set_recording_consent(int consent)`:
  consent 1 = "include me in recordings" (the default), consent 0 =
  opted out. Last-write-wins; never blocks on the network; no wire
  traffic in v1. Returns `LP_OK`, `LP_NOT_LINKED` when there is no
  session (the header's no-session code — B8.17 names it
  `LP_NOT_CONNECTED`; the claim reconciles the name if it pins it as
  a distinct code), `LP_INVALID_ARGUMENT` for anything but 0/1.
- **Getter** — `LpStatus lp_get_recording_consent(int* consent_out)`:
  the session-flag read, added by this chunk at the task's direction.
  Core owns the in-memory flag (the `transcriptConsent` shape —
  `ChatHistory.kt:907`); the shell reads it back. The stub echoes the
  default (1) and returns `LP_NOT_LINKED` — an echo, never a live
  flag. The freeze owns the name: if the B8.17 claim decides the get
  is shell-side state only, this header drops it.
- **Nearby snapshot** — `int lp_nearby_json(char* out, size_t out_len)`:
  the pre-existing base name (session-window spec §9.2 shape), first
  declaration in this header. Payload: `{"avatars": [{"id", "name",
  "x", "y", "z", "distance", "recording_consent": true|false}, …]}`.
  The field is present ONLY when the base knows the value;
  absent/null = unknown (D-U67-8 — never fabricated). On SL/OpenSim
  the field is populated for the SELF ROW ONLY (D-U67-9) — the base
  knows our own preference and no other resident's until a
  distribution channel exists.
- **Constants** — `LP_RECORDING_CONSENT_DEFAULT` 1 (consent given by
  default — K-U67-3, load-bearing: O16's "defaults off" is the
  opt-out); `LP_RECORDING_GREY` 0.3f (the `jellyColor` grey for
  `DO_NOT_RENDER`/`MUTE_LIST` today, `RenderMode.kt:376`; the survey's
  "grey4" label ↔ 0.3f mapping is unverified, G-U67-1);
  `LP_RECORDING_HONEST_LIMIT_SENTENCE` — `Other screen-recording
  programs can't be stopped.` (verbatim, T20);
  `LP_RECORDING_SCOPE_LINE` — the Settings scope line, both sentences
  verbatim (spec §2).
- **Freeze delta (recorded, NOT decided)** — +1 action
  (`lp_set_recording_consent` — B8.17's 1 action, already inside the
  scan's firm +14, freeze 152 stands) +1 getter
  (`lp_get_recording_consent`, this chunk) +1 getter declaration
  (`lp_nearby_json` — pre-existing base name, first declaration in
  this header). The C-ABI claim owns the freeze.

## 2. Qt 6 consumption (Linux parameters)

### 2.1 Settings PRIVACY section (D-U67-L1)

- **Home:** a new PRIVACY category in the Settings dialog
  (SETTINGS · 4030), following the CONTROLLER precedent (a
  spec-added category with shell-defined sub-views). The Linux
  Settings dialog does not exist yet (the shell has LoginDialog
  only) — the PRIVACY section is specified-not-built (G-U67-L1).
- **Toggle:** `Don't include me in other people's recordings` —
  a `QCheckBox` styled as a switch, default OFF. ON = opted out.
  Sub-line (always visible, caption size): the scope line
  (`LP_RECORDING_SCOPE_LINE` — the second sentence is the
  WolfViewer honest limit, carried verbatim).
- **M2/M3 split (spec §8):** in M2 the toggle is visible-but-
  disabled with the honest line `Recording consent arrives with
  the U-67 core.` — no file written (D-U67-6: a disabled control
  must not write state that pretends to be live). At the U-67
  milestone (B8.17 landed, live session) the toggle goes LIVE.
  The scope line is shown with the toggle at every milestone.
- **No person-row surface (D-U67-1):** the flag is never shown on
  a person row — no RADAR badge, no Friends column, no chat
  header, no profile row. The only place an opt-out is ever
  visible is the recorder's aggregate count (§2.3), which names
  no one.
- **Not the U-54 toggle (K-U67-9):** `saveChatHistory` drives
  `transcriptConsent` (default true, syncs history); the U-67
  toggle drives `recording_consent` (default true in consent
  terms, governs recordings). Different consent, different store,
  different default framing — never merge them into one "privacy"
  switch. The U-43 privacy-notice link joins the PRIVACY section
  when U-43 lands (G-U67-5); the U-54 chat-history toggle stays
  in its current home and is NOT moved here.

### 2.2 Persistence — shell owns the file (D-U67-L2)

- **Store:** the shell settings store under XDG config,
  `~/.config/linkpoint/` — the same per-account store the login
  profiles use — key `recording_consent`, scoped by the account
  slug. If the store cannot scope per-account, the claim session
  adds a dedicated per-account file and records it; an
  identity-bound preference is never silently shared per-machine.
  No new filename is invented here: the key lives in the existing
  per-account settings file layout, not a new v1 file (unlike the
  U-59/U-61 dedicated files — those hold lists, this holds one
  bool in the settings store).
- **Write order (spec §2.2):** toggle flipped with a live session
  → write the store key, then call `lp_set_recording_consent`
  immediately. Toggle flipped with no session (pre-login Settings)
  → write the store key only; the value is pushed at the next
  login. Login → push the stored value once via
  `lp_set_recording_consent` — always, even when the stored value
  is the default `true` (explicit push, no "skip if default"
  cleverness). Logout → the session flag is cleared with the
  session; the store key persists; the next login re-pushes it.
  Fresh install (no key) → toggle OFF, consent `true`; no key is
  created until the first live flip (D-U67-6).
- **Polarity (spec §2.1, D-U67-4):** the mapping lives in ONE
  place (the harness's `u67_consent_for_toggle`, the Qt 6 slot
  mirrors it) — toggle OFF → `true`, toggle ON → `false`. Never
  an inline `!` at a call site.

### 2.3 Recorder UI — count pill + honest-limit sentence

- **Hosts:** the U-66 Director recording panel (§10) and the
  future U-73 capture UI. Both are M3; in M2 there is no recorder,
  so there is no count pill anywhere (D-U67-10 — a count with no
  recorder would be a number about nothing).
- **Count pill:** a `QLabel` pill in the recording panel's Privacy
  row — `N opted out nearby`. A SHELL-SIDE count over
  `lp_nearby_json`: rows with `recording_consent === false`.
  Absent rows do not count; `true` rows do not count. The pill
  shows a count, never names (D-U67-1). On SL/OpenSim the count
  can only ever be 0 or 1 today (the self row — D-U67-11); the
  pill does not apologise for this; the honest-limit sentence
  beside it states the limit.
- **Honest-limit sentence:** a caption-size `QLabel` beside the
  count — `LP_RECORDING_HONEST_LIMIT_SENTENCE`, verbatim, always
  (T20). No paraphrase, no softening.
- **Own flag in the recorder:** the recording panel's Privacy row
  shows the SAME toggle as Settings (§2.1) — one store, two
  doors. Flipping either flips both.
- **Refresh (T14):** the count re-reads on every nearby snapshot
  refresh and on the Director 1 s poll while the recording panel
  is open. No new event kind, no network block.
- **Voice is a separate ask (T9):** a live U-10 call IS in a
  recording; mic commentary defaults off; voice consent stays a
  separate ask. The U-67 flag never covers voice, never mutes
  voice, and the recorder UI never implies it does.

### 2.4 Grey-shape rule — Filament render-time only (D-U67-L3)

- **Rule (spec §5):** while a recording is running, the shell
  asks the core for each nearby avatar's render decision with a
  capture-mode flag: if the avatar's `recording_consent ===
  false` (and only then — unknown renders normally), the decision
  is forced to `RenderDecision.SILHOUETTE`, whatever the live
  decision would have been. Ordered: mute-list HIDDEN first (a
  blocked avatar is invisible, never a jelly — `decideRender`
  D57.1), then the capture-mode opt-out → SILHOUETTE, then the
  rest of `decideRender`. It does NOT beat HIDDEN and it does NOT
  apply to self (T13, D-U67-13 — self is never greyed in our own
  recording; the flag governs OTHERS' recordings of us).
- **Whole avatar, attachments included (D-U67-14).** The opted-out
  person is still visibly present as an anonymous blob — that
  matches Linden's crowd-scene exemption and keeps the recording
  honest about who was there. The shape is a substitution, never
  an invisibility.
- **Name tag suppressed in the capture frame only; chat bubbles
  stay (D-U67-15).** Live name tags are ALWAYS visible (B8.17 O10
  / O308.5 — abuse-report visibility). The live view is untouched
  by every part of this section: your own screen still shows
  everyone, exactly as WolfViewer does.
- **Render-time enforcement only (D-U67-16):** a screen recorder
  records the composited screen, so the grey-shape rule CANNOT be
  enforced at capture time — only at render time. While recording,
  the Filament view draws opted-out avatars as grey shapes (the
  user sees it live, the UI says so — §2.3). A landing that ships
  recording with the U-67 sentence left in place and no
  render-time enforcement is a silent privacy breach; the grey
  shape and the sentence arrive together (spec §8).
- **Linux consumption:** the Qt 6 shell passes capture-mode to the
  render decision; no Qt widget change carries the rule. The
  capture-mode override does NOT drive the live render bar — a
  grey shape in a recording is not a live reduction (session-window
  spec §5.5 pointer, spec §13.6). The 3D view does not exist on
  Linux yet; the suppression rule is specified-not-built until
  then (G-U67-7).
- **No new render outcome:** `RenderDecision.SILHOUETTE`
  (`RenderMode.kt:89`) + `jellyColor` grey 0.3f already exist;
  `JellyReason` gains one reason, `RECORDING_OPT_OUT` (the
  survey's example name — the base half pins it). No new C-ABI
  symbol carries this rule in this chunk (spec §7: 0 new names) —
  the override hangs off core's `renderDecisionFor`
  (`ViewerSession.kt:4999`), which has no Linux-header symbol yet.
  The harness checks the ordering against a harness-local
  reference model (T13), labelled as such.

### 2.5 Capabilities key (G-U67-L2)

- The `lp_settings_capabilities_json` `"recording_consent"` key
  (spec §7 — `false` in M2, `true` with a live session at the U-67
  milestone, the settings spec §8 pattern: one key for the whole
  section, not per-control) rides a getter this header does not
  declare yet. The rule is recorded here, not faked as a symbol;
  the B8.17 claim owns that getter.

## 3. Test vectors T1–T20 (spec §9, translated into harness checks)

All twenty are checked in `tools/u67_recording_consent_harness.cpp`
against the stub + harness-local reference models (the count and the
decision are shell / core-internal rules with no C-ABI symbol of
their own — the models are labelled as models):

- **T1** Fresh install default: no store key → toggle OFF,
  `recording_consent` is `true`, no action call, no key created.
- **T2** Toggle ON with a live session: store key `false`;
  `lp_set_recording_consent(false)` called once, `LP_OK`; the self
  row in the next `lp_nearby_json` re-read carries `false`.
- **T3** Toggle OFF with a live session: store key `true`; action
  called once, `LP_OK`.
- **T4** Toggle flipped pre-login: store key written, NO action
  call; at the next login the stored value is pushed once — always,
  even when the value is the default `true`.
- **T5** Login push, stored false: exactly one
  `lp_set_recording_consent(false)` after the session exists; the
  self row carries `false` on the first nearby snapshot. Stored
  `true` → exactly one `lp_set_recording_consent(true)`.
- **T6** Count vector (computed live in the spec via python3; the
  harness re-checks it): nearby fixture of 4 avatars — self
  `recording_consent: false`, two strangers with the field absent,
  one friend `recording_consent: true` — the count pill shows **1**
  (opted_out=1, unknown=2, consented=1, total=4). Absent rows never
  count; `true` rows never count.
- **T7** Unknown never greys, never consents: a row with the field
  absent renders FULL per the live decision in capture mode AND in
  the live view; the count pill ignores it; no UI text ever calls
  it consented or opted out.
- **T8** Name tag, capture vs live: while recording, an opted-out
  avatar's name tag is hidden in the captured frame; the same
  avatar's name tag is visible in the live view at the same moment.
  Stopping the recording restores the tag in the frame. (M3 — no
  live leg until the Filament view exists.)
- **T9** Voice is untouched: with a live U-10 call running and a
  recording running, an opted-out avatar's voice is still in the
  recording. The flag never mutes voice, never gates the voice
  engine, never appears in the voice UI.
- **T10** Attachments grey with the avatar: one grey shape in the
  capture frame — attachments included. No attachment floats
  un-greyed beside a grey body.
- **T11** Chat bubbles stay: an opted-out avatar's chat bubble
  renders in the capture frame. Only the name tag is suppressed.
- **T12** Grey value pin: `jellyColor` returns `0.3f` grey for
  `DO_NOT_RENDER`/`MUTE_LIST` (`RenderMode.kt:376`) — the grey the
  `RECORDING_OPT_OUT` reason returns when the base half lands.
  (The survey's "grey4" label ↔ 0.3f mapping is unverified,
  G-U67-1.)
- **T13** Override ordering: capture mode, avatar opted out, live
  decision FULL via `ALWAYS_RENDER` → SILHOUETTE. Capture mode,
  avatar opted out AND on the mute list → HIDDEN. Capture mode,
  SELF opted out → live decision, never SILHOUETTE. Live view (not
  recording), avatar opted out → live decision, never SILHOUETTE.
- **T14** Count refresh: the count re-reads on every nearby
  snapshot refresh and on the Director 1 s poll while the
  recording panel is open. A newly arrived opted-out avatar
  appears in the count within one refresh; a departure leaves it
  within one refresh.
- **T15** Count never names: with 3 opted-out avatars nearby the
  pill reads `3 opted out nearby` — no names, no UUIDs, no tooltip
  listing them, no log line with identity (B8.17 O13).
- **T16** Cross-grid honesty: Wolf Territories — the flag is stored
  on the account there by WolfViewer; Linkpoint claims no interop
  (no published mechanism, B8.17 O1). Agni/Aditi/OpenSim: local
  half only — toggle persists, self row carries the field,
  distribution BLOCKED (not Joe-gated). The Settings scope line is
  the same on every grid.
- **T17** Logout clears the session flag: after logout the session
  flag is gone (a fresh `lp_nearby_json` with no session returns
  `LP_NOT_LINKED`); the store key persists; the next login
  re-pushes it (T5).
- **T18** RLVa: no interaction. An active RLVa restriction neither
  sets nor clears the flag, and the flag neither grants nor refuses
  a restriction.
- **T19** OpenSim leg (local half only): login on the local test
  grid, toggle ON, assert the preference persists locally and the
  nearby snapshot carries the field for the self row (B8.17 §4 tier
  6). The OpenSim leg proves the local half only — there is no wire
  form to prove on any grid, so the distribution leg is BLOCKED on
  SL/OpenSim alike, not Joe-gated.
- **T20** Honest-limit sentence verbatim: the recording panel
  carries exactly `Other screen-recording programs can't be
  stopped.` — byte-identical to the WolfViewer release-notes
  sentence. No paraphrase, no softening, no "most" or "usually".

## 4. Decisions this chunk (Linux translations)

- **D-U67-L1** — the Settings PRIVACY category is a new category in
  the Qt 6 Settings dialog (QCheckBox toggle + QLabel scope line);
  specified-not-built (the Linux Settings dialog does not exist
  yet — the shell has LoginDialog only).
- **D-U67-L2** — the store key `recording_consent` lives in the
  existing per-account settings store under `~/.config/linkpoint/`
  (same store as the login profiles); no new filename is invented
  here. If the store cannot scope per-account, the claim session
  adds a dedicated per-account file and records it.
- **D-U67-L3** — the grey-shape rule is a Filament render-time rule;
  the Qt 6 shell passes capture-mode to the render decision and
  changes no widget for it. The live render bar never shows capture
  greying.
- **D-U67-L4** — the count pill + honest-limit sentence are Qt 6
  `QLabel`s in the Director recording panel / U-73 capture UI (M3);
  the count is computed shell-side from `lp_nearby_json` re-reads
  (same cadence + Director 1 s poll while the panel is open). No
  C-ABI count symbol exists or is added (spec §7: 0 new names).

## 5. Key corrections carried (spec §10)

- **K-U67-1** — `renderDecisionFor` is at `ViewerSession.kt:4999`,
  not :4483 (the design survey cites :4483; lines shifted).
- **K-U67-2** — Settings has no Privacy category (the header
  subtitle promises "privacy controls" but renders none) — the
  PRIVACY section is spec-added (D-U67-2, CONTROLLER precedent).
- **K-U67-3** — O16 "defaults off" is the opt-out, i.e.
  `recording_consent` defaults TRUE. The inverted reading would
  grey every Linkpoint user out of every other Linkpoint user's
  recordings on first run. `LP_RECORDING_CONSENT_DEFAULT` is 1.
- **K-U67-4** — Design §14 "Quick" is unqualified. The re-rate is
  Quick (local) + blocked (interop) (B8.17 O19).
- **K-U67-5** — "Saved on your Wolf Territories account straight
  away" is Wolf-only. On SL/OpenSim there is no account service
  that accepts the flag; v1 persists locally only (D-U67-7).
- **K-U67-6** — The Director spec's G-U66-7 ("no protocol
  counterpart") is about DISTRIBUTION, not the local half. It does
  not block this spec: the own-preference toggle + local
  persistence + self-row field are buildable now.
- **K-U67-7** — `jellyColor` "grey4" is the survey's label. The
  base's grey is `0.3f` for `DO_NOT_RENDER`/`MUTE_LIST`
  (`RenderMode.kt:376`); the grey4↔0.3f mapping is unverified
  (G-U67-1). Do not assert the value matches WolfViewer's exact
  grey until the claim pins it.
- **K-U67-8** — `NearbyAvatar` has no consent field today
  (`core/model/Models.kt:80`). The shell must not read a field
  that isn't there — until the U-67 base half lands, every row is
  unknown (§3, D-U67-8).
- **K-U67-9** — The toggle is NOT the U-54 chat-history toggle.
  Different consent, different store, different default framing —
  never merge them into one "privacy" switch.
- **K-U67-10** — The flag is not a "don't record" switch for our
  own recorder. It governs OTHERS' recordings of us (B8.17 O11).
  Our own Director recording films our view regardless of our flag.

## 6. Gaps (spec §11 + Linux gaps)

- **G-U67-1** — Grey4 exact value unverified. Re-pin at the claim
  (B8.17 O17).
- **G-U67-2** — WolfViewer's own default unpinned. Linkpoint's
  default is OFF (D-U67-3); do not assert parity.
- **G-U67-3** — No U-67 queue item; base half unlanded. The main
  session owns U-chunks in rank order (U-63 in flight, then
  U-64–U-67).
- **G-U67-4** — Distribution carrier is Joe's / standardisation's
  call (D-B8.17.3). No channel may be invented by a claim session.
- **G-U67-5** — No privacy notice exists yet (U-43). The Settings
  PRIVACY section has no notice link until U-43 lands.
- **G-U67-6** — OpenSim cannot store or distribute the flag.
  OpenSim 0.9.3.0 has zero "recording" files and no
  `UpdateAgentInformation` cap (B8.17 O12).
- **G-U67-7** — Capture-time name-tag suppression needs the M3
  nameplate surface. The 3D view does not exist on Linux yet; the
  suppression rule is specified-not-built until then.
- **G-U67-8** — The count on SL covers only the self row today.
  Until a channel exists the pill can only ever show 0 or 1
  (D-U67-11) — the UI must not imply it counts the room.
- **G-U67-9** — No WORK-QUEUE home for the WinUI wiring chunk (and
  none for the Linux wiring chunk either). Claim one before writing
  code (design survey) — this chunk claims none; the U-67 base half
  has no queue item.
- **G-U67-10** — WolfViewer may publish source later. If it does,
  the claim session re-verifies B8.17 O1 against it.
- **G-U67-11** — The Video Recorder's Privacy section on Linux is
  the Director panel, not a WolfViewer clone. Do not copy
  WolfViewer's recorder layout — only the setting, the count, and
  the sentence.
- **G-U67-12** — Replay export flag-state capture is U-72's half.
  The recorder stores each avatar's flag state at record time.
- **G-U67-L1** — The Linux Settings dialog does not exist yet (the
  shell has LoginDialog only); the PRIVACY section + toggle +
  scope line are specified-not-built.
- **G-U67-L2** — `lp_settings_capabilities_json` is not declared in
  this header yet; the `"recording_consent"` capability-key rule
  (false in M2, true with a live session at the U-67 milestone) is
  recorded in §2.5, not faked as a symbol. The B8.17 claim owns
  that getter.
- **G-U67-L3** — The `lp_get_recording_consent` name is this
  chunk's addition (the task's "recording-consent get"); the B8.17
  claim owns the freeze — if it decides the get is shell-side
  state only, this header drops it.

## 7. Open items (spec §12 — NOT decided here)

- **O-U67-1** — Carrier standard (Joe's call). Profile marker? New
  cap? A Linkpoint-side account service?
- **O-U67-2** — Nearby field name + polarity (claim pins).
  Recommended: `recording_consent`, §2.1 polarity.
- **O-U67-3** — Settings key name (claim pins). Recommended:
  `recording_consent`.
- **O-U67-4** — Grey4 exact value (G-U67-1). Pin at the claim from
  the official viewer source (`LLVOAvatar::calcMutedAVColor`
  verbatim).
- **O-U67-5** — WolfViewer default (G-U67-2). Unpinned; re-check
  the release notes / a WolfViewer install at landing.
- **O-U67-6** — U-43 notice link (G-U67-5). The PRIVACY section
  gains the link when U-43 lands.
- **O-U67-7** — Attachments in the grey shape (decided D-U67-14).
  Whole avatar is the plain reading; if a later survey shows
  WolfViewer keeping attachments visible, this decision re-opens
  with evidence, not preference.
- **O-U67-8** — Chat-bubble suppression (decided D-U67-15).
  Bubbles stay in v1; a future design pass may revisit with a
  user-facing reason, not silently.

## 8. Live legs (real-.so / Qt checks — NOT this cycle)

- **L1 OpenSim local half (spec §14 tier 5):** login on the local
  test grid, toggle the preference, assert it persists locally and
  the nearby snapshot carries the field for the self row (B8.17 §4
  tier 6). Waits on the `.so` link + a live session. Proves the
  local half only — there is no wire form to prove on any grid.
- **L2 Agni local half (spec §14 tier 6, JOE-GATED):** the same
  local half on the live grid — toggle persists, self row carries
  the field. The distribution leg is BLOCKED on SL/OpenSim alike,
  not Joe-gated.
- **L3 Qt 6 build (Joe's PC or a Qt 6 machine):** Settings PRIVACY
  section + toggle + scope line render; the M2 visible-but-
  disabled state shows the honest line and writes no file; the
  count pill + sentence render in the Director panel (M3).

## 9. Deliberately NOT declared

No distribution / wire symbol (O-U67-1); no
`lp_settings_capabilities_json` getter (G-U67-L2); no capture /
record symbol (K-U67-10 — U-66/U-73 are separate chunks); no
name-tag symbol; no LSL surface (§6.6); no voice symbol (T9); no
per-avatar render-mode symbol (B8.7 — not a privacy flag); no
`transcriptConsent` reuse (K-U67-9); no grey-value symbol beyond
the 0.3f constant (G-U67-1); no capture-decision symbol (the
override hangs off core's `renderDecisionFor` — spec §7: 0 new
names; the harness models the ordering, it does not declare it).
