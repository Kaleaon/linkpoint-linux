# C455 — Per-request HTTP response byte caps (Linux parameters)

Mirror cycle 455 (Dec 11, 2026). Target: Android PR #113
"Enforce per-request HTTP response byte caps in OkHttp and
UrlConnectionHttp", merge `39c53bfdc4fd095ef1aaadcd881a10877b1933d0`,
HEAD form at Android head `052ce1a27b4e9d402898a8c6ff0587bce2f26a85`,
31 files +883/-114, read exact via the PAT route (PR JSON + file
patches, `gh.py GET`, `GH_LIMIT=1000000`, uppercase verbs). Purpose:
an untrusted grid, region capability, or asset server must not be
able to OOM the viewer with an unbounded response body (CWE-789).

## Android semantics, exact

- **API**: `Http.get/post/put/delete/request` each gained
  `maxResponseBytes: Int = Http.DEFAULT_MAX_RESPONSE_BYTES`
  (16 MiB = 16777216), preserving source compatibility. Default
  `put` delegates to `post` forwarding the cap; default `delete`
  answers 405 with an empty body; default `request` routes
  GET/POST/PUT/DELETE (case-insensitive, body default
  `ByteArray(0)`, content type default `application/octet-stream`)
  forwarding the cap, and throws `UnsupportedOperationException`
  for any other method. `timeoutMs` default stays 30000.
- **Error cap**: `effectiveResponseCap(status, maxResponseBytes)` =
  `min(maxResponseBytes, Http.MAX_ERROR_RESPONSE_BYTES)` (64 KiB =
  65536) when `status >= 400`, else the caller cap unchanged
  (3xx included). A negative cap is
  `IllegalArgumentException("maxResponseBytes must be
  non-negative: N")` in `effectiveResponseCap`, `CachingHttp.get`,
  and `OkHttpViewerHttp.request`; `UrlConnectionHttp.request`
  fails its continuation with the same exception before any I/O.
- **Bounded reader**: `readBoundedBytes(stream, declaredLength =
  -1, maxBytes)` rejects a negative `maxBytes`
  (`"maxBytes must be non-negative: N"`), rejects
  `declaredLength > maxBytes` before reading
  (`"HTTP response body length D exceeds limit of M bytes"`),
  sizes its buffer `min(declaredLength, 65536)` when declared > 0
  else `min(maxBytes, 8192)` (a spoofed `Content-Length` never
  pre-allocates), then streams 8 KiB chunks and throws
  `IOException("HTTP response body exceeded limit of M bytes")`
  the moment the total passes the cap — early abort, the stream
  is not drained (test pins read ≤ cap + 8 KiB). Exact boundary
  succeeds; a spoofed smaller declared length does not weaken
  the streamed check.
- **UrlConnectionHttp**: forwards the cap through every method;
  upfront, for non-HEAD, `contentLengthLong > effectiveCap`
  throws the declared-length message before the body stream is
  touched (HEAD exempt); body is `errorStream` for status ≥ 400
  else `inputStream`, read via `readBoundedBytes(declared,
  effectiveCap)`; a null stream is an empty body. The
  `ProtocolException` fallback passes the cap into
  `rawSocketRequest`.
- **rawSocketRequest**: status line + headers share one
  `Http.MAX_HEADER_BYTES` (64 KiB) budget, each `readAsciiLine`
  counting bytes including the newline and throwing
  `"HTTP response header exceeded limit of 65536 bytes"` past
  the remaining budget. Body dispatch precedence: HEAD / 204 /
  304 → empty (never read); else chunked; else `Content-Length`
  fixed; else close-delimited bounded read. `Content-Length` is
  trimmed, unparseable/overflow →
  `"Malformed Content-Length header: H"`, parsed negative →
  `"Negative Content-Length header: N"`. Fixed reads reject
  declared > cap upfront, read at most the declared length in
  8 KiB chunks, and return a truncated body on EOF.
  `readChunkedBody` drops `;extensions`, rejects empty/signed
  sizes (`"Invalid HTTP chunk size: 'S'"`) and non-hex/overflowed
  sizes (`"Invalid or overflowed HTTP chunk size: 'S'"`) — never
  the old silent break — rejects a chunk that would pass the cap
  before reading it (`"Chunked HTTP response exceeded limit of
  M bytes"`), throws `"Unexpected EOF while reading HTTP chunk"`
  on mid-chunk EOF, consumes the post-chunk CRLF, and gives the
  0-chunk trailers one fresh 64 KiB budget.
- **OkHttpViewerHttp**: forwards the cap through every method;
  replaces unbounded `resp.body?.bytes()` with
  `effectiveResponseCap(resp.code, cap)` +
  `readBoundedBytes(respBody.byteStream(),
  respBody.contentLength(), effectiveCap)`; null body is empty.
  No HEAD exemption here — the declared check inside the reader
  applies.
- **CachingHttp**: forwards the cap to the delegate on every
  method (unknown methods delegate `request` with the cap); a
  cacheable GET hit larger than the caller's cap throws
  `IOException("Cached HTTP response body (C bytes) exceeds
  limit of M bytes")` — not served, not refetched; equal serves.
  Cache-store rules unchanged (ok, non-empty, ≤
  `maxCacheableEntryBytes`).
- **Domain caps at call sites**: capability RPCs 1 MiB
  (`Caps.MAX_CAPABILITY_RESPONSE_BYTES`: seed fetch, event
  queue, and ViewerSession ExtEnvironment / ObjectMedia /
  chat-session / notecard / upload / script / environment PUT);
  grid metadata 1 MiB (GridInfoClient live-info + status);
  login 1 MiB (`MAX_XMLRPC_RESPONSE_BYTES`,
  `MAX_GRID_INFO_RESPONSE_BYTES` probe); voice signaling 1 MiB
  (both POSTs + SimulatorFeatures GET); material writer 1 MiB
  literal; texture 32 MiB (`MAX_TEXTURE_RESPONSE_BYTES`); mesh
  32 MiB (`MAX_MESH_RESPONSE_BYTES` via CapabilityAssetCache);
  sculpt 32 MiB literal via CapabilityAssetCache; sound
  `maxBytesPerSound` (default 4 MiB, post-read size check kept);
  CapabilityAssetCache itself defaults to 16 MiB.
- **Tests**: new `HttpResponseCapTest` (:core) and
  `OkHttpViewerHttpCapTest` (:app) — declared/streaming
  rejection, exact boundary, spoofed length, error cap, fixed /
  chunked / 500 / small-error bodies, raw-socket CL / 500 /
  giant-header / chunked / negative-hex / overflow-hex / valid
  chunked, caching forward + hit guard, sound streaming
  rejection. Every `Http` fake across :core/:app gained the
  parameter (HEAD form at 052ce1a2 includes fakes added by the
  intervening PR wave).

## Linux translation (C++ + Qt 6 parameters, not a copy)

- **D-C455-1**: no HTTP surface exists in `src/` (main /
  LoginDialog / SessionController; the only URL is the OpenSim
  login default `http://127.0.0.1:9000/`). The exact cap
  arithmetic and bounded readers therefore land Qt-free in
  `include/linkpoint_linux/HttpResponseCap.h` (constants, domain
  caps, `effectiveResponseCap`, `readBoundedBytes`,
  `readBoundedFixedLength`, `readAsciiLine`, chunk-size /
  Content-Length parsers, `readChunkedBody`, body-kind dispatch,
  cache-hit guard, declared-length check, method dispatch) with
  Android's exact messages as `std::runtime_error` /
  `std::invalid_argument`, plus the C455 C-ABI contract
  (`lp_c455_*`) in `include/linkpoint_base.h` + labelled stub.
  Contract-only; no Qt wiring is claimed.
- **D-C455-2**: when the Qt shell gains HTTP, it is
  `QNetworkAccessManager` — never an unbounded `readAll()` on a
  finished reply. The wiring must: pass a per-request
  `maxResponseBytes` (default 16 MiB, domain caps above) through
  every verb; check the `Content-Length` header against
  `effectiveResponseCap(status, cap)` before consuming (HEAD
  exempt, mirroring UrlConnectionHttp); consume incrementally on
  `readyRead` in bounded chunks and `abort()` the reply the
  moment the streamed total passes the effective cap; apply the
  64 KiB error-body cap for status ≥ 400. Chunked transfer is
  Qt-internal, so the streaming cap is the enforcement there;
  the raw-socket header/trailer/chunk-size hardening has no Qt
  equivalent surface and stays pinned in the header for any
  future raw transport — Qt's own header limits are not claimed
  as the 64 KiB rule.
- **D-C455-3**: a Linux disk cache in front of HTTP must forward
  the caller's cap to the network delegate and throw on a hit
  larger than the cap (never serve, never silently refetch),
  exactly as `CachingHttp`.
- **D-C455-4**: test fakes/doubles of the HTTP surface must
  forward `maxResponseBytes`, never drop it. (Three Android test
  fakes in PR #113 accept the parameter but delegate to
  `request(...)` without it, silently restoring the 16 MiB
  default; that drop is a test-only artifact and is explicitly
  not mirrored — `lp_c455_http_plan` fails without
  `fakes_forward_cap`.)
- **D-C455-5**: the policy is a linkpoint-base candidate (shared
  core owns HTTP for every shell); base is untouched this cycle
  (U-67 in flight), so the contract lives shell-side until base
  claims it. No protocol behaviour is invented — caps are a
  local resource bound, not wire behaviour.

## Verification

`tools/http_response_cap_harness.cpp` runs PR #113's test cases
as vectors over the real header readers on in-memory streams
(no socket verb, per the no-live-socket rule) plus the C455
contract, domain-cap table, dispatch and plan matrices, and a
file audit. Counts and push record: `docs/VERIFICATION.md`
cycle 455. Qt 6 build/wiring pending (no Qt 6 on this VM);
live oversized-response leg pending a real HTTP surface.
