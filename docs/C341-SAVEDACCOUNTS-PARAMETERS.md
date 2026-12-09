# C341 saved accounts on login — Linux parameters

Mirror cycle 341 (Dec 8, 2026): Android a60b1d1c "feat(viewer): add new
UI layout packs and movement preferences" (v2.0.0.106, remote Android
main d7557524), `SavedAccountProfiles.kt` (ADDED, +95 lines, blob
9863ad16, 3,381 B) + `LoginScreen.kt` (MODIFIED, +205 lines, blob
1c75ea8f, 56,521 B) + the store verbs in `Prefs.kt` (:603-622, blob
10a46f9e) + the host flow in `ViewerHost.kt` (:253, :658-668,
:1738-1785, blob a5451036). All four blobs fetched fresh via the
GitHub API from the a60b1d1c tree ac97d8af and SHA-verified this cycle.
The Android parity spec (mirror-savedaccounts-parity-spec.md) does NOT
exist — this doc is pinned from the blobs, not from a spec. The
movement enums in the same file were already mirrored in cycle 338
(D-L-JOYSTICK-1). Contract: `include/linkpoint_base.h`, "C341
SavedAccountProfiles" section (`LpSavedAccountProfile`,
`lp_savedaccount_*`). Harness: `tools/savedaccounts_harness.cpp`
(120 checks, all passing against the stub).

## 1. What Android landed

A saved-account list for the one-tap Alt Switcher, shown on the login
screen as a row of chips:

- Model: `SavedAccountProfile(gridKey, gridLabel, residentName,
  startLocation = "last", lastLoginMs = 0L)`. Identity is
  `gridKey.trim().lowercase(US) + "|" + residentName.trim().lowercase(US)`.
  Passwords and MFA hashes are NEVER in the profile — they stay in
  Keystore-backed SecretStore.
- Codec: one SharedPreferences string under `"saved_account_profiles"`,
  one line per profile, `esc(gridKey)|esc(gridLabel)|esc(residentName)|
  esc(startLocation)|lastLoginMs`, joined with `"\n"`. esc: `\` -> `\\`,
  `|` -> `\p`, `\n` removed. decode: blank/null -> empty; per line skip
  blank lines and <5-field lines; blank gridKey or name drops the line;
  blank gridLabel -> gridKey; blank start -> `"last"`; bad timestamp ->
  0; dedupe by identity, FIRST wins; sort by lastLoginMs descending.
- Store (`Prefs.kt`): `loadSavedAccounts()` decodes the string.
  `upsertSavedAccount()` replaces the same identity, appends, sorts
  desc, takes 16 (oldest falls off), persists. `removeSavedAccount()`
  drops by identity (gridLabel irrelevant).
- Host (`ViewerHost.kt`): on a SUCCESSFUL login, when `remember` and
  the trimmed name is non-empty, upsert with the grid key/label, the
  trimmed name, `start.ifBlank { "last" }`, and the login time in ms. A
  failed login upserts nothing. `removeSavedAccount(profile,
  alsoClearPassword = true)` clears the saved password first, then
  removes. `switchToSavedAccount(profile)` logs out first if connected
  (up to 4 s wait), sets the prefs from the profile, and auto-logs in
  only when a saved password exists AND the grid ToS is already
  accepted; otherwise it lands on the login screen pre-filled.
- Login screen (`LoginScreen.kt`): the "Saved Accounts" section renders
  ONLY when the list is non-empty — a heading plus a horizontally
  scrollable row of chips `"residentName · gridLabel"`, where the grid
  label is resolved LIVE via `Grid.byKey(account.gridKey,
  customGrids).label`, NOT from the stored gridLabel. A chip is
  selected when its gridKey equals the form gridKey (ignoreCase) AND
  its residentName equals the form name trimmed (ignoreCase). A chip
  click (while not working) fills gridKey, name, start, and derives
  custom-start mode from the `uri:` prefix. There is NO remove
  affordance on the login screen itself. `remember` defaults true;
  unchecking "Remember my name" clears save-password; checking "Save
  password" forces remember-me true.

## 2. Linux translation

The behaviour travels; the storage and the credential rule are Linux:

- **No password is ever stored (D-C341-2).** Linux has no SecretStore
  equivalent and no save-password checkbox. The profile records the
  account (grid / name / start) and never a credential, so
  switch-to-saved-account on Linux ALWAYS lands pre-filled on the
  login dialog and never auto-logs in, and remove has no
  password-clear step. The "Remember my name on this device" checkbox
  is the only remember control; there is no "Save password
  (encrypted)" row.
- **Storage (D-C341-3).** Android keeps one SharedPreferences string.
  Linux keeps the codec text verbatim in ONE file,
  `~/.config/linkpoint/saved_accounts` (root_dir `~/.config/linkpoint`
  — the same XDG dir that holds `ao.conf` and the camera presets
  file), one line per profile, no trailing newline. A missing file
  loads as empty; any read error loads as empty. This is a DIFFERENT
  file from the O3 profiles (`~/.config/linkpoint/linkpoint.conf`) —
  see §5.
- **Login dialog (Qt 6).** Resizable desktop window, keyboard-first
  (Tab / Enter / Esc). The "Saved Accounts" section sits above the
  grid selector, exactly as on Android: heading + horizontally
  scrollable chip row, shown only when the list is non-empty. Chip
  label `"residentName · gridLabel"` with the label resolved live from
  the shell's grid table (custom grids included); the stored gridLabel
  is persisted verbatim but never rendered (in a60b1d1c nothing reads
  it — it is Alt Switcher model data). Chip click fills grid, name,
  and start, and re-derives custom-start mode; Esc does NOT select a
  chip. The list is sorted by last login, newest first; at most 16
  profiles, oldest falls off on upsert. The dialog has no remove
  control for saved accounts — removal lives in the account manager
  surface (host-side), not on this dialog.
- **Per-account files.** The saved-accounts file itself is per-install
  (one list, all grids). The per-account settings files the shell
  already uses (`ao.conf`, camera presets, chat logs) keep their
  existing per-account layout; the profile's `gridKey|residentName`
  identity is the key that ties them together.
- **Remember gate.** Upsert happens only on a successful login with
  remember on and a non-blank trimmed name — the same gate as
  Android. A failed login writes nothing.
- **Switch.** Switching to a saved account while connected logs out
  first (same as Android: clear beacon/payment/profile/teleport
  targets, stop the session), then pre-fills the login dialog from
  the profile. It never signs in by itself.

## 3. Qt 6 consumption

- `LoginDialog` gains a `SavedAccountsRow` above the grid selector:
  a heading label + a horizontally scrolling chip row (`QScrollArea`,
  horizontal, 6dp-equivalent spacing). Chips show
  `"residentName · gridLabel"`; the active chip (matching the current
  grid + trimmed name, case-insensitive) renders in the active state.
  Clicking a chip fills the grid selector, the name field, and the
  start-location control, and re-derives custom-start mode
  (`lp_savedaccount_is_custom_start`); the password field is left
  blank and focused, since no password is stored.
- The dialog reads the list at open via `lp_savedaccount_load` and
  refreshes it after every successful login (the upsert runs in the
  host, not in the dialog). The list is held in memory as
  `QList<LpSavedAccountProfile>`; no file I/O happens on the UI thread.
- Keyboard: Tab walks heading -> chips -> grid selector -> name ->
  password -> start -> remember checkbox -> Log in. Enter on a
  focused chip selects it. Esc closes the dialog (it does not select).
- The `testTag` equivalent is the object name
  `login_saved_account_<gridKey>_<residentName>` per chip, for the
  same automation hook Android exposes.

## 4. Vectors

Vectors are the harness checks (`tools/savedaccounts_harness.cpp`);
the live leg replays them against the real `.so` + a live session:

- **V1 identity.** `("agni", "Alice Example")` -> `"agni|alice
  example"`; trims and lowercases both sides; empty/empty -> `"|"`.
- **V2 codec.** esc/unesc round-trip incl. `|` in a name, `\` in a
  name, `\n` removed from a start location, negative ms prints as
  `-5`; `\r` passes through encoding and splits on decode (pinned,
  not fixed).
- **V3 decode drops.** <5 fields, blank gridKey, blank name, blank
  lines — all dropped; a valid line among dropped lines still loads.
- **V4 decode tolerance.** `>5` fields decode (extras ignored);
  `" 100"` / `"100 "` / overflow -> 0; `"+42"` -> 42; `"-7"` -> -7;
  blank label -> gridKey; blank start -> `"last"`.
- **V5 dedupe + sort.** First duplicate wins (file order), then
  stable sort by lastLoginMs descending; equal timestamps keep file
  order; CRLF lines split like LF.
- **V6 selection.** Chip selected on case-insensitive grid + trimmed
  name; a form gridKey with surrounding spaces does NOT select
  (the comparison trims the name only).
- **V7 custom start.** `"uri:..."` (any case) -> custom; `"last"` /
  `"home"` / `""` / `"uri"` / `"uriX:..."` -> not custom.
- **V8 file verbs.** load/upsert/remove return `LP_NOT_LINKED`
  against the stub; NULLs and negative capacities return
  `LP_INVALID_ARGUMENT`; load leaves `out_count` untouched while
  not linked.
- **V9 live leg (waits on the .so).** Log in with remember on ->
  profile appears on the next login screen, newest first; log in
  with remember off -> no profile; 17th distinct account drops the
  oldest; remove drops exactly that identity; switch while connected
  logs out first and lands pre-filled, never auto-logged-in.

## 5. What is NOT in this contract

- **O3 profiles are a different surface.** `LpLoginProfile` /
  `lp_login_profile_*` (cycle 137) is the PC-derived profile:
  dropdown + SAVE/REMOVE, avatar name + grid + custom URL + start,
  NO lastLoginMs, NO gridLabel, NO codec, NO 16-cap, NO recency sort,
  persisted in `~/.config/linkpoint/linkpoint.conf`. C341 is the
  Android Alt Switcher surface. Different prefixes, different files,
  no shared code path. A shell must not merge them.
- **No credential symbol.** No password / MFA-hash / SecretStore
  symbol exists here and none may be added under this prefix — the
  profile is credential-free by construction (D-C341-2).
- **No host login / switch symbol.** `switchToSavedAccount` is host
  flow — the shell composes `lp_logout` + the pure profile values +
  `lp_login`. Auto-login never happens on Linux.
- **No SLurl-parse symbol** (`lp_slurl_parse` already exists) and no
  `Grid.byKey` label symbol (the shell resolves the chip label from
  its own grid table).
- **No QuickPrefsDrawer / Alt Switcher UI symbol.** The drawer and
  the switcher UI are Qt 6 shell UI.
- **No D243 symbol.** D243 is NOT landed anywhere.
