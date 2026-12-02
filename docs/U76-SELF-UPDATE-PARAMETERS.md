# U76 — Self-update parameters (mirror cycle 76, Dec 2, 2026)

Self-update: the "Update available" popup with download + installer
hand-off, landed on Linkpoint-Android remote main
[93fcd098](https://github.com/Kaleaon/Linkpoint-Android/commit/93fcd09888888f606d29c0dcd32197221a9848db)
(2026-12-02T20:42:45Z; parent `ccfab4bf`, tree `c6e3c276`).
PR #8's merge (`c5522739`, URL→URI refactor) touched none of the
update files — all six blob SHAs are identical in both trees.

Trunk surface (blobs SHA-verified on decode via
`~/workspace/linkpoint-repos-work/gh.py`):

| File | Blob |
| ---- | ---- |
| `update/UpdateInfo.kt` | `4f64b67974dea89a70aae5532615978130de8b33` |
| `update/UpdateChecker.kt` | `902a4171345dad223226ffa7d073eb78fa3a86cc` |
| `update/UpdateController.kt` | `08085c57e3a2549ff1f97fa07224e7436961bf57` |
| `update/UpdateGate.kt` | `9c8aa89814ab06b0185ac14ec0054987f7f8ba37` |
| `update/UpdateInstaller.kt` | `065dcfb561631e3dae6b15efd884af4461f41a25` |
| `update/UpdateInfoTest.kt` | `8c882d90b676ccfa6300b721bda302570500a744` |
| `data/Prefs.kt` (update hunks only) | `748f276357721d6068374d1242a1b3d5716e4923` |

C contract: `include/linkpoint_base.h` § SELF-UPDATE (freeze +21
PROPOSED-ONLY). Vectors: `tools/cycle76_harness.cpp` (U1–U11,
123 checks). This doc is the Linux consumption spec.

## 1. The trunk model

- **Release** (`ReleaseInfo`): `tag` (`"v2.0.0.15"`), human name
  (or null), publish `run` parsed from the tag, and the installable
  asset — the first asset whose name ends in `.apk`
  (case-insensitive), or null.
- **Asset** (`ReleaseAsset`): `name`, `browser_download_url`,
  `sizeBytes` (-1 when the payload carried none), `sha256`
  (lower-case hex from the asset's `digest` field
  `"sha256:<hex>"`, null when absent).
- **Run rules** (`runFromVersion` / `installedRun`): a leading
  `v`/`V` is optional; the run is the last dotted component.
  `installedRun` takes a full CI stamp (`2.0.0.<run>`, i.e. a
  versionName with >= 3 dots) when present, else
  `versionCode - 1000` when `versionCode >= 1000`, else 0. A
  plain local build (name `"2.0.0"`, code 1) is run 0, so every
  published release counts as newer.
- **Availability** (`isUpdateAvailable`): offered iff the release
  run is strictly newer than the installed run, the release
  carries an installable asset, and the user has not skipped
  exactly this tag. A newer release has a different tag, so a
  skip never hides future releases.
- **Parse** (`parseReleaseJson`): `GET .../releases/latest`
  payload. Returns null on ANY malformed input — a bad payload
  reads as "no update", never a crash. Assets with a blank name
  or blank `browser_download_url` are skipped.
- **Check** (`UpdateChecker.fetchLatest`): OkHttp GET on the
  releases endpoint, `User-Agent: Linkpoint-Android/<version>
  (self-update check)`, `Accept: application/vnd.github+json`.
  Non-2xx, empty body, or unparsable body all read as null.
- **Download** (`UpdateChecker.download`): streams to
  `cacheDir/updates/<asset name>` with `(downloaded, total)`
  progress; verifies the byte count against the API-reported
  size (when known) and the SHA-256 digest (when provided); on
  any mismatch the partial file is deleted and the result is a
  failure.
- **Controller** (`UpdateController`): states Idle / Checking /
  UpToDate / Available / Downloading / NeedsInstallPermission /
  Failed. `checkAuto` once per launch, throttled to one network
  hit per 6 h (`AUTO_CHECK_INTERVAL_MS = 21600000`), fully
  silent (offline, rate-limited, skipped releases change
  nothing). `checkManual` from Settings ignores the throttle
  and the skip list and reports UpToDate or plain-language
  Failed. `skip` records the tag; `dismiss` ("Later") closes
  without recording; `retry` re-downloads when the failure had
  a release, else re-checks. Downloads are not dismissible
  while in flight.
- **Gate dialog** (`UpdateGate`): "Update available" —
  `Linkpoint <tag> is ready to install.` + release name when
  it differs from the tag + `You're on v<current>. The new build
  downloads from the project's GitHub releases and installs
  over this one — your settings are kept.` Buttons: **Update
  now** / **Skip this version** / **Later**. Downloading shows
  a progress bar + `"<percent>% of Linkpoint <tag>"` (or an
  indeterminate bar when the total is unknown). Failure shows
  the plain-language message with **Retry** / **Dismiss**.
- **Settings row** (`UpdateSettingsRow`): "Check for updates"
  button (disabled while Checking/Downloading) + inline
  "Checking for updates…" / "You're on the latest version —
  v<version>" line. An available update surfaces through the
  popup, not the row.
- **Installer** (`UpdateInstaller`): hands the downloaded APK
  to the system installer via the app's FileProvider
  (authority `<package>.files`, the same one the bug-report
  share flow uses); when Android's per-app install grant is
  missing, the controller goes to NeedsInstallPermission and
  routes the user to the "Install unknown apps" settings
  screen, then retries on return. All published builds share
  one signing key, so the installer offers an in-place update.
- **Prefs** (`Prefs.kt`): `update_skipped_tag` (key
  `"update_skipped_tag"`, default `""`) and
  `update_last_check_ms` (key `"update_last_check_ms"`,
  default `0`).

## 2. What the trunk's test proves (UpdateInfoTest)

20 tests, all reproduced in the C harness (U1/U2/U4/U5/U6/U8):

- `runFromVersion`: `v2.0.0.15`→15, `2.0.0.15`→15,
  `2.0.0.007`→7; null for null / `""` / `"v"` / `"garbage"` /
  `"v2.0.0.x"` / `"2.0.0."`.
- `installedRun`: CI stamp wins (`2.0.0.15`/1015→15,
  `v2.0.0.11`/1011→11); falls back to code−1000 (null/1015→15,
  `"unparseable"`/1007→7, `"2.0.0"`/1015→15); dev build is 0
  (`"2.0.0"`/1, null/1, null/999).
- `selectApkAsset`: first `.apk` among other assets;
  case-insensitive, first wins (`A.APK` before `B.apk`); null
  for no `.apk` / empty list.
- `isUpdateAvailable`: newer→yes, equal/older→no, skipped
  exact tag→no, newer tag past the skip→yes, no apk→no, no
  run (`"nightly"`)→no, dev build sees every release→yes.
- `parseReleaseJson`: realistic v2.0.0.15 payload (tag, name,
  run 15, apk name/size 45927654/sha256/download URL all
  pinned); no-digest payload→null checksum; no-apk
  payload→release with no apk, not an update; malformed
  payloads (`"not json"`, `""`, `{}`, no-tag) → null.
- Downloading state: 25/200 → fraction 0.125, percent 12;
  unknown total (-1) → fraction 0, percent 0.

The controller, gate, and installer have no unit test in the
trunk; their rules are pinned from the source (U7/U9/U10/U11).

## 3. Linux translation — version rule

`lp_update_installed_run` is the trunk rule verbatim; only the
INPUTS change. The Linux shell supplies:

- `version_name`: the installed package version string (from
  the package metadata / CMake project version). Local dev
  builds report the bare version (e.g. `"0.1.0"` — 2 dots, so
  the fallback applies, exactly like the trunk's `"2.0.0"`).
- `version_code`: the installed build number — **0 for local
  builds** unless Linux CI adopts the same `1000 + <run>`
  stamp as Android CI. No Linux CI stamp exists yet, so local
  builds are run 0 today and every published Linux release
  counts as newer — the same dev-build behaviour as the
  trunk.

If Linux CI later stamps `2.0.0.<run>` version names (the
recommended scheme, so the shared rule holds unchanged), the
name branch takes over with no contract change. The C
contract is tag-agnostic: it only needs the last dotted
component to be numeric.

## 4. Linux translation — asset type (OPEN, not invented)

The trunk hardcodes `.apk`. Linux does NOT copy that: the C
selector takes the suffix as a parameter
(`lp_update_select_asset`, `lp_update_parse_release_json`),
and the shell passes the suffix of the format its release
pipeline publishes.

**No Linux asset suffix is pinned in this cycle.** No Linux
release exists yet and no packaging format is decided.
Candidates — `.AppImage`, `.deb`, `.tar.gz` — are candidates,
not a decision. The first Linux release pipeline decision
pins the suffix (and the C harness already proves the
mechanism: the same payload yields an asset for `".apk"` and
none for `".AppImage"`, U6; the suffix matcher itself is
pinned case-insensitive, first-wins, U4).

The releases endpoint IS pinned: `lp_update_latest_url`
returns
`https://api.github.com/repos/Kaleaon/linkpoint-linux/releases/latest`
— the per-platform URL, NEVER Android's (U10 checks the URL
names `linkpoint-linux` and not `Linkpoint-Android`).

## 5. Linux translation — installer hand-off (OPEN, not invented)

There is **no C symbol for any Android-only mechanism**: no
FileProvider, no `REQUEST_INSTALL_PACKAGES`, no per-app
install-permission detour, no unknown-sources settings
intent. There is **no `NeedsInstallPermission` state** in
`LpUpdateUiState` — that state exists only for Android's
per-app install grant (U9 pins that state value 6 is
unknown).

`lp_update_install_handoff(path)` is declared as the single
hand-off verb and fails `LP_NOT_LINKED` in the stub. What the
Linux shell will do with a verified download is a later
decision, NOT made here. The candidates, in no order:

- hand the file to the system package manager
  (e.g. `dpkg -i` / distro installer — needs a privilege
  escalation path that does not exist yet);
- run a bundled installer script;
- replace the running AppImage in place;
- open the download in the file manager and let the user
  install it.

Until the packaging format (§4) and the hand-off are
decided, the flow ends at a verified download under
`~/.cache/linkpoint/updates/` with the dialog telling the
user where the file is. No mechanism is invented here.

## 6. Linux parameters — Qt 6 consumption (specified, not built)

No Qt 6 on this VM — the widgets below are specified, not
built. When Qt 6 lands, they follow the Linux parameters
(`docs/LINUX-PARAMETERS.md`): resizable desktop window,
keyboard-first Tab/Enter/Esc, XDG config, password never
stored.

- **Update dialog** (`QDialog`, modal, resizable): title
  "Update available"; body `Linkpoint <tag> is ready to
  install.` + release name when it differs from the tag +
  `You're on v<current>. The new build downloads from the
  project's GitHub releases and installs over this one —
  your settings are kept.` Buttons, Tab order left to right:
  **Update now** (default, Enter), **Skip this version**,
  **Later** (Esc = Later, never Skip — Esc must never record
  a skip). Test tags mirror the trunk's: `update_now_button`,
  `update_skip_button`, `update_later_button`,
  `update_available_dialog`.
- **Downloading dialog** (modal, not dismissible while in
  flight): title "Downloading update"; `QProgressBar` with
  percent label `"<percent>% of Linkpoint <tag>"`, or an
  indeterminate bar when the total is unknown; a disabled
  "Please wait" button. Esc does nothing while downloading
  (the trunk's `onDismissRequest` is a no-op in this state).
- **Failed dialog**: title "Update failed"; the
  plain-language message in the error colour; **Retry** /
  **Dismiss**.
- **Settings row** (Settings → General, or the About page —
  placement follows the Settings layout when it lands):
  "Check for updates" button (disabled while Checking /
  Downloading) + inline status line ("Checking for
  updates…" / "You're on the latest version — v<version>").
  The manual check ignores the throttle and the skip list.
- **State machine** (Qt shell owns it; the C contract
  supplies the pure rules): Idle → Checking → UpToDate /
  Available → Downloading → (hand-off) Idle, or Failed →
  Retry. `checkAuto` runs once per launch from the main
  window's show event (the trunk's `LaunchedEffect(Unit)`),
  never at login, never while a download is in flight.
- **Prefs** (QSettings, `~/.config/linkpoint/linkpoint.conf`):
  `update/skipped_tag` (default `""`),
  `update/last_check_ms` (default `0`). App-level, not
  per-account — the same keys the trunk stores in
  SharedPreferences, translated to QSettings paths.
- **Downloads**: `~/.cache/linkpoint/updates/<asset name>`
  (the trunk's `cacheDir/updates` equivalent; XDG cache
  root per `docs/CACHE-PARAMETERS.md`). The directory is
  created on first download; a failed verification deletes
  the partial file, exactly as the trunk's `.onFailure`
  delete does.
- **User-Agent**: `Linkpoint-Linux/<version> (self-update
  check)` — the platform name in the agent string is Linux,
  never Android (same rule as `LoginRequest.platform`).

## 7. Traps (do not "fix" them)

- A malformed payload is "no update", never a crash — parse
  returns 0 and the auto check stays silent. The C stub
  reader requires `tag_name` to be a JSON string; the trunk's
  `JSONObject.optString` would stringify a numeric tag —
  documented divergence, untested either way.
- The digest is lower-cased but NOT hex-validated:
  `"sha256:XYZ"` yields `"xyz"`, exactly as the trunk does.
- `"2.0.0.007"` is run 7 — the run is numeric, not the raw
  suffix.
- A bare versionName (`"2.0.0"`, 2 dots) never counts as a
  CI stamp, even when the versionCode is a real run number
  in disguise — the fallback branch applies.
- A blank skipped tag means nothing is skipped; a skip is an
  exact tag match only.
- The throttle is `now - last >= 21600000 ms`. Clock skew
  (`now < last`) counts as not-due, never as due.
- The download fraction clamps to 0..1 and is 0 for an
  unknown total; the percent truncates (25/200 → 12, not
  13).
- The size check passes when the API reported no size
  (`size -1`); the SHA-256 check is skipped when the API
  provided no digest. Both halves are independent.
- `LpReleaseInfo` carries only the SELECTED asset, not the
  full asset list — the shell never sees the other assets.
- The trunk's `UpdateInstaller` (FileProvider) and the
  per-app permission detour are Android-only and have no
  Linux equivalent in this contract.

## 8. Divergences (trunk vs Linux C side)

| Area | Trunk (Android) | Linux C side |
| ---- | ---- | ---- |
| Releases URL | `Kaleaon/Linkpoint-Android` | `Kaleaon/linkpoint-linux` (pinned, U10) |
| Installable asset | first `.apk` | suffix parameter; suffix UNPINNED (§4) |
| Installer hand-off | FileProvider + per-app grant | no mechanism pinned (§5); `lp_update_install_handoff` only |
| UI states | 7 incl. NeedsInstallPermission | 6 — no NeedsInstallPermission (U9) |
| Download | OkHttp in `UpdateChecker` | Qt shell (`QNetworkAccessManager`); no download symbol in the C contract — the base contract starts at parse/select and resumes at verify + hand-off |
| Prefs store | SharedPreferences | QSettings `~/.config/linkpoint/linkpoint.conf` |
| Download dir | `cacheDir/updates` | `~/.cache/linkpoint/updates/` |
| Numeric tag_name | `optString` stringifies it | C parser requires a JSON string (malformed otherwise) |
| SHA-256 verify | real (MessageDigest) | real-.so computation; stub has no SHA-256 (same standing as the cycle-73 diagnostics fingerprint) |

## 9. Base follow-up

The self-update surface lives in the Android trunk's
`app/.../update/` package (app-side, not
`linkpoint-base` commonMain) — same standing as the
streaming cache (cycle 75): if a shared update surface
belongs in base commonMain, that is a base-side decision,
not made here. Base-seed untouched this cycle (U-67 in
flight there; Session 2 flag blocks base-seed ops).

## 10. Live legs (wait on the `.so` + Qt 6 + a real release)

- **L1 (parse)**: `GET .../linkpoint-linux/releases/latest`
  against the live endpoint once the first Linux release
  ships; malformed-payload → silent auto / plain Failed
  manual.
- **L2 (throttle)**: two launches inside 6 h → one network
  hit; manual check inside the window → hits anyway.
- **L3 (skip)**: Skip this version → no popup on relaunch;
  a newer tag pops.
- **L4 (download + verify)**: download the real release
  asset to `~/.cache/linkpoint/updates/`, size + SHA-256
  verified; a corrupted download deletes the partial file
  and reports Failed. **Joe-gated: downloading + installing
  a real release is not attempted without his go-ahead.**
- **L5 (hand-off)**: the decided hand-off mechanism (§5)
  installs the verified download over the running build
  with settings kept.
- All five wait on the `.so` link (+ Qt 6 for the widget
  legs, + the first Linux release for L1/L4/L5).
