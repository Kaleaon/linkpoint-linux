# U-63 i18n — English / French / Japanese UI — Linux parameters

Mirror cycle 24, 2026-12-01 ~04:25 CST. Target: U-63 i18n
(English / French / Japanese UI, design §14). No Windows
shell spec exists for U-63 to mirror — the source is the
core landing itself: `core/i18n/StringsTable.kt`,
`StringKeys.kt`, `LanguagePreference.kt`,
`LanguageResolver.kt`, `ViewerSession.t()` /
`updateLanguagePreference()` / `updateAgentLanguage()` /
`markLanguageCachePurged()`, `Caps.kt` WANTED, and the
landing record (WORK-QUEUE.md ~:2247), all re-read this
cycle.

Shared core: LANDED in linkpoint-base remote main
`b72d1104` (record `765ee1ff`, local base-seed `821856c`,
tree `e2d3b62e`, claim `f16bce33`). Base-seed is
read-only reference only — do NOT touch it (U-64 in
flight there, tree dirty; Session 2 flag blocks
base-seed ops). No WORK-QUEUE claim — U-63 core already
landed; this cycle is the Linux shell-side contract
only.

Standing: TARGET CONTRACT. The base exports no C ABI yet
(no @CName exports, no `.so`), so
`include/linkpoint_base.h`'s U-63 section is a
documented target contract the base-side export must
satisfy; it is NOT a live link. The harness proves only
the pure-function goldens + the session-call shapes vs
the stub, never a live leg.

## 1. What U-63 is (and is not)

The core owns a hand-rolled strings table (D63.1 — zero
new dependency: Lyricist would pull KSP and is
Compose-first, moko-resources 0.27.1 would add a
third-party dependency for what a small table does):
`core/i18n/StringsTable.kt`, 346 keys over the 22
mockup screens (145 screen candidates + 268 shared,
hand-curated), en/fr/ja complete with variable parity
asserted by the generator. Lookup falls back request
-> English -> the key itself (Aurora's rule: a missing
message falls back to English, never blank). Variables
are `{name}` placeholders, substituted from the
caller's map; a message whose variables differ between
languages fails the core's StringsTableTest parity
check. 40 emission sites are routed through
`ViewerSession.t()` (all 27 inventoried core-owned
messages + teleport status texts + the force-closed
chat system message); en text is word-for-word the old
literals.

What U-63 is NOT:

- Not a re-translation. fr/ja are hand-written
  first-pass (D63.5 — NOT machine output); shells
  consume them as shipped, never re-translate or
  "fix" them here. Native-speaker review is owed
  before release (core landing, honest limits).
- Not a per-shell table in the core. Each shell ALSO
  keeps its own platform file (xcstrings /
  values-xx / .resw / .ts) for the strings IT renders;
  the core table covers core-owned text and the
  canonical inventory the shells generate from. The
  Qt .ts file is the Linux half of that follow-up —
  specified in §7, not built here.
- Not German, not appearance-parameter names, not
  EventQueue error strings — all three are follow-ups
  (core landing, honest limits). No symbol for any of
  them is declared here.
- Not a locale seam in the shell. The core owns the
  seam (`base/Locale.kt` expect + JVM/Android/native/
  Apple actuals; Apple UNVERIFIED-ON-APPLE). On Linux
  the shell reads the host locale itself and passes
  the BCP 47 code in (see §7.4).

## 2. The 346-key inventory (core table, by prefix)

Counted from `StringKeys.kt` this cycle (StringKeys.COUNT
= 346; the generator asserts en/fr/ja complete and
variable parity). The `.ts` catalogue (§7.1) is keyed
off exactly this inventory — same keys, same
`{name}` placeholders, no key added, none dropped.

| Prefix | Keys | What lives there |
|---|---|---|
| `settings.` | 75 | Settings labels, incl. `settings.system_match` ("System Match") |
| `chrome.` | 34 | Window chrome / navigation / dock |
| `world.` | 28 | In-world actions and toggles |
| `screen.` | 22 | Screen / view labels |
| `session.` | 17 | Session and connection states |
| `offlinegrid.` | 17 | Offline-grid / grid-console strings |
| `common.` | 17 | Shared buttons and verbs |
| `login.` | 16 | Login screen |
| `teleport.` | 11 | Teleport status texts (routed through `t()`) |
| `parcel.` | 10 | Parcel labels |
| `chat.` | 10 | Chat UI, incl. `chat.send_message` |
| `notices.` | 9 | Notice / toast texts |
| `friends.` | 9 | Friends list |
| `map.` | 8 | Map labels |
| `inventory.` | 8 | Inventory labels |
| `transactions.` | 7 | Transaction history |
| `outfits.` | 7 | Outfit labels |
| `groups.` | 7 | Group labels |
| `objects.` | 6 | Object labels |
| `diagnostics.` | 6 | Diagnostics labels |
| `gridconsole.` | 5 | Grid console |
| `mutelist.` | 4 | Mute list |
| `gesture.` | 4 | Gesture labels |
| `group.` | 3 | Single-group labels |
| `camera.` | 3 | Camera presets |
| `profile.` | 2 | Profile labels |
| `search.` | 1 | Search label |

Two keys the harness quotes verbatim (never paraphrased):

- `chat.send_message` — en "Send message", fr "Envoyer
  le message", ja "メッセージを送信".
- `camera.preset.not_found` — en `No camera preset named
  "{name}"`, fr `Aucun préréglage de caméra nommé
  « {name} »`, ja `「{name}」というカメラプリセットはあ
  りません。` — the `{name}` placeholder survives in all
  three, which is what the core's parity assertion
  guarantees.

## 3. The preference (per-account, shell-owned file)

`LanguagePreference` (`# linkpoint-language-preference
v1`, ViewerMode precedent D56.5 — the shell owns the
per-account file, core owns the format):

```
# linkpoint-language-preference v1
language=fr
language_is_public=true
purge_cache_on_next_startup=false
```

Rules (LanguagePreference.parse, modelled in the
harness):

- The stored value is the catalogue code, `"default"`
  means the system language (Aurora's convention) —
  never a display name. The picker shows native names
  ("English (US)", "Français", "日本語" — §7.2) but
  stores the code.
- The preference survives disconnect/relog — it is a
  per-account preference, not per-login state.
- `language_is_public` is what scripts read via
  `llGetAgentLanguage` — a privacy-visible choice, not
  just a UI one (F335.3). Default true.
- Parsing is tolerant by design: blank lines, `#`
  comments and unknown keys are ignored. An unknown
  `language` code is kept verbatim — the resolver fails
  it to English, and keeping it preserves the choice
  for when a catalogue for it arrives (Aurora: adding
  a file adds the language). An unparseable
  `language_is_public` / purge value fails safe to the
  default (public / no purge).
- D-U63-L1 (this chunk decides): on Linux the file
  lives under the XDG config home, per account —
  `~/.config/linkpoint/<account>/language.conf`
  (the same per-account directory shape the other
  per-account settings use). The shell writes it on
  every preference change; the core never touches the
  filesystem.

## 4. The resolve ladder + grid code

LanguageResolver (Aurora's selection model, session
335 survey F335.1, pinned from Aurora's own
`aurora-i18n-lib.rs` resolve_language/select and the
official viewer's tier-one set). Ladder, for a wanted
code (the saved preference, or the system language
when the preference is `"default"`):

1. the regional mapping below (scripts are never
   swapped);
2. the exact catalogue;
3. the parent (strip subtags one at a time:
   `zh-Hant-TW` -> `zh-Hant` -> `zh`);
4. another region of the same language (`pt-PT` reads
   `pt-BR` when its own catalogue is missing);
5. English.

Regional mapping (F335.1): `zh-CN`/`zh-SG` ->
`zh-Hans`, `zh-TW`/`zh-HK`/`zh-MO` -> `zh-Hant`
(scripts never swapped); `pt-AO`/`pt-MZ` -> `pt-PT`;
`no`/`nn` -> `nb` (Bokmål); `en-AU` -> `en-GB`;
`en-NZ`/`en-IE`/`en-ZA`/`en-IN`/`en-SG`/`en-HK`/
`en-MY`/`en-MT` -> `en-GB`; `en-CA` -> `en`.

The ladder takes the available set as a parameter and
never hardcodes three languages: a community catalogue
(German first — tier-one in the official viewer, next
in Aurora's queue) joins by being added to the
available set, with no code change in the core. The
shipped catalogues in this chunk are en/fr/ja.

D-U63-L2 (this chunk decides): the C ABI resolves
against the SHIPPED set {en, fr, ja} only — the C
function takes no available-set argument. Consequence,
pinned by the harness: with the shipped set, `pt-PT`
resolves to `en` (no pt-BR catalogue) and `en-AU` to
`en` (no en-GB catalogue; the parent step). The
wider-set steps (pt-PT -> pt-BR, en-AU -> en-GB) are
proven by the harness's wider-set model with the core
test's available sets, not by the C function — the
stub implements the step verbatim, and the step fires
the moment a community catalogue joins the set.

Grid code (F335.3): the first subtag of the resolved
language (`zh-Hans`/`zh-Hant` -> `zh`, `pt-BR` ->
`pt`, `en-GB` -> `en`) — the grid gets the Legacy
Viewer code, which scripts compare with
`llGetAgentLanguage`. The cap POST carries the grid
code, never the resolved catalogue code.

## 5. The cap POST (UpdateAgentLanguage)

`UpdateAgentLanguage` is in Caps WANTED (28 -> 29).
`ViewerSession.updateAgentLanguage()` POSTs
`{language, language_is_public}` where `language` is
the grid code of the resolved language — after login /
region change (from startCaps) and on preference
change. The POST body is LLSD XML, `Content-Type:
application/llsd+xml`, 30 s timeout; it returns false
when the region does not offer the cap or the POST
fails, and a failed POST is silent by design — the
grid keeps the last language either way.

Live-leg proof (core landing, not this cycle):
OpenSim 0.9.3.0 DOES offer UpdateAgentLanguage once
requested (14 caps; the old "13 caps, no language
cap" baseline was a request gap, not a grid gap), and
the cap POST to the real cap URL answers true (2xx).

D-U63-L3 (this chunk decides): the Linux shell calls
`lp_language_update_agent_language()` only to force a
re-POST (e.g. after a failed first attempt). The core
calls it itself on a resolved-language change — the
shell never drives the POST on a timer and never
re-POSTs on every region heartbeat.

## 6. The purge flag (EXT-8308)

A change in the RESOLVED language sets
`purge_cache_on_next_startup`; the shell purges the
inventory-name cache on the next startup so default
item names retranslate, then clears the flag. The
flag is set by a resolved-language change, not by any
preference write: writing the same resolved language
again sets nothing (modelled in the harness).

D-U63-L4 (this chunk decides): clearing is via
`lp_language_set_preference` with the flag cleared —
there is NO separate clear symbol. The shell purges
BEFORE the first inventory-name render of the session
and writes the cleared preference before login
completes, so a crash mid-purge re-purges next start
rather than silently skipping it.

## 7. Routed notices follow the resolved language

Side finding of the core live leg (record 765ee1ff):
a routed notice follows the resolved language — with
the preference on ja the preset error renders in
Japanese. That is the live switch working as
designed, not a bug: any core-owned message routed
through `t()` renders in the resolved language,
including error notices. The shell must never
re-translate a routed notice itself, and must never
assume an error notice is English (G-U63-L1: log
lines that grep for English error text will miss
routed notices in fr/ja — match on the key or the
error code, never on the rendered text).

## 8. Qt 6 consumption (Linux parameters)

Specified, not built — no Qt 6 on this VM.

### 8.1 The .ts catalogue (Linux half of the per-shell follow-up)

- One Qt translation file per shipped catalogue,
  generated from the core 346-key inventory:
  `i18n/linkpoint_en.ts` (source, English — the
  fallback), `i18n/linkpoint_fr.ts`,
  `i18n/linkpoint_ja.ts`. Context per prefix
  (`settings`, `chat`, `login`, … — §2), source text
  the English literal, translation the fr/ja literal
  copied from the core table — never re-translated,
  never hand-edited (D-U63-L5: the .ts files are
  GENERATED from the core inventory by the same
  generator shape as `generate_strings.py`; a
  hand-edit to a .ts file is a drift bug, fixed by
  regenerating).
- Variable placeholders in .ts are `{name}` in the
  source text, exactly as in the core table — Qt's
  `QString::arg()` substitution happens at the call
  site (§8.3), never by rewriting the .ts source.
  The core's variable-parity assertion is what keeps
  the placeholder sets identical across en/fr/ja; the
  Qt build fails the `lrelease` step if a translation
  drops a placeholder (G-U63-L2: the parity check at
  the Qt layer is owed — `lrelease` does not check
  placeholders, so the generator must).
- D-U63-L6 (this chunk decides): the .ts files ship
  as compiled `.qm` beside the binary and load at
  startup from the resolved language; a missing `.qm`
  falls back to English at the Qt layer, mirroring
  the core's request -> English -> key rule — never
  blank, never a startup failure.

### 8.2 Settings — language picker (Linux parameters)

- Location: Settings, GENERAL section, first row —
  "Language" with a native-name dropdown:
  "System Match" (`settings.system_match`, the
  `"default"` entry, listed first), then
  "English (US)", "Français", "日本語" in that order
  (Aurora's convention — native name + code, D-U63-L7:
  the picker shows the native name first and the code
  in parentheses only where the native name alone
  would be ambiguous; the shipped trio needs none).
- The picker stores the catalogue code (`default` /
  `en` / `fr` / `ja`), never the display name.
- Behaviour on change (the preference-change path):
  1. the shell calls `lp_language_set_preference`
     with the new code (the core sets the purge flag
     itself when the resolved language changes, and
     fires the cap POST);
  2. the shell writes the per-account file (§3);
  3. the shell reloads the `.qm` and re-renders every
     visible string in place — no restart required
     (D-U63-L8: a language change applies live; a
     restart prompt is a failure of the re-render, not
     an acceptable flow);
  4. the inventory-name cache purge happens on the
     NEXT startup (EXT-8308, §6) — the current
     session keeps the old item names until relog,
     and the UI says so in one line next to the
     picker ("Item names update after restart" —
     wording pinned here, not a core string).
- The picker is keyboard-first like every Linux
  Settings control: Tab to reach it, arrow keys to
  move, Enter to commit, Esc to close without
  committing. The Settings window is resizable; the
  picker row never clips at narrow widths (the
  dropdown opens downward and scrolls).
- `language_is_public` rides beside the picker as a
  checkbox, "Let scripts see my language
  (llGetAgentLanguage)" — default checked, labelled
  as a privacy choice, not a UI one (F335.3). It is
  part of the same preference write, not a separate
  setting.

### 8.3 Call-site substitution (Qt side)

- A key whose text carries variables is rendered by
  `lp_language_string` with the placeholders INTACT;
  the shell substitutes them with `QString::arg()` /
  chained `.arg()` calls at the call site. The shell
  never formats a translated string with positional
  reordering of its own — the placeholder NAME is the
  contract, and the core's parity assertion keeps it
  identical across en/fr/ja.
- D-U63-L9 (this chunk decides): no `tr()` call in
  the Linux shell ever takes a raw English literal —
  every user-visible string goes through
  `lp_language_string` by key. A literal in a `tr()`
  is a bug, caught by the same grep that guards the
  login screen's literals.

### 8.4 Host locale (system language source)

- D-U63-L10 (this chunk decides): on Linux the
  system language is `QLocale::system().bcp47Name()`,
  falling back to `LANG` / `LC_MESSAGES` parsed the
  same way `lp_language_normalize` parses them
  (`en_US.UTF-8` -> `en-US`). The shell passes the
  code to `lp_language_resolve` as the system
  language; it never passes a display name or a
  bare locale name. `C` / `POSIX` / empty resolve to
  `en` (the normalizer's junk rule, harness-pinned).

### 8.5 Control map

| Control | Keys / action | Result |
|---|---|---|
| Language dropdown | Arrow keys, Enter | Commits the code, live re-render (§8.2) |
| `language_is_public` checkbox | Space / click | Privacy flag in the same preference write |
| Esc | Anywhere in Settings | Closes without committing an open dropdown |
| Tab / Shift+Tab | Settings | Moves between controls, never traps |

## 9. C-ABI surface (header `include/linkpoint_base.h`, U-63 section)

Pure functions — computed by the stub for real, no
session, no freeze count (LOD-resolver standing):

| Symbol | Behaviour |
|---|---|
| `lp_language_normalize(code, out, len)` | BCP 47 normalizer; junk -> `"en"`; 0 ok / non-zero on NULL / empty out / overflow, writes nothing |
| `lp_language_map_regional(code, out, len)` | Pinned regional mapping (F335.1); scripts never swapped |
| `lp_language_resolve(pref, sys, out, len)` | Resolve ladder vs shipped set {en, fr, ja}; `"default"` follows the system language |
| `lp_language_grid_code(resolved, out, len)` | First subtag, lowercased (F335.3) |
| `lp_language_string(key, lang, out, len)` | Core-table lookup, request -> en -> key; stub rc 1 (no table linked), writes nothing |

Session verbs — LP_NOT_LINKED until the export lands:

| Symbol | Behaviour |
|---|---|
| `lp_language_get_preference(out)` | Current per-account preference; stub echoes defaults (`"default"` / public 1 / purge 0) |
| `lp_language_set_preference(pref)` | Replaces the preference; core sets the purge flag on a resolved change; unknown code kept verbatim; NULL / empty language / bool outside 0/1 -> LP_INVALID_ARGUMENT |
| `lp_language_update_agent_language()` | POSTs `{language, language_is_public}` to the UpdateAgentLanguage cap; LP_OK on 2xx, LP_NOT_LINKED with no session or no cap |
| `lp_language_purge_flag(out)` | 1 when a purge is pending, else 0; cleared via set_preference, never a separate symbol |

Constants: `LP_LANGUAGE_DEFAULT_CODE` `"default"`,
`LP_LANGUAGE_KEY_COUNT` 346,
`LP_LANGUAGE_CODE_MAX` 32,
`LP_LANGUAGE_SUPPORTED_COUNT` 3,
`LP_LANGUAGE_PREFERENCE_FORMAT`
`"# linkpoint-language-preference v1"`.

Freeze delta (recorded, NOT decided — the freeze is
the C-ABI claim's job): +2 preference verbs +1 cap
action +1 flag getter = +4 names -> freeze 160 ->
164 (PROPOSED-ONLY). The five pure functions carry no
freeze count, per this header's convention.

## 10. Test vectors (harness `tools/i18n_harness.cpp`)

99 stub checks, all passing (see `docs/VERIFICATION.md`
cycle-24 record): constants 5; normalize 12 (incl.
`en_US.UTF-8` -> `en-US`, `zh_hans` -> `zh-Hans`,
`C`/`POSIX`/empty -> `en`, NULL + tiny-buffer
failures); regional mapping 14 (all F335.1 rows +
passthrough + NULL); resolve 23 (core-test goldens
against the shipped set + the wider-set model for
pt-PT -> pt-BR, pt-BR-x -> pt-BR, en-AU/en-NZ ->
en-GB, en-CA -> en); grid code 7; string-vs-stub 5
(rc 1, sentinel intact, NULLs); fallback model 9
(verbatim fr/ja, de -> en, unknown key -> key,
`{name}` substitution en/fr/ja); preference-format
model 10 (NULL/blank -> defaults, round-trip,
comments + unknown keys ignored, bad bools fail
safe, unknown code kept verbatim + resolves to en,
purge set on resolved change / not on same /
cleared); session calls 11 (getter echo, setter
validation incl. `de` accepted, cap POST, purge
echo); POST-body model 3 (ja/fr bodies + three
trigger points).

One in-cycle correction, kept on record: the first
harness ported three core-test vectors (pt-PT ->
pt-BR, pt-BR-x -> pt-BR) against the C function
directly, but the C contract resolves against the
shipped set {en, fr, ja} — pt-BR is not in it, so
the correct C result is `en`. The expectations were
fixed to `en` and the wider-set steps moved into
the harness model with the core test's available
sets (D-U63-L2). The stub was right; the harness
was wrong.

## 11. Gaps (carried from the core landing)

- **G-U63-1** (core): fr/ja are first-pass, pending
  native-speaker review before release.
- **G-U63-2** (core): Apple locale actual
  UNVERIFIED-ON-APPLE.
- **G-U63-3** (core): per-shell catalogues are the
  follow-up (Apple xcstrings, Android values-fr/
  values-ja, WinUI .resw, Qt .ts — this doc §7.1
  is the Linux half, specified not built).
- **G-U63-4** (core): appearance-parameter names,
  EventQueue error strings, German (first community
  catalogue) are follow-ups.
- **G-U63-5** (core): the live leg proved the POST
  against OpenSim; the Agni leg (real Second Life
  grid) is Joe-gated and unrun.

### Linux gaps (this chunk)

- **G-U63-L1**: log lines must never grep for
  English error text — routed notices render in
  the resolved language (§7). Match on the key or
  the error code.
- **G-U63-L2**: the Qt-layer placeholder-parity
  check is owed — `lrelease` does not check
  placeholders, so the .ts generator must (§7.1).
- **G-U63-L3**: the `.qm` fallback (missing file ->
  English) is specified, not probed — no Qt 6 on
  this VM.
- **G-U63-L4**: `QLocale::system().bcp47Name()` on
  the Linux host is assumed to answer a BCP 47 tag
  — unverified on this VM (no Qt 6, no locale probe
  run here).

## 12. Open items (carried, not decided here)

- **O-U63-1** (core): German as first community
  catalogue — the resolver takes it with no code
  change; the catalogue itself is unmade.
- **O-U63-2** (core): per-shell catalogue generation
  (the generator shape) is a follow-up chunk.
- **O-U63-3** (core): appearance-parameter names
  and EventQueue error strings have no i18n home
  yet.
- **O-U63-4** (this chunk): whether the Settings
  picker also offers the community codes the
  resolver knows (de, es, it, nb, pl, pt-BR,
  pt-PT, ru, tr, uk, zh-Hans, zh-Hant) as
  disabled-but-visible entries before their
  catalogues ship — Joe's call, not this cycle's.
  Until he calls it, the picker lists the shipped
  trio only.

## 13. Decisions (this chunk)

- **D-U63-L1**: per-account file at
  `~/.config/linkpoint/<account>/language.conf`.
- **D-U63-L2**: the C ABI resolves against the
  shipped set {en, fr, ja} only; wider-set steps
  are proven by the harness model, not the C
  function.
- **D-U63-L3**: the shell calls the cap POST only
  to force a re-POST; the core drives it on change.
- **D-U63-L4**: the purge flag clears via
  set_preference after the purge, before login
  completes — no separate clear symbol.
- **D-U63-L5**: the .ts files are GENERATED from
  the core inventory; a hand-edit is a drift bug.
- **D-U63-L6**: missing `.qm` falls back to English
  at the Qt layer, never a startup failure.
- **D-U63-L7**: the picker shows native names
  ("English (US)", "Français", "日本語"), stores
  codes; "System Match" first.
- **D-U63-L8**: a language change applies live, no
  restart required (item names excepted, §8.2).
- **D-U63-L9**: no `tr()` call in the Linux shell
  ever takes a raw English literal — every
  user-visible string goes through
  `lp_language_string` by key.
- **D-U63-L10**: the system language is
  `QLocale::system().bcp47Name()`, falling back to
  `LANG` / `LC_MESSAGES`; `C` / `POSIX` / empty
  resolve to `en`.

## 14. Live legs (follow-up, not this cycle)

- **L1**: preference round-trip + cap POST vs the
  local OpenSim (the core proved the POST live;
  the Linux leg re-proves it through the C ABI
  once the `.so` links).
- **L2**: Qt 6 build — Settings picker renders,
  `.ts` -> `.qm` loads, live re-render on change.
- **L3**: Agni leg (real Second Life grid) —
  Joe-gated, unrun.
- **L4**: native-speaker review of fr/ja before
  release (G-U63-1).

## 15. Deliberately not declared

No re-translation symbol; no appearance-parameter-
name symbol; no EventQueue error-string symbol; no
German catalogue symbol; no native-name symbol (the
picker's labels are Qt-side data, pinned in §8.2);
no per-shell catalogue symbol (the Qt .ts file is a
shell asset, not a core call); no locale-seam symbol
(the shell reads the host locale itself); no
separate purge-clear symbol (the flag clears through
set_preference); no `lp_language_available` getter
(the available set is the shipped trio, pinned by
`LP_LANGUAGE_SUPPORTED_COUNT` — a community catalogue
joining is a core change, not a runtime query).
