# C446 — MCP app-shell parameters (Linux)

Mirror cycle 446, sub-chunk B of Android
`5959400e1f409846bf418f3b11eb1c38b9743f84`
("feat(mcp): add MCP relay client, test runner, and
session bridge enhancements"), read exact via the PAT
route (commit + full blobs + patches). In scope ONLY:

- `McpOkHttpRelayClient.kt` +194 (new)
- `McpAppTestRunner.kt` +308 (new)
- `McpSessionBridgeImpl.kt` +801/-4
- `McpBridgeService.kt` +119/-20 (PR80 / cycle-436
  lifecycle residual only; foreground-service lifecycle
  itself was already mirrored, not re-landed)
- `ViewerHost.kt` +193/-6 (MCP part)

Sub-chunk A (core protocol/policy) landed cycle 445.
UI screens / prefs / teleport-history UI are other
sub-chunks, not this one.

## Linux translation

D-C446-1: there is no Qt MCP surface in `src/` (only a
`memcpy` false positive), so this is a pure C ABI
contract in `include/linkpoint_base.h`, computed for
real by `tools/linkpoint_base_stub.cpp` and checked by
`tools/mcp_app_shell_harness.cpp`. No socket, thread,
session, or UI verb is declared or exercised —
**contract only, labelled**. The future Qt 6 shell
expresses it with QWebSocket/QTcpServer +
QJsonDocument, desktop mouse+keyboard parameters, and
XDG config; it does not copy Android's foreground
service / notification / OkHttp shapes.

D-C446-2: ViewerHost's non-MCP additions in the same
diff (recent-teleport persistence, `teleportToHistory
Location`, local-grid start/stop bodies) belong to
their own sub-chunks. Only their MCP surface
(`manage_session` start/stop_local_grid,
`teleport_history_action`, recent count in app state)
is contracted here.

## Relay client (McpOkHttpRelayClient)

State: `active`, `connected`, `relayUrl`, `statusText`
(default `Off`). `start()` validates via the cycle-445
relay URL rule: invalid → state
`(false,false,rawUrl,reason)` and throws
IllegalArgumentException(reason); valid → dial with the
normalized URL. Dial state: active, not connected,
"Connecting to internet relay…". Handshake headers:
`Authorization: Bearer <token>` (never logged),
`X-Linkpoint-Mcp-Protocol: <PROTOCOL_VERSION>`.
Defaults: connect timeout 15 s, read timeout 0 (none),
ping interval 25 s, retry-on-connection-failure.
Worker pool 4 daemon threads
(`linkpoint-mcp-relay-worker`), single reconnect
scheduler (`linkpoint-mcp-relay-retry`), so approval
waits never stall pings.

- onOpen: if closed, close 1000 "Service stopped";
  else reset reconnect attempt to 0, state connected
  "Connected via encrypted WSS relay", send hello
  `{"type":"linkpoint_ready","protocolVersion":...}`
  with no credentials.
- onMessage: ignored when closed; otherwise dispatched
  to the worker pool, `allowUnenvelopedOnAuthenticated
  Socket=true`, default client name "Internet WSS
  Relay"; ReplyText → send, Rejected → send error text
  iff present, NoReply → nothing.
- onClosing: close 1000, then schedule reconnect
  "Relay closed (<code>)" unless closed.
- onFailure: ignored when closed; status
  "Reconnecting (HTTP <code>)…" or the exception class
  simple name ("Network error" fallback); log tag
  `McpOkHttpRelay`, code/class only, never the token.
- Reconnect: attempt = min(prev+1, 5),
  delay = clamp(1<<(attempt-1), 2, 30) s →
  2, 2, 4, 8, 16 s; status
  "<status> · retry in <delay>s".
  D-C446-3: the 30 s cap is unreachable given the
  attempt cap of 5 — recorded as-is, not "fixed".
- close(): idempotent (CAS); close socket 1000
  "Stopped", shutdown both executors, state
  `(false,false,validatedUrl,"Disconnected")`.

## Test runner (McpAppTestRunner)

`run(suite="all", includeNetworkProbe=false,
restoreOriginalRoute=true)`. Suite key trim+lowercase,
blank → "all". Suites/cases: security 3
(bearer_token_entropy, world_build_confirmation_floor,
internet_url_ssrf_and_tls_guards), storage 2
(cache_manager_and_disk_quotas,
graphics_preset_and_slurl_codecs), teleport_history 1,
renderer 3 (alias "shaders" selects renderer only),
navigation 1, session 1, networking 1 (+ grid_info_
live_probe iff includeNetworkProbe). "all" = 12 cases
(13 with probe). D-C446-4: an unknown suite runs zero
cases and the report still has `allPassed=true`
(failedCount==0) — as-is.

Each case: duration clamped ≥ 0 ms; a thrown exception
becomes FAIL with "<ExceptionClass>: <message>".
Report JSON keys: suite, allPassed, passedCount,
failedCount, skippedCount, durationMs, results[]
(suite/name/status/durationMs/details; status
PASS/FAIL/SKIP).

Case predicates contracted: token length ≥ 22; rez_prim
ALLOW clamped to ASK then previous permission restored;
URL guards (cleartext ws invalid, metadata invalid,
wss valid, https valid and normalized ending /mcp);
cache quota = limitMB×1024×1024 > 0 and used ≥ 0;
preset codec round-trip size 1 + SLURL
secondlife://Ahern/128/64/32; teleport merge dedupes
to 2, "harbor" filter 1, codec round-trip 2; shader
records with non-blank error fail (empty records pass);
render stats SKIP when disconnected, else drawn ≤
objectsInRegion or objects == 0; navigation walk:
connected → CHAT/PEOPLE/RADAR/MAP/MORE/WORLD then
MORE/SETTINGS, MORE/DIAGNOSTICS, 40 ms between steps,
restore original route iff requested; disconnected →
SETTINGS/DEVELOPER_SETTINGS/DIAGNOSTICS/MCP_AGENT
overlays; session SKIP when disconnected, else region
present and 0 ≤ x,y ≤ 256; networking FAIL on active
recovery error, else PASS with online/MCP/relay status.

## Bridge service residual (McpBridgeService)

`McpRuntime` gains a relay-state flow. Running status
gains `scope` (default LAN if lanEnabled else
LOOPBACK), `localLoopbackUrl`, `publicEndpointUrl`,
`relayUrl`. Extras: `mcp_enabled`, `mcp_lan_enabled`
(legacy), `mcp_scope`, `mcp_public_url`,
`mcp_relay_url`, `mcp_port`; kill-switch action and
channel id `mcp_bridge` unchanged (PR80), channel name
now "MCP Agent Server".

Scope resolution precedence: valid `mcp_scope` extra >
`mcp_lan_enabled` extra present (true→LAN, false→
LOOPBACK) > persisted scope. Port/public/relay from
extras or prefs; scope+port always persisted,
public/relay persisted only when the extra is present;
enabled persisted true. Restart sequence: stop server
and relay first, status Starting, foreground text
"Starting MCP server (<scope label>)…".

Per scope: LOOPBACK bind/advertise 127.0.0.1; LAN
advertise private LAN address, bind 0.0.0.0;
REMOTE_PUBLIC advertise LAN address with loopback
fallback, bind 0.0.0.0, and validate the public URL
only when non-blank (invalid → throw; valid →
allowedPublicHosts={host}); INTERNET_RELAY
bind/advertise loopback, then start the relay client
with the same bearer token, relay state forwarded to
the notification ("Internet Relay · <status>") while
the server lives. Non-relay scopes set relay state
"Off (<scope label>)". `lanEnabled` flag =
LAN || REMOTE_PUBLIC; local URL
`http://<advertised>:<port>/mcp`. Mode labels:
"Device only · ", "Wi-Fi / LAN · ",
"Internet Tunnel · ", "Internet WSS Relay · " +
endpoint/relay URL ("Connecting" fallback).
Any exception: stop server and relay, persist
enabled=false, status Failed(message or "Could not
start MCP server"), stopSelf. Disabled start and
onDestroy both stop relay before server and reset
relay state; onDestroy preserves a Failed status.
Missing LAN address error now ends "…use Device Only /
WSS Relay mode."

## ViewerHost MCP surface

New flows: relay state, access scope, public URL,
relay URL (lanEnabled derived LAN||REMOTE_PUBLIC),
plus navigation telemetry defaults — activeTab "CHAT",
activeMoreSubscreen null, activeWorldTool "NONE",
zenMode false, activeStartupOverlay "NONE", latest
world stats empty — each with a pending
(requestId, value) flow.

`setMcpServerEnabled` sends all six extras; disabling
also resets status Stopped and relay state.
`setMcpAccessScope` persists, derives lan flag, and
restarts iff Running. `setMcpLanEnabled` delegates to
scope LAN/LOOPBACK. Public/relay URL setters trim,
persist, and restart only when Running *and* in the
matching scope (REMOTE_PUBLIC / INTERNET_RELAY).
`applyMcpPermissionProfile` applies then persists the
exported permissions.

`requestAppNavigation(tab, moreScreen,
clearMoreScreen, worldTool, zenMode, startupOverlay)`:
one shared nanoTime stamp; each non-blank field is
trimmed+uppercased, sets the active value and the
pending pair; clearMoreScreen sets more to null with
pending (stamp, null); zenMode applies iff non-null.
Reporters set active values verbatim (no
normalization); consumers clear pending only on exact
requestId match.

## Session bridge (McpSessionBridgeImpl)

30 tools in executeTool order, 13 added this
sub-chunk (get_app_state, get_app_diagnostics,
list_saved_accounts, navigate_app, manage_session,
configure_viewer_settings, capture_viewport_and_scene,
run_app_test_suite, assert_app_state, control_movement,
teleport_history_action, send_social_message,
wear_or_detach_inventory); unknown tool →
"Unhandled MCP tool: <name>". 10 resources, 3 added
(app/state, app/diagnostics, app/render-stats);
unknown URI → "Unknown resource URI: <uri>".
Kill switch: always stop autopilot ("Halted by MCP
Kill Switch"), zero movement only when connected.

- navigate_app: tab ∈ {CHAT, PEOPLE, RADAR, MAP,
  WORLD, MORE}, overlay ∈ {NONE, SETTINGS, CONTROLS,
  DEVELOPER_SETTINGS, DIAGNOSTICS, MCP_AGENT}
  (trim+uppercase; D-C446-5: tab validated before
  overlay); moreScreen "NONE" clears; moreScreen
  without tab implies tab MORE; result keys navigated,
  connectionState, activeTab, activeMoreScreen
  ("NONE" fallback), activeWorldTool, zenMode,
  startupOverlay.
- manage_session actions: start_local_grid (poll
  15×100 ms for Hosting/Failed, else Starting),
  stop_local_grid, logout (already-disconnected is a
  success no-op), switch_alt (match resident/grid
  case-insensitively, ToS gate), login_saved
  (disconnected only, match, encrypted password
  present, ToS gate; remember+savePassword true),
  login_credentials (disconnected only, name+password
  required, ToS gate; remember true, savePassword
  false — D-C446-6). MFA token empty in both logins.
  Unsupported action lists all six.
- configure_viewer_settings fields in order:
  renderBackend (filament/pbr, gles/opengl_es/
  opengles/lumiya, or enum name), graphicsPreset
  (low/medium/high/ultra/recommended), showRenderStats,
  developerMode, performanceMonitor, drawDistanceMeters
  clamp 32..512, palette, layout, rlvaEnabled,
  miniMapVisible, aoEnabled, localHoverHeight (sync
  immediately). Unknown backend/preset errors *after*
  earlier fields already applied (partial apply);
  no recognized fields is an error.
- capture_viewport_and_scene: defaults includeScene
  and includeSnapshot true, resolveMissingNames false;
  image iff snapshot present with non-empty JPEG,
  mime defaults image/jpeg, null without image; scene
  markdown take(16000) iff includeScene; keys
  sceneObjectCount, sceneDrawnCount, hasViewportImage,
  imageWidthPx, imageHeightPx, activeBackend,
  sceneMarkdown.
- run_app_test_suite: suite default "all",
  includeNetworkProbe default false,
  restoreOriginalRoute default true; result is the
  report JSON, never an error result itself.
- assert_app_state: expectations expectedConnection
  State/expectedTab/expectedMoreScreen (case-insensitive
  equality), expectedRegionContains, expectedRender
  Backend (key/shortLabel/name), requireZeroShader
  Errors, requireNoActiveRecoveryError; result
  {passed, actual{...}, failures[]}, isError = !passed.
- control_movement: connected only; hover height
  applied first when present; actions forward,
  back/backward, left/strafe_left (+1), right/
  strafe_right (−1), up/ascend (forces fly),
  down/descend, turn_left, turn_right, fly_on,
  fly_off, stop; RLVa fly gate after action decode;
  durationMs clamp 50..3000 with timed reset to zero
  axes (fly preserved) only when an axis/turn is
  non-zero — fly_on/off alone never auto-resets.
- teleport_history_action: list (no connection
  needed; query filter; index/regionName/x/y/z as
  ints/timestampMs), back/forward/home/
  teleport_recent (connected + RLVa gates; home
  accepts landmark OR location permission;
  teleport_recent target by index, else regionName/
  query filter first match, else most recent).
- send_social_message: presence (online/away/busy by
  name or label, no connection needed), im and
  group_chat (connected, message trim take(1024)
  non-empty, resolve targetUuid or name substring
  case-insensitively among friends then nearby /
  groups, RLVa sendim gate).
- wear_or_detach_inventory: connected only;
  wear_item (UUID then name substring), detach_item
  (item, else bare UUID detach), wear_outfit
  (folder UUID then name substring, replaceOutfit
  default true).
- JSON builders: app state 20 keys (incl. mcpAccess
  Scope, relay connected/status, recentTeleportCount,
  localGridStatus), render stats 25 keys, diagnostics
  13 top-level keys (telemetry take(15), breadcrumbs
  take(25) iff included, mesh scan iff requested and
  connected), saved accounts (6 keys each, password
  presence only — never the password) + grids
  (key/label/loginUrl/tosAccepted) + local grid.
  Pre-existing builders' caps also pinned: recent chat
  limit clamp 1..50 default 20, search limit 1..50
  default 25, max distance 1..256 default 64, name
  take(48), nearby avatars take(40), inventory limit
  1..30 default 20, top folders take(20).

## Decisions

- D-C446-1 contract-only, no Qt/socket verb (above).
- D-C446-2 non-MCP ViewerHost bodies are other
  sub-chunks; only their MCP surface contracted.
- D-C446-3 reconnect 30 s cap unreachable (attempt
  cap 5 → max 16 s); recorded, not fixed.
- D-C446-4 unknown test suite = 0 cases, allPassed.
- D-C446-5 navigate_app validates tab before overlay.
- D-C446-6 login_credentials does not save the
  password; login_saved re-saves; MFA token empty.

## Catch-up / pending (honest)

Qt 6 build (absent on VM); base .so link (no C ABI
export yet — contract only); Qt QWebSocket relay
client + TCP MCP server wiring; Qt navigation/
telemetry, approval and audit UI; live MCP client and
relay legs. Base untouched (U-67); relay/test-runner/
bridge plans are base candidates.
