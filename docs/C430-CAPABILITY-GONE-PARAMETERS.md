# C430 — Seed / ExtEnvironment 404/410 is capability-gone (Linux parameters)

Mirror cycle 430 (Dec 10, 2026). Target: Android
`4fb59a32d6fb8802cef253ec697e024f4da0313d`
`fix(caps): seed/ExtEnvironment 404 is capability-gone, not a
retryable crash` (5 files, +187/-4: `ViewerSession.kt`,
`net/Caps.kt`, `net/ErrorRecoveryManager.kt`, plus
`ErrorRecoveryTest` / `SessionRobustnessTest` vectors), read
exact via the PAT route.

## The bug

A simulator answering 404/410 for the seed capability has
deleted the whole cap set for that sim session — region
restart, agent re-established elsewhere, or a duplicate login
revoked it — while the UDP circuit stays up. The viewer
retried the dead seed and ExtEnvironment URLs 3× each, filed a
NETWORK_ERROR bug report, and then sat CONNECTED but cap-less
(no event queue, inventory, or environment) with stale
capability URLs retained. Retrying a deleted URL can never
succeed; only a fresh seed (re-login / new region entry) or
the sim re-creating the caps at the same seed restores them.

## Contract (C ABI, `include/linkpoint_base.h`)

- **Typed failure**: `CapabilityGoneException(status, what)`
  extends `PermanentFailureException` extends `IOException`.
  `lp_cap_gone_classify` / `lp_cap_gone_message`: only 404 and
  410 are capability-gone, for both subjects (`"Seed
  capability"`, `"ExtEnvironment"`); exact message
  `"<what> answered HTTP <status> (capability gone)"`. Every
  other non-OK status keeps the generic retryable
  `IOException` path (`"<what> answered HTTP <status>"`).
  Cancellation is rethrown before either catch.
- **Error recovery**: a `PermanentFailure` stops after exactly
  **one attempt** however large `maxRetries` is, is removed
  from the retry queue (`isRetrying` recomputed), logs
  `"<code>_GONE"` telemetry
  (`"<description> cannot succeed by retrying: <error>"`), and
  never raises the active-error / bug-report path — a known
  grid condition is not a client crash.
  (`lp_cap_gone_recovery`, `lp_cap_gone_telemetry_*`.)
- **Caps supervisor** (`lp_cap_gone_supervisor_step`), order
  exact: stale seed → ignore; DISCONNECTED / LOGGING_OUT →
  ignore; otherwise drop stale caps + forget the environment
  base, count the probe, log `caps` / `CAPS_FETCH_GONE`
  (`"Seed capability is gone (probe <n>/6)"`), and:
  - probes > `MAX_SEED_GONE_PROBES` (6), i.e. the 7th gone
    answer: Disconnected notice `"The region's capabilities
    expired and could not be restored"`, teardown, stop — so
    auto-relogin fetches a fresh seed instead of stranding the
    session. Total seed fetches for a permanently-gone seed:
    **7** (Android test vector).
  - probe 1 only: Error notice `"The region's capabilities
    expired; trying to restore them…"`.
  - otherwise delay `baseBackoffMs * (1 << probes)` when the
    base is > 0 (doubling: 2×, 4×, … 64× the base — the sim
    restart window) and re-probe the same seed. A successful
    seed fetch resets the probe count to 0.
- **Refresh handoff**: a capability-gone inside a caps-refresh
  retry task (event-queue restart / refresh) is swallowed and
  handed back to the supervisor — restart caps with
  `preserveEnvironment = true`, no telemetry of its own, no
  disconnect (`lp_cap_gone_refresh_handoff`).
- **Gone ExtEnvironment** (`lp_cap_gone_environment_step`):
  fetched **once**, forgotten (only when the env base is still
  the one fetched — a later caps refresh installs a fresh
  one), never retried, **never disconnects**; the
  fallback/fixed environment stays. Telemetry:
  `environment` / `ENV_FETCH_GONE` / `"ExtEnvironment
  capability is gone; keeping the current environment"`.
- **Teardown** (`lp_cap_gone_teardown`): clears the
  capability map and the environment base alongside the seed
  capability and circuit code, before job cancellation, so a
  later login (or a still-running fetch) cannot reuse a dead
  session's caps.
- Seed POST / ExtEnvironment GET timeout stays 30 000 ms.

## Linux parameters

- Qt 6 shell: the Error notice is a non-modal status/banner
  line (desktop window stays usable; no Android-style toast),
  the Disconnected notice lands on the existing disconnect
  card, and auto-relogin reuses the c426 background-session
  policy. Keyboard-first dismissal, XDG config unchanged —
  this chunk adds no preference.
- No new localhost surface: any local probe stays on the
  permanent 127.0.0.1:18777 (OpenSim 9000 exempt); the harness
  opens no socket at all.

## Decisions

- **D-C430-1**: no caps-supervisor / error-recovery surface in
  `src/` (only a `seedCapability` field on the login result),
  so this lands as a pure-resolver contract + harness,
  labelled; Qt/session wiring is catch-up. No
  Qt/session/HTTP/socket verb declared.
- **D-C430-2**: 404 and 410 only. Other 4xx/5xx (incl. the
  event queue's 499/502/503/504 offline family from c424)
  stay generic/retryable — never widen "gone" by analogy.
- **D-C430-3**: probe budget is 6 re-probes / 7 total fetches
  with `base * 2^probes` delay; disconnect only when the
  count *exceeds* 6. Do not "fix" the off-by-one.
- **D-C430-4**: permanent failures never file a bug report
  and never set the active error, on any category.
- **D-C430-5**: a gone ExtEnvironment alone never disconnects
  and is never retried; environment is optional.
- **D-C430-6**: base untouched (U-67 in flight); the typed
  permanent-failure + supervisor policy is a base candidate
  for consolidation, mirrored here as contract only.

## Catch-up (not mirrored)

Qt banner/disconnect-card/auto-relogin wiring; live
seed-gone → re-probe → disconnect/relogin and
ExtEnvironment-gone legs against a real sim; base `.so`
export of these resolvers. Qt 6 build still pending (no Qt 6
on this VM).
