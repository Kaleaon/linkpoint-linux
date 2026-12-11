# C436 — MCP bridge timeout + lifecycle (Linux parameters)

Mirror cycle 436 (Dec 10, 2026). Target: Android PR #80 merge
`ea44e0243807be709214bcf84a2a6652e1b7a803` (parents `1bc47c84` +
`6e896bc0`, 7 files +476/-28), read exact via the PAT route
(`gh.py GET`, `GH_LIMIT=1000000`, uppercase; compare
`1bc47c84...ea44e024` for patches). `fix(mcp): handle Android 15+
FGS timeout and tighten McpBridgeService lifecycle`.

## Android contract extracted

- Manifest: `.McpBridgeService`, `exported=false`,
  `foregroundServiceType=dataSync`, **`stopWithTask=true`** (new).
- Every `onStartCommand` path returns **`START_NOT_STICKY`** (2);
  `START_STICKY` is gone (kill-switch path included).
- **Null intent** (OS restart): `shutdownAndStop(clearEnabledPref=
  false, Stopped, stopSelf(startId))` — never silently resurrect a
  dataSync FGS, and the enabled pref survives.
- **Kill switch**: policy `triggerKillSwitch("Notification")` +
  notification "Kill Switch engaged — agent actions halted";
  service, server, relay and watchdog all keep running.
- **Disabled**: shutdown, clear enabled pref, Stopped,
  `stopSelf(startId)`.
- **Missing policy/bridge**: `Failed("Viewer session is not
  initialized yet.")`, `stopForeground(REMOVE)`, `stopSelf(startId)`
  — watchdog/server/relay/pref untouched (D-C436-2, as landed).
- **Enabled start** (idempotent restart): scope/port/URLs/enabled
  prefs written first, `cancelIdleWatchdog()`, `stopServerAndRelay()`,
  status Starting, then inside try: `startForegroundNow(...)`
  (moved inside the try, D-C436-3), server+relay start, Running,
  notification, `startIdleWatchdog()`. Any exception:
  `Failed(e.message ?: "Could not start MCP server")`, shutdown with
  pref cleared, status stays Failed, `stopSelf(startId)`.
- **`onTimeout(startId, fgsType)`** (API 35+) and
  **`onTimeout(startId)`** (API 34 fallback) and **`onTaskRemoved`**:
  shutdown, clear pref, Stopped, foreground removed, unconditional
  `stopSelf()` — stop well inside Android's grace window, never
  `ForegroundServiceDidNotStopInTimeException`.
- **`onDestroy`**: cancel watchdog, stop server+relay, remove
  foreground, status Stopped unless it is Failed.
- **Idle watchdog**: daemon single-thread scheduled executor
  (`linkpoint-mcp-idle-watchdog`), `scheduleWithFixedDelay` initial
  = period = 60 000 ms, evaluation wrapped in `runCatching`;
  cancel is `future.cancel(false)` + `executor.shutdown()` (never
  `shutdownNow`), both `runCatching`. Evaluation: no server → keep;
  `idleMs = max(0, now - server.lastActivityAtMs)`; connected probe
  exception counts as disconnected (D-C436-4); threshold
  **900 000 ms disconnected / 3 600 000 ms connected**; stop when
  `idleMs >= threshold` (clear pref, Stopped, unconditional stop).
- **`McpRuntime.isSessionConnected`**: default `{ false }`;
  `ViewerHost` wires `{ session.state == CONNECTED }` (only
  CONNECTED counts). Host start failure is now caught:
  pref cleared, `Failed(e.message ?: "Could not start MCP
  foreground service")`. Host disable: `stopService` + Stopped.
- **Core `McpLocalServer.lastActivityAtMs`** (+4 lines, the
  base-candidate delta): `@Volatile`, initialised `clock()` at
  construction, reset in `start()` after the socket binds, refreshed
  at `processJsonRpc` entry — before parsing, so malformed bodies
  and notifications count; transport/auth failures before
  `processJsonRpc` do not refresh (D-C436-5, as landed).
- Test-fixture only (D-C436-6): `FakeSim.suppressLogoutReply`
  (default false) suppresses the `LogoutReply`; the mobile-network
  recovery test sets it before cancelling a logout. No product
  behaviour. Android tests pin the timeout/task/null/idle vectors
  (10 min disconnected keep, activity resets, 15 min stop; 30 min
  connected keep, 60 min stop) and the manifest attributes.

## Linux translation (C++ + Qt 6, Filament/Vulkan, base .so C ABI)

No MCP bridge, Qt service or notification surface exists in `src/`
(LoginDialog/SessionController/main only), so this lands as a pure
C ABI lifecycle contract in `include/linkpoint_base.h`
(`lp_mcp_bridge_step`, `lp_mcp_idle_step`, `lp_mcp_activity_step`,
`lp_mcp_watchdog_step`, `lp_mcp_connected_step`,
`lp_mcp_logout_reply_step`, constants, strings) computed for real
by the labelled stub, plus `tools/mcp_bridge_lifecycle_harness.cpp`.
Contract-only, honestly labelled (D-C436-1): no Qt/thread/HTTP/
socket verb is declared.

For the future Qt 6 shell, the parameters translate as: a bounded
bridge worker owned by the main window (never detached/auto-
restarting — the `START_NOT_STICKY` + `stopWithTask` analogue is
"dies with the app, never resurrects on its own"); a `QTimer`
60 s watchdog on the GUI thread or a named worker thread; idle
thresholds 15 min disconnected / 60 min connected against a
`lastActivityAtMs` refreshed at JSON-RPC dispatch entry; kill
switch as a tray/menu action that halts agent actions without
stopping the bridge; enabled/scope/port/URL prefs in XDG config
(`~/.config/linkpoint/`), cleared on timeout/task-end/disabled/
start-failure but not on an unexpected-restart shutdown; status
Stopped/Starting/Running/Failed surfaced in the status bar.
Keyboard-first, resizable window, no touch gestures. The core
`lastActivityAtMs` delta and the lifecycle policy are
linkpoint-base candidates; base untouched this cycle (U-67).

## Catch-up / pending

Qt 6 build (no Qt 6 on VM), base .so link (no C ABI export yet),
Qt bridge worker/timer/tray wiring, live idle-timeout and
kill-switch leg against a real MCP client. Nothing here claims a
running Linux MCP server.
