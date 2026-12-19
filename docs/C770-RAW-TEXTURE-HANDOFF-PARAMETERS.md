# C770 — raw texture in-flight handoff retention (Linux)

Origin: Android 3251ceca "retain raw texture bytes across
the inFlightRaw handoff" (97c25f04..564b1029 = 3c/9f; the
rest is Compose viewport test pins + Publish soak
diagnostics; Apple a9a2de93..ad57e604 = 1c/2f test fix).
A decode path arriving after a raw download finished but
before the first decode stored/dropped its copy missed
both the in-flight map and the retention ring, issuing a
duplicate HTTP fetch (coalescing failure).

- D-C770-1: on download completion retain raw bytes in
  the in-memory promotion ring BEFORE the job leaves the
  in-flight map, only when no disk cache exists (disk is
  then the retention) and the request generation is still
  current. Failure/cancellation retains nothing. Ring
  bounded at 32, access-ordered (insert/read refreshes,
  eldest evicted past the bound).
- D-C770-2: raw requests resolve ring hit -> disk cache
  -> join in-flight -> new download, exactly. A retained
  hit never duplicate-fetches.
- D-C770-3: completed full decode drops the retained
  entry (current generation only); partial preview keeps
  it for promotion. Reset/grid-switch clears the ring and
  bumps generation; stale bytes never served/re-retained.
- D-C770-4: Qt objectName + KEY only, polite AT-SPI, no
  focus steal, counters retained/joined/ring-hit/dropped/
  evicted, teardown clears ring+counters and refuses
  retention (lookups miss honestly, base refetches).

Defects not copied: retention after in-flight removal
(the race); retaining beside a disk cache; stale-
generation retention; unbounded ring; duplicate fetch on
retained hit; full decode pinning raw bytes; English
status literals.

Pending: Qt6/moc texture-feed mount + base .so raw-fetch
feed U-66 contract-only; arm64 CI; #776 untouched.
Queued: Publish guardrail 42e385c5, contributor/filamat/
fingerprint+breadcrumbs/@recvim=n.
