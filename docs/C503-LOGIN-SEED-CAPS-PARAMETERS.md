# C503 — Login/seed response caps (Linux parameters)

Mirror cycle 503. Android origin `ce10de8b0f92966eebae48862e3580ef50c76f40`
in delta `bca61a0a..8707335d`; caps slice = `Login.kt`, `Caps.kt`,
`LoginResponseCapTest.kt`, read exact via PAT `gh.py` (compare + commit +
`Http.kt`/`Caps.kt` contents at `8707335d`, `GH_LIMIT=1000000`, uppercase).
Camera-bookmark Linux leg still owed separately — not this chunk.
Base untouched (U-67).

## Semantics (exact)

| Reply | Before | After | Why |
|---|---|---|---|
| XML-RPC login (`MAX_XMLRPC_RESPONSE_BYTES`) | 1 MiB | **16 MiB** | inventory skeleton + buddy list + gestures scale with account; large Agni accounts were blocked outright (Erin, 2.0.247); matches `Http.DEFAULT_MAX_RESPONSE_BYTES` |
| Capability seed (`MAX_SEED_RESPONSE_BYTES`, new) | 1 MiB | **8 MiB** | full capability map + inline SimulatorFeatures; 30 s timeout unchanged |
| EventQueueGet (`MAX_EVENT_QUEUE_RESPONSE_BYTES`, new) | 1 MiB | **8 MiB** | batch scales with queued activity; 45 s poll timeout unchanged |
| Small capability (`MAX_CAPABILITY_RESPONSE_BYTES`) | 1 MiB | 1 MiB | SetDisplayName, SimulatorFeatures, GetDisplayNames, legacy material stay tight |
| `/get_grid_info` (`MAX_GRID_INFO_RESPONSE_BYTES`) | 1 MiB | 1 MiB | small fixed-shape document |

Enforcement is unchanged cycle-455 machinery: declared length rejected
before reading, 8 KiB streamed chunks, throw on crossing, exact-cap
succeeds, cap+1 fails, no pre-allocation of untrusted declared length,
and status ≥ 400 error bodies still capped at 64 KiB whatever the
domain cap. The raise is per-domain, never a blanket raise.

## Linux translation

- `include/linkpoint_linux/LoginSeedCaps.h` (D-C503-1..6) is the policy;
  `HttpResponseCap.h` domain table updated in place (`LoginXmlRpc` 16 MiB,
  `EventQueue` 8 MiB, appended `Seed` = 13 at 8 MiB; existing domain
  values unchanged for ABI stability).
- Qt wiring **pending (contract-only labelled)**: `QNetworkReply`
  `readyRead` streaming with `abort()` on crossing, declared
  `Content-Length` checked first, bounded `readBufferSize`, never
  unbounded `readAll()`. No Qt 6 on this VM; no HTTP surface in `src/` yet.
- Login progress: cancellable `QDialog`/`QProgressDialog`, Esc cancels,
  focus returns to the login form, AT-SPI status names the phase and
  never the password. Mouse + keyboard desktop parameters throughout.
- A cap rejection is deterministic — no automatic retry; the error names
  reply kind, cap, and declared size when known. Caps are not user
  tunables (Android exposes none). Seed/event caps live in the base
  linuxX64/linuxArm64 `.so` session layer; the shell surfaces status.

## Defects/gaps recorded, not copied (8)

1. Android tests never probe exact 16/8 MiB or cap+1; EventQueue is
   asserted only as a constant, never polled. Linux harness adds both.
2. `/get_grid_info` 1 MiB retention untested upstream.
3. Small-cap test calls `readBoundedBytes` directly, not the
   SetDisplayName/GetDisplayNames/material call sites.
4. Fake transport bypasses `effectiveResponseCap`; 64 KiB error rule
   untested on these paths upstream (covered here).
5. Seed fixture pads an unknown `Padding` key — parser tolerance, not a
   realistic large seed shape.
6. `MAX_XMLRPC` widened private→internal for the test; Linux keeps the
   constant in the policy header.
7. Still hard-fails above 16/8 MiB with no fallback/telemetry/distinct
   diagnosis upstream; Linux adds diagnosis text only.
8. Body + parsed-tree copies coexist; other account-scaled 1 MiB cap
   RPCs were not audited in this slice — neither invented here.

## Verification

`login_seed_caps_harness` (ASan+UBSan) + `build_manifest_harness` +
`version_metadata_harness`; counts in `docs/VERIFICATION.md`.
Pending: Qt 6 wiring, base linux `.so`, live large-account login leg.
