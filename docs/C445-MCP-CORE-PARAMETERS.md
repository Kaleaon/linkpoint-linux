# C445 — MCP relay/protocol/policy core (Linux parameters)

Mirror cycle 445, Linux leg. Target: Android
`5959400e1f409846bf418f3b11eb1c38b9743f84`
("feat(mcp): add MCP relay client, test runner, and session
bridge enhancements", parent e3118ece) **sub-chunk A only**:
core `McpRelayProtocol.kt` (new, +268), `McpProtocol.kt`
(+316/−106), `McpLocalServer.kt` (+123/−22),
`McpPolicyController.kt` (+37/−2), read exact via the PAT
route (gh.py GET, GH_LIMIT=1000000, uppercase) plus the full
files at that commit. Sub-chunks B–E (OkHttp relay client,
app test runner, session bridge, UI/prefs) are **not** in this
cycle. PR80 bridge FGS lifecycle was cycle 436 — credited,
not re-mirrored.

## What landed

Pure C ABI contract in `include/linkpoint_base.h`, computed
for real by the labelled stub, checked by
`tools/mcp_core_harness.cpp` (814 checks):

- **Catalogue** (`McpProtocol`): `PROTOCOL_VERSION`
  "2025-03-26", `SERVER_VERSION` **1.1.0**; 4 access scopes
  (LOOPBACK / LAN / REMOTE_PUBLIC / INTERNET_RELAY) with exact
  labels+summaries; 3 permission profiles (SAFE_DEFAULT /
  INTERACTIVE_ASK / FULL_APP_TEST); 7 tool categories;
  OFF/ASK/ALLOW; **30 tools** (9 read-only, 3 app-control,
  3 testing, 7 navigation, 4 social, 2 creative, 2 world-build;
  defaults 12 ALLOW / 16 ASK / 2 OFF; confirmation floor only
  on `rez_prim` + `rename_object`; 84 schema props, 16
  required) with per-prop name/type/required; 10 resources
  (all `application/json`); 4 prompts with templates.
  Schema helpers: `objectSchema` always emits
  `{type:object, properties:{…}}`, `required` key iff
  non-empty; `emptyObjectSchema` = 0 props, no required key.
  `McpExecutionResult.imageBase64/imageMimeType`: text block
  always, image block iff base64 non-blank, mime defaults
  `image/jpeg`; resource-read mime `text/plain` on error else
  `application/json`.
- **URL validation** (`McpRelayProtocol`): relay = `wss://`
  (plain `ws://` loopback only: 127.0.0.1 / localhost / ::1);
  public endpoint = `https://` (plain `http://` loopback or
  RFC-1918 private LAN only — 10/8, 172.16/12, 192.168/16),
  empty/`/` path normalised to `…/mcp`. Embedded userinfo
  always rejected; cloud metadata hosts blocked
  (169.254.169.254, metadata.google.internal, metadata.goog,
  100.100.100.200, fd00:ec2::254) plus all 169.254/16
  link-local. Exact Android reason strings; effective ports
  443/80 defaults.
- **Relay frames**: malformed JSON → rejected −32700;
  `{"type":"ping"}` → `{"type":"pong"}`; pong/relay_ack → no
  reply; envelope `{bearerToken, clientName, correlationId,
  payload}` requires a valid token (−32001, error wrapped
  `{type:mcp_response,correlationId,payload}` iff correlation
  present); direct JSON-RPC only on an authenticated socket
  or with a valid in-frame token, auth fields stripped before
  dispatch; `clientName` trim + take(48) + fallback
  "Internet Relay Client"; notification RPC → no reply.
- **Server policy** (`McpLocalServer`): defaults
  127.0.0.1:8765, 64 KiB body cap, 8 workers, 55 s socket
  timeout, 32-byte token, ≥16-byte token required at start,
  backlog 32, ≤64 headers, 4096-char lines. Auth rate limit:
  **5 failures → 60 s lockout** per source IP, `Retry-After:
  60`, bucket cleared on success/expiry. `verifyRawToken`:
  blank false, provided trimmed, equal length, constant-time
  compare; Bearer prefix exact case-sensitive `"Bearer "`.
  Host allowlist (loopback + advertised + bind unless
  0.0.0.0; public hosts only in REMOTE_PUBLIC; private-LAN
  host only LAN/REMOTE_PUBLIC with bind 0.0.0.0) and Origin
  allowlist (`null` rejected, http/https only, public hosts
  honoured whenever listed — Android as-is). Endpoint URL:
  REMOTE_PUBLIC + non-blank public URL verbatim, else
  `http://advertised:port/mcp`. HTTP check order pinned:
  Host 403 → Origin 403 → rate-limit 429 → auth 401 →
  GET /health → 404 → 405 → 413 → dispatch (202 for
  notifications). `processJsonRpc`: parse −32700,
  missing/blank method −32600 **before** the notification
  check, absent id or `notifications/…` → no response,
  8 handlers (initialize/ping/tools/list/tools/call/
  resources/list/resources/read/prompts/list/prompts/get),
  else −32601.
- **Policy** (`McpPolicyController`): `applyPermissionProfile`
  clears session approvals, then per tool — SAFE_DEFAULT =
  catalogue defaults; INTERACTIVE_ASK = read-only +
  `stop_movement` ALLOW, floor tools OFF, rest ASK;
  FULL_APP_TEST = floor tools ASK, rest ALLOW; audit
  `PROFILE_<name>`. `setPermission` floor clamp ALLOW→ASK,
  session approval cleared unless effective ALLOW; unknown
  tool permission OFF. Audit: approval timeout 45 s, ring
  100 newest-first, client take(40), summary take(160), note
  take(120), ids take(12)/take(10); argument summary redacts
  any key containing `password`/`token` (case-insensitive) to
  `[REDACTED]`, other values repr take(48), empty args
  `(no arguments)`.

## Linux parameters (translation, not copy)

- **D-C445-1 — contract only.** No Qt MCP surface exists in
  `src/` (LoginDialog/SessionController/main only). This is a
  pure C ABI contract for the future Qt 6 shell
  (QTcpServer/QWebSocket + QJsonDocument, desktop
  mouse+keyboard, XDG config paths). No socket verb is
  declared or exercised; the harness opens nothing.
- **D-C445-2 — server name/port are Linux parameters.**
  Android pins `SERVER_NAME "linkpoint-android"` and default
  port 8765; both are recorded as contract constants, but the
  Linux shell must advertise its own name and take its bind
  port from deployment configuration (this VM's permanent
  port registry governs any local bind during development —
  never an ephemeral port), not copy Android's.
- **D-C445-3 — URL parser subset.** The stub hand-parses
  scheme/authority/path to mirror `java.net.URI` outcomes for
  the pinned cases; IDN/punycode, percent-encoded hosts and
  exotic URI forms are shell work (QUrl) and are not claimed
  equivalent. Host comparison is lowercased, brackets stripped.
- **D-C445-4 — token compare.** Constant-time only over equal
  lengths; length mismatch returns immediately (Android
  behaviour, leaks token length only). Per-IP buckets, the
  worker pool and socket timeouts are shell state; the
  contract pins the numbers and transitions.
- **D-C445-5 — JSON is shell work.** Correlation ids and RPC
  ids are echoed verbatim as JSON elements on Android; the
  contract pins the wrapping/strip/dispatch decisions, the Qt
  shell owns QJsonDocument parsing/serialisation.
- **D-C445-6 — audit redaction mirrored as-is.** Only
  top-level keys containing `password`/`token` are redacted;
  nested secrets or differently-named credential fields are
  not — flagged, not silently "improved", so parity stays
  honest. Same for Origin public-host handling above.
  Form superseded cycle 451: Android ffc5db73 harmonized
  both MCP sides to the house form `[REDACTED]`
  (BugReportModels/ErrorRecoveryManager), replacing the
  star-mask mirrored here originally.

## Not mirrored (catch-up)

Qt TCP/WebSocket server + relay client wiring, QJsonDocument
RPC dispatch, approval-card UI, audit-log UI, live MCP client
leg (initialize/tools/call over loopback + relay), base `.so`
link. Core catalogue/policy/URL rules are base candidates
(U-67); base untouched this cycle.
