# U-64 — In-viewer account creation: Linux parameters

**Mirror cycle 20, 2026-12-01 ~02:30 CST.** Land code: the U-64 C ABI
contract + parameters + harness in linkpoint-linux only. The target is
design §14 U-64, mirroring Windows loop session 175's WinUI 3 shell
spec (`~/workspace/goals/linkpoint-viewer-for-windows-continual-
development/hidden_files/u64-account-creation-spec.md`, 675 lines,
§§0–14 — read in full this cycle) translated to Linux parameters.
Design §14 U-64 (`NEW-VERSION-DESIGN.md:3555–3623`) re-read this
cycle; every pin below traces to one of those two sources.

## 0. What U-64 is (do not re-decide it)

The official viewer's mechanism, pinned from its own source (main
branch): `LLPanelLogin::onClickSignUp` opens `LLFloaterJoin`, a modal
floater (1024×768, single instance, no title/close/minimize/resize,
centred, scroll-wrapped, `trusted_content` off, screen darkened 0.8)
whose `LLMediaCtrl` loads the `JoinURL`
(`https://join.secondlife.com/`). The join page talks back through a
`secondlife:///app/floaterjoin/{ACTION}` SLapp bridge (handler
marked sensitive — the join password must never reach the log):
`close` hides the floater; `tos` / `tc` / `privacy` open separate
`web_modal` floaters with the ToS / Terms-and-Conditions / Privacy
URLs; `join/<username>/<password>` fills the login panel's username
+ password fields, sets remember-name + remember-password, and
enables login — the user then logs in normally (normal login
hashing; the viewer never stores the handoff password beyond the
form field). There is ONE endpoint, the JoinURL web page — no signup
API client exists; the legacy Registration API (`check_name` /
`create_user` / `get_last_names`, SL wiki ~2008) is NOT the viewer
path and must not be built against. The join page owns its step
order (starter avatar, username, email, DOB, password, security
question, ToS checkbox, "Create my account", email verification —
order varies by browser); the shell must not assume an order.
Landing order: (1) Create-account entry on the login screen, gated
to system grids; (2) modal web sheet + scheme interceptor (5
actions, no-log); (3) ToS/Privacy sheets; (4) credential prefill;
then normal login → U-56 onboarding (`LoginResult.firstLogin` is
the grid's first-login-ever flag, NOT the install first-run flag).

## 1. The Linux contract (what landed this cycle)

In `include/linkpoint_base.h` (U-64 section), `tools/
account_creation_harness.cpp` + stub extension, this doc, and a
`docs/VERIFICATION.md` cycle-20 record:

- **URL constants** — `LP_JOIN_URL`
  `https://join.secondlife.com/`, `LP_JOIN_TOS_URL`
  `https://lindenlab.com/tos`, `LP_JOIN_TC_URL`
  `https://lindenlab.com/legal/second-life-terms-and-conditions`,
  `LP_JOIN_PRIVACY_URL` `https://lindenlab.com/privacy` (all pinned
  from the official viewer's `settings.xml` via the survey).
- **Bridge prefix** — `LP_JOIN_BRIDGE_PREFIX`
  `secondlife:///app/floaterjoin/` (three slashes, lowercase).
- **Modal constants** — `LP_JOIN_MODAL_WIDTH` 1024,
  `LP_JOIN_MODAL_HEIGHT` 768, `LP_JOIN_MODAL_DIM_OPACITY` 0.8f.
- **`LpJoinAction`** — NONE / CLOSE / TOS / TC / PRIVACY / JOIN /
  IGNORED / REJECTED.
- **`LpJoinPrefill`** — `{ char username[256]; char password[256]; }`,
  form fields ONLY. No storage symbol, no log symbol, anywhere.
- **`lp_is_second_life_login_server(login_url)`** — the system-grid
  gate: host-or-subdomain of `lindenlab.com` / `secondlife.com`,
  case-insensitive host, port stripped, scheme-less tolerated;
  oracle base `Login.kt:139–143`, evil-host vectors
  `LoginTest.kt:52–53`.
- **`lp_join_action_parse(url, prefill)`** — the SLapp bridge
  interceptor: split-then-decode parse rules, `join` requires
  exactly two segments, unknown actions ignored, case-sensitive
  match, verbatim username, no-log.

**Deliberately NOT declared** (header § "DELIBERATELY NOT DECLARED",
spec §§1/8/9 — do not add them without the chunk that owns them):
no `lp_grid_create_account` reuse (K-U64-2); no Registration API
symbols; no forgot-password URL symbol (G-U64-1, unpinned); no
web-view / renderer symbols; no stored-password symbols (K-U64-4);
no login-call symbol (the existing `lp_login` path is used
unchanged); no onboarding symbol (U-56 handoff via `firstLogin`,
G-U64-10).

## 2. Qt 6 consumption

### 2.1 LINKS row (login screen)

| Official element | Qt 6 control | Notes |
|---|---|---|
| CREATE ACCOUNT (links panel) | `QPushButton`, text `CREATE ACCOUNT` | Visible ONLY when §2.5's gate passes for the selected grid. Below PASSWORD, above CONNECT TO GRID (same position as the official `links` panel). Disabled while busy (login in flight); hidden, never greyed, when the gate fails — a greyed create-account button on an OpenSim grid would imply the viewer could create the account and refuses to. |
| FORGOT PASSWORD? (links panel) | `QPushButton`, text `FORGOT PASSWORD?` | Same visibility rule. Opens the external browser (§2.4), never the modal. Disabled while busy. **Spec-only until G-U64-1 is pinned: if the URL is still unpinned at build time, the button is NOT built** — a button with a guessed URL is worse than a missing button. |
| (grid switch) | — | Changing the selected grid recomputes the gate immediately; the row appears/disappears with no animation and no toast. The selected grid is the only input to the gate — the row never depends on network state. |

Tab order: AVATAR NAME → PASSWORD → CREATE ACCOUNT → FORGOT
PASSWORD? → START LOCATION → SAVE PROFILE → CONNECT TO GRID.
The row is not a numbered LCARS screen (K-U64-5): no JOIN code
exists in the canonical table and none is invented. The login
screen keeps its `LOGIN · 4010` title; the links row carries no
panel title of its own.

### 2.2 JOIN modal

- A modal `QDialog` over the login window, reference size 1024×768
  (the official `floater_join.xml` size), centred, single instance
  (a second CREATE ACCOUNT tap while the modal is open brings the
  existing modal to front — it never opens a second one).
- **Window flags:** `Qt::CustomizeWindowHint | Qt::WindowTitleHint`
  (no `Qt::WindowCloseButtonHint`, no minimise/maximise) — the
  official floater has no close control (K-U64-3); Linux keeps **Esc
  + a labelled CLOSE button** in the modal footer, because a web page
  that never fires `close` must not trap the user. Title:
  `CREATE ACCOUNT` (the real action name, Joe's labelling rule).
- **Dimming:** a plain `QWidget` overlay over the login window,
  solid black at 0.8 opacity, behind the modal (the official 0.8,
  pinned from the settings reference, not a Linkpoint choice).
- **Size cap (D-U64-8, translated):** on a login window smaller than
  1024×768 the modal caps at the login window's client size minus a
  32 px margin on each side, keeping the aspect ratio; it never
  extends past the login window. The page owns its own scrolling
  inside the frame; the shell never re-lays-out the page.
- **States:** `Closed` → `Loading` (JoinURL fetch; spinner +
  `CREATE ACCOUNT` title, no page content yet) → `Open` (page live;
  the five SLapp actions active) → (`TosSheet` / `TcSheet` /
  `PrivacySheet` — §2.3, each a modal over the modal, same shape)
  → `Closed` (by `close`, Esc, CLOSE, or a successful `join`
  prefill) | `Failed` (load error or web-engine missing — §2.2
  honest lines, never a blank frame). A load failure shows RETRY +
  CLOSE in the modal — never a blank white frame, never a silent
  close. RETRY reloads the JoinURL only. Closing the modal abandons
  the flow and persists NOTHING: no username, no password, no
  partial form state is kept anywhere (the page's own cookies /
  storage are the page's business; the shell keeps no copy).
- **Keyboard-first:** Tab/Enter/Esc throughout; Esc closes the
  modal (same as the `close` action); focus lands on CONNECT TO
  GRID after a successful prefill. The main window is resizable;
  the modal follows the §2.2 cap rule.

### 2.3 Web frame — Qt WebEngine where available, else system browser

**Decision D-U64-L2 (this chunk):** the Linux web frame is
`QWebEngineView` where the build has Qt WebEngine; where it does
not, the shell falls back to opening the JoinURL in the **system
browser** (`QDesktopServices::openUrl`) and shows the honest line
in the modal's place. The build records WHICH path it took — never
fake one. The fallback CANNOT intercept the SLapp bridge (there is
no in-process frame to intercept in), so the `join` handoff cannot
prefill: the user creates the account in the browser and then logs
in manually with the credentials they chose. The fallback is honest
about that limitation in its own text; it never claims a prefill
happened. (On this VM there is no Qt 6 at all, so neither path is
proven here — the Qt 6 build is pending proof on a machine with Qt,
as for every cycle.)

- The frame loads exactly one URL: the JoinURL
  `https://join.secondlife.com/`. The frame navigates ONLY within
  the join flow: any navigation away from `*.secondlife.com` /
  `*.lindenlab.com` that is not a SLapp bridge URL is blocked and
  shown as a local error line in the modal ("This page tried to
  leave the account-creation flow.") — the join page must never
  become a general browser. The four §1 URLs all pass this rule.
- **No page content is ever logged.** No URL (including any query
  string the page carries), no page title, no console message, no
  navigation event reaches the log or any telemetry. The
  `trusted_content` off posture from the official floater is carried
  over: no script injection from the shell, no cookie or storage
  access from the shell, no devtools in the shipped build.
- **Scheme interceptor:** a `QWebEngineUrlSchemeHandler` registered
  for the `secondlife` scheme intercepts
  `secondlife:///app/floaterjoin/…` URLs in the navigation handler
  BEFORE the frame navigates, calling `lp_join_action_parse` and
  dispatching on the returned `LpJoinAction`. Intercepted URLs never
  load as pages.
- **Runtime (G-U64-7, Linux form):** Qt WebEngine is a separate Qt
  module (`qt6-webengine-dev` on Debian/Ubuntu) and its presence on
  the target machine is NOT assumed. If it is missing, CREATE
  ACCOUNT shows the honest line in the modal's place ("Account
  creation needs the Qt WebEngine module, which isn't installed
  with this build.") with a button opening the system browser on
  the JoinURL (the D-U64-L2 fallback). No crash, no blank modal.

### 2.4 ToS / Terms-and-Conditions / Privacy sheets

- Each action opens a **separate modal `QDialog`** over the JOIN
  modal (the official `web_modal` floaters), same shape as §2.2:
  1024×768 reference, centred, 0.8 dimming over the JOIN modal,
  Esc + CLOSE to dismiss, single instance per sheet (a second `tos`
  tap while the ToS sheet is open brings it to front).
- Titles (real names, no invented codes): `TERMS OF SERVICE`,
  `TERMS AND CONDITIONS`, `PRIVACY POLICY`.
- URLs: `https://lindenlab.com/tos`,
  `https://lindenlab.com/legal/second-life-terms-and-conditions`,
  `https://lindenlab.com/privacy`. The sheets load exactly those
  URLs; the §2.3 navigation rule applies inside them too
  (same-domain only, no SLapp interception inside a sheet — a
  `floaterjoin/…` URL inside a sheet is ignored, not acted on,
  because the sheet has no join context).
- Closing a sheet returns to the JOIN modal, which keeps its page
  state (the join page is not reloaded when a sheet closes).
- The sheets are read-only: no prefill, no handoff, no state is
  carried out of them.

### 2.5 Gating — system grids only

- The LINKS row (§2.1) is visible iff
  `lp_is_second_life_login_server(selectedGrid.loginUrl)` is true.
  Agni and Aditi pass; OSgrid, Kitely, and every custom grid fail;
  on those grids the row does not exist (not greyed — §2.1).
- The gate is evaluated on the SELECTED grid only — the custom-grid
  form never shows the row while it is open, and a custom grid,
  once added, never shows it. The gate never depends on network
  state: an offline machine still shows the row on Agni (the modal
  then fails honestly at load, §2.2).
- The gate is about the GRID, not the account: a Linden-grid login
  with an existing account shows the row (the button is for anyone
  who wants a second account); there is no "already has an account"
  state to detect, and none is invented.
- **Drift warning (G-U64-12):** the C-ABI gate duplicates the
  base's `isSecondLifeLoginServer` rule. If the base's rule ever
  changes, the shell copy must follow in the same session.

### 2.6 Credential prefill + login handoff

On a valid `join/<username>/<password>` (§4.2 of the spec):

1. Fill the login form's AVATAR NAME `QLineEdit` with the decoded
   username, verbatim (no `parseName` normalisation at prefill time
   — the name is validated by the normal login path when the user
   presses CONNECT TO GRID; `ruth.resident` stays `ruth.resident`,
   T14).
2. Fill the PASSWORD `QLineEdit` (`EchoMode::Password`) with the
   decoded password. The password lives **only in the form field**
   from this moment: it is never written to any store, never
   written to a profile, never logged (§4.3 of the spec). If the
   user closes the app without logging in, the password is gone —
   that is the rule, not a bug.
3. Set remember-name: save a profile (name + grid + start, no
   password) via the existing saved-profile store, IF no profile
   with that name+grid already exists. This is the official
   `setCredentialFields` remember-name half, mapped onto the
   shell's existing store.
4. Remember-password: **no effect in M2** (K-U64-4). The official
   viewer's `setCredentialFields` sets remember-password; the Linux
   shell has no password store to set it on, so the flag is
   acknowledged and dropped. The password remains in the form field
   for this login attempt only. A future opt-in for password storage
   is a Joe/design decision (G-U64-11) — it is not smuggled in
   through this handoff.
5. Close the modal. Focus lands on CONNECT TO GRID. The user presses
   it (or Enter) to log in normally: `LoginRequest` with the
   prefilled username/password, `$1$`+MD5 hashing, MFA flow, start
   location — all unchanged. The prefill changes NOTHING about the
   login call.
6. After a successful first login (`LoginResult.firstLogin == true`),
   the U-56 onboarding mode engages per its own rules (core landed;
   shell trim still to come, G-U64-10). The join flow's job ends at
   the login call — it does not detect first-login itself and does
   not show any onboarding UI of its own.

If the grid refuses the login (e.g. the account is unverified —
email verification is page-owned, G-U64-3), the normal failure path
shows the grid's message. No special-casing for "unverified account"
exists until the `LoginFailure` mapping is pinned (G-U64-3).

### 2.7 Forgot-password — external browser only

FORGOT PASSWORD? opens the password-reset page in the **external
browser** (`QDesktopServices::openUrl`), never in the modal and never
in a WebEngine sheet. **The URL is unpinned (G-U64-1)** — the survey
does not give it, and this cycle does not guess one. The landing
session pins it from the official viewer (`LLPanelLogin`
forgot-password handler) before the button ships. Until then the
button exists in the spec only (§2.1).

### 2.8 XDG config — no new key

The join flow persists NOTHING of its own: closing the modal
abandons the flow and keeps no copy of any field. The only
persistence is the remember-name profile (step 3 of §2.6), which
uses the existing saved-profile store — no new XDG key is created
by this chunk. (Compare: the LOD UI chunk added
`renderVolumeLodFactor` / `drawDistance`; U-64 adds none.)

## 3. Test vectors (spec §12, T1–T20)

T1–T16 + T13 gate hosts + T17/T18 are checked by
`tools/account_creation_harness.cpp` against the stub (75 checks,
all passing this cycle — see `docs/VERIFICATION.md` cycle-20
record). T19/T20 are live legs (§6), not harness checks.

| # | Input | Expected |
|---|---|---|
| T1 | `secondlife:///app/floaterjoin/close` | Action CLOSE; modal closes, nothing persisted. |
| T2 | `secondlife:///app/floaterjoin/tos` | Action TOS; ToS sheet opens with `https://lindenlab.com/tos`. |
| T3 | `secondlife:///app/floaterjoin/tc` | Action TC; T&C sheet opens with `https://lindenlab.com/legal/second-life-terms-and-conditions`. |
| T4 | `secondlife:///app/floaterjoin/privacy` | Action PRIVACY; Privacy sheet opens with `https://lindenlab.com/privacy`. |
| T5 | `…/join/Ruth%20Resident/hunter2` | JOIN; username `Ruth Resident`, password `hunter2`. |
| T6 | `…/join/a/b%2Fc` | JOIN; username `a`, password `b/c` (`%2F` decoded AFTER the split — it does not create a third segment). |
| T7 | `…/join/onlyuser` | REJECTED (one segment); honest line, modal stays open. |
| T8 | `…/join/` | REJECTED (zero segments); honest line, modal stays open. |
| T9 | `…/floaterjoin/unknown` | IGNORED; modal stays open, no error line. |
| T10 | `https://join.secondlife.com/` | NOT intercepted; loads as a page. |
| T11 | `secondlife:///app/other` | NOT intercepted. |
| T12 | `secondlife:///app/FloaterJoin/close` | NOT intercepted (case-sensitive match). |
| T13 | Gate hosts | `login.agni.lindenlab.com` → system; `login.osgrid.org` → not; `login.kitely.com` → not; `lindenlab.com.evil.example` → false; `notlindenlab.com` → false; `login.example.com:8002` (custom) → not. |
| T14 | `…/join/ruth.resident/p%40ss%21` | JOIN; username `ruth.resident` (verbatim, no `parseName` at prefill), password `p@ss!`. |
| T15 | `…/join/a/b/c` | REJECTED (three segments); honest line, modal stays open. |
| T16 | `…/join//pass` | REJECTED (empty username); honest line, modal stays open. |
| T17 | Grid = OSgrid, then switch to Agni | Links row absent, then appears; no toast, no animation. (Predicate side harness-checked; widget side is a live leg.) |
| T18 | Prefill then close app without login | Password gone (never in a store, never in a profile, never in the log). (Harness-checked: every non-JOIN parse leaves the sentinel prefill byte-identical; the no-store/no-log half is by inspection — no such symbol exists.) |
| T19 | WebEngine missing | CREATE ACCOUNT shows the honest WebEngine-missing line + system-browser fallback; no crash, no blank modal. (Live leg L2.) |
| T20 | JoinURL unreachable (offline) | Modal shows load failure + RETRY + CLOSE; RETRY reloads only the JoinURL. (Live leg L3.) |

## 4. Corrections carried (K-U64-1–5, spec §13)

- **K-U64-1 — gate function is `isSecondLifeLoginServer`.** The
  survey's `isLindenHost` name is wrong; the base function is
  `Login.kt:139–143`. The C-ABI name `lp_is_second_life_login_server`
  follows the base name.
- **K-U64-2 — `lp_grid_create_account` is the offline-grid local-
  account feature, NOT the Linden web join.** NOT reused, ZERO new
  C-ABI names for it. The join flow takes a password through a URL
  and must never take one through the C ABI, so the two features
  cannot share a name.
- **K-U64-3 — the official floater has no close control but every
  shell keeps Esc + a labelled CLOSE.** Linux: Esc key + CLOSE
  button (§2.2), keyboard-first Tab/Enter/Esc; a web page must never
  trap the user.
- **K-U64-4 — remember-password has no M2 effect.** The shell has
  no password store; the flag is acknowledged and dropped (§2.6.4).
- **K-U64-5 — no canonical LCARS code.** The modal sits over
  `LOGIN · 4010`; no JOIN code is invented (§2.1).

## 5. Gaps (G-U64-1–12 from the spec + Linux gaps G-U64-L1–L3)

- **G-U64-1 — Forgot-password URL unpinned.** Pin from the official
  viewer at landing; until then the button is spec-only (§2.7).
- **G-U64-2 — ToS age floor unverified.** DOB is collected by the
  page; the current ToS age floor was not re-verified in the survey.
  Landing chunk checks the live ToS page.
- **G-U64-3 — Unverified-account login error unpinned.** Email
  verification is page-owned; what `LoginFailure` reason an
  unverified account returns is not pinned. Check the mapping at
  landing; until then the normal failure path shows whatever the
  grid returns.
- **G-U64-4 — Firestorm 7.2.5 re-check owed.** Survey: Firestorm
  has no in-viewer join floater in 7.2.5 (links out instead).
  Re-check at landing; if Firestorm has since added one, its shape
  is a second oracle.
- **G-U64-5 — Scheme case behaviour unpinned.** The official
  handler's case-sensitivity is not pinned; this contract matches
  case-sensitively (D-U64-5 in the spec). One-place flip if the
  landing session finds otherwise.
- **G-U64-6 — Username containing a literal `/`.** Split-then-decode
  lets `%2F` produce a `/` inside the username
  (`join/user%2Fname/pass` → `user/name`). SL usernames cannot
  contain `/`, so the prefill would carry an invalid name into the
  form and the normal login validation would reject it — harmless,
  and harness-pinned this cycle.
- **G-U64-7 — WebEngine presence.** Qt WebEngine is a separate
  module and is never assumed (§2.3 honest line + fallback).
  Packaging interaction (whether the shell bundles it) is a
  packaging decision, not this chunk's.
- **G-U64-8 — Modal size cap.** 1024×768 reference; the cap rule
  (login-window size minus 32 px margin, aspect kept) is the spec's
  choice (D-U64-8), unpinned against any viewer.
- **G-U64-9 — No WORK-QUEUE home for U-64.** 0 mentions in the
  base `WORK-QUEUE.md`; no U-64 queue item exists yet — the base
  claim session claims one before working it. This Linux chunk
  makes NO WORK-QUEUE claim (base-seed untouched, U-63 in flight
  there, Session 2 flag blocks base-seed ops).
- **G-U64-10 — U-56 shell-side trim still to come.** Core landed
  2026-11-30; the shell-side menu/XUI trim is not built. The join
  flow hands off via `firstLogin` and builds no onboarding UI.
- **G-U64-11 — Remember-password future.** No password store exists
  to honour the official remember-password half (K-U64-4). A future
  opt-in for password storage is a Joe/design decision, not
  smuggled in through this handoff.
- **G-U64-12 — Shell-side gate drift.** The §2.5 gate duplicates
  the base's `isSecondLifeLoginServer` rule. If the base's rule ever
  changes, the shell copy must follow in the same session.
- **G-U64-L1 — D-U64-L1 is this chunk's decision, not the spec's.**
  The design left "core vs shell for the URL constants + parser"
  open; this chunk decides commonMain for the pure parts (URL
  constants, parser, gate) and shell for the web frame / modal /
  prefill application. The C-ABI claim session owns the freeze —
  the pure symbols cost it nothing but names. If the claim decides
  shell-only (the Windows §9 shape), the Linux header drops
  `lp_join_action_parse` / `lp_is_second_life_login_server` to
  shell-side helpers and keeps only the constants + `LpJoinPrefill`
  shape as documentation.
- **G-U64-L2 — Empty password accepted as JOIN.** The spec names
  only the empty username as a rejection; `join/user/` parses to
  JOIN with an empty password, and the normal login path rejects
  it. Harness-pinned this cycle.
- **G-U64-L3 — Trailing segments after a no-argument action are
  ignored.** `close/extra` still parses to CLOSE. The spec does
  not cover it; this is this chunk's choice (forward-tolerant,
  same spirit as ignoring unknown actions). Harness-pinned this
  cycle.

## 6. Live legs (not claimed)

No live join leg is claimed: the base has NO exported C ABI yet
(no @CName exports, no `.so`), there is no Qt 6 on this VM, and
the header remains a documented target contract the base-side
export must satisfy; the harness fails honestly vs the stub for
everything stateful and proves only the pure gate + parser. The
live legs wait on the `.so` link + a Qt 6 machine:

- **L1 modal leg (Joe's PC):** CREATE ACCOUNT on Agni opens the
  modal on the real JoinURL page; closes via Esc / CLOSE / `close`;
  the row is absent on OSgrid / Kitely / custom; a `join/…`
  handoff prefills name + password and the password is absent from
  the log afterwards (grep the test password — it must not appear).
- **L2 runtime-missing leg (T19):** no Qt WebEngine on the machine
  → the honest line + system-browser fallback, no crash, no blank
  modal.
- **L3 offline leg (T20):** JoinURL unreachable → load failure +
  RETRY + CLOSE; RETRY reloads only the JoinURL.
- **L4 live-grid gate (JOE-GATED):** a real account creation on
  Agni is never attempted by an agent — creating a Linden account
  is a real-world action with a real identity attached. The live
  gate is: the modal loads the real JoinURL page on Joe's PC and
  the prefill path is exercised with credentials JOE supplies (or
  a throwaway he creates). No agent creates an account, ever.

## 7. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (LoginDialog LINKS row, JOIN modal `QDialog`,
  `QWebEngineView` frame + `QWebEngineUrlSchemeHandler`
  interceptor, ToS/T&C/Privacy sheets): no Qt 6 on this VM.
- **Base `.so` link**: the base exports no C ABI yet — the header
  is a documented target contract the base-side export must
  satisfy.
- **Live legs L1–L4** (see §6): wait on the `.so` link + a Qt 6
  machine (+ Joe for L4).
- **Forgot-password URL** (G-U64-1): unpinned; the button is
  spec-only until pinned from the official viewer.
- **ToS age floor** (G-U64-2): unverified; landing chunk checks
  the live ToS page.
- **animesh_harness.cpp still has NO CMake target**
  (pre-existing since cycle 2, noted, not fixed here).
- **Disk**: 54 GB free at cycle start — BELOW the 55 GB floor.
  Nothing was downloaded this cycle; source-only work, /tmp
  harness binaries removed.
