# Automated bug / log reporting — Linux parameters

Mirror cycle 34 (Joe's order, Dec 1, 2026: "for every format,
make sure to add in automated bug/log reporting that
immediately gets sent to you"). Core package landed in
linkpoint-base remote main `1acf07fd` (local base-seed
`9ab9dd4`, tree == remote tree; read-only reference —
base-seed untouched, U-67 in flight there, Session 2 flag
blocks base-seed ops). Full spec:
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/bug-reporting-spec.md`
(read in full this cycle). C ABI contract:
`include/linkpoint_base.h`, "Automated bug / log reporting"
section. Harness: `tools/diagnostics_harness.cpp`.

## 1. What the core gives the shell (pinned, read-only)

- `LogBuffer` — thread-safe ring, capacity 300 lines
  (`LP_DIAGNOSTICS_LOG_CAPACITY`), atomicfu lock (the core's
  seam-#8 pattern). `LpLog.i/w/e(tag, msg)` writes
  `"I/<tag>: <msg>"` lines. The shell ALSO mirrors each
  line to its platform log file (`linkpoint-linux.log`) —
  the buffer is the report's source, not a replacement for
  the on-disk log (the Nov 30 lesson: render errors must
  reach the log, and the log must reach Tinker).
- `BugReport` — schema v1 (`LP_DIAGNOSTICS_SCHEMA` = 1):
  `id`, `epochMs`, `platform` (`"linux"`), `appVersion`,
  `kind` (CRASH / ERROR / MANUAL), `title` (capped 300),
  `detail` (message + stack trace, capped 24,000),
  `logTail` (last 200 buffer lines, oldest first),
  `context` (small string map: grid, region, avatar name —
  set by the shell/session; NEVER credentials, NEVER
  chat/IM content).
- `ReportRedactor` — applied to EVERY text field before a
  report is queued: strips password/token/secret
  assignments, `Authorization:` headers, and Second Life
  session-id / secure-session-id values — including the
  quoted-value form `api_key "…"` (fixed during core
  verification). Deliberately narrow: ordinary log text
  survives untouched. A bare `password hunter2` (space,
  no quote, no `=` or `:`) is NOT redacted — the core does
  not match it either; pinned in the harness, do not
  "fix" it. Chat content is excluded by the shell never
  putting it in the buffer, not by the redactor.
- `DiagnosticsReporter` — built with the core `Http` seam
  (`createHttp()`), an endpoint, platform and app version.
  `capture(kind, title, throwable?)` is SYNCHRONOUS and
  non-suspending (safe on a crash path): builds the report,
  redacts, appends its JSON to the in-memory pending queue,
  returns the report id
  (`"<epochMs>-linux-<counter>-<6 hex>"`). The shell
  persists the queue (below). `flush()` POSTs each pending
  report as JSON to the endpoint, dropping it only on a
  2xx; failures stay queued. `pendingJson()` /
  `restorePending(json)` are the shell's persistence seam
  (restore dedupes by id, skips garbage silently).
- Core verification: 9 `DiagnosticsTest` tests pass at
  landing (buffer wrap, LpLog levels, redactor strips
  assignments + auth headers, ordinary text untouched,
  capture carries buffer + context with `session_id` →
  `REDACTED`, flush oldest-first drops on 2xx only, flush
  keeps queued on 5xx/throw, restore round-trips +
  dedupes, restore skips garbage). The Linux harness
  replays the redactor + buffer vectors against the
  stub's pure `lp_diagnostics_redact` and a harness-local
  ring model.

## 2. Linux parameters (this shell's expression)

- **Window:** resizable desktop window (Qt 6 `QMainWindow`);
  the crash path never touches the window — capture and
  the file write run before any UI.
- **Input:** keyboard-first — Tab/Enter/Esc everywhere.
  The Settings toggle is a checkbox (Space toggles);
  the endpoint override is a text field; the Help/About
  "Send bug report now" button is a normal button
  (Enter activates, Esc closes the dialog).
- **Config:** XDG config `~/.config/linkpoint/` — the
  auto-send toggle and the endpoint override live in the
  shell's settings file there (per-account settings file
  alongside the other per-account v1 files). The toggle
  defaults ON (Joe's order); the endpoint override
  defaults to empty (= the default URL).
- **Data:** per-user data `~/.local/share/linkpoint/` —
  the pending queue persists as one `<id>.json` per report
  in `bug-reports/` under it, written on capture
  (crash-safe — the write happens before the handler
  chains on) and reloaded at launch, oldest first.
  A report id is core-assigned at capture, never invented
  by the shell; a path is built only from a safe id (no
  `/`, no `..` — a hostile id must never escape the
  folder; pinned in the harness).
- **Log file:** the shell mirrors every `LpLog` line to
  `linkpoint-linux.log` in the data dir (the PC bridge
  attaches the tail of its log file; the Linux shell does
  the same — the buffer tail in a report and the on-disk
  log are the same lines).

## 3. Crash capture (Qt 6 shell, startup)

At startup the shell installs, in this order:

1. Signal handlers for `SIGSEGV`, `SIGABRT`, `SIGFPE`,
   `SIGILL`, `SIGBUS` (POSIX `sigaction`, async-signal-safe
   path only — no allocation past the capture call).
2. `std::set_terminate` for uncaught C++ exceptions.

Each handler calls `lp_diagnostics_capture(CRASH, …)`
synchronously (the capture is non-suspending by core
design), persists the pending queue to `bug-reports/`
(one `<id>.json` per report), then chains to the
previous handler / default behaviour — capture, persist,
chain, always in that order (pinned in the harness model).
The flush is NOT on the crash path past the file write:
after a capture the shell attempts `lp_diagnostics_flush`
on a background thread (Qt `QtConcurrent` / a worker
thread), and also flushes at launch (a crashed run's
queue goes out first) and after login.

No signal-handler-install symbol exists in the C ABI —
installing handlers is Qt shell code, not a core verb.
The handler never touches the UI, never allocates a
`QString` on the signal path, and never blocks on the
network.

## 4. The verbs (C ABI, `lp_diagnostics_*`)

| Verb | Kind | Behaviour |
| --- | --- | --- |
| `capture(kind, title, detail, context_json, id_out, id_len)` | action | Sync, non-suspending; returns the report id. `context_json` is a flat string-pair object or NULL. |
| `pending_count(out)` | getter | Queue size. Stub echoes 0. |
| `pending_json(index, out, len)` | getter | One queued report as JSON, oldest first. |
| `restore_pending(json)` | action | Restore one persisted report; dedupe by id; garbage skipped silently. |
| `flush(sent_out)` | action | POST oldest-first, drop only on 2xx; `sent_out` counts this call. |
| `flush_state(sent_total_out, pending_out)` | getter | Bookkeeping read, no send. |
| `endpoint_get(out, len)` / `endpoint_set(url)` | getter / action | Default URL until overridden; empty override = default. |
| `auto_send_get(out)` / `auto_send_set(v)` | getter / action | Toggle, default ON; `v` is 0 or 1. |
| `log_add(level, tag, message)` | action | `LpLog` feed (`I`/`W`/`E`); shell mirrors to the log file. |
| `log_tail_count(out)` / `log_tail_line(index, out, len)` | getters | Buffer size / one line, oldest first. |
| `redact(in, out, len)` | **pure** | The redactor, computed for real by the stub; no freeze count. |

Session verbs return `LP_NOT_LINKED` until the export
lands (the stub echoes the defaults: endpoint URL,
auto-send ON, counts 0). Pure validation (NULL outs,
out-of-range enums, empty endpoint) returns
`LP_INVALID_ARGUMENT` without a session.

## 5. Settings + Help/About (Qt 6 UI, specified — not built)

- Settings → Privacy (or Diagnostics): "Send bug reports
  to Tinker automatically" checkbox, default ON, with the
  scope line next to it; endpoint override text field
  below it (placeholder shows the default URL).
- Help/About: "Send bug report now" button — MANUAL kind,
  optional user note (a `QLineEdit` / text area; the note
  becomes the report detail). The button is
  `capture(MANUAL, …)` with the note as detail; no
  separate verb exists for it.
- When auto-send is OFF, capture still queues reports
  on-device (a crash is still evidence); flush simply
  does not run until the user turns it back on or sends
  one manually. The toggle gates sending, never capture.

## 6. Transport honesty (read this before believing a delivery)

- The Vercel ingest function is WRITTEN
  (`~/workspace/linkpoint-reports/api/report.js` —
  schema-1 validation, forwards head + log tail to the
  bot; `REPORTS_BOT_TOKEN` / `REPORTS_CHAT_ID` env vars
  only) but NOT DEPLOYED: deploy is BLOCKED on Vercel
  team-scope authorization (403 on 'kaleaons-projects';
  awaiting Joe's reconnect decision). **Do NOT attempt
  the Vercel deploy from this cycle.**
- The reports bot exists: `@linkpoint_reports_bot`
  (id 9186006753); its token lives ONLY in
  `~/workspace/telegram-user/.private/bots/linkpoint-reports.json`
  (600) — never printed, never referenced by code, never
  touched by this cycle. **Deliberately NO transport
  symbol beyond the endpoint URL** — no bot token, no
  Telegram symbol anywhere in this repo.
- Until the endpoint deploys, every flush attempt fails
  honestly and the queue stays on-device (flush retries
  at launch/login). Capture and queue work from day one;
  delivery starts the day the endpoint deploys.
  "Immediately" = immediate send attempt on capture +
  flush on launch/login, not a guarantee against a dead
  network.
- The local stub `~/workspace/linkpoint-reports/collector.py`
  is loopback-only, for verification legs (a flush posts
  to it and the file lands in its `inbox/`). It is not a
  deployment target.

## 7. Freeze delta (PROPOSED-ONLY)

+13 counted names → freeze 178 → 191 standalone /
188 → 201 standing order. The pure helper
`lp_diagnostics_redact` carries no freeze count per the
header's convention. The freeze is the C-ABI claim's
job; this section records the delta, it does not decide
it.

## 8. Verification (this cycle)

- `diagnostics_harness` compiles clean
  (`g++ -std=c++17 -Wall -Wextra`, zero warnings) and
  runs: redactor vectors replayed from `DiagnosticsTest`
  verbatim (dirty string, ordinary text) plus the
  quoted-value form, the auth-header forms, the
  deliberately-narrow bare-password trap, context-JSON
  redaction, and the NULL/empty/too-small failures;
  every session verb fails honestly vs the stub
  (echoes are the viewer defaults, never caller values);
  ring-wrap / LpLog-format / file-layout / settings /
  flush-points / crash-chain models all pass.
- All prior harnesses re-run after the stub change,
  counts identical, zero `[FAIL]` markers.
- Local OpenSim answers on `http://127.0.0.1:9000/`
  (HTTP 404 = grid listening).
- NOT verified (pending, labelled in code and docs):
  Qt 6 build (no Qt 6 on VM); base `.so` link (no C ABI
  export yet); live reporting leg (capture → file →
  reload → flush to the real endpoint) waits on the
  `.so` + the Vercel deploy (Joe-gated) + a live session.

## 9. Live leg (not claimed)

L1: a test capture lands in `bug-reports/` as
`<id>.json` (crash-safe write). L2: relaunch restores
the queue from the files (dedupe by id). L3: flush
posts to the local collector stub and the file arrives
in its `inbox/`; a 500 keeps the report queued. L4:
flush to the real Vercel endpoint once deployed, and
the report arrives in Tinker's Telegram chat. L5: a
real crash (signal) captures, persists, and chains to
the default handler. All five wait on the `.so` link;
L4 additionally waits on Joe's Vercel reconnect
decision.
