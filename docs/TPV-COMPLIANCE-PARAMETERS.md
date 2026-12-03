# TPV 3-gap fix — Linux parameters

Mirror cycle 110 (Dec 3, 2026). The TPV Directory 3-gap fix,
landed in Kaleaon/Linkpoint-Android remote main 41e8d244 (parent
e32ae6d3; commit 7b35d2b, 7 files +149/−11) + follow-up 7d63ca88
(full sha 7d63ca8866496bdad2d3310f23c0bf5748b45fd0, Login.kt only).
TPV Directory application filed Dec 3, 12:09 CST as
secondlife/third-party-viewers#29. The three gaps: (1) the login
sent a hardcoded "2.0.0" as the version instead of the real build
version, (2) the login asserted `agree_to_tos` (and
`read_critical`) without ever showing the user the grid's Terms
of Service, (3) the app nowhere disclosed it is not Linden Lab /
not the official viewer.

Source of truth (read-only): the Android trunk at 7d63ca88 —
`core/.../login/Login.kt` (LoginRequest.viewerVersion /
tosAccepted / criticalRead, Grid.termsUrl, buildParams,
describeFailure), `core/.../ViewerIdentity.kt`,
`viewer/data/Prefs.kt` (tosAccepted / setTosAccepted),
`viewer/ui/LoginScreen.kt` (ToS link + checkbox + disclosure),
`viewer/ui/MoreScreens.kt` (disclosure in Settings/About),
`viewer/ViewerHost.kt` (host-side enforcement + critical-message
seen-grid tracking), `test/.../LoginTest.kt` (ToS-gate + build
version tests). The Android leg's parity spec
(MIRROR-C110-ANDROID-SPEC.md) did not exist when this cycle
started; this doc is pinned from the Android code directly.

## §1 Real build version at login

- `LpLoginRequest.viewer_version` carries the shell's REAL
  stamped build version. Linux source: the CMake project version
  as stamped by CI/packaging for Kaleaon/linkpoint-linux
  (`project(linkpoint-linux VERSION ...)` in CMakeLists.txt) —
  the value the build system stamps into the binary, never a
  literal typed into a source file.
- The base sends `version` = the effective version and
  `viewer_digest` = md5Hex("Linkpoint Viewer <version>").
  `lp_login_effective_version` is the buildParams rule, pure:
  trim, take 32 chars, empty/NULL → the base's
  ViewerIdentity.VERSION fallback ("2.0.0", pinned from
  base-seed read-only). The fallback exists only so a caller
  that genuinely has no build version still logs in — it is
  never a version a shell ships.
- The 32-char cap is applied AFTER trimming, not before
  (LoginTest: `"  "` → fallback; `"2.0.0.68"` → `"2.0.0.68"`).
- Qt 6 consumption: SessionController fills `viewer_version`
  from the stamped build version when it builds the
  LpLoginRequest (follow-up for a machine with Qt 6 — the Qt
  sources are untouched this cycle; see §6). The About surface
  shows the same stamped version, so what login sends and what
  the user sees agree.

## §2 Test vectors (transcribed from LoginTest.kt)

Tos gate (`tosIsNotAssertedWithoutExplicitAcceptance`):
- `buildParams(req)` with defaults → `agree_to_tos` false,
  `read_critical` false.
- `buildParams(req.copy(tosAccepted = true, criticalRead = true))`
  → both true.

Build version (`loginVersionReflectsTheBuildVersion`):
- `buildParams(req)["version"]` == ViewerIdentity.VERSION
  (the fallback — the default request carries no build version).
- `req.copy(viewerVersion = "2.0.0.68")` → `version` "2.0.0.68",
  `viewer_digest` == md5Hex("Linkpoint Viewer 2.0.0.68").
- `req.copy(viewerVersion = "  ")` → `version` ==
  ViewerIdentity.VERSION.

Linux harness (tools/tpv_harness.cpp, T2) reproduces these
through `lp_login_effective_version`, plus the 40-char →
32-char truncation, the exactly-32-char identity, and the
small-buffer / NULL-out error cases. The digest itself is
computed inside the base — no symbol is declared for it here.

## §3 In-app ToS acceptance gate (Linux parameters)

The gate is enforced twice, as on Android:

1. **Login dialog (Qt 6, follow-up — specified here, not yet
   built).** Above the Log in button, in Tab order after the
   start-location control:
   - A ToS link row: when `lp_grid_terms_url(grid_key)` is
     non-empty, a "Read the <grid label> Terms of Service" link
     (opens the URL in the system browser); when empty, the
     fallback line "Before logging in, read the Terms of Service
     published by <grid> on its website."
   - A checkbox "I agree to the Terms of Service of the grid I'm
     logging into" — keyboard-first (Tab-reachable, Space
     toggles), checked state persisted per grid on change.
   - The Log in button is DISABLED until the box is ticked for
     the currently selected grid (in addition to the existing
     name/password/start conditions). Enter does not submit while
     it is disabled.
   - Switching grids re-reads that grid's acceptance key — the
     dialog never shows Agni's acceptance while Aditi is
     selected.
2. **Session controller (Qt 6, follow-up).** `SessionController`
   refuses to start a login with `tos_accepted == 0`, showing
   "Please read and accept <grid>'s Terms of Service on the login
   screen before logging in." — the ViewerHost rule, translated.
   The base then asserts `agree_to_tos` only from
   `LpLoginRequest.tos_accepted`, and `read_critical` only from
   `critical_read`. Neither is ever hardcoded anywhere in the
   chain.

Persistence (shell-side, no `lp_` symbol by design):
- QSettings ("Linkpoint" / "Linkpoint Viewer"), key
  `tos/tos_accepted_<gridKey>`, bool, default false.
  XDG file: `~/.config/linkpoint/linkpoint.conf` — the same
  store as the remembered grid/username/device id.
- Keyed by the grid KEY (`agni`, `aditi`, `osgrid`, `kitely`,
  `local`, or a custom grid's key), never by label or login URL.
- A blank grid key is NEVER accepted: the lookup returns false
  and a set for a blank key is a no-op (the Prefs.kt rule,
  verbatim).
- Acceptance is sticky per grid across restarts, but unchecking
  clears it.
- `critical_read` is NOT persisted: an in-memory, per-session
  record of the grid whose critical message was actually shown
  (ViewerHost's `criticalMessageSeenGridKey`). A new session
  starts with no grid marked; a `critical` login refusal marks
  its grid only after its message has actually been displayed to
  the user (the LoginUi.Failed surface), so the next attempt for
  that grid may honestly assert `read_critical`.

Deliberately NOT declared: no ToS-persistence `lp_` symbol (the
store is the shell's QSettings, exactly as Android keeps it in
Prefs — the base cannot supply a shell's settings store); no
"force accept" / "accept all grids" symbol; no symbol that opens
the ToS URL (the shell opens it in the system browser); no
critical-message persistence symbol.

## §4 Not-Linden-Lab disclosure (Linux parameters)

- Wording (verbatim from the Android login screen and
  Settings/About header — the same wording as the README;
  `LP_NOT_LINDEN_LAB_DISCLOSURE` in the header):
  "Linkpoint is an open-source third-party viewer. It is not
  made by, affiliated with, or endorsed by Linden Lab. Second
  Life is a trademark of Linden Lab."
- Shown on the login dialog (below the Log in button, same
  small-label style as the other login footnotes) AND in the
  Settings/About header. Both surfaces, not one — the Android
  fix put it in both places and the Linux shell does the same.
- It is a string constant, not a symbol: the shell displays it,
  the base never sends it anywhere. Do not paraphrase it and do
  not shorten it — the wording is the compliance text.

## §5 The REASONS null-check lesson (7d63ca88)

- 41e8d244's critical-message branch dereferenced
  `known.second` on the nullable `REASONS[reason]` lookup — a
  hard compile error that failed every CI/Publish job on
  41e8d244 and on the C-caustics head built on it (Publish
  #69/#70, CI #46/#47, all at their Gradle test/build step).
  7d63ca88 added `known != null` to the condition, enabling the
  smart cast; behaviour is unchanged (REASONS contains
  "critical", so the branch is taken exactly when it was before).
  v2.0.0.71 is live on 7d63ca88.
- The C rule, in `lp_login_describe_failure`: the REASONS table
  lookup is NULLABLE. The critical-message branch is taken only
  when reason == "critical" AND the lookup hit AND the grid
  message is non-blank. The stub's implementation already guards
  its table pointer this way.
- Cycle-110 audit of the stub surface for the same shape: the
  only table lookup in `tools/linkpoint_base_stub.cpp` is the
  `kLoginReasons` table, null-guarded at every use; every other
  `.find(` in the stub is a `std::string::find` guarded by
  `!= std::string::npos`, and every `out` pointer is null-checked
  before being written. No other nullable-lookup dereference
  exists. Any future lookup added to this surface must carry the
  same guard — a lookup result is never dereferenced bare.

## §6 What remains (honest, not faked)

- **Qt 6 build** (no Qt 6 on this VM): the dialog + controller
  wiring in §1/§3/§4 (SessionController fills `viewer_version`
  / `tos_accepted` / `critical_read`; LoginDialog gains the ToS
  link + checkbox + disclosure label; About gains the
  disclosure) is SPECIFIED here, not landed — the Qt sources
  are untouched this cycle because they cannot be
  compile-verified on this VM, and an unverified Qt edit is
  worse than a specified one.
- **Base C ABI export** (no @CName exports yet): `lp_grid_terms_url`
  and `lp_login_effective_version` are target-contract symbols
  until the export lands.
- **Base follow-ups** (base sessions' work, not this repo's):
  - BF-TPV-1: base-seed `buildParams` (read-only,
    `login/Login.kt` :209-217 as read this cycle) STILL hardcodes
    `version` = ViewerIdentity.VERSION, `viewer_digest` =
    md5Hex(ViewerIdentity.IDENTITY), `agree_to_tos` = true and
    `read_critical` = true; its LoginRequest has no
    viewerVersion / tosAccepted / criticalRead fields and its
    Grid has no termsUrl. Until BF-TPV-1 lands, the base half of
    this fix does not exist.
  - BF-TPV-2: the base C ABI export itself — the standing
    catch-up item for the whole header.
- **Live legs** (wait on the .so + Qt 6 + a live session):
  L-TPV-1 login sends the stamped build version and the digest
  matches it; L-TPV-2 ToS gate blocks login until accepted,
  per-grid, across restarts, and unchecking clears it;
  L-TPV-3 critical refusal surfaces the grid text and the retry
  asserts `read_critical` only after it was shown; L-TPV-4 the
  disclosure is visible on the login dialog and in About.
