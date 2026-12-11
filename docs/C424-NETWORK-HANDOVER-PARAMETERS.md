# C424 — PR #72 network handover / cancellable login+teleport (Linux)

Mirror cycle 424 (Dec 10, 2026). Source: Android
`cd1ee0163fa9bc6feb4cdfcaac0071a13b852eda` (PR #72 merge,
parents `16c129fb` + `b41ab0ed`, 19 files +1678/-233),
read exact via the PAT route (`gh.py GET` commit,
`GH_LIMIT=1000000`): ViewerHost, AndroidConnectivityObserver,
OkHttpViewerHttp, DesignPackShells, ErrorRecoveryComponents,
LoginScreen, Root, strings, ViewerSession, Login, Models,
Caps, Circuit, ErrorRecoveryManager, Http, Messages,
NetworkMonitor + 14 new tests.

## Linux desktop translation (not a copy)

- Interface change is desktop-shaped: wired ↔ Wi-Fi, VPN
  up/down, dock/undock, suspend/resume. The "handle" is an
  interface id (NetworkManager / `QNetworkInformation`
  analogue), not Android `Network.networkHandle`; no
  Wi-Fi/cellular assumption, no `ACCESS_NETWORK_STATE`.
- No foreground service: Android's immediate
  `ViewerService` stop on DISCONNECTED / cancelLogin has
  no Linux counterpart and is NOT declared (D-C424-1).
  Desktop equivalent is cancelling the session jobs.
- Mouse/keyboard: Cancel/Reconnect/Retry/Dismiss are
  ordinary Qt buttons (Esc cancels login/teleport where
  the dialog already binds it — no new shortcut invented,
  PR #72 adds none); Android 48dp targets become the Qt
  desktop minimum height, not an ABI constant (D-C424-3).
- Banner placement in every layout pack (Android: Zen +
  all four DesignPackShells) is design-gated placement
  (D-C424-5); the visibility predicate is pinned here.
- HTTP cancellation mechanism is the Qt/base analogue of
  disconnect()/call.cancel(): abort the in-flight request
  on cancel, propagate cancellation, never swallow it.

## What landed (C ABI contract, pure resolvers)

- `LpConnectionState424` — DISCONNECTED 0, CONNECTING 1,
  CONNECTED 2, **RECONNECTING 3** (new, before
  LOGGING_OUT 4). Main/world stays mounted in
  CONNECTED + RECONNECTING; region title
  "Reconnecting…"/"Connecting…"/"—".
- Network generation — starts 0, offline→online
  increments, `notifyNetworkHandover` forces online and
  always increments; snapshot rule (offline for a
  non-active handle ignored, different online handle =
  seamless handover, same/first/null = setOnline(true));
  host collector rebinds only on generation advance
  while online + CONNECTED/RECONNECTING
  (`network`/`TRANSPORT_REBIND`).
- `Circuit.rebind` plan — closed refuses; else fresh
  socket (soTimeout 500 ms) swapped under lock, old
  closed after swap, sequence/pending/toAck/seen
  preserved, all pending reliable packets retransmitted
  immediately; send failure retries once on the new
  socket only if not closed and socket changed.
  `Messages.startPingCheck`: u8 `pingId & 0xFF` + u32
  `oldestUnacked & 0xFFFFFFFF`, unreliable.
- EventQueue supervision — offline pause (no failure
  counted, cancelled scope = CANCELLED), held-poll
  499/502/**503**/504 resets failures and keeps ack,
  404 = GONE_404, other non-ok throws; failure path
  counts to max 15 (was 5), backoff
  `min(base*failures, base*15)`, base 1000 ms, poll
  timeout 100 s. Exit enum CANCELLED/GONE_404/
  MAX_FAILURES.
- Caps supervision — GONE_404 refetches seed with delay
  `base*goneRefreshes`, stops at 4 refreshes with the
  404 notice; MAX_FAILURES enqueues
  `caps`/`EVENT_QUEUE_RECOVERY`, fetch failure enqueues
  `caps`/`CAPS_FETCH` (retry only if seed still current
  and not DISCONNECTED/LOGGING_OUT), else the
  capabilities notice. `preserveEnvironment` skips the
  env reset and refetches env only if still FALLBACK;
  env fetch 30 s, generation-gated apply,
  `environment`/`ENV_FETCH` retry.
- `rebindActiveTransport` plan — CONNECTED/RECONNECTING
  only, root required + root rebind must succeed, code
  current-else-login-else-0, position defaults
  128/128/30, root UseCircuitCode → AgentUpdate →
  StartPingCheck then each rebound child the same trio
  (pingSeq increments per ping), non-blank seed restarts
  caps preserving environment. Scene/heightmap/chat are
  NOT wiped.
- Watchdog — silence in CONNECTED: no recovery manager
  = "The simulator stopped responding" + teardown; with
  one = RECONNECTING, wait online up to silence timeout,
  `session`/`CIRCUIT_TIMEOUT` maxRetries 3, probe =
  rebind + poll 50 ms up to 3000 ms for
  `lastReceivedAt` advance or CONNECTED else throw;
  exhausted tears down. Any incoming circuit message
  while RECONNECTING flips CONNECTED + clears error.
- Teleport deadline/guards — 45 s deadline arms only
  with an attempt, fires only still-waiting (not
  cancelled, askedAt set, same attempt, non-terminal
  phase) clearing askedAt/request/awaiting-retry, fail
  "The teleport timed out before the simulator
  responded" + notice "Teleport timed out"; cancel sets
  the cancelled flag, start/complete/local clear it;
  send blocked only cancelled-with-no-session;
  `requireActive` updates drop when no session or
  cancelled; late TeleportStart/Progress (40 % / 65 %
  floor, blank-message texts) and TeleportFailed
  cannot reopen a cancelled session; stale-failure
  retry window keeps CONTACTING 40 %; TeleportFinish
  cancels the deadline, ARRIVING 90 %.
- Cancellation — `cancelConnection` no-ops when
  DISCONNECTED, else cancels the logout wait and tears
  down immediately (seed/circuitCode/teleport state
  cleared); logout teardown only for the same deferred
  still LOGGING_OUT (5 s wait). Login bounded: step
  20 s, overall 45 s, "Login timed out after 45s".
  HTTP abort-on-cancel + CancellationException
  propagation, including ErrorRecovery retry (task
  removed, isRetrying recomputed, rethrown).
- Redaction — sanitizeMap sensitive set extended with
  seedcapability/seed_capability/capability/capurl/
  cap_url/sessionid/session_id/circuitcode/
  circuit_code plus substrings session/capability/
  cap_url/capurl/seedcap; value `[REDACTED]`.
- Disconnect feedback — DisconnectNotice formatting
  (trim, blank → "The simulator stopped responding",
  trailing dots stripped, " in <region>" unless already
  contained case-insensitively, final dot); captured
  only when not user-initiated, region session-else-
  last-known, cleared on CONNECTED/login start/logout/
  dismiss; canReconnect gate; verbatim strings
  "Session disconnected", "Dismiss alert", "Cancel",
  "Reconnect to %1$s"/"Reconnect"; cancelLogin plan;
  retryActiveRecovery plan; recovery-banner visibility
  (!online || retrying || RECONNECTING); modal Safe
  Home teleports only when CONNECTED, else View Chat.

## Deliberately NOT declared

- No socket/HTTP/session/Qt verb (D-C424-1): `src/` has
  no network-monitor/recovery surface yet, so Qt wiring
  (interface observer, banner/card/cancel buttons in the
  login dialog and shells) is catch-up, labelled
  pending — contract only, not faked parity.
- No Android foreground-service, ConnectivityManager,
  OkHttp, or Compose symbol; no keyboard shortcut
  (none in PR #72).
- Forward/back untouched (D-C424-6): no movement symbol
  added; the teleport `setMovement(0,0,0)` on send is
  pre-existing behaviour, not re-pinned here.
- Base untouched (U-67 in flight); this contract is a
  base candidate — the core half (NetworkMonitor,
  Circuit, Caps, ViewerSession, Login, Http) belongs in
  linkpoint-base commonMain when U-67 lands.

## Pending (honest)

Qt 6 build (no Qt 6 on VM); base .so link; live leg
(interface switch mid-session against a real region,
EventQueue 404 seed refresh, watchdog rebind probe,
cancel during login/teleport) waits on Qt + base.
