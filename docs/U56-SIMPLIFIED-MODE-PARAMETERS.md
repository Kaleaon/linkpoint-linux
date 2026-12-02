# U-56 Simplified / onboarding mode — Linux parameters

Mirror cycle 61 (2026-12-02). Core LANDED in linkpoint-base remote
main 116c08f4f (2026-11-30; claim 6490445d, record 5b37b2754; suite
1028 → 1043), pinned field-for-field against remote main f251ca87
(ViewerMode.kt 182 lines, Login.kt firstLogin, ViewerSession.kt
viewerMode verbs). This doc is the Qt 6 CONSUMPTION of that core
surface on Linux: the shell-side menu/XUI trim, the per-account
file, the keyboard-first interaction, and the test vectors the
live leg will run. The C ABI contract is in
include/linkpoint_base.h ("Simplified / onboarding mode (U-56)");
the stub check is tools/u56_viewer_mode_harness.cpp.

## 1. What U-56 is (and is not)

Scenegate's mechanism, pinned from its own source (survey session
297, F297.1): one `Mode` setting (`simplified` / `extended`)
selecting a whole alternate XUI tree at startup
(`llappviewer.cpp:832-836`). Measured trim (F297.2): ~37% fewer
menu calls (131 vs 208) with Build and Communicate dropped
entirely, though Advanced/Develop/Admin remain. The trim also
extends beyond menus in Scenegate (its own pie menus, top info
bar, status bar, camera floater) — scope decision O297.6 is
STILL OPEN: menu trim only, or status-bar/camera-floater trim
too. This doc carries menu trim as the Linux default and records
the status-bar/camera-floater trim as a follow-up, not decided
here.

The core half is a new seam (ViewerMode enum + defaults bundle +
first-run flag), and the one core-side wire behaviour is the
`agentUpdate` far value (F297.6): the mode's draw distance MUST
flow through it or the sim keeps streaming the full set. The
shell's jobs are: own the per-account file, select the XUI tree
at startup, apply the defaults bundle's camera tuning through
the U-61 camera surface, and flip the mode through the session
verbs.

## 2. Pinned values (landing choices, not Scenegate facts)

| Value | Simplified | Extended | Source |
|---|---|---|---|
| Draw distance (agentUpdate far) | 64 m | 128 m | D56.1 — CHOSEN: half the base's far default 128f, double the official auto-tune floor 32.0. RenderFarClip is 256.0 in Scenegate AND the official viewer — no shorter draw distance is a Scenegate fact. |
| FirstPersonAvatarVisible | 1 | 0 | D56.4 — Scenegate vs official @ cf586871 |
| CameraOffsetRearView | (-2.0, 0, -0.4) | (-3.0, 0, 0.75) | D56.4 — Scenegate vs official |
| CameraOffsetScale | 1.3 | 1.0 | D56.4 — Scenegate vs official |
| Mode parse | "simplified" only | everything else | D56.2 — fails OPEN to Extended (null/empty/unknown, case-insensitive, trimmed) |
| Fresh-install default | Simplified, first_run true | — | D56.2 — parse != default |
| first_run parse | "true"/"1" true, "false"/"0" false, else true | — | D56.5 — unparseable fails safe to true |

## 3. Per-account file (shell-owned, core owns the format — D56.5)

- Path: `~/.config/linkpoint/<account>/viewer-mode` (the
  per-account XDG directory; `<account>` is the login name
  as stored by the login screen, same layout as the U-51
  blacklist file). The shell creates the directory on first
  login; the file name `viewer-mode` is this shell's choice
  (the base pins only the FORMAT, not the file name).
- Format (`linkpoint-viewer-mode v1`):
  ```
  # linkpoint-viewer-mode v1
  mode=simplified
  first_run=false
  ```
  `#` comments, blank lines and unknown keys are ignored; an
  unknown or missing `mode` line parses fail-open to Extended;
  an unparseable `first_run` value fails safe to true. The
  shell NEVER invents a mode line: a missing file means a
  fresh install (Simplified, first run pending), and the shell
  passes NULL to `lp_viewer_mode_load` in that case.
- The shell writes the file after every mode change and after
  the first-run flag clears (from `lp_viewer_mode_text`).
  Password is never stored in or near this file.

## 4. Qt 6 consumption

### 4.1 Menu / XUI trim (the shell-side half)

- At startup the shell reads the mode and selects the menu
  tree BEFORE the main window shows: Simplified builds the
  trimmed tree, Extended the full tree. The trim is a whole
  alternate QMenuBar/QToolBar layout, not visibility flags on
  the full tree (Scenegate's mechanism is a whole alternate
  XUI tree; there is no mode branching in its menu builder).
- Simplified top-level menus: Me, World, Advanced, Help,
  Develop, Admin. Build and Communicate are DROPPED ENTIRELY
  (not hidden, not disabled — not built). Advanced/Develop/
  Admin REMAIN (their contents presumably differ; not diffed
  in the survey — the Linux shell keeps their full contents
  until a later chunk diffs them).
- Simplified toolbar: the trimmed button set only (Build /
  Communicate buttons are not built). The exact simplified
  button list is a follow-up: Scenegate's simplified
  `menu_viewer.xml` is the reference, not a copy — Linux
  buttons are Qt 6 widgets, not XUI.
- Status bar and camera floater: NOT trimmed in this chunk
  (O297.6 open — menu trim only, carried as the default).
  Scenegate ships its own simplified `panel_status_bar.xml`
  and `floater_camera.xml`; whether Linux follows is a later
  decision, recorded not decided here.

### 4.2 Mode change

- The user flips the mode in Settings → Interface → Mode
  (a two-option control: Simplified / Extended; the setting
  is labelled with what it does — "fewer menus, shorter draw
  distance" vs "full menus, full draw distance" — never with
  a bare code name).
- The flip calls `lp_viewer_mode_set` immediately: when
  connected and the mode actually changed, an AgentUpdate
  goes out at once at the new mode's draw distance (D56.6),
  and the shell persists the new state with
  `lp_viewer_mode_text`. The far value re-sends at once; the
  XUI tree does NOT rebuild live.
- RESTART (open at landing, carried as the default):
  Scenegate selects the XUI tree at startup, so a mode change
  takes effect on the menu/toolbar at the NEXT LAUNCH. The
  shell tells the user so on flip ("Menus change at next
  launch; draw distance changed now"). If a later chunk
  rebuilds the menu bar live, this doc is updated — the
  restart rule is a shell decision, not a base verb, and no
  restart symbol is declared.

### 4.3 First run / onboarding

- On a fresh install (no mode file) the shell starts
  Simplified with the first-run flag pending, and shows the
  onboarding once: a short first-run panel (what Simplified
  mode is, where the full mode lives, how to flip it).
- The flag clears after the first successful login
  (`lp_viewer_mode_clear_first_run`, mirroring
  `FirstLoginThisInstall`); the mode stays Simplified until
  the user flips it — clearing first-run never changes the
  mode. The shell persists the cleared flag with
  `lp_viewer_mode_text`.
- `first_login` (the grid's "first login ever for this
  account", `lp_login_first_login`) is a DIFFERENT flag and is
  NEVER conflated with first-run: it is per-login (reset on
  disconnect), it is -1 (unknown) on OpenSim because OpenSim
  does not send it, and the shell uses it only to decide
  whether to show grid-side first-login content (e.g. the
  U-64 join flow's handoff), never to decide onboarding.
  U-64 is U-56's front door: LoginResult.firstLogin is the
  grid flag, NOT the install first-run flag.

### 4.4 Camera tuning (data, not a model — D56.4)

- The shell applies the defaults bundle's camera tuning
  through its own U-61 camera surface on login and on mode
  flip: `firstPersonAvatarVisible`, `cameraOffsetRearView`,
  `cameraOffsetScale`. There is no camera-model symbol in
  the core, and no first-person DEFAULT camera mode is set
  here — that default is U-61's work (F297.4).
- The first-person default itself is NOT faked: the bundle
  carries only the tuning the shell applies.

### 4.5 Linux parameters (every cycle)

- Resizable desktop window; the mode panel and the Settings
  mode control are keyboard-first (Tab / Enter / Esc); the
  mode flip is a plain control, never a gesture.
- XDG config: `~/.config/linkpoint/` (per-account
  `viewer-mode` file, §3). Window geometry under the same
  root, per the established Linux layout.
- Password never stored. Per-install device id hashed by
  the base (login contract, unchanged).

## 5. Test vectors (for the live leg)

- T1 Fresh install: no mode file → Simplified, first_run
  true, AgentUpdate far 64 m.
- T2 First login clears first-run: after a successful login,
  `lp_viewer_mode_get` shows first_run false, mode still
  Simplified; the file round-trips `first_run=false`.
- T3 Flip to Extended while connected: AgentUpdate re-sent
  at once with far 128 m; the file round-trips
  `mode=extended`; menus change at next launch.
- T4 Flip back to Simplified: far 64 m at once.
- T5 Corrupt file (`mode=basic`): parses fail-open to
  Extended; `first_run=maybe` fails safe to true.
- T6 Missing mode line: Extended; missing first_run line:
  true.
- T7 `first_login` vs first-run: on the local OpenSim,
  `lp_login_first_login` is -1 (grid sends nothing) while
  first_run clears on login — the two flags move
  independently.
- T8 Restart: after a flip to Extended and a relaunch, the
  full menu tree is built (Build + Communicate present);
  after a flip to Simplified and a relaunch, they are absent.
- T9 Camera tuning: on flip, the U-61 camera surface
  receives the mode's offset/scale/visibility values
  (Simplified (-2.0, 0, -0.4) / 1.3 / visible; Extended
  (-3.0, 0, 0.75) / 1.0 / hidden).

## 6. Live legs (pending the .so + Qt 6)

- L1 T1–T2 vs the local OpenSim (production login as
  Linkpoint Tester): fresh install Simplified, first-run
  cleared on login, far 64 m.
- L2 T3–T4: mode flips re-send AgentUpdate with the new far
  from the live circuit (64 / 128 / 64).
- L3 T5–T6: corrupt-file behaviour against the real
  per-account file in `~/.config/linkpoint/`.
- L4 T7: `first_login` surfaces as -1 on OpenSim; the parse
  half rests on the base's LoginTest unit test, not on a
  live grid that sends it.
- L5 T8–T9: menu-tree selection at startup + camera tuning
  application, on a Qt 6 machine (no Qt 6 on this VM).

## 7. Decisions (D-U56-L*)

- D-U56-L1 — The per-account file lives at
  `~/.config/linkpoint/<account>/viewer-mode`. The base pins
  only the format; the file NAME and directory are this
  shell's choice (U-51 blacklist precedent).
- D-U56-L2 — Menu trim only in this chunk (O297.6 carried as
  the default, not decided): status-bar/camera-floater trim
  is a follow-up.
- D-U56-L3 — Mode change takes effect on the menu/toolbar at
  the next launch (Scenegate: yes, at startup); the far value
  changes at once. The shell says so on flip.
- D-U56-L4 — Advanced/Develop/Admin keep their full contents
  in Simplified until a later chunk diffs Scenegate's
  simplified menu contents.

## 8. Gaps (G-U56-L*)

- G-U56-L1 — Simplified toolbar button list unpinned (follow
  Scenegate's simplified `menu_viewer.xml` as reference, do
  not copy it — Qt 6 widgets, not XUI).
- G-U56-L2 — Simplified Advanced/Develop/Admin menu contents
  undiffed (survey did not diff them).
- G-U56-L3 — Status-bar/camera-floater trim scope is OPEN
  (O297.6); this chunk carries menu-only.
- G-U56-L4 — Whether a mode change needs a restart is OPEN
  at landing (O297.5's sibling); carried as "yes, at
  startup" per Scenegate, D-U56-L3.
- G-U56-L5 — `setMenuMode` body unpinned (O297.5): the
  XUI-subdir resolution step is inferred from the
  `simplified/` directory + the `llappviewer.cpp:833-834`
  call site, not observed.
- G-U56-L6 — The `first_login` parse half rests on the base's
  unit + session tests; no live grid in reach sends it
  (OpenSim does not).

## 9. Deliberately NOT declared (header §U-56)

- No camera-model symbol (D56.4); no menu-trim / XUI symbol
  (shell-side Qt 6 consumption, §4.1); no restart symbol
  (shell decision, D-U56-L3); no settings-store symbol (the
  base has no settings store — the file is shell-owned);
  no draw-distance-override symbol here (the override lives
  on the U-57 surface — the U-56 section reports the mode's
  far only); no first-run setter (the flag is only ever
  cleared, by connect()); no mode auto-derive symbol (mode
  is shell-set, never derived).
