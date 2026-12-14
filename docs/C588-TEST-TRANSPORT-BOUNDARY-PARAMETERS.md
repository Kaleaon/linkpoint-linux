# C588 — Test-only transport boundary (Android PR #756, Linux parameters)

Android PR #756 (merge `2ece76dc`, head `79774c26`, 11 files
+563/-557) relocates 494 lines of test-only networking out of
`:core` production sources: `UrlConnectionHttp` moves from
`core/src/main` to `core/src/testFixtures`, and
`OkHttpAisTransport` moves to `core/src/test` renamed
`FakeAisTransport` (5 test callers updated). `Http`,
`HttpResponse`, the cap helpers, `HttpAisTransport` and
`EndpointPolicy` stay production; zero references remain under
any `src/main`; no module dependencies or behaviour change.
Not shipped in a release yet (direct tag `v2.0.0.575` target
`a68d13fb` predates it; 576/600 absent). The 188-commit range
since c587's `3fc17cbb` remainder stays queued.

Linux expression (Qt 6, contract-only; Qt build and base
linux `.so` proof U-66 pending), in
`include/linkpoint_linux/TestTransportBoundary.h`, crediting
c455 `HttpResponseCap.h`, c469 `EndpointPolicy.h`, c505
`DnsPinning.h` and the PR15 AIS status contract:

- Classification first: production interfaces/bridges and the
  production transport (Qt `QSslSocket` pinned transport,
  c505 — `QNetworkAccessManager` cannot pin) live in
  production (`src/`, `include/`); test-only transports (a
  socket HTTP implementation, a lambda-injected AIS fake)
  live only in test/testFixtures/harness source sets
  (`tools/*_harness.cpp` here).
- Placement **and link** gate: a test-only transport is never
  referenced from production sources and never linked into
  the installed `linkpoint` app target — relocation is not
  done while a fixture can still be linked into the app.
  (Origin defect not copied: grep-only zero-reference proof.)
- The zero-reference gate counts code references, including
  string/reflection names, in production; historical
  doc/comment mentions are not violations, but stale doc
  references to a relocated symbol are updated (the origin
  fixed its `EndpointPolicy` KDoc).
- Honest naming: the lambda-injected transport was never
  OkHttp, hence `FakeAisTransport`; a name must not claim a
  stack it does not use. The retired name is banned outside
  docs/history.
- One shared AIS status mapping for production bridge and
  fake alike: 405/501 → capability-unavailable, other
  non-2xx → HTTP error with Retry-After, 2xx → ok. (Origin
  defect not copied: the fake carries a second copy of this
  mapping that can drift from `HttpAisTransport`.)
- Relocation only: signatures, caps, endpoint policy and
  behaviour unchanged, no new dependencies; socket/TLS
  includes leave the production interface TU with the
  relocated code (Linux: no `QSslSocket`/`QTcpSocket` in
  interface headers, only in the production transport TU).
- Test-helper visibility (`remainingTimeoutMs`,
  `formatHostHeader`) may widen only inside the test fixture
  — never into production API or the `lp_*` C ABI. No live
  sockets in harnesses (OpenSim 9000 exception only); the
  fake is in-process, no UI/AT-SPI/XDG surface.

Catch-up, not faked: a real Qt production transport TU and
an automated source-scan gate over `src/`+`include/`, plus
Qt6/`.so` proof (U-66), remain owed. Linux `src/` currently
holds no fake/mock transport, verified by inspection.
