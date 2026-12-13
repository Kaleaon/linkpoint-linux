# C505 — DNS-rebinding pinning (Android PR #369)

Mirror cycle 505 (Linux). Origin: Android delta
30a0456e..44013776 (16 commits); PR #369 feature
0c3739fc5d57f45308e98f9ad7516f2ad72db05a, merge
8f6955cd0f75e8f5ece720ec06e4765dbd2b8dc4; 3 files:
EndpointPolicy.kt +53/-20, Http.kt +135/-100,
UrlConnectionHttpDnsRebindingTest.kt +242 (new).
Head at brief time b90f15c1. Credits: cycle-469
EndpointPolicy (validation/redirect rules), cycle-455/
503 response caps. Camera-bookmark Linux leg remains
owed, untouched this cycle.

## What Android changed

`UrlConnectionHttp` no longer uses HttpURLConnection
at all. Previously it validated the host with
EndpointPolicy, then `openConnection()` re-resolved
DNS at connect time — a classic rebinding TOCTOU: a
host answering public on lookup 1 and loopback on
lookup 2 reached loopback under PUBLIC_ONLY. The old
raw-socket fallback (for PATCH/MOVE/COPY) re-resolved
again and used only the first address. Now every verb
goes over a raw TCP/TLS socket connected to an address
from the single validated result for that hop;
EndpointPolicy gained an injectable resolver
(`withResolver`, test seam; production default
`InetAddress.getAllByName`), and `validateRedirectHop`
returns the next hop's validated addresses, which the
loop carries forward instead of re-querying.

## Decisions (Linux translation)

- D-C505-1 Resolve once per hop. `resolveHopOnce`
  wraps cycle-469 `resolveAndValidate` (every address
  must be permitted; mixed public+private answers block
  whole). The validated list is the only connect
  target set. `peerHost` = original hostname, trimmed
  and unbracketed, used for TLS SNI, hostname
  verification (HTTPS endpoint identification) and the
  Host header — never the connected IP.
- D-C505-2 Connect in resolver order, fall through to
  the next validated address on connect failure
  without re-querying DNS; cancellation checked before
  each attempt and after a failure; empty/all-failed
  surfaces the last error. No sorting, no re-resolution.
- D-C505-3 Host header exact: unbracket, re-bracket iff
  the host contains ':', omit port only for the scheme
  default (http 80 / https 443). Android vectors pinned
  verbatim in the harness (incl. 443-over-http shown,
  `[::1]:8443`).
- D-C505-4 Request framing: caller Host / Connection /
  Content-Length dropped case-insensitively;
  Content-Type defaults to application/octet-stream
  only with a body and none supplied; Content-Length
  sent iff body present or method POST/PUT/PATCH (even
  empty), omitted otherwise; `Connection: close`,
  HTTP/1.1, path defaults to `/`.
- D-C505-5 Response framing: 1xx except 101 skipped
  (headers discarded, shared header-byte budget);
  301/302/303/307/308 with non-blank Location is a
  redirect hop, body unread; HEAD/204/304 empty body
  regardless of Content-Length; otherwise chunked,
  then Content-Length, then read-to-EOF, all under the
  existing effective cap.
- D-C505-6 Redirect loop: max 5 (6th redirect response
  errors); each hop revalidated (cycle-469 scheme /
  userinfo / downgrade / cross-origin-POST / address
  rules) and resolved exactly once with addresses
  carried in `RedirectVerdict.addresses` (new this
  cycle); cross-host (case-insensitive) strips
  Authorization + Cookie; 303 any-method and 301/302
  POST become GET dropping body + content type;
  307/308 preserve both.
- D-C505-7 Qt translation (pending, contract-only):
  QNetworkAccessManager resolves by hostname itself
  and CANNOT honour pinning, so pinned traffic must
  use QTcpSocket/QSslSocket `connectToHost(QHostAddress,
  port)` after a single QHostInfo lookup validated by
  cycle-469 policy, with `setPeerVerifyName(peerHost)`
  for SNI/verification. Desktop parameters: Esc/dialog
  cancel closes the active socket (no hostname
  reconnect); multi-window sessions each own their hop
  state; no secrets in logs/status bar.

## Defects in the Android change, recorded not copied

1. Connect timeout is per-address: N validated
   addresses can take N × timeoutMs; no overall
   deadline, no Happy Eyeballs racing.
2. Sequential fallback only — a slow first address
   delays a good second one by the full timeout.
3. TLS handshake failure does not fall back to the
   next validated address (only connect IOException
   does); a bad-cert first address fails the request.
4. 101 Switching Protocols is treated as final and a
   body read is attempted; no upgrade handling.
5. Duplicate response headers: last wins silently;
   malformed header lines (no colon / colon at 0) are
   ignored, not rejected.
6. No proxy support: pinned direct sockets bypass any
   system/app proxy silently — on Linux this must be
   explicit and surfaced (plan item i), not silent.
7. No IDNA/punycode or trailing-dot normalisation in
   peerHost/Host header; zone ids unhandled.
8. Redirect response body is never drained (socket
   close makes this safe, but no keep-alive reuse —
   every hop is a fresh connection by design).
9. Cancellation during a blocking connect relies on
   closing the socket from another thread; the
   activeSocket compare-and-set dance can still race
   a just-connected socket into one extra write
   attempt before the isActive check.

## Pending (honest)

Qt6 build + QSslSocket wiring, base linux .so, and a
live rebinding leg (scripted resolver public→loopback
against a local listener) are all pending. This cycle
is contract + harness only, labelled so; no socket was
opened by the harness (resolver/connect injected).
