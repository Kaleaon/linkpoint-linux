# Diagnostics auto-upload context gate — parameters

Mirror cycle 176 (Dec 5, 2026): Android
`98b61e9e133a240715a8881b61c0d8a8f6f0af47`
"fix(diagnostics): never auto-upload bug reports without
an Android context" (parent `76a562ab`, CI + Publish
SUCCESS, release v2.0.0.94). Pinned from the trunk at
that ref via the GitHub API — `AutoBugReporter.kt`,
`CrashCaptureAndLoginPopupTest.kt`,
`core/.../diagnostics/BugReportModels.kt` (for
`DEFAULT_ENDPOINT`), and `viewer/data/Prefs.kt` (for the
defaults) — not from the brief alone. Scratch copies at
goal `hidden_files/scratch-c176-linux/`.

## 1. The bug (trunk)

JVM unit tests construct `AutoBugReporter` with
`context = null` while the default prefs leave
auto-upload ON (`Prefs.bugAutoUploadEnabled` defaults
true — `sp.getBoolean("bug_auto_upload", true)`) against
the production endpoint
`https://bug-report-endpoint.kalaeon.workers.dev/report`
(`BugReportFormatter.DEFAULT_ENDPOINT`,
`BugReportModels.kt:260`) with a real CI key
(`BuildConfig.BUG_REPORT_KEY`, GitHub secret
`BUG_REPORT_KEY`; email fallback only). Every test /
publish run therefore POSTed every synthetic crash a
test captured to the production bug-report endpoint as
if a user had hit it. Real crashes stay genuine bugs —
the gate is about context, not silencing real reports.

## 2. The fix (trunk)

Automatic flushes now require a real Android context via
`shouldAutoUpload()` (`AutoBugReporter.kt:544-545`):

```
context != null && autoUploadEnabled.value &&
    isValidEndpoint(uploadEndpoint.value) &&
    appKey.isNotBlank()
```

applied at all FOUR automatic sites (the diff's four
hunks):

| # | Site | Trunk location | Old condition |
| --- | --- | --- | --- |
| 1 | Init launch flush, reason `"launch"` | `AutoBugReporter.kt:167-168` | `autoUploadEnabled.value` |
| 2 | Historical-exit tail flush (`inspectPreviousProcessExitReasons`) | `:1172-1173` | `autoUploadEnabled && isValidEndpoint` |
| 3 | `persistAndPublish` async branch, `flushPendingInternal(isManual = false)` | `:1322-1323` | `autoUploadEnabled && isValidEndpoint && appKey.isNotBlank()` |
| 4 | `persistAndPublish` non-sync branch, `uploadPendingReportsAsync("capture")` | `:1331-1332` | same triple condition as 3 |

The fatal-capture path (`syncToDisk == true`, the
`UncaughtExceptionHandler` on the dying thread) NEVER
flushes over the network — unchanged, and NOT one of
the four sites.

`isValidEndpoint` (`AutoBugReporter.kt:1401-1416`),
pinned: trimmed, non-empty, no whitespace anywhere, a
parsable URI, no `userInfo`; `https` requires a host
containing `.` or `== "localhost"`; `http` requires
host `== "127.0.0.1"` or `== "localhost"`; anything
else is invalid.

## 3. Explicit flushes — untouched

The trunk's KDoc names exactly three, and the diff
leaves them alone:

| Flush | Trunk location | Gate |
| --- | --- | --- |
| `uploadPendingReportsNow()` (manual, `isManual = true`) | `:560` | none — always sends |
| `onLoginCompleted()` (`"login"`) | `:211-214` | `autoUploadEnabled.value` only |
| `onConnectivityRestored()` (`"connectivity"`) | `:218-221` | `autoUploadEnabled.value` only |

Two further user-triggered flushes are likewise NOT
gated by `shouldAutoUpload()` (the diff leaves them
untouched — they were never gated by it):

| Flush | Trunk location | Gate |
| --- | --- | --- |
| `setAutoUploadEnabled(true)` (`"settings"`) | `:188-190` | `enabled && isValidEndpoint` |
| `setUploadEndpoint(valid)` (`"endpoint_updated"`) | `:204-206` | `autoUploadEnabled && isValidEndpoint` |

The gate is a context check on AUTOMATIC flushes only.
A user pressing "Send bug report now", logging in, or
regaining connectivity is never blocked by it.

## 4. The three leaking tests

The diff adds `bugAutoUploadEnabled = false` (with the
comment "Keep synthetic test crashes local: default
prefs auto-upload to the production endpoint.") to
three tests that construct the reporter with
`context = null`:

- `uncaughtHandlerSynchronouslyPersists…` (test `:134`)
- the GitHub / URL-launcher test (`:226`)
- `bugReportExporterSanitizesFileNames…` (`:359`)

Rule for every test harness on every platform: a
reporter built without a context MUST disable
auto-upload, or its synthetic crashes leak to
production. On Linux that is `lp_diagnostics_auto_send_set(0)`
in the harness's setup — a settings value, not a verb.

## 5. The regression test, translated

`noAndroidContextNeverAutoUploads`
(`CrashCaptureAndLoginPopupTest.kt:432-477`):
`context = null`, `bugAutoUploadEnabled` deliberately
left at its default (true), endpoint pointed at a
loopback `HttpServer` on `127.0.0.1:0`, appKey
`"test-bug-report-key"`, `installDefaultHandler = false`;
`captureEvent(NATIVE_OR_ANR, "ANR on main thread",
"Input dispatching timed out")`; sleep 500 ms so a
`Dispatchers.IO` auto-flush has a chance to fire;
assert 0 requests reached the server; then an explicit
`uploadPendingReportsNow()` sends exactly 1
(`batch.sent == 1`, `requestCount == 1`).

The Linux harness (`tools/diagnostics_autoupload_harness.cpp`)
replays it as a model: a context-less reporter with
default prefs fires 0 automatic flushes across all four
sites, and its explicit flush still sends exactly 1.
The 500 ms settle window is the trunk's, not the
model's — the model counts attempts, and the gate
blocks every one. The loopback server itself is not
rebuilt here: no live-socket tests on this VM, and the
endpoint-validity leg is pinned through
`lp_diagnostics_endpoint_valid` on the loopback URL
form instead.

## 6. Linux parameters (this shell's expression)

- **Runtime context:** the "real Android context" is
  the linked base runtime context — on Linux, a live
  Qt 6 shell process with `liblinkpoint-base.so`
  linked. A harness / test construction with no linked
  context must never auto-upload. Until the base
  export lands, every Linux construction is
  context-less by this definition, and the stub's gate
  proves the predicate only — no live leg is claimed.
- **Config:** XDG config `~/.config/linkpoint/` — the
  auto-upload preference (`lp_diagnostics_auto_send_get` /
  `_set`, default ON, Joe's order) and the endpoint
  override (default empty = the default URL) persist
  there, as in `docs/DIAGNOSTICS-PARAMETERS.md` §2.
- **Endpoint:** the Linux default is
  `LP_DIAGNOSTICS_DEFAULT_ENDPOINT` = the live collector
  Worker (`https://bug-report-endpoint.kalaeon.workers.dev/report`,
  updated Dec 18, 2026; the old Vercel URL is dead). The
  collector requires a Bearer app key injected at build
  time (Android `BUG_REPORT_KEY` pattern; never committed,
  sent only to the default endpoint). No live Linux upload
  leg exists yet — the base C ABI is not exported — so this
  pins the target, it does not claim delivery.
- **Flush inventory (Linux):** the same nine sites as
  the trunk — launch flush, previous-run exit tail
  flush, both capture flushes (automatic, gated);
  manual "Send bug report now", on-login,
  on-connectivity-restored (explicit, ungated);
  settings-toggle and endpoint-update flushes
  (user-triggered, ungated). The Qt shell's launch /
  login flush points are the ones in
  `docs/DIAGNOSTICS-PARAMETERS.md` §3; the exit-tail
  flush is the previous run's `bug-reports/` queue
  reloaded at launch, oldest first.
- **Input:** keyboard-first — Tab/Enter/Esc everywhere.
  The Settings toggle is a checkbox (Space toggles);
  the Help/About "Send bug report now" button is a
  normal button (Enter activates, Esc closes).

## 7. The C ABI contract

`include/linkpoint_base.h`, section "Diagnostics —
AUTO-UPLOAD CONTEXT GATE (mirror cycle 176)":

- `LpDiagnosticsFlushSite` — all nine flush sites, in
  trunk order; the first four are automatic
  (`LP_DIAG_FLUSH_COUNT` 9,
  `LP_DIAG_FLUSH_AUTOMATIC_COUNT` 4).
- `lp_diagnostics_should_auto_upload(has_runtime_context,
  auto_send_enabled, endpoint_valid, has_app_key)` —
  PURE, returns 1 iff all four inputs are nonzero.
  The endpoint rule is NOT re-implemented here: the
  caller supplies the `lp_diagnostics_endpoint_valid`
  verdict as the `endpoint_valid` input, so the
  predicate stays exact while the endpoint rule stays
  owned by its existing symbol. Nonzero-but-not-1
  inputs count as true (C truthiness).
- `lp_diagnostics_flush_site_is_automatic(site)` —
  PURE, returns 1 for the four automatic sites, 0 for
  the five explicit / user-triggered sites and for any
  out-of-range value.

Both pure helpers carry NO freeze count per the
header's convention (`lp_diagnostics_redact`,
`lp_diagnostics_endpoint_valid`,
`lp_diagnostics_severity_to_kind` likewise carry none).
They are computed FOR REAL by the stub — the second and
third diagnostics pure verbs that need no base link.

## 8. Recorded divergence — endpoint validity

The stub's `lp_diagnostics_endpoint_valid` (cycle 73)
is a PREFIX approximation of the trunk's
`isValidEndpoint`: it returns 1 for any `https://`
prefix and for the `http://127.0.0.1` / `http://localhost`
prefixes, and does NOT enforce the host-dot /
no-userinfo / no-whitespace rules. The harness pins
this with a check (`https://nodot` returns 1 here, 0
in the trunk). Closing the gap is a base-side decision
for `lp_diagnostics_endpoint_valid`; it is NOT fixed
by widening the gate, which takes the verdict as an
input precisely so it stays exact regardless.

## 9. Deliberately NOT declared

- No live upload path: the base has NO exported C ABI
  yet, so every session verb fails honestly
  `LP_NOT_LINKED` vs the stub.
- No context-setter verb: the runtime context is the
  linked `.so` + the live Qt shell, not a settable
  value.
- No new queue verb: the queue is `lp_diagnostics_*`
  (cycle 34 / cycle 73).
- No test-only auto-upload-off symbol: the tests' fix
  is a settings value (`lp_diagnostics_auto_send_set(0)`),
  not a verb.

## 10. Live legs (NOT RUN — waiting on the .so + Qt 6)

- L-AU-1: a real Qt 6 shell with the base linked
  auto-uploads a captured crash at launch (gate open:
  context + auto-send ON + valid endpoint + key).
- L-AU-2: the same shell with auto-send OFF uploads
  nothing automatically, but the manual "Send bug
  report now" button still sends.
- L-AU-3: a context-less harness build (no .so) with
  default prefs fires zero automatic uploads — the
  regression, live.
- L-AU-4: the previous-run exit tail flush fires after
  a native crash (Filament / WebRTC) once the shell
  reloads `bug-reports/` at launch.
- L-AU-5: Qt 6 build proof of the Settings toggle +
  endpoint override on a machine with Qt.

## 11. Verification

`tools/diagnostics_autoupload_harness.cpp`, 65 checks
(see `docs/VERIFICATION.md`, cycle-176 record): the
gate's full 16-combination truth table, C-truthiness
legs, the nine-site classification, endpoint-validity
pins (including the recorded prefix divergence), the
regression model (0 automatic flushes context-less,
explicit flush still sends 1), the real-context
counter-model (all 4 sites fire), the three-leaking-
tests fix model (auto-send OFF closes the gate even
with a context), the fatal-path model (persist only,
never flush), the settings-flush rule (not
context-gated), the XDG settings model, and transport
honesty (`lp_diagnostics_flush` still `LP_NOT_LINKED`).
