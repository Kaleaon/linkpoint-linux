# C506 — Login HTTP reply size limit (Android PR #376)

Mirror cycle 506, Linux leg. Origin: Android PR #376
merge `3b4a2710`, head `7ccdf21e`, base `28352ca3`,
4 commits, 7 files +384/-60, read exact via PAT
`gh.py` (pulls/376 + files + Http/Caps contents at
merge and main `b90f15c1`). Credits cycle-455
`HttpResponseCap.h` and cycle-503 `LoginSeedCaps.h`.
Camera-bookmark Linux leg still owed, not claimed.

## What actually changed upstream

The PR body is stale: it claims login 1→16 MiB and a
4 MiB capability cap. The diff does neither — at its
base, login was already 16 MiB and seed/EventQueue
already 8 MiB (ce10de8b, mirrored cycle 503), small
capability and grid-info 1 MiB. Mirroring the body
would regress seed/event to 4 MiB; Linux keeps
16/8/8/1/1 MiB exactly (D-C506-1).

The real delta: a typed `HttpResponseTooLargeException`
(IOException subclass, `maxBytes` + `declaredLength`
default -1, exact default messages, caller-message
override) thrown by `readBoundedBytes` (declared and
streamed), the raw fixed-length and chunked readers
(chunked message custom, declared -1), and
`CachingHttp`'s cache-hit guard (declared = cached
size, custom message); `LoginClient.login` gains
`maxResponseBytes = 16 MiB` (require ≥ 0, applied on
every indeterminate hop) and maps that post's typed
failure to `LoginFailure(reason=code=
"response_too_large", mfaRequired=false, message=
"The login server's response exceeded the maximum
supported size (<formatByteLimit>).")`;
`Caps.fetchWithFeatures`/`fetch` and `EventQueue`
gain `maxResponseBytes` parameters defaulting to
their 8 MiB constants, oversize propagating typed
with no structured mapping. `formatByteLimit`:
exact MiB → `n MiB`, other ≥1 MiB → one decimal,
exact KiB → `n KiB`, else `n bytes` (1536 → bytes).

## Linux translation

`LoginReplyLimit.h` (Qt-free) + typed
`httpcap::HttpResponseTooLarge` in place in
`HttpResponseCap.h` (6 throw sites). Qt plan
(contract-only, no Qt surface consumes this yet —
labelled pending): streaming abort on crossing,
declared length judged first, exact-cap accepts,
error bodies 64 KiB effective, login dialog surfaces
`response_too_large` deterministically with no auto
retry, Esc/focus/AT-SPI per c503. Linux additionally
requires seed/event cap parameters non-negative
(upstream validates only login).

## Defects not copied (9)

Stale PR body (above); unvalidated Caps/EventQueue
caps; login catch covers only `http.post` and
error-status failures report the 64 KiB effective cap
as the maximum; coarse unlocalized `formatByteLimit`;
streamed/chunked `declaredLength` lost (-1);
CachingHttp types only cache-hit, no eviction;
ephemeral-socket Android tests with no exact-cap,
negative-cap, or format-table probes (this harness is
socket-free, boundary-exact); zero cap allowed, hard
fail above cap with no fallback/telemetry; public
constant widening (Linux keeps policy-header values).

## Pending

Qt 6 build + QNetworkReply/QSslSocket wiring, base
linux `.so` C ABI, live large-account/new-user login
leg. Nothing here claims them.
