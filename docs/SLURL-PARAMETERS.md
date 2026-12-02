# SLurl link + coordinate parsing — Linux (Qt 6)

Mirror cycle 74, Dec 2, 2026. The shell-side piece of the
SLurl landing on Kaleaon/Linkpoint-Android remote main
9fc18230 (Merge PR #4, 2026-12-02T19:23:16Z; parent cb2c91d2,
tree d451ccf20ad5a5c4c2890678ce10e66672903d84).

Status: SPECIFIED + CONTRACT LANDED. The parser is pure and
runs in the stub for real (`tools/cycle74_harness.cpp`, 88
checks); the session verb `lp_slurl_teleport` fails honestly
as `LP_NOT_LINKED` until the base exports the ABI (no `.so`),
and the Qt 6 widgets are specified here, not built (no Qt 6
on this VM). Nothing here is a live link; nothing here claims
a login or a teleport reaches the grid.

Source of truth (read from the remote tree d451ccf20 via
gh.py blob reads — every blob SHA-verified by recomputation;
the local Android tree at 94a86e5 does NOT contain 9fc18230
and was not fetched or merged):
- `core/tools/SlurlParser.kt` (NEW, blob f7bc67808c29, 262
  lines) — `SlurlDestination` + `SlurlParser`, "modeled after
  Official Viewer `llslurl.cpp`".
- `core/ToolsTest.kt` (+100, blob d32a71d61d18) — the four
  slurl tests, reproduced vector-for-vector in the harness.
- `SlurlManifestAndFlowTest.kt` (NEW, blob a6a52cdf3e9a) —
  the manifest + flow wiring test.
- `core/login/GridSplashInfo.kt` (+5/-52, blob 931470d5ab1e)
  — `SlurlDestination` / `SlurlParser` are now typealias
  re-exports of `core.tools`; `GridLiveInfo` /
  `GridInfoClient` (OpenSim `get_grid_info` + Statuspage
  summary) unchanged.
- `ui/LoginScreen.kt` (+101/-6, blob fa22fba9294f),
  `ViewerHost.kt` (+50, blob 7722b71ba799), `ui/Root.kt`
  (+61, blob fc2772fc3c4f), `MainActivity.kt` (+14/-2, blob
  7b6e477ad8ad), `ui/MapScreen.kt` (+46/-16, blob
  3104ff857b45), `ui/GridSplashPanel.kt` (+3/-3, blob
  2bca3c59b8f0) — the flow (§2–§5).
- `AndroidManifest.xml` (+18, blob 0003090599e6) — the
  Android intent-filter registration. NOT copied: Linux
  registers deep links as a `.desktop` MimeType (§4).

Contract: `include/linkpoint_base.h` (§ SLurl, +7 counted
names, PROPOSED-ONLY) — `LpSlurlDestination`,
`lp_slurl_parse` / `lp_slurl_parse_url` /
`lp_slurl_known_grid_key` / `lp_slurl_to_start_uri` /
`lp_slurl_to_display_label` / `lp_slurl_to_coordinate_path`
(pure, stub-computed) + `lp_slurl_teleport` (session verb).

## 1. The parser model

Two entry points, exactly as in the trunk:

- `lp_slurl_parse_url` = `SlurlParser.parseUrl`: STRICT
  schemes only — `secondlife://`, `sl://`, `hop://`,
  `http(s)://maps.secondlife.com/secondlife/`,
  `http(s)://(www.)slurl.com/secondlife/`. A plain region
  name or a `Region/x/y/z` string returns 0 here, so an
  external deep link only ever fires on a genuine SLurl
  link (the trunk's `ACTION_VIEW` / WebView-interceptor
  rule).
- `lp_slurl_parse` = `SlurlParser.parse`: `parseUrl` first,
  then `uri:Region&x&y&z` (the login start-URI form), then
  `Region/x/y/z` and plain region names. Any other `:` in
  the input rejects it outright (`javascript:`, `mailto:`,
  `https://example.com/...` — never misread as a region).
  Query and fragment are stripped BEFORE the scheme match,
  so a `?next=...` smuggle never reaches the host check.

Schemes, case-insensitive throughout:

- `secondlife://` and `sl://` take a region path, or
  `app/teleport/...` and `app/worldmap/...` (any other
  `app/...` — agent, chat — rejects); a grid-qualified
  viewer SLurl (`secondlife://<host>/secondlife/Region/...`)
  carries the host as `grid_host`.
- `hop://` takes `<host>/Region/...` (the host is required
  — `hop:///Region` rejects) with the same optional `app/`
  prefix; the host is the `grid_host`.
- The web-map form requires the host to be
  `maps.secondlife.com`, `slurl.com` or `www.slurl.com`
  and the path to start with `secondlife/`.

Region names: percent-decoded with a STRICT UTF-8 decoder
(a malformed escape or a malformed UTF-8 byte sequence
rejects the whole input — `%2`, `%ZZ`, `%FF` all fail),
then matched against `[\w .'-]{1,64}` where `\w` is ASCII
`[A-Za-z0-9_]` (Kotlin Regex default). A percent-decoded
non-ASCII letter (e.g. `%C3%A9` = e-acute) therefore FAILS
the region match — the trunk accepts ASCII region names
only, and so does this contract. 1..4 segments; an empty
segment or a 5th segment rejects. A numeric region name
(`"128"`) is legal — digits are `\w`.

Coordinates: an integer, else a finite double rounded to
the nearest integer (Kotlin `roundToInt`: ties toward
+infinity; the C stub uses `round()`, which agrees with it
on every value that survives clamping — a negative tie
differs pre-clamp only, and both forms clamp to 0). x/y
clamp to 0..255, z to 0..4095; out-of-range values CLAMP,
never reject (`300/999/5000` -> `255/255/4095`). Missing
coords fall back to the defaults 128/128/30.

Known grid keys (`lp_slurl_known_grid_key`): `osgrid.org` /
`*.osgrid.org` -> `osgrid`; `kitely.com` / `*.kitely.com`
-> `kitely`; contains `aditi.lindenlab.com` -> `aditi`;
contains `agni.lindenlab.com` or ends `.secondlife.com`
-> `agni`. The host is lowercased and the port stripped
before matching. Anything else -> no key (return 0, not an
error — an unknown grid is a normal input, the shell keeps
its current grid).

Formatters: `lp_slurl_to_start_uri` is `"uri:Region&x&y&z"`
— the exact string `LpLoginRequest.start` takes (cycle 1);
`lp_slurl_to_display_label` is `"Region (x, y, z)"`;
`lp_slurl_to_coordinate_path` is `"Region/x/y/z"` — the
LoginDialog custom-start field's round-trip form (a stored
`uri:` start is shown to the user in this form).

## 2. Login flow — start location from a SLurl

Trunk (`LoginScreen.kt` :60-100, :300-360): start is Last /
Home / Custom. Custom takes `"Region, Region/x/y/z, or
SLurl"` in one field; every keystroke re-parses, the parsed
destination becomes the start (`"uri:Region&x&y&z"`), a
known hop grid switches the grid, and a blank-but-invalid
input is an inline error (`"Enter a valid region name,
Region/x/y/z, or SLurl"`). An external SLurl received while
disconnected prefills the same field
(`pendingLoginDestination`) and switches the pane to
sign-in. The `uri:` string is validated by the base at login
through `LoginClient.normalizeStart` — there is NO
`lp_login_normalize_start` symbol; the C side pins
parse -> `to_start_uri` -> parse(start uri) identity
instead (harness S4/S10).

Linux (Qt 6, specified — `src/LoginDialog.cpp` is Qt code
and cannot be compile-checked on this VM, no Qt 6
installed; the widget change is the follow-up when Qt 6
exists):

- The `Start at:` combo gains a third entry, `"Custom
  region or SLurl…"`, alongside `"Last location"` (`last`)
  and `"Home"` (`home`). Selecting it reveals a `QLineEdit`
  (placeholder `"Ahern/128/128/30 or secondlife://…"`,
  object name `login_custom_start_input` — the same test
  tag the trunk uses).
- On every edit the shell calls `lp_slurl_parse`; a parsed
  destination sets the start to `lp_slurl_to_start_uri`
  and shows `"Destination: Region (x, y, z)"` (from
  `lp_slurl_to_display_label`) as supporting text; a
  non-blank unparsable input shows the inline error
  `"Enter a valid region name, Region/x/y/z, or SLurl"`
  and disables Log in. A known hop grid switches the grid
  combo via `lp_slurl_known_grid_key` (the grid key
  selects the grid; the login URL comes from the grid
  table, cycle 1 — a SLurl never sets a login URL).
- The stored start (`login/start` in
  `~/.config/linkpoint/linkpoint.conf`) is the `uri:` form
  when custom; on dialog open a stored `uri:` start
  re-opens in custom mode with the field showing
  `lp_slurl_to_coordinate_path`. `last` / `home` behave
  exactly as in cycle 1.
- Keyboard-first, as in `docs/LINUX-PARAMETERS.md`: the
  custom field joins the Tab order (password -> start ->
  custom field -> Log in), Enter submits, Esc closes.
  The password is never stored; the per-install device id
  is unchanged.
- An external SLurl received while disconnected (§4)
  prefills the custom field, switches the grid on a known
  host, and focuses the sign-in pane — the Linux shape of
  `pendingLoginDestination` (Qt-shell state, not a C ABI
  symbol).

## 3. Teleport flow — teleport target from a SLurl

Trunk (`ViewerHost.kt` :266-300, `Root.kt` :331-395):
`handleExternalSlurl` parses with `parseUrl` (strict — a
plain region never teleports from outside); while
DISCONNECTED / LOGGING_OUT it prefills the login start and
switches the grid on a known host; while CONNECTING /
CONNECTED it queues `pendingTeleportPrompt` and the shell
shows `"Teleport to SLurl?"` with the destination label,
the grid host when present, Cancel and Teleport buttons —
the teleport fires ONLY on an explicit confirm
(`session.teleport(region, x, y, z)`).

Linux (Qt 6, specified, same standing as §2):

- The confirmed verb is `lp_slurl_teleport(dest)` —
  `ViewerSession.teleport` via `lp_teleport`'s shape
  (region + float coords, MapNameRequest + TeleportLocation
  -Request under the cycle-15 epoch guard; the outcome is
  observed via `lp_teleport_session`, and the retry
  overlay from `docs/TELEPORT-UI-PARAMETERS.md` displays
  it). The C call itself performs no confirmation.
- The pending prompt state (`pendingLoginDestination` /
  `pendingTeleportPrompt`) and the confirm dialog live in
  the Qt shell, not the C ABI: a resizable child window of
  the main window (same chrome as the teleport overlay),
  title `"Teleport to SLurl?"`, subtitle `"External link"`
  or `"External link · <grid host>"`, body the destination
  label (`"Region (x, y, z)"`) + the grid host line when
  present + `"An external link requested an in-world
  teleport to this region and coordinates. Confirm to
  teleport now."`, Cancel (default, Esc) and Teleport
  buttons, keyboard-first. Dismiss clears the pending
  prompt without touching the session; confirm clears it
  and calls `lp_slurl_teleport`.
- An in-session external SLurl NEVER teleports without an
  explicit confirm. A SLurl received while LOGGING_OUT
  prefills the login start (§2); while CONNECTING it
  queues the prompt like CONNECTED (the trunk's branch).

## 4. Deep-link registration — Linux terms

Trunk (`MainActivity.kt` :65-66, manifest test): Android
registers `secondlife://`, `sl://`, `hop://` and
`maps.secondlife.com/secondlife/` as VIEW/BROWSABLE
intent-filters on a singleTask MainActivity. That file is
NOT copied — there is no AndroidManifest on Linux.

Linux registration is `packaging/linkpoint.desktop`:

```ini
MimeType=x-scheme-handler/secondlife;x-scheme-handler/sl;x-scheme-handler/hop;
```

Install (on a machine with the app installed, not this
VM — no desktop environment here, and the file is a
packaging artefact, not a runtime write):

```sh
desktop-file-install --dir=$HOME/.local/share/applications packaging/linkpoint.desktop
xdg-mime default linkpoint.desktop x-scheme-handler/secondlife
xdg-mime default linkpoint.desktop x-scheme-handler/sl
xdg-mime default linkpoint.desktop x-scheme-handler/hop
update-desktop-database ~/.local/share/applications
```

Verify: `xdg-mime query default x-scheme-handler/secondlife`
prints `linkpoint.desktop`, and
`xdg-open 'secondlife://Ahern/128/128/30'` launches the
app with the URL as its argument.

- The web host is NOT registered: `https:` is a generic
  scheme and Linux has no per-host handler — a
  `maps.secondlife.com` link opens in the browser, which
  may offer the app via the `secondlife://` redirect; the
  app never claims `https:`.
- Hand-off (specified, Qt-side): `main.cpp` reads the URL
  from `argv` (the `%u` in `Exec=`) and, once a session
  controller exists, routes it through the §2/§3 flow
  (disconnected -> prefill, connected -> confirm prompt).
  A second invocation while the app runs must route to the
  running instance, not start a second login — the
  single-instance hand-off is Qt-side follow-up (the
  trunk's `singleTask` launchMode is the behaviour being
  translated, not a symbol).
- The `.desktop` file is verified by inspection (grep for
  the three `x-scheme-handler/` entries + the `%u`
  `Exec=`), recorded in `docs/VERIFICATION.md` — no
  harness reads files.

## 5. Map / splash equivalents

Trunk (`MapScreen.kt` :68-81, `GridSplashPanel.kt`
:302-325): the map parses its destination string and shows
the region + float coords; the splash panel's WebView
intercepts SLurl links with `parseUrl` and hands the
destination to the login flow.

Linux (Qt 6, specified): the map widget parses its
destination field with `lp_slurl_parse` and shows the
region + float coords from the parsed destination (the
`dest.x.toFloat()` shape, not the raw string); the grid
splash panel shows the `lp_slurl_to_display_label` for the
selected destination and routes a clicked SLurl through
`lp_slurl_parse_url` into the §2/§3 flow. No new symbol
beyond the §1 formatters.

## 6. Vectors (harness S1–S10)

S1–S4 reproduce the trunk's four `ToolsTest` slurl tests
vector-for-vector: schemes + encoded names + hop hosts
(`secondlife://Welcome%20Hub/100/200/35`,
`sl://St.%20Martin%27s/64/32/28`,
`secondlife:///app/teleport/Sandbox%20Cordova/42/88/30`,
`https://maps.secondlife.com/secondlife/Bay%20City%20-%20Morton/128/64/25?title=Bay`,
`hop://grid.osgrid.org:8002/Wright%20Plaza/128/128/24`);
clamps + plain fallbacks (`300/999/5000` -> `255/255/4095`,
`-15/-1/-200` -> `0/0/0`, `"  Ahern  "` -> defaults,
`parseUrl` rejects plain regions); the twelve rejects
(empty, blank, `app/agent`, `app/chat`, bare hop, hostless
hop, wrong web host, `?next=` smuggle, `javascript:`,
`Ahern/notacoord`, five segments, `<script>`); the
kitely round trip (`127.6/64.2` -> `128/64/30`,
`uri:...` parses back identically).

S5–S10 pin the remaining trunk code paths and the Linux
surface: `slurl.com` / `www.slurl.com` / `http:` web
forms, `app/worldmap`, grid-qualified viewer SLurls
(`util.aditi.lindenlab.com` -> `aditi`,
`agni.lindenlab.com` -> `agni`), `uri:` forms (1 and 4
parts parse, 2 and 5 reject), percent/UTF-8 edges
(truncated escape, bad hex, `%FF`, `%C3%A9` non-ASCII
region), coordinate edges (`127.5` -> `128`, `1e2` ->
`100`, `0x10` / `NaN` / `Infinity` reject), the numeric
region `"128"`, trailing-slash / whitespace / uppercase
-scheme tolerance, the three formatters + their NULL /
too-small / out-of-range validation, the ten-vector
known-grid-key table (incl. case-insensitivity and the
empty-key return), the teleport verb failing honestly
(`LP_NOT_LINKED`) vs the stub, and the login composition
(SLurl -> `uri:` start string -> parse-back identical).

## 7. Traps (do not "fix" them)

- `parseUrl` rejects plain regions — an external link
  must BE a SLurl.
- Any `:` in a `parse()` input rejects it — never
  misread a URL as a region.
- Query/fragment are stripped before the scheme match
  (the `?next=` smuggle is dead).
- The region regex is ASCII-only (a percent-decoded
  non-ASCII letter fails).
- `app/` accepts `teleport`/`worldmap` ONLY.
- `hop://` requires a host.
- Five segments reject; coords clamp, never reject.
- `127.6` rounds to 128, `127.5` rounds to 128 (tie
  toward +infinity, never banker's rounding).
- z defaults to 30, never 0.
- A numeric region name (`"128"`) is legal.
- A known hop grid switches the GRID, never the login
  URL.
- An in-session external SLurl NEVER teleports without an
  explicit confirm.

## 8. Deliberately not declared / base follow-up

- No AndroidManifest / intent-filter symbol (Linux
  registration is a file, not a call).
- No WebView / link-interceptor symbol (Qt-side).
- No `lp_login_normalize_start` (base-side
  `LoginClient.normalizeStart`).
- No pending-login / pending-teleport state symbol
  (Qt-shell state, §2–§3).
- No hop-grid login-URL symbol (the matched grid key
  selects the grid; the login URL comes from the grid
  table).
- No SLurl fetch symbol (the parser is pure — no
  network, no grid lookup; the region lookup happens
  inside `lp_slurl_teleport`, as in `lp_teleport`).

BASE FOLLOW-UP (recorded, not done here — base-seed
untouched this cycle, U-67 in flight there; Session 2 flag
blocks base-seed ops): the parser lives in the Android
trunk's `core/tools/`, i.e. in shared-core territory, not
in an Android shell file. If it belongs in linkpoint-base
commonMain, that is a base-side claim (WORK-QUEUE, owned
by the base sessions) — this C contract mirrors the trunk
function-for-function so the move is mechanical, and the
Linux shell keeps calling these C names either way.

## 9. Live legs (not attempted — wait on the `.so`)

- L1 (login): type a SLurl into the LoginDialog custom
  field, watch the destination label appear, log in to
  the local OpenSim and arrive at the region/coords —
  waits on the `.so` + a live login.
- L2 (external, disconnected): `xdg-open
  'secondlife://Ahern/128/128/30'` with the app closed —
  the app opens with the custom field prefilled —
  waits on the `.so` + the installed `.desktop` file.
- L3 (external, connected): same link while logged in —
  the confirm dialog appears, Cancel does nothing,
  Teleport arrives — waits on the `.so` + a live session.
- L4 (hop grid switch): a `hop://login.kitely.com:8002/...`
  link switches the grid combo to Kitely — waits on the
  `.so` + the grid table.
- L5 (map/splash): the map and splash panel show the
  SLurl destination label and coords — waits on the `.so`
  + the Qt 6 build.
