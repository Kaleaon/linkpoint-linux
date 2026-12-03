# Linux parameters honoured by the linkpoint-linux shell

The shell re-expresses the shared login behaviour in Linux desktop
parameters — a translation, never a copy of another platform's shell
(Joe's different-parameters rule, Nov 30, 2026).

## Window and input
- **Resizable desktop window.** The login dialog is a 480×360 minimum
  window the user can resize; the main window defaults to 1280×800
  and is user-resizable. No fixed phone/tablet form factor, no safe
  areas, no notch handling — those are iOS parameters, not Linux ones.
- **Keyboard-first.** Full Tab order (grid → name → password → start
  → Log in), Enter submits, Esc closes. The password field submits on
  Return. Nothing in the flow requires a pointer.
- **Mouse-driven where used.** Standard Qt Widgets controls; no
  touch gestures, no long-press (there is none on this desktop).

## Files and configuration (XDG Base Directory)
- Config: `~/.config/linkpoint/linkpoint.conf` via QSettings
  (`Linkpoint` / `Linkpoint Viewer`) — remembered grid, username,
  start location, per-install device id.
- The **password is never stored**: typed every login, held only for
  the duration of the attempt.
- The per-install device id is a random UUID created on first run; the
  base hashes it into the `id0` / `mac` login fields and never sends
  it raw (LoginRequest.deviceId contract).
- Cache/data dirs (`~/.cache/linkpoint`, `~/.local/share/linkpoint`)
  are reserved for later milestones (textures, inventory cache); no
  files are written beside the binary and nothing is written into the
  repo tree at runtime. (Cycle 75: `~/.cache/linkpoint/` is now the
  streaming-cache root — five buckets, per-account subdirs, 2 GiB
  default cap; see docs/CACHE-PARAMETERS.md. Credentials are never
  cached; no cache key is ever built from a password or session key.)
  (Cycle 76: `~/.cache/linkpoint/updates/` is the self-update
  download dir; update prefs live in QSettings (`update/skipped_tag`,
  `update/last_check_ms`) and the releases endpoint is the
  per-platform `Kaleaon/linkpoint-linux` one, never Android's; the
  Linux installable-asset suffix and installer hand-off mechanism
  are UNPINNED — see docs/U76-SELF-UPDATE-PARAMETERS.md §4–§5.)
  (Cycle 78: per-account `# linkpoint-input-config v1` text file
  under `~/.config/linkpoint/` holds the world key/gamepad
  bindings (`v=1` serialisation — the full defaults are 1248
  bytes, callers must allow at least 2048; see
  docs/WORLD-HUD-A11Y-PARAMETERS.md §3.)

## Platform strings
- `LoginRequest.platform` is `"Linux"` — never the base default
  `"Android"` (the base's MESSAGE-DIGEST-SEAM-DESIGN §8 warning: the
  default must not be carried to other platforms verbatim).
- `platformVersion` is the distro string from `/etc/os-release`
  `PRETTY_NAME` (e.g. `Ubuntu 24.04`), falling back to `"Linux"`.

## Login behaviour (shared, from linkpoint-base LoginClient)
- One name field: `"First Last"`; the base splits on space, dot or
  underscore and a lone name becomes `"Resident"`.
- Password hashing happens inside the base: `"$1$"` + MD5 hex, with
  the 16-character truncation applied ONLY for Second Life login
  servers — OpenSim passwords longer than 16 characters are hashed
  whole, or the grid rejects them with reason `"key"`.
- Start location: `"last"`, `"home"`, or a custom region /
  SLurl (`"uri:Region&x&y&z"`, validated by the base) — the
  custom mode is specified in `docs/SLURL-PARAMETERS.md` §2
  (cycle 74); the dialog's custom field is the follow-up
  when Qt 6 exists.
- Errors are shown verbatim from the base's LoginFailure codes
  (`bad_credentials`, `mfa_required`, `already_logged_in`, …); the
  shell never invents a reason. A `critical` refusal surfaces the
  grid's own message verbatim after the label ("The grid has a
  critical message that must be read before logging in: <grid
  text>") — see docs/TPV-COMPLIANCE-PARAMETERS.md §5.
- TPV compliance (cycle 110): the login sends the shell's REAL
  stamped build version, never a hardcoded "2.0.0"
  (`LpLoginRequest.viewer_version`); the login dialog presents
  the grid's Terms of Service (link from
  `lp_grid_terms_url`, Agni/Aditi → Linden Lab's Second Life
  terms) with an explicit acceptance checkbox, per-grid persisted
  in QSettings (`tos/tos_accepted_<gridKey>`, default false), and
  the Log in button stays disabled until it is ticked for the
  selected grid — `agree_to_tos` / `read_critical` are asserted
  only from the user's actual acceptance / reading, never
  hardcoded; the login dialog and the About surface both carry
  the not-Linden-Lab disclosure verbatim ("Linkpoint is an
  open-source third-party viewer. It is not made by, affiliated
  with, or endorsed by Linden Lab. Second Life is a trademark of
  Linden Lab."). Full parameters:
  docs/TPV-COMPLIANCE-PARAMETERS.md. The Qt 6 wiring is a
  follow-up for a machine with Qt 6.
- `lp_login` blocks on the grid, so it runs on a worker thread
  (QtConcurrent); the UI never freezes during login.
- Logout goes through `SessionController::logout()` → base
  `lp_logout()` → state cleared, and only then is any widget hidden
  or destroyed — the teardown order that avoids the Windows 6.0.0
  logout crash shape (render/network objects used after their owner
  is gone).

## Rendering (next milestone, not this one)
- Filament on Vulkan for the 3D view, once the login milestone is
  proven. The login screen itself is Qt Widgets and needs no
  renderer. Filament is not bundled or downloaded by this cycle
  (disk is at the 55 GB floor; the Filament 1.81.0 install already on
  this VM at `~/workspace/tools/filament/v1.81.0/` is the candidate
  when the 3D view lands).
