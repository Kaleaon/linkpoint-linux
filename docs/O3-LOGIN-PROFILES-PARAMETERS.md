# O3 login screen — saved profiles + grid chips — Linux parameters

Mirror cycle 137 (Dec 4, 2026): linkpoint-pc remote main
`e044a841`, "Modernization 2026-12-04: docked window default
+ maximised + live resize (O2 complete), O3 login (pack
geometry, LOGIN 4010 title, saved profiles, Aditi/Kitely
chips, fullscreen-capable), Diagnostics header dialog (G-D1)",
committed 2026-12-04T16:29:13Z, parent `5f6bfc83`;
`AppConfig.kt` +70/-7, `Main.kt` +297/-23, `SelfTest.kt`
+143/-8, `PcDockedWindow.kt` +17/-0. Patches read from the
fetched commit JSON via the PAT API route (the O2 docked
default/maximised/live-resize half of the same commit is
mirrored in `docs/O2-DOCKED-SESSION-WINDOW-PARAMETERS.md`
§2/§15/§16 and `tools/o2_docked_harness.cpp` V-O2-1/V-O2-13;
the G-D1 diagnostics half is in
`docs/G-D1-DIAGNOSTICS-DIALOG-PARAMETERS.md`).
Contract: `include/linkpoint_base.h`, "O3 LOGIN SCREEN"
section (`LpLoginProfile`, `lp_login_profile_*`,
`lp_login_picker_grid_*`, `lp_login_form_column_width`,
`lp_login_start_valid`). Harness:
`tools/modernization_137_harness.cpp` (49 checks, all
passing against the stub).

## 1. What the PC landed

The O3 login screen (`Main.kt` `LoginWindow`, O3 login
screen spec §3/§4/§6/§7):

- A saved-profile dropdown above the avatar-name row
  ("-- Custom Profile --" first, then one entry per saved
  profile) + SAVE PROFILE + REMOVE buttons. Selecting a
  profile fills avatar name, grid, custom URI and start
  location — never the password (none is stored).
- Aditi + Kitely join the grid picker: the order is Agni /
  Aditi / OSgrid / Kitely / Local grid, then the separate
  "+ CUSTOM" entry. The base already carries all four grids
  (`Grid.ALL`); the picker now agrees with it.
- The screen names itself — LOGIN · 4010 — in the pack's
  header treatment, on a top bar spanning the width.
- The form's geometry comes from the active layout pack
  (gaps = the O1 geometry record's `panelGapDp`, row insets
  follow the pack's `spacingUnit`); no per-screen geometry
  table, no hardcoded hex (design §7).
- The window is resizable and honours a maximised state;
  the form lives in a centring wrapper that caps its column
  at ~480 px instead of letting the fields stretch across a
  maximised screen. The default open stays the centred
  460×430 until Joe answers O-3 (D-O3-3) — capable, not
  forced.

## 2. The profile

`PcLoginProfile` (O3 spec §6): avatar name + grid + start
location. NEVER a password — the schema has no credential
field by construction (the M1 spec §6 rule). The C carriage
is `LpLoginProfile` (`name[128]`, `grid_key[16]`,
`custom_url[512]`, `start[256]` — buffer sizes, not base
limits).

- Label: `avatarName (gridKey)` — `lp_login_profile_label`.
- `KNOWN_GRID_KEYS` = agni, aditi, osgrid, kitely, custom,
  local; anything else loads as Agni (fail-open, V-O3-5).
  `lp_login_profile_grid_key_known` is that test.
- `sanitized()`: name trimmed, gridKey fail-open,
  customUrl trimmed, start validated —
  `lp_login_profile_sanitize`. The PC validates the start
  through `LoginClient.normalizeStart`; the Linux stand-in
  is `lp_login_start_valid`: "last", "home", or a parseable
  "uri:..." destination (via the existing `lp_slurl_parse`),
  else "last". The V-O3-5 vector ("uri:Bad Region!&1&2" →
  "last") agrees with `normalizeStart`, because "Bad
  Region!" fails the SLurl region match — and a plain region
  name or `Region/x/y/z` is NOT a valid start here:
  `LpLoginRequest.start` takes only "last" / "home" /
  "uri:..." (cycle 1).
- A blank name drops the entry at load and never saves:
  `lp_login_profile_sanitize` returns `LP_INVALID_ARGUMENT`
  for a blank-after-trim name, and `lp_login_profiles_upsert`
  passes a blank-named profile through unchanged.

## 3. Upsert / remove (the form's SAVE / REMOVE rules)

`upsertLoginProfile` / `removeLoginProfile`, pure list
functions over the sanitized profiles:

- SAVE PROFILE stores the form's current name + grid +
  start (the start validated through the same resolver
  login uses); an existing entry with the same name +
  grid is replaced in place, a new one appends.
- REMOVE deletes the selected profile and clears the
  selection back to the neutral entry.
- The list is compared on exact name + gridKey (callers
  pass sanitized profiles, so the names are already
  trimmed).
- `lp_login_profiles_upsert` / `lp_login_profiles_remove`
  take an explicit output buffer: an append past the
  buffer is `LP_INVALID_ARGUMENT` (the shell sizes its
  buffer at the load cap + 1).

## 4. The grid chips + SLurl switching (c74)

Picker order, pinned by V-O3-6: agni (0), aditi (1),
osgrid (2), kitely (3), local (4) — `lp_login_picker_grid_count`
== 5, `lp_login_picker_grid_key`. The four shared grids
agree with `Grid.ALL`; "local" is the shell-side
development grid (`http://127.0.0.1:9000/`).

- "custom" has NO picker index: it is the separate
  "+ CUSTOM" row, exactly as on the PC.
- SLurl switching (`pickerGridKeyForSlurl`, SelfTest c74,
  updated by this commit): a SLurl host's known grid key
  switches the picker exactly when it has a picker index
  (`lp_login_picker_grid_index`). A kitely hop SLurl
  switches to kitely and an aditi SLurl to aditi — the old
  "no kitely/aditi entry" behaviour is gone. An unknown
  host never switches (the shell keeps its current grid).
- The host→key mapping itself is unchanged:
  `lp_slurl_known_grid_key` (osgrid.org → osgrid, kitely.com
  → kitely, aditi.lindenlab.com → aditi, agni.lindenlab.com
  / *.secondlife.com → agni).

No grid-label symbol is declared: the picker labels come
from the base `Grid` records — never invented here.

## 5. Title, pack geometry, column, window

- Title: `LOGIN · 4010` (`LP_LOGIN_SCREEN_TITLE`, O3 spec
  §3). V-O3-1 also pins that every pack geometry record is
  usable: `lp_layout_geometry` for polished / terminal /
  lcars returns `LP_OK` with a positive `panel_gap_dp`.
- Column: `lp_login_form_column_width` = `coerceIn(0, 480)`
  (V-O3-7: 1920 → 480, 460 → 460, 320 → 320, −5 → 0).
  Pure, so the selftest pins the fullscreen-capable rule
  without a window.
- Window: resizable, maximised-capable; default open
  centred 460×430 (`LP_LOGIN_WINDOW_DEFAULT_WIDTH/HEIGHT_DP`,
  V-O3-2) until Joe answers O-3 (D-O3-3).

## 6. Persistence

The PC stores flat indexed properties keys
(`layout.login.profiles` = count, then
`layout.login.profile.$i.name|gridKey|customUrl|start`),
count clamped 0..64; a blank name drops the entry, an
unknown grid key loads as Agni, an unparsable start loads
as "last", and a corrupt count loads as no profiles —
never a throw. `lp_login_profiles_load_count` is the
numeric clamp (65 → 64, −5 → 0); a corrupt/non-numeric
count loads as 0 by the shell-side parse.

Linux: QSettings ("Linkpoint" / "Linkpoint Viewer"), XDG
file `~/.config/linkpoint/linkpoint.conf`, keys
`login/profiles/count` +
`login/profiles/<i>/name|gridKey|customUrl|start` (the PC's
`layout.login.profile.$i.*` shape translated to QSettings
groups; the values are identical). Selecting a profile
fills the login form; it never replaces the last-used
values until a login actually happens. No password is ever
stored with a profile. The ToS gate (cycle 110) is
untouched: profiles never carry acceptance — the login
button still gates on this grid's ToS acceptance.

## 7. Qt 6 consumption (Linux parameters)

- The profile dropdown sits above the avatar-name row
  (the LoginScreen order), neutral entry first;
  SAVE PROFILE + REMOVE beside it. Profile controls are
  form controls: disabled while a login is in flight, like
  the rest of the form; REMOVE keeps its selection rule
  when re-enabled.
- The grid picker is a `QComboBox` in the pinned order
  with the separate custom row; the start-location control
  (Last / Home / Custom, cycle 74) is untouched by this
  cycle — a profile's start selects the stored mode, and a
  custom start shows as its coordinate path
  (`Region/x/y/z`).
- The title bar carries LOGIN · 4010 in the pack's header
  treatment; the form column caps at 480 dp in a centring
  wrapper; keyboard-first Tab/Enter/Esc throughout; the
  login button stays the default button.
- The start-location control is NOT the omission the PC
  login form once had — Linux already has it (cycle 74);
  this cycle does not re-litigate it.

## 8. Test vectors (trunk V-O3-1..V-O3-7 + the diagnostics meta, translated)

The harness is `tools/modernization_137_harness.cpp` (49
checks). The trunk vectors are Swing-shaped; each row is
the Linux translation:

| vector | trunk | Linux harness |
|---|---|---|
| V-O3-1 | title is LOGIN · 4010 and every pack geometry record is usable | title constant exact; `lp_layout_geometry` for polished/terminal/lcars returns LP_OK with `panel_gap_dp > 0` |
| V-O3-2 | (window default open, O3 §7) | default open 460×430 constants |
| V-O3-3 | (V-O3-4 on the trunk: profiles round-trip) | two sanitized profiles (custom grid + custom start) upsert in order; labels exact; remove leaves exactly the other |
| V-O3-4 | profiles fail-open (V-O3-5) | unknown grid → agni, bad start → last, blank name dropped, load count clamps 65→64 / −5→0 |
| V-O3-5 | profile upsert/remove helpers | replace in place, append, remove exact, blank never saves, buffer overflow INVALID |
| V-O3-6 | grid chips (V-O3-6) + c74 | picker order Agni/Aditi/OSgrid/Kitely/Local; indices 0–4; custom/unknown −1; kitely + aditi SLurls switch, unknown host never switches |
| V-O3-7 | fullscreen-capable column cap | 1920→480, 460→460, 320→320, −5→0, 0→0, 480→480 |
| V-O3-8 | (start validity + label shape) | last/home/uri valid; plain region and Region/x/y/z invalid; name trimmed; label "name (gridKey)"; short buffer INVALID |
| V-O3/D1-meta | the whole vector set ran | modRun == 11 before this vector's own increment |

## 9. Pending (honest, not faked)

- Qt 6 build (no Qt 6 on VM): the profile dropdown, the
  grid picker and the title bar are specified here, not
  built. The contract is the conformance suite for that
  build.
- Base .so link (no C ABI export yet): the live O3 leg
  waits on the .so + Qt 6 + a live session.
- Live O3 legs (wait on the .so + Qt 6 + a live session):
  L-O3-1 save a profile from the form and re-select it
  after a restart (values fill, password field stays
  empty); L-O3-2 the fail-open load against a hand-edited
  `linkpoint.conf` (unknown grid, bad start, blank name,
  corrupt count); L-O3-3 a kitely hop SLurl switches the
  picker to kitely while disconnected; L-O3-4 the column
  cap at a maximised window (form stays ~480 px);
  L-O3-5 the default 460×430 open, centred, until Joe
  answers D-O3-3; L-O3-6 profile + ToS interplay (a
  profile never bypasses this grid's ToS gate).
- D-O3-3 stays open (Joe's call: whether the login window
  should open maximised by default).

## 10. Deliberately NOT declared

No Qt widget / `QComboBox` symbol, no grid-label symbol
(labels come from the base `Grid` records), no
`lp_login_normalize_start` symbol (base-side — the C side
pins parse → to_start_uri → parse identity instead), no
ToS symbol (the cycle-110 gate is untouched), no
live-session symbol (selecting a profile fills the form;
it never logs in), no per-profile password symbol (the
schema has no such field, by construction), no
`lp_slurl_parse` return-convention change (it returns 1 on
a match — the stub and harness say so where they use it).

## 11. Traps (do NOT copy)

- A profile NEVER carries a password — if a future design
  adds one, it is a new schema, not a field on this one.
- An unknown grid key loads as Agni — fail-open, never a
  throw, never a dropped profile for a bad key alone.
- A blank name drops the entry; a blank name never saves.
- "custom" is not a picker chip — it is its own row, and
  `lp_login_picker_grid_index("custom")` is −1 by design.
- The SLurl c74 rule is picker-index membership, not host
  recognition: `lp_slurl_known_grid_key` already knew
  aditi/kitely hosts — only the picker was missing them.
- The column cap is `coerceIn(0, 480)` on the viewport
  width: a negative width is 0, never a negative column.
- The default open stays 460×430 centred — capable, not
  forced — until Joe answers D-O3-3.
