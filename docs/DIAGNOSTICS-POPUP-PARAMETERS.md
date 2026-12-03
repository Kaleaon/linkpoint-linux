# Post-crash GitHub "Send bug report" popup on the login screen — Linux parameters

Mirror cycle 84 (Dec 2, 2026). Mirror target: PR #20
"feat(diagnostics): add post-crash GitHub 'Send bug report' popup
on LoginScreen", merged on Kaleaon/Linkpoint-Android main as
`474f28cf8bf8b2d7f3ad2e35f20d81b4ebbe272a` (first parent
`d24b2cb3`, second parent `9e4790be`; merge diff vs first parent
= 9 files, read in full via the GitHub API this cycle, saved in
the goal `hidden_files/scratch-c84/pr20.diff`). PR #6 content
EXCLUDED — s287 flag still pending, no PR #6 fetch/checkout/
build. C ABI contract: `include/linkpoint_base.h`, "Diagnostics
— POST-CRASH GITHUB 'SEND BUG REPORT' POPUP ON THE LOGIN
SCREEN" section. Harness:
`tools/diagnostics_popup_harness.cpp` (102 stub checks).
Companion doc: `docs/DIAGNOSTICS-PARAMETERS.md` (§10 cycle-73
AutoBugReporter addendum, §11 cycle-84 pointer).

## 1. What PR #20 adds (pinned from the trunk diff)

- **Popup decision** (`LoginScreen.kt`,
  `LoginCrashPromptLogic.shouldShowPostCrashPopup`, pure):
  show iff a pending crash exists AND its severity is
  FATAL_CRASH or NATIVE_OR_ANR AND it is unreviewed AND its
  status is neither DISMISSED nor SENT AND login is not
  working AND no overlay is open. A non-fatal report
  (NETWORK_ERROR, RENDERER_ERROR, NON_FATAL_ERROR,
  USER_FEEDBACK) NEVER prompts. Pinned pure in C:
  `lp_diagnostics_should_show_post_crash_popup` — the stub
  computes it for real, checked against the trunk test's
  vectors verbatim (including the FAILED-status trap: a
  FAILED report still prompts; only DISMISSED and SENT
  suppress it).
- **Login form button**: an OutlinedButton under the login
  form, "Send bug report" — or "Send bug report (N saved)"
  when N fatal/native crash reports are saved. It opens the
  diagnostics overlay directly (`openedDiagnosticsDirectly`
  = true, so Back returns to NONE, not SETTINGS). Pinned
  pure: `lp_diagnostics_login_send_button_label`.
- **CrashDetectedDialog** (`BugReportUi.kt`, `reportOverride`
  param): previews the GitHub payload for the pending crash,
  warns when the stack trace was trimmed for the URL limit
  ("the full sanitized report will also be copied to your
  clipboard automatically"), offers Send-to-GitHub and
  Dismiss. `Root.kt`: the dialog is ALSO shown whenever the
  connection state is not DISCONNECTED — the prompt is no
  longer login-only.
- **Send path** (`AutoBugReporter.sendBugReportToGitHub`):
  merge notes into the report, build the pre-filled GitHub
  issue payload, copy the FULL Markdown to the clipboard
  (when a Context exists — the clipboard copy happens BEFORE
  the browser launch, so a cut URL still leaves the full
  report in the user's hands), launch the issue URL, mark
  the report SENT + reviewed, clear the pending prompt AND
  the unacknowledged-crash id. On launch failure with no
  urlLauncher it falls back to shareReport.
- **Manual send** (`createAndSendManualBugReportToGitHub`):
  captures a USER_FEEDBACK report from a summary + notes (a
  blank summary defaults to "Bug report from Linkpoint
  v<version>") and sends it by the same path. The bug-report
  list gains per-report Send-to-GitHub (testTag
  `bug_card_send_github_<fingerprint>`) and the manual-send
  button (testTag `manual_bug_send_github`).
- **State machine** (`dismissCrashPrompt` / reopen /
  `selectPendingCrash` / `isUnacknowledgedCrash`): dismiss
  moves PENDING -> DISMISSED (reviewed = true) and clears
  the prompt + the unacknowledged id; reopen moves DISMISSED
  -> PENDING (reviewed = false), re-raising the prompt. A
  dismissed or sent crash NEVER re-prompts — including
  across restarts (verified in the trunk test by relaunching
  the reporter against the same reports dir + prefs).
- **Sync crash-path write** (`Prefs.setUnacknowledgedCrashIdSync`):
  the `bug_unacknowledged_crash_id` key is written with
  `commit = true` inside the uncaught-exception handler so it
  flushes before the OS terminates the crashing process.
- **Touch targets** (`ThemedToolChrome.kt` + LoginScreen):
  close buttons and the settings gear gain a 48 dp minimum
  size. On Linux this is already covered by the 44 px
  touch-target floor (PR #7 a11y) — no new symbol.
- **Tests**: `CrashCaptureAndLoginPopupTest.kt` (+442, 4 tests)
  and the GitHub builder golden in
  `BugReportAndMatParserTest.kt` (+129). The builder golden
  is the real-.so expectation for
  `lp_diagnostics_github_build` (see §5).

## 2. The GitHub issue builder (contract)

`GitHubBugReportBuilder.build` in the trunk core
(`BugReportModels.kt`) — the C contract is
`lp_diagnostics_github_build` + the three pure helpers
below. The builder itself is a base follow-up (§8): its
implementation lives in linkpoint-base commonMain when the
base sessions land it; the Linux stub computes only the
pure helpers for real and fails the build honestly.

- **Repo translation (deliberate):** the trunk opens its
  pre-filled issue on `Kaleaon/Linkpoint-Android`. The Linux
  shell opens its own on `Kaleaon/linkpoint-linux`
  (`LP_DIAGNOSTICS_GITHUB_ISSUES_NEW_URL`). Each model's
  reports go to its own repo, per the repo rule. URL shape,
  budget, tiers and redaction are identical; only the
  owner/repo differs.
- **Encoding** (`lp_diagnostics_github_encode_query_component`,
  pure, stub computes for real): RFC 3986 percent-encoding;
  space -> `%20` (NOT `+`); `+` -> `%2B`; unreserved
  `[A-Za-z0-9-_.~]` pass through; every other byte, including
  each UTF-8 byte of a non-ASCII character, -> `%XX`
  uppercase hex.
- **Title** (`lp_diagnostics_github_issue_title`, pure, stub
  computes for real): `"[<severity label>] <summary>"`,
  safe-sliced to 110 chars. Summary = title, else exception
  class, else `"Bug report"`. The slice cuts on a UTF-8
  code-point boundary (the Kotlin `safeSlice` cuts on a
  UTF-16 surrogate-pair boundary; same rule, different
  encoding) — an emoji at the cut survives whole or is
  dropped whole, never split. Severity labels, verbatim:
  "Fatal Crash", "Native / ANR", "Renderer / Shader",
  "Network / Grid", "Non-Fatal Error", "User Report".
- **URL** (`lp_diagnostics_github_compose_issue_url`, pure,
  stub computes for real): `"<issues-new>?title=<enc(title)>
  &body=<enc(body)>"`.
- **Budget**: `LP_DIAGNOSTICS_GITHUB_MAX_ENCODED_URL_LENGTH`
  6,500 (so GitHub's `issues/new` router never rejects the
  URL with HTTP 414); effective budget =
  `max(maxEncodedUrlLength, 320)`.
- **Tiers** (T1–T4, see the header comment for the full
  text): T1 full body (breadcrumbs in) fits -> not
  truncated; T2 drop breadcrumbs, keep the full stack ->
  truncated iff the report had breadcrumbs; T3 binary-search
  the longest stack slice that fits, prefer ending on a stack
  frame newline within 120 chars of the cut, append the
  stack-truncation note; T4 binary-search a body prefix +
  the body-truncation note, and if even that fails, title
  sliced to 40 and body = "Sanitized crash report copied to
  clipboard." The full Markdown (`fullMarkdown`) is ALWAYS
  returned untruncated — it is what goes to the clipboard.
- **Sanitize first**: the whole report is sanitized
  (`sanitizeReport` caps: title 160, exceptionClass 160,
  message 1,200, stackTrace 64,000, threadName 120,
  appVersion 80, filamentVersion 40, androidVersion 80,
  deviceModel 120, abi 60, regionName 120, connectionState
  60, layoutPack 60, palette 60, userNotes 2,000,
  lastUploadError 240; breadcrumbs 240 each, telemetry
  lines 240 each) before the title/body are built. The
  Linux shell sanitizes via `lp_diagnostics_redact` + the
  caps before calling the pure title/URL helpers — the
  helpers slice and encode only, they do not sanitize.
- **Body shape** (`renderIssueBody`): `## Crash / Bug
  Summary` (severity / exception (thread) / fingerprint
  (occurrences) / timestamp); `## Environment` (app +
  Filament version / device / OS + ABI / session · region ·
  theme); `## User Notes` when non-blank; `## Error Message`;
  `## Stack Trace` in a ` ```text ` fence when non-blank;
  `## Recent Breadcrumbs`, last 10, when included; footer
  "_Sanitized automatically by Linkpoint — passwords, auth
  tokens, session IDs, and capability URLs redacted._"

## 3. Linux parameters (this shell's expression)

- **Window:** resizable desktop window (Qt 6 `QMainWindow`
  for the main window; the login dialog is a resizable
  `QDialog`). The popup is a modal `QDialog` over the login
  dialog — or over the main window when connected (Root.kt
  rule) — never a separate top-level window. The crash path
  never touches the window: capture and the file write run
  before any UI, as in §3 of
  `docs/DIAGNOSTICS-PARAMETERS.md`.
- **Input:** keyboard-first — Tab/Enter/Esc everywhere.
  Tab moves between the dialog's buttons (Send to GitHub /
  Not now / Copy full report); Enter activates the default
  (Send to GitHub); Esc dismisses (same as "Not now" —
  PENDING -> DISMISSED, reviewed, prompt cleared). The
  login form's "Send bug report" button is a normal button
  (Enter activates, Esc does nothing — it is on the form,
  not in a dialog). The manual-send summary is a `QLineEdit`
  and the notes a `QPlainTextEdit` (Tab leaves the field).
- **Config:** XDG config `~/.config/linkpoint/` — the
  `bug_unacknowledged_crash_id` value lives in the shell's
  settings file there, alongside the auto-send toggle and
  the endpoint override. The sync write
  (`lp_diagnostics_unacknowledged_crash_id_set_sync`) must
  fsync the settings file before returning: on Linux this
  is the crash-path guarantee that corresponds to the
  trunk's `commit = true` — a value written inside the
  signal handler must be on disk before the OS terminates
  the crashing process. A NULL/empty value removes the key.
- **Data:** per-user data `~/.local/share/linkpoint/` —
  the pending queue persists as one `<id>.json` per report
  in `bug-reports/` under it (unchanged from
  `docs/DIAGNOSTICS-PARAMETERS.md` §2); the popup reads the
  pending crash from the reloaded queue at launch.
- **Dismiss / never-show:** Esc or "Not now" dismisses
  THIS crash (DISMISSED, reviewed) — it never re-prompts.
  There is no global "never show crash prompts again":
  the next, different fatal/native crash prompts again
  (the trunk has no such toggle either, and Joe's order is
  that crashes reach him). Reopen (DISMISSED -> PENDING,
  reviewed = false) is available from the bug-report list
  for a dismissed crash the user wants to send after all.
- **Send success / failure:** on a launched URL the report
  is SENT + reviewed and the prompt clears; the dialog
  closes with a status line ("Opened GitHub issue on
  Kaleaon/linkpoint-linux (full report copied to
  clipboard)."). On a launch failure the report stays
  PENDING with `lastUploadError` set, the dialog stays open
  with the error shown, and the shell offers the Qt share
  sheet fallback (the trunk's `shareReport` fallback when
  no urlLauncher is set). `xdg-open` is the Linux URL
  launcher (the trunk's `ACTION_VIEW` intent equivalent);
  a missing `xdg-open` is a launch failure, not a silent
  drop. The full Markdown is copied to the `QClipboard`
  BEFORE the launch, so a cut URL still leaves the full
  report in the user's hands.
- **Manual send:** the diagnostics overlay's "Send bug
  report" action captures a USER_FEEDBACK report (blank
  summary -> "Bug report from Linkpoint v<appVersion>"
  with the shell's version) and sends it by the same path.
  A manual report never raises the post-crash popup
  (USER_FEEDBACK is not a crash severity).
- **No ActivityManager equivalent:** the trunk ingests
  `getHistoricalProcessExitReasons` at startup for native
  crashes / ANRs / low-memory kills from the previous run.
  Linux has none: the Qt shell's signal handlers +
  `std::set_terminate` ARE the crash capture, and the queue
  reload at launch IS the previous-exit inspection — a
  crashed run's queue goes out first at flush. No
  handler-install symbol is declared.

## 4. The verbs (C ABI, `lp_diagnostics_*` — new in cycle 84)

| Verb | Kind | Behaviour |
| --- | --- | --- |
| `github_encode_query_component(raw, out, len)` | **pure** | RFC 3986 percent-encoding, space -> `%20`. Stub computes for real. |
| `github_issue_title(severity, title, exception_class, out, len)` | **pure** | `"[<label>] <summary>"`, safe-sliced to 110 chars on a UTF-8 code-point boundary. Stub computes for real. |
| `github_compose_issue_url(title, body, out, len)` | **pure** | `"<issues-new>?title=<enc>&body=<enc>"`. Stub computes for real. |
| `should_show_post_crash_popup(has_crash, severity, reviewed, status, working, overlay)` | **pure** | The login popup decision, verbatim. Stub computes for real. |
| `login_send_button_label(saved_crash_count, out, len)` | **pure** | `"Send bug report"` / `"Send bug report (N saved)"`. Stub computes for real. |
| `github_build(report_id, notes, max_len, url_out, len, truncated_out)` | action | Tiered builder T1–T4 for the stored report. Real-.so computation; stub fails LP_NOT_LINKED honestly. |
| `send_to_github(report_id, notes, url_out, len)` | action | Build + clipboard copy + xdg-open launch + mark SENT/reviewed + clear prompt and unack id. Stub fails LP_NOT_LINKED honestly. |
| `create_manual_github_report(summary, notes, url_out, len)` | action | USER_FEEDBACK capture + the same send path. Stub fails LP_NOT_LINKED honestly. |
| `dismiss_crash_prompt(report_id)` | action | PENDING -> DISMISSED, reviewed, clears prompt + unack id. Stub fails LP_NOT_LINKED honestly. |
| `reopen_crash_prompt(report_id)` | action | DISMISSED -> PENDING, reviewed = false, re-raises the prompt. Stub fails LP_NOT_LINKED honestly. |
| `pending_crash_prompt(id_out, len)` | getter | Id of the pending crash prompt, or empty. Stub echoes empty. |
| `unacknowledged_crash_id_get(out, len)` | getter | The unacknowledged-crash id, or empty. Stub echoes empty. |
| `unacknowledged_crash_id_set_sync(report_id)` | action | Sync (fsync) settings write; NULL/empty clears. Stub fails LP_NOT_LINKED honestly. |

Session verbs return `LP_NOT_LINKED` until the export
lands. Pure validation (NULL outs, out-of-range enums,
empty report ids, too-small buffers) returns
`LP_INVALID_ARGUMENT` without a session.

## 5. Verification (this cycle)

- `diagnostics_popup_harness` compiles clean
  (`g++ -std=c++17 -Wall -Wextra`, zero warnings) and
  runs: 102 stub checks pass — encoding vectors (space ->
  `%20`, `+` -> `%2B`, UTF-8 per-byte, the trunk golden
  `"& <special> #chars?"`), title vectors (trunk golden
  fatal-crash title, all six severity labels, blank-title
  fallbacks, 110-char slice, emoji at/past the cut never
  split), URL composition (linkpoint-linux repo, no raw
  space/#/</>/newline), the full popup truth table
  (fatal/native show; network/renderer/non-fatal/user never;
  working/overlay/reviewed/dismissed/sent hide; FAILED still
  shows), button labels, session-verb honesty, and the
  trunk test's dismiss/send state machine as a harness-local
  model (crash -> popup -> dismiss -> never re-prompts ->
  second crash -> popup -> send -> SENT, never re-prompts).
- The builder's trunk golden is recorded as a real-.so
  expectation, not computed: short report -> URL starts
  with `"<issues-new>?title="`, host github.com, path
  `/Kaleaon/linkpoint-linux/issues/new`, no raw space in the
  query, decoded title starts `"[Fatal Crash]"` and keeps
  `"& <special> #chars?"`, decoded body keeps `"2.0.0 (1)"`,
  `"Google Pixel 9"`, `"15 (API 35)"`, `"LoginScreen.kt:120"`
  and contains NO secret-cap-token / mySecretSession /
  superSecretPassword / hidden-cap-999 / userNoteSecret;
  huge stack (350 frames, emoji/surrogates) at budget 3,500
  -> truncated, URL length <= 3,500, body contains "Stack
  trace truncated", code fences balanced, fullMarkdown still
  contains the last frame (`renderFrame_349`).
- All prior harnesses re-run after the stub change, counts
  identical to the cycle-83 baseline, zero `[FAIL]` markers.
- Local OpenSim answers on `http://127.0.0.1:9000/`
  (HTTP 404 = grid listening).
- NOT verified (pending, labelled in code and docs):
  Qt 6 build (no Qt 6 on VM); base `.so` link (no C ABI
  export yet); live popup leg (crash -> relaunch -> popup
  -> send -> GitHub issue opens in the browser, clipboard
  holds the full Markdown) waits on the `.so` + Qt 6 + a
  live session.

## 6. Live leg (not claimed)

L-PR20-1: a fatal crash writes the report + the
unacknowledged id (fsync) before the process dies. L-PR20-2:
relaunch shows the popup on the login dialog (and only
there while logging in — hidden while login is working or
an overlay is open). L-PR20-3: "Not now" dismisses and the
crash never re-prompts, across a restart. L-PR20-4: "Send
bug report" opens the pre-filled issue on
Kaleaon/linkpoint-linux in the browser, the clipboard holds
the full untruncated Markdown, the report is SENT and the
prompt never returns. L-PR20-5: a huge stack trace sends a
URL <= 6,500 chars with the truncation note and balanced
fences, and the clipboard still holds the last frame.
L-PR20-6: the manual "Send bug report" button captures a
USER_FEEDBACK report and opens its issue without ever
raising the crash popup. All six wait on the `.so` link (+
Qt 6, + a live session); L-PR20-4/5 additionally need a
browser + `xdg-open` on the test machine.

## 7. Traps (do not "fix" them)

- The encoder writes space as `%20`, never `+`, and `+`
  as `%2B` — a bare `+` in a URL query decodes to a space
  on the GitHub side.
- The issue title slices to 110 chars, NOT the formatter's
  160 (`toGitHubIssueTitle` uses 160; `build()` uses 110)
  — the two caps are different on purpose.
- A FAILED report still prompts. Only DISMISSED and SENT
  suppress the popup.
- Dismiss and send both clear the unacknowledged-crash id.
  A crash that was sent must not re-prompt after a restart.
- The full Markdown is never truncated, even when the URL
  is cut to budget — the clipboard copy is the escape hatch
  for the trimmed stack trace.
- The repo in every URL is `Kaleaon/linkpoint-linux`.
  The trunk's `Kaleaon/Linkpoint-Android` must never appear
  in a Linux-built URL.
- The redaction rule is unchanged: credentials/session keys
  must never leave the machine unredacted — the builder
  sanitizes before building, and the clipboard copy carries
  the SANITIZED Markdown only.

## 8. Base follow-ups (base-side, NOT this repo)

- **BF-PR20-1 — GitHubBugReportBuilder in commonMain:**
  `GitHubBugReportBuilder` + `GitHubIssuePayload` (tiers
  T1–T4, 6,500 default budget, 320 floor, safeSlice,
  `renderIssueBody`, `composeIssueUrl`) live in the trunk
  core (`core/.../diagnostics/BugReportModels.kt`) and need
  a linkpoint-base commonMain home. The C contract pins the
  behaviour; the implementation is the base sessions' work.
  Note the builder is Android-shaped in one place: the
  Environment section renders "Android:" + device/ABI —
  the base port must take a platform label (Linux fills its
  distro + `linuxX64`/`linuxArm64` ABI, never an Android
  version string).
- **BF-PR20-2 — sanitizeReport caps in commonMain:**
  `sanitizeReport`'s field caps (title 160, message 1,200,
  stackTrace 64,000, userNotes 2,000, …) and
  `toMarkdown` / `toGitHubIssueTitle` / `toGitHubIssueBody`
  are trunk-core additions in the same file — same
  base-side home as BF-PR20-1.
- **BF-PR20-3 — sanitizer widening (already recorded in
  cycle 73):** the trunk sanitizer strips emails,
  non-loopback IPs, `mfa_hash`/`mfa_token`, `bearer`,
  `cookie`, `circuit_code` and capability URLs; the base
  redactor still matches only secret assignments +
  `Authorization:` headers. The builder golden depends on
  the wider sanitizer (the body must contain NO
  secret-cap-token / session id) — until the base closes
  this gap, the Linux shell must sanitize cap URLs and
  session ids itself before handing text to the builder.
- **BF-PR20-4 — dedupe by fingerprint (already recorded in
  cycle 73):** the trunk bumps `occurrenceCount` on a
  repeat fingerprint; the base `DiagnosticsReporter` has
  no dedupe. The popup's "N saved" count and the
  re-prompt suppression both assume one stored entry per
  fingerprint — until the base lands dedupe, a repeat
  crash stores a second file and the count can double.

## 9. Freeze delta (PROPOSED-ONLY)

+13 counted names (the 13 `lp_diagnostics_*` verbs in §4).
The constants carry no freeze count, per the header's
convention.
