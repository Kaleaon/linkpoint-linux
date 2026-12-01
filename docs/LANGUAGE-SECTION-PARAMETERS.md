# U-63 LANGUAGE section — Settings · LANGUAGE — Linux parameters

Mirror cycle 27, 2026-12-01 ~05:56 CST. Target: the WinUI 3
LANGUAGE section spec (U-63 i18n shell layer), Windows loop
session 184, `hidden_files/language-section-spec.md` (661 lines,
§§0–12, COMPLETE ~05:45 CST Dec 1, 2026) — read in full before
writing anything. The U-63 core already landed in linkpoint-base
remote main `b72d1104` (record `765ee1ff`, claim `f16bce33`) and
was mirrored in cycle 24 (remote `8ee7eee2`); this cycle mirrors
the native-shell SECTION spec, not the core.

Shared core: LANDED. Base-seed is read-only reference only —
do NOT touch it (U-65 in flight there; Session 2 flag blocks
base-seed ops). No WORK-QUEUE claim — the section consumes the
landed core + the pre-staged claim; nothing new is claimed in
the base.

Standing: TARGET CONTRACT. The base exports no C ABI yet (no
@CName exports, no `.so`), so `include/linkpoint_base.h`'s
LANGUAGE-SECTION block is a documented target contract the
base-side export (the U-63 C-ABI claim) must satisfy; it is NOT
a live link. The harness proves only the section vectors
(T1–T20) against the stub + harness-local reference models,
never a live leg.

## 1. What the section is (and is not)

The section is the native shell's Settings LANGUAGE section —
picker + public checkbox + Apply semantics + purge-flag
behaviour — on the landed U-63 core surface. It consumes the
claim's 4 counted names (`lp_language_get_preference`,
`lp_language_set_preference`, `lp_language_update_agent_language`,
`lp_language_purge_flag`) + the 5 pure helpers, and adds NO new
C-ABI name of its own (spec §8). Verdict: LIVE in M2 (D-LANG-2):
the core surface is landed, the bridge piece is landed, and the
claim is pre-staged.

What the section is NOT:

- Not a re-translation (D-LANG-10, D63.5). fr/ja are hand-written
  first-pass in the core and consumed verbatim. The `.ts`
  catalogue is GENERATED from the core inventory, never
  hand-edited. Native-speaker review is owed at the core before
  release (O-U63-R4) — a release gate, not a landing gate.
- Not "Translate incoming chat" (K-LANG-1). That row is U-50, a
  service that does not exist yet. The two must never share a
  control, a pref key, or a capabilities key: `translate` (chat)
  stays `"Off"` in M2, while `language` (interface) is live.
- Not a locale seam in the shell (K-LANG-7, D-U63-C8). The shell
  reads the host locale itself and passes the code in; it must
  NOT invent a locale C-ABI call.
- Not a login-screen control (D-LANG-8). The picker lives only
  in Settings; the login screen renders in the resolved language
  for the chosen account and carries no picker, no checkbox, no
  Apply.

## 2. Decisions

### From the spec (D-LANG-1..10, applied to Linux)

- **D-LANG-1 — LANGUAGE is an eighth category pill
  (spec-added).** The mockup's five pills plus CONTROLLER (6th)
  and PRIVACY (7th) are the precedent: a coherent group with no
  mockup control becomes a pill.
- **D-LANG-2 — LIVE in M2, not visible-but-disabled.** The
  picker, the public checkbox, Apply, and the file persist are
  live in M2, pre-login and in-session. The cap POST is
  session-gated and reports `LP_NOT_LINKED` outside a session
  (D-U63-C3) — that gates the POST, not the section.
- **D-LANG-3 — Own Apply button, never piggybacked on SAVE
  CHANGES.** The write-then-update order (§5) and the live
  session are section-local, and a pre-login Settings has no
  session to apply to. SAVE CHANGES persists the shell settings
  store; it must never claim the language preference was applied
  to the grid.
- **D-LANG-4 — Live switch, no restart.** The official viewer
  applies language on next run; Linkpoint switches live — the
  core's `t()` re-resolves per call, and the live leg proved a
  routed notice renders in Japanese after a preference change.
  On Apply, the Qt shell re-renders its chrome from the `.qm`
  catalogue in the new resolved language immediately: the
  Settings window itself, the session window, and the login
  window (if open). No "restart to apply" line is ever shown.
- **D-LANG-5 — Pre-login language rule.** Before any account is
  chosen, the shell renders in the system language
  (`resolve("default")` against `systemLanguage()`). Once an
  account is chosen, that account's stored preference governs;
  the login window re-renders when the account picker changes.
  The preference is per-account, never per-machine: two accounts
  on one machine keep different languages, and a fresh account
  with no file starts at "System default".
- **D-LANG-6 — Purge-flag behaviour: set/clear per contract,
  purge when the cache lands.** The Qt shell performs the REAL
  purge (inventory default names retranslate, EXT-8308) only
  when it lands its own inventory-name cache (O-U63-R8 — the
  flag has no consumer on any shell yet). Until then the flag is
  set by `lp_language_set_preference` on a resolved-language
  change and cleared through the same setter, exactly per the
  core contract — and the section shows the pending state
  honestly ("Names will re-translate on next start." while the
  flag is set) without ever claiming a purge happened.
- **D-LANG-7 — The settings capabilities map gains
  `"language": true`.** The map (`lp_settings_capabilities_json`,
  settings spec §8) is the SHELL-side honesty mechanism for the
  section's own controls — and the LANGUAGE controls are live in
  M2 (D-LANG-2). This is not a base capabilities getter:
  D-U63-C3 forbids `lp_language_capabilities_json` because
  availability is session-gated + per-region cap; the shell-side
  map key says only "this section's controls are live", and the
  per-call session gating is reported by `LP_NOT_LINKED` on the
  verbs. One key for the whole section, not per-control. NO such
  getter symbol is declared in the Linux header (the cycle-22
  U-67 record stands: `lp_settings_capabilities_json` itself is
  undeclared there too — the key is recorded, not faked).
- **D-LANG-8 — No language row on the login screen itself.**
  (See §1.)
- **D-LANG-9 — `{name}` substitution is shell-side (D-U63-C6).**
  `lp_language_string` renders placeholders INTACT; the shell
  substitutes them (Qt `QString::arg()` chains at the call site).
  The section's own copy never contains a `{name}` it does not
  substitute, and an unknown variable stays literal (never blank,
  never dropped).
- **D-LANG-10 — The shell NEVER re-translates or "fixes" fr/ja.**
  (See §1.)

### Linux decisions (this chunk)

- **D-LANG-L1 — LANGUAGE is its own Settings section on Linux.**
  The Qt Settings window gives LANGUAGE its own section (own page
  in the settings stack), mirroring D-LANG-1's eighth pill. This
  SUPERSEDES the cycle-24 placement ("GENERAL section, first row",
  U63-I18N-PARAMETERS.md §8.2) — the section spec decides the
  placement, and there is no Linux reason to keep the picker
  inside GENERAL. The cycle-24 doc is left untouched as the
  cycle-24 record; the supersession is recorded here.
- **D-LANG-L2 — The Linux purge line is the spec's verbatim line.**
  The section shows "Names will re-translate on next start."
  (`LP_LANGUAGE_SECTION_PURGE_LINE`) while the flag reads 1.
  This SUPERSEDES the cycle-24 Linux wording ("Item names update
  after restart", U63-I18N-PARAMETERS.md §8.2) — same meaning,
  one shared section line across platforms, no Linux reason to
  differ. The cycle-24 doc is left untouched as history.
- **D-LANG-L3 — No new C-ABI symbols, no stub function changes.**
  The section adds 0 names (spec §8), so the harness proves the
  section vectors against the stub's EXISTING pure functions
  (T1–T3, T6 over `lp_language_resolve`, T7 over
  `lp_language_grid_code`) + harness-local reference models
  (picker index, Apply order, status line, capabilities map,
  file round-trip). The picker index is NOT a C-ABI surface —
  the rows are Qt-side data, like the native-name labels the
  cycle-24 header already excludes — and the purge condition is
  a model over `lp_language_resolve`, not a sixth pure helper:
  the claim pre-stage §5 counts exactly 4 + 5, and this cycle
  does not expand the claim's surface. The brief's "stub
  extension" slot is therefore intentionally empty, with the
  reason recorded here.
- **D-LANG-L4 — Qt consumption keeps the cycle-24 rules.**
  The `.ts` files are GENERATED from the core inventory
  (D-U63-L5); a missing `.qm` falls back to English at the Qt
  layer, never a startup failure (D-U63-L6); no `tr()` call ever
  takes a raw English literal — every user-visible string goes
  through `lp_language_string` by key (D-U63-L9); the system
  language is `QLocale::system().bcp47Name()`, falling back to
  `LANG` / `LC_MESSAGES`, with `C` / `POSIX` / empty resolving
  to `en` (D-U63-L10). The picker shows native names ("English
  (US)", "Français", "日本語"), stores codes, "System Match"
  first (D-U63-L7); the per-account file lives at
  `~/.config/linkpoint/<account>/language.conf` (D-U63-L1).
  The checkbox label stays "Let scripts see my language
  (llGetAgentLanguage)" (cycle 24 §8.2) — the WinUI wording
  "Share my language with scripts (llGetAgentLanguage)" names
  the same choice; the Qt label is kept, not re-worded, so the
  Linux copy does not churn.

## 3. Control map (Qt 6, Linux parameters)

| Control | Keys / action | Result |
|---|---|---|
| Language dropdown (4 rows) | Arrow keys, Enter | Row 0: "System default (<resolved native name>)" — e.g. "System default (English (en))" when the system is en; then `English (en)`, `Français (fr)`, `日本語 (ja)` — labels from the resolve data (native name + code, never a display name as the stored value). The stored value is always the catalogue code (`"default"`, `"en"`, `"fr"`, `"ja"`); labels never leak into the store. An unknown stored code falls back to the System default row. |
| "Let scripts see my language (llGetAgentLanguage)" | Space / click | The `llGetAgentLanguage` visibility choice (`language_is_public`, default true). Label carries the script name so the user can see what it governs. |
| APPLY | Enter / click (primary, section-local) | §5. Own button per D-LANG-3. |
| Honest line 1 | Text, muted | "Sets the interface language for the core and the Qt shell. This window re-renders in the new language immediately — no restart." (D-LANG-4.) |
| Honest line 2 | Text, muted | "Saved for this account; sent to the grid when you connect (UpdateAgentLanguage). The grid keeps your last language if the region does not offer it." (The cap POST itself is silent on failure by core design.) |
| Purge line | Text, muted, conditional | Shown only while `lp_language_purge_flag` reads 1: "Names will re-translate on next start." (D-LANG-6, D-LANG-L2.) Hidden when the flag is 0. Never claims a purge happened. |
| Status line | Text, transient | After Apply: "Interface language saved for this account — <native name> (<resolved code>). <grid line>." The grid line is "The grid is told now." with a live session, "The grid is told when you connect." pre-login. (K-LANG-5: the bridge line is the pre-login case only.) |

No other controls. No "Translate incoming chat" row here (U-50,
K-LANG-1); no German row (G-LANG-1); no `.ftl` import button
(G-LANG-4); no per-catalogue download, no "check for updates"
for languages. The Settings window is resizable; the picker row
never clips at narrow widths (the dropdown opens downward and
scrolls). Keyboard-first like every Linux Settings control: Tab
to reach it, arrow keys to move, Enter to commit, Esc to close
without committing.

## 4. The prefs model

- Stored value: the catalogue code (`"default"` / `"en"` /
  `"fr"` / `"ja"`), NEVER the resolved code and NEVER a label.
  `"default"` means the system language; the resolved code
  comes from the ladder at render time (K-LANG-4).
- File: the shell-owned per-account file in the core's
  `# linkpoint-language-preference v1` format verbatim — core
  owns the format, shell owns the path (D-U63-L1):
  `~/.config/linkpoint/<account>/language.conf`, slug = grid
  key + login name folded to `[a-z0-9._-]`.
- Parse: the core's tolerant parse (blank lines / `#` comments /
  unknown keys ignored; unknown language code kept verbatim so
  the resolver fails it to English while preserving the choice;
  unparseable booleans fail safe to defaults). Missing or corrupt
  file → core default (system language, public, no purge pending).
  No file is created by a load.
- The three fields: `language` (code, default `"default"`),
  `languageIsPublic` (default true),
  `purgeCacheOnNextStartup` (default false, EXT-8308).
- The preference is per-account (D-LANG-5). The `.ts` catalogue
  choice is NOT a separate pref — the shell renders from the same
  resolved language the preference names. There is no per-machine
  language override.

## 5. Apply semantics

Order (write-then-update, the voice-processing / recording-
consent precedent):

1. Read the picker row → code; read the checkbox →
   `language_is_public`. Build the preference (the core's
   `LanguagePreference` value, not a JSON blob — the C-ABI
   layer carries it through `lp_language_set_preference`).
2. Persist the per-account file FIRST (the core's v1 format
   verbatim). A failed write surfaces a status line ("Could not
   save the language preference.") and stops — the session
   value is not changed when the file did not persist.
3. Call `lp_language_set_preference`. The core replaces the
   stored preference; when the RESOLVED language changes it
   sets `purgeCacheOnNextStartup` itself and fires the cap POST
   (the flag is set only when the resolved language actually
   changes; picking a different code that resolves to the same
   catalogue, e.g. `fr` while the system is already `fr-FR`,
   sets no flag and fires no POST).
4. Public-only flip (D-U63-C4, K-LANG-9): after any set where
   `language_is_public` changed but the resolved language did
   not, the shell calls `lp_language_update_agent_language` to
   force the re-POST — the core posts only on a resolved-
   language change, so a public-only flip needs the shell push.
   (The bridge does NOT do this — O-U63-C6. The Qt section must
   not reproduce the bridge gap.)
5. Re-render the shell chrome from the `.qm` catalogue in the
   new resolved language (D-LANG-4). The picker row stays on
   the STORED code; the "System default" row's parenthetical
   shows the newly resolved native name.
6. Status line (§3). The purge line (§3) appears while the
   flag is set.

No-session behaviour: steps 1–2 run; step 3 persists the
preference in the shell file and the core's in-memory value;
the POST is deferred to the next login / region change (the
core's `startCaps` call site). The status line says "The grid
is told when you connect." — never "told now" without a
session.

Failure behaviour: a failed POST is silent by core design
(`updateAgentLanguage()` returns false; the grid keeps the
last language). The section does NOT surface a POST failure as
an error — it surfaces only what the shell itself failed to
do (a file write). A missing cap (`LP_NOT_LINKED`) is not an
error state in the UI: the section shows the honest line 2
(the grid keeps your last language).

## 6. The .ts position

- The generated files `i18n/linkpoint_{en,fr,ja}.ts` are the Qt
  shell's catalogue, GENERATED from the core inventory
  (`StringKeys.ALL` for en, the `StringsTable` FR/JA maps for
  fr/ja). **Never hand-edit them** — edit the core inventory
  and regenerate (D-U63-L5).
- 346 keys × 3 catalogues. A missing translation is a HARD
  failure at generation time, not a silent fallback to English
  — a gap must be visible. The generator re-parses the three
  files and verifies every value against the core maps, the key
  sets identical across languages, and each file holding exactly
  `StringKeys.COUNT` entries (the harness models this shape on
  a 5-key sample, T15).
- `{name}` placeholders pass through untouched; the shell
  substitutes at render time (D-LANG-9). A new catalogue
  (German first) joins by adding its file and regenerating —
  no code change in the resolver. The picker gains a row when
  the core's `SUPPORTED` gains a code; the section never offers
  a catalogue the core does not ship.
- Honest limit: these files are UNBUILT-ON-QT — no Qt 6 build
  has consumed them (no Qt 6 on this VM). The check-only shape
  proves the key sets and values equal the core inventory; it
  does not prove the Qt resource loader accepts the files. That
  proof waits on a Qt 6 machine.

## 7. Cross-screen wiring

- Login window: renders in the resolved language for the chosen
  account (D-LANG-5); carries no picker (D-LANG-8). No
  login-window spec edit is needed: the language rule is stated
  here. (G-LANG-L1: the Qt login window has no account picker
  yet, so the re-render on account-picker change of G-LANG-6
  has nothing to render from on Linux — the rule is specified,
  not built.)
- Session window: renders from `.qm` from the start once the
  preference is loaded before connect (the bridge loads it in
  `collectSession` before connect — Main.kt :1716–1731 pattern).
  The core's routed strings (`t()`, 41 calls on 40 call lines,
  33 distinct keys) render in the resolved language: teleport
  status, chat/group invites, gestures, camera presets,
  landmarks, circuit/caps/disconnect errors.
- Chat history (U-54): the stitched transcript keeps the
  language each line arrived in; history lines are resident
  text, never re-translated (scope guard: translate only what
  the viewer writes).
- Settings HEAD line: unchanged by this section — pack/palette
  names are identifiers, not translated strings.
- Diagnostics: the telemetry log keeps English protocol text;
  the shell's own labels render from `.qm`. No new diagnostics
  row. Log lines must never grep for English error text — routed
  notices render in the resolved language (G-U63-L1); match on
  the key or the error code.
- No other screen needs an edit. The 22 screens render from the
  one catalogue; there is no per-screen language pref.

## 8. C-ABI surface (header `include/linkpoint_base.h`, LANGUAGE-SECTION block)

Consumes the U-63 claim's 4 counted names (claim pre-stage §5)
+ the 5 pure helpers — all declared by cycle 24, none
re-declared here. **0 new names from this section** (spec §8).

Section constants (verbatim section copy, the cycle-22
`LP_RECORDING_*` precedent):

| Constant | Value |
|---|---|
| `LP_LANGUAGE_SECTION_PICKER_ROW_COUNT` | 4 |
| `LP_LANGUAGE_SECTION_CAPABILITIES_KEY` | `"language"` |
| `LP_LANGUAGE_SECTION_STATUS_GRID_NOW` | `"The grid is told now."` |
| `LP_LANGUAGE_SECTION_STATUS_GRID_LATER` | `"The grid is told when you connect."` |
| `LP_LANGUAGE_SECTION_PURGE_LINE` | `"Names will re-translate on next start."` |

Claim pre-stage §5 recap (recorded, NOT re-decided — the claim
owns its home/scope; the claim itself is NOT landed):
`lp_language_get_preference` (getter, writes the STORED code),
`lp_language_set_preference` (action; the flag clears through
this setter, no separate clear symbol),
`lp_language_update_agent_language` (action; shell calls it
only to force a re-POST, e.g. after a public-only flip,
D-U63-C4), `lp_language_purge_flag` (getter, read-only) — +
5 pure helpers (`lp_language_normalize`,
`lp_language_map_regional`, `lp_language_resolve`,
`lp_language_grid_code`, `lp_language_string`), carrying NO
freeze count. Freeze arithmetic (standing order): 152 → 156 /
162 → 166 (E-1 +2, LOD +4, B8.12 +4 in the landing order);
160 → 164 if B8.12 takes its 2-action form. (Cycle 24 recorded
the same +4 as 160 → 164 PROPOSED-ONLY under the then-current
freeze 160 — same delta, different base; the claim session pins
the base.) NO `lp_language_capabilities_json` (D-U63-C3). NO
locale-seam symbol (D-U63-C8). NO native-name symbol.

No new event kind. No new session event. The language change
is a shell-side re-render, not an event the base fires; the
core's cap POST is silent by design.

## 9. Key corrections (design vs reality — Linux reading)

- **K-LANG-1 — "Translate incoming chat" is U-50, not U-63.**
  The mockup's `content.js:1935–1938` row (icon `"languages"`,
  "Machine translation of local chat and IMs into your
  language.") is chat translation, NOT the interface-language
  picker. The icon name is a trap. Never share a control, a pref
  key, or a capabilities key between them.
- **K-LANG-2 — The official viewer applies on next run;
  Linkpoint switches live.** (D-LANG-4.) No "restart to apply"
  line is ever shown.
- **K-LANG-3 — Two stale KDocs still say OpenSim does not
  offer the cap.** `ViewerSession.kt:2222–2223` and
  `LanguagePicker.kt`'s `agentLanguagePostBody` KDoc are STALE
  — the U-63 live leg proved OpenSim 0.9.3.0 DOES offer
  `UpdateAgentLanguage` once requested. The fix is the main
  session's (base-seed write, Session 2 flag) — recorded here,
  not fixed here. The Linux spec pins to the tree: the cap IS
  offered.
- **K-LANG-4 — "System default" is not a catalogue.** The
  stored `"default"` resolves via the ladder at render time;
  the section never stores the resolved code. A picker row
  showing "System default (English (en))" stores `"default"`,
  not `"en"`.
- **K-LANG-5 — The bridge status line is the pre-login case
  only.** The WinUI/Linux status line says "The grid is told
  now." in session. Do not copy the bridge line verbatim into
  the in-session case.
- **K-LANG-6 — The scan's U-63 verdict is OVERTURNED.** The
  `u51-u67-cabi-impact-scan.md` §U-63 "0 surface" verdict is
  false: design §14 U-63 is CORE LANDED, the queue entry is
  LANDED (remote `b72d1104`), and the claim pre-stage counts
  4 names + 5 pure helpers. (Windows session 184 updated the
  scan; the Linux header records the same overturn here.)
- **K-LANG-7 — No locale-seam symbol (D-U63-C8).** The shell
  reads the host locale itself and passes the code in.
- **K-LANG-8 — The purge flag has no consumer on any shell
  yet (O-U63-R8).** The section shows the pending state and
  never claims a purge happened.
- **K-LANG-9 — The bridge does NOT re-POST on a public-only
  flip (O-U63-C6).** The Qt section MUST call
  `lp_language_update_agent_language` after a public-only flip
  (D-U63-C4, §5 step 4). The bridge gap is recorded, not
  reproduced.
- **K-LANG-10 — fr/ja are first-pass hand-written (D63.5).**
  The shell consumes them verbatim and never "fixes" them
  (D-LANG-10). Native-speaker review is owed at the core
  before release (O-U63-R4) — a release gate, not a landing
  gate.

## 10. Gaps

Carried from the spec (G-LANG-1..12):

- **G-LANG-1** — German as first community catalogue
  (O-U63-R5). No date, no owner — the core's follow-up.
- **G-LANG-2** — Appearance-parameter names (O-U63-R5).
- **G-LANG-3** — EventQueue error strings (O-U63-R5).
- **G-LANG-4** — User `.ftl` file import (O-U63-R10). The
  tolerant parse keeps unknown codes verbatim (the import
  hook), but no import surface exists.
- **G-LANG-5** — fr/ja native-speaker review owed before
  release (O-U63-R4, D63.5).
- **G-LANG-6** — Login-screen language before any profile
  exists. Decided here (D-LANG-5: system language) — but the
  login window's own re-render on account-picker change is
  specified, not built.
- **G-LANG-7** — Per-region cap absence. A region that does not
  offer the cap keeps the last language silently — the section
  shows honest line 2 and never an error. No region-by-region
  table exists; none is invented here.
- **G-LANG-8** — Purge consumer (inventory-name cache).
  O-U63-R8: the flag has no consumer on any shell yet.
- **G-LANG-9** — Bridge O-U63-C6 follow-up (the bridge's Apply
  handler does not re-POST on a public-only flip — the
  bridge's own session fixes it, not this one).
- **G-LANG-10** — No WORK-QUEUE home for the WinUI wiring
  chunk. (The Linux section has no queue home either — it
  consumes the landed core + the pre-staged claim.)
- **G-LANG-11** — WinUI resource-loader acceptance.
  UNVERIFIED-ON-WINDOWS; the Qt analogue is the `.qm` load
  (§6), unbuilt on this VM.
- **G-LANG-12** — `{name}` substitution edge cases. An unknown
  variable stays literal — pinned here (T16), but no test
  vector exists for a key whose catalogue text contains an
  unknown `{name}`; the claim session owns that vector.

### Linux gaps (this chunk)

- **G-LANG-L1** — The Qt login window has no account picker
  yet, so the D-LANG-5 re-render on account-picker change has
  nothing to render from on Linux (see §7). Specified, not
  built.
- **G-LANG-L2** — The Qt-layer placeholder-parity check is owed
  (G-U63-L2, carried): `lrelease` does not check placeholders,
  so the `.ts` generator must.
- **G-LANG-L3** — The `.qm` fallback (missing file → English)
  is specified, not probed — no Qt 6 on this VM (G-U63-L3).
- **G-LANG-L4** — `QLocale::system().bcp47Name()` on the Linux
  host is assumed to answer a BCP 47 tag — unverified on this
  VM (G-U63-L4, carried).

## 11. Test vectors (harness `tools/language_section_harness.cpp`)

T1–T20 from spec §11, adapted to the C contract + harness-local
reference models (the section adds 0 names, so the picker /
Apply / status-line behaviour is modelled, not declared). 87
stub checks, all passing (see `docs/VERIFICATION.md` cycle-27
record): constants 6; T1–T3 6 (stub pure functions);
T4 picker index 7 (model); T5 stored-vs-resolved 3; T6 purge
condition 5 (model over stub resolve); T7 POST body 3 (model
over stub grid_code); T8 file round-trip 4 (model); T9 corrupt
fail-safe 5 (model + stub resolve); T10 public-only flip
re-POST 4 (model + stub rc); T11 Apply pre-login 5 (model);
T12 Apply in-session 4 (model); T13 cap absent 3 (model); T14
live-switch render 3 (model); T15 .ts check-only shape 4
(model on a 5-key sample); T16 `{name}` intact 4 (stub rc 1 +
model substitution); T17 two accounts 3; T18 fresh account 4;
T19 capabilities map 2 (model); T20 no re-translation 4
(verbatim fr/ja pairs); session-call honesty 8 (getter echo,
setter validation, purge-flag echo — all LP_NOT_LINKED vs the
stub).

## 12. Live legs (follow-up, not this cycle)

- **L1** — Apply pre-login vs the local OpenSim: file written,
  no POST attempted, status line "told when you connect"
  (T11 live).
- **L2** — Apply in-session vs the local OpenSim: resolved
  change fires the POST, public-only flip re-POSTs, purge line
  appears (T10/T12 live).
- **L3** — Qt 6 build: Settings LANGUAGE section renders, `.ts`
  → `.qm` loads, live re-render on change, picker stays on the
  stored code (T14 live).
- **L4** — Agni leg (real Second Life grid) — Joe-gated, unrun.
- **L5** — Native-speaker review of fr/ja before release
  (G-LANG-5).

## 13. Deliberately not declared

No new C-ABI name of any kind (spec §8: 0 new names); no
picker-index symbol (Qt-side data — harness model, D-LANG-L3);
no purge-condition symbol (harness-local model over
`lp_language_resolve` — the claim pre-stage counts exactly
4 + 5); no `lp_language_capabilities_json` getter (D-U63-C3);
no locale-seam symbol (D-U63-C8); no native-name symbol; no
"Translate incoming chat" row (U-50, K-LANG-1); no German row
(G-LANG-1); no `.ftl` import button (G-LANG-4); no new event
kind, no new session event; no re-translation symbol (D-LANG-10);
no appearance-parameter-name / EventQueue-error-string symbol
(follow-ups); no per-shell catalogue symbol (the Qt `.ts` file
is a shell asset, not a core call); no separate purge-clear
symbol (the flag clears through `lp_language_set_preference`).
