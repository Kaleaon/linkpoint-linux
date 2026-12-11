# C431 — Seed-capability reuse, permanent-4xx fast-fail, handover escalation

Mirror cycle 431 (Dec 10, 2026). Target: Android PR #87 merge
`d51a1c1951203e99bb7db9a1a4cc79b89e9739df`
`fix(net): avoid re-POSTing consumed seed capabilities, fail fast on
4xx, and escalate failed UDP rebind cleanly` (9 files +737/-101:
shell `ViewerHost.kt`; core `ViewerSession.kt`, `net/Caps.kt`,
`net/ErrorRecoveryManager.kt`, `net/Http.kt`, `voice/VoiceController.kt`,
`voice/VoiceSignaling.kt`; tests `ErrorRecoveryTest.kt`,
`MobileNetworkRecoveryTest.kt`), read exact via the PAT route
(`gh.py GET`, `GH_LIMIT=1000000`, uppercase method).

Builds on C424 (network handover / cancellable login+teleport) and
C430 (seed/ExtEnvironment 404/410 capability-gone). PR87's root
fact: Second Life's `seed_capability` URL is **single-use** — a
second POST answers HTTP 404. Re-POSTing it on every network
handover therefore manufactured capability-gone failures, bug
reports, and retry storms out of a healthy session.

## Contract (`include/linkpoint_base.h`, stub computes for real)

- **Permanent 4xx** (`lp_seed_reuse_http_permanent`):
  `HttpStatusException.isPermanentClientError` = status in
  400..499 except 408 (Request Timeout) and 429 (Too Many
  Requests). Seed and ExtEnvironment failures now throw the typed
  `HttpStatusException` instead of a plain `IOException`, messages
  unchanged (`"<what> answered HTTP <status>"`).
- **Non-retryable** (`lp_seed_reuse_non_retryable`):
  `ErrorRecoveryManager.isNonRetryable` walks the cause chain —
  any `PermanentFailureException` (incl. capability-gone, C430) or
  permanent-4xx `HttpStatusException` fails fast: exactly 1
  attempt, `"<code>_GONE"` telemetry, queue removal, **no active
  error** (no bug report). This generalises C430's
  permanent-only catch.
- **Silent exhaustion** (`lp_seed_reuse_retry_outcome`): new
  `RetryTask.reportErrorOnFailure` (default true). Transient
  exhaustion runs `min(maxRetries, 3)` attempts and always
  telemeters `"<code>_EXHAUSTED"` (`"Operation failed after
  <n> retries"`), but sets the active error only when reporting
  is on. Silent callers: `ENV_FETCH`, `EVENT_QUEUE_RECOVERY`,
  `CIRCUIT_TIMEOUT` — whose budget also drops 3 → **2**.
  Cancellation rethrows. Android vectors: 404/410 fail on
  attempt 1 with `CAPS_FETCH_GONE` and no `*_EXHAUSTED`; 429 then
  503 recovers on attempt 3; silent `CIRCUIT_TIMEOUT` runs 2
  attempts, `CIRCUIT_TIMEOUT_EXHAUSTED`, no active error.
- **Consumed-seed tracking**: `seedCapabilityConsumed` is set only
  when a seed fetch **succeeds** (Kotlin `.also` — a throwing
  fetch does not consume), and reset on new circuit, on teardown,
  and by a new-region `startCaps` (neither preserve-environment
  nor reuse-existing). `lastRebindStartedAt` (set on successful
  UDP rebind) resets with it.
- **Rebind caps decision** (`lp_seed_reuse_rebind_caps`):
  resolved caps are kept across a handover; the EventQueue
  supervisor restarts reusing them only if it stopped and
  `EventQueueGet` is present. The seed is POSTed only when caps
  are empty, the seed is non-blank and unconsumed, and no caps
  job is running.
- **startCaps reuse pass** (`lp_seed_reuse_start_caps`):
  `reuseExistingCaps` seeds the supervisor loop with the resolved
  caps and skips republishing caps, ObjectMedia dirty-marking,
  gesture fetch, voice region-entry, and ExtEnvironment install
  on that pass. Early return only when the seed is blank **and**
  there are no reusable caps. Fresh pass: publish, media,
  gestures, voice, env install; environment re-request only when
  not preserving or the current environment is the fallback.
- **One seed POST carries SimulatorFeatures**
  (`lp_seed_reuse_seed_fetch`): `Caps.WANTED` gains
  `"SimulatorFeatures"`; `fetchWithFeatures` returns
  `SeedResult(caps, simulatorFeatures)` — string-valued caps
  only, inline features map carried separately, non-map body →
  empty caps + null features (still consumed, probes reset),
  404/410 → capability-gone, other non-OK → `HttpStatusException`.
  `Caps.fetch` is now `fetchWithFeatures(...).caps`. Timeout 30 s.
- **Voice features without re-POSTing**
  (`lp_seed_reuse_features_source`, `..._cap_get`):
  `VoiceController.onRegionEntered` priority — prefetched inline
  features, else GET on the resolved `SimulatorFeatures` cap URL
  (30 s, `Accept: application/llsd+xml`; non-OK or unparseable →
  null; `"SimulatorFeatures"` sub-map wins over root), else null
  when the seed was already fetched, else the legacy seed POST.
  Early return when seed blank, nothing prefetched, no cap URL.
  Cancellation rethrows.
- **ExtEnvironment** (`lp_seed_reuse_env_step`): 404/410 keeps
  the C430 gone path; other permanent 4xx forgets the base (if
  still current), telemeters `ENV_FETCH_GONE` with
  `"ExtEnvironment unavailable (HTTP <s>); keeping the current
  environment"`, never retries, never disconnects. Transient
  failures enqueue silent `ENV_FETCH`; inside the retry, gone /
  permanent-4xx forgets the base and rethrows into the
  fail-fast path. Android vector: env 404 fetched exactly once,
  no active error, no `ENV_FETCH_EXHAUSTED`, stays CONNECTED.
- **EventQueue 404 recovery** (`lp_seed_reuse_eq_recovery`):
  error notice `"The event queue is gone (HTTP 404)"` and stop
  when gone refreshes reach the cap **or the seed is blank**;
  else silent `EVENT_QUEUE_RECOVERY` — reuse resolved caps when
  the seed is consumed and `EventQueueGet` survives, else POST
  once (marking consumed) then reuse, and on capability-gone
  hand back to the plain supervisor re-probe path (C430).
- **Supervisor escalation** (`lp_seed_reuse_supervisor_gone`,
  `..._generic`): stale-seed and DISCONNECTED/LOGGING_OUT guards
  first; caps + env base dropped; then if the EventQueue already
  went 404 (`goneRefreshes > 0`) **and** the seed was consumed,
  the sim evicted this session's caps — `CAPS_FETCH_GONE`
  telemetry (`"Region capabilities expired (<msg>); disconnecting
  for re-login"`), `Disconnected("The region's capabilities
  expired and could not be restored")` + teardown (Error notice
  `"The event queue is gone (HTTP 404)"` when no recovery
  manager), so auto-relogin acquires a fresh seed. Otherwise the
  C430 re-probe path. Generic failures: non-retryable telemeters
  `CAPS_FETCH_GONE` `"Seed capability unavailable: <msg>"` and
  stops (Error `"Could not reach the region's capabilities:
  <msg>"` only without a recovery manager); retryable failures
  enqueue `CAPS_FETCH` only while the seed is unconsumed, and the
  task re-checks consumed before POSTing, then republishes
  (media/gestures/voice/env) and restarts reusing caps.
  Android vector: EQ 404 + consumed-seed 404 disconnects after
  exactly 2 seed fetches (initial + one probe), no active error,
  no `CAPS_FETCH_EXHAUSTED`.
- **Handover probe** (`lp_seed_reuse_handover`):
  `probeOrReconnectAfterHandover` is single-flight (CAS), runs
  only from CONNECTED with a circuit, rebinds UDP in place, and
  polls every **50 ms** for `reconnectProbeMs` (session
  parameter; PR87 tests pin 120/200 — no default appears in the
  diff, so the contract takes it as an input, D-C431-3) for any
  packet newer than the pre-rebind stamp. An answer (or leaving
  CONNECTED) ends it. Silence enters RECONNECTING, rebinds and
  probes once more; an answer restores CONNECTED and clears the
  active error; continued silence — unless already DISCONNECTED
  or LOGGING_OUT — telemeters `HANDOVER_RECONNECT_ESCALATED`
  (`"Simulator did not answer after network handover;
  escalating to full reconnect"`), emits
  `Disconnected("The simulator stopped responding")`, and tears
  down for full-login auto-reconnect. The single-flight flag
  always clears. Android vectors: repeated rebinds keep seed
  fetches at 1, no `CAPS_FETCH*` telemetry, stays CONNECTED;
  silent sim escalates to DISCONNECTED with seed fetches still 1.
- **Circuit-lost suppression**
  (`lp_seed_reuse_circuit_lost_notice`): the
  `"The simulator did not answer the circuit request"` Error
  notice for a lost `UseCircuitCode` is suppressed while a
  teleport retry is pending, while RECONNECTING, or after any
  rebind has started.
- **Shell rules** (`lp_seed_reuse_host_*`): handover launches the
  probe only on generation advance + online + **CONNECTED**
  (RECONNECTING no longer rebinds; the old queued
  `TRANSPORT_REBIND` retry is gone), breadcrumb `"Network
  handover (gen=<n>); probing active transport"`. The exact
  circuit-request Error text while RECONNECTING is
  breadcrumb-only (`"Suppressed transient rebind error: …"`, no
  alert sound, no bug capture). An active recovery error while
  offline, or coded `CIRCUIT_TIMEOUT` / `TRANSPORT_REBIND`, is
  expected handover recovery — breadcrumb `"Transient recovery
  notice [<code>]: <msg> (attempts=<n>)"` only; anything else
  captures. Auto-reconnect waits for connectivity
  (`"Auto-reconnect waiting for network connectivity"`, first
  online) before an attempt, then re-checks wants-connected,
  the preference, and already-connected. Exact strings are
  indexed by `lp_seed_reuse_string` (21 entries).

## Linux translation

Desktop window, keyboard-first, XDG config. Interface change
arrives via NetworkManager / route watch rather than Android
connectivity callbacks; the generation counter and CONNECTED-only
probe launch carry over unchanged. Breadcrumb-only suppression
maps to the diagnostics log + no desktop notification / no bug
capture; the alert sound maps to the freedesktop notification
sound. No Android foreground-service or `WifiLock` counterpart is
declared.

## Decisions

- D-C431-1: contract only — no Qt/session/HTTP/socket verb is
  declared; `src/` has no caps-supervisor, voice, or
  network-handover surface. Wiring is catch-up.
- D-C431-2: Linux parameters above; behaviour travels via
  linkpoint-base, the shell re-expresses it.
- D-C431-3: `reconnectProbeMs` has no default in the PR87 diff
  (tests inject 120/200), so the contract pins the 50 ms poll
  and the two-round shape, not a guessed window.
- D-C431-4: `TRANSPORT_REBIND` survives only as a suppressed
  active-error code in the shell; nothing enqueues it any more.
- D-C431-5: C430's re-probe path is retained for a first
  seed-gone; escalation requires EQ-gone **and** consumed seed.
- D-C431-6: base untouched (U-67 in progress); this policy is a
  base candidate. Contract-only honestly labelled: no base `.so`
  / Qt surface yet.

## Catch-up

Qt network-observer / banner / disconnect-card / auto-reconnect
wiring; live handover leg (interface switch against a real
region: caps reused, seed POSTed once, silent-circuit escalation
to re-login); base `.so` link; Qt 6 build.
