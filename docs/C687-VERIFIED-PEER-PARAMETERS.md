# C687 — Verified peer gate (Linux parameters)

Mirror cycle 687. Source: Android `verifiedPeer` in
`core/src/main/kotlin/app/linkpoint/core/sim/LocalGridServer.kt`
(head 9d5c8129), from the c686 queued-parity list. Linux had
circuit/session state but no gate pinning an inbound datagram's
claimed agent/session/circuit to the stored peer's exact bound
endpoint before handling or acking.

## Decisions

- D-C687-1 identity binding: verify iff stored agent + session
  match the claim, circuit matches when supplied, stored port is
  non-zero, and normalized address + port equal the stored
  endpoint exactly. Empty agent/session never verifies.
- D-C687-2 UseCircuitCode bind: resolve by circuit code; agent,
  session, normalized address must match; stored port 0 (unbound)
  binds to the claim port, exact port is already-bound, any other
  port is refused — first bind wins, no silent rebind.
- D-C687-3 message gate: CompleteAgentMovement uses the
  circuit-checked form; the 20 agent/session messages
  (RegionHandshakeReply … LogoutRequest) need body ≥ 32 bytes
  then the plain form; StartPingCheck resolves by exact endpoint
  only; unknown messages drop. Reliable packets ack only after
  the gate passes.
- D-C687-4 consumer: registry by agent and by circuit, per-cause
  rejection counters, status projection, teardown refuses work.

## Linux parameters

- Header: `include/linkpoint_linux/VerifiedPeerPolicy.h`
  (Qt-free, namespace `linkpoint::verifiedpeer`).
- Qt diagnostics pane object name `diagnostics_verified_peer_pane`;
  AT-SPI label via catalogue key `diagnostics.verified_peer`;
  status key `shell.net.verified_peer_status`. No English literals
  for user-facing text. Keyboard-first: no pointer-only verb.
- Address normalization (case, brackets, `::ffff:` IPv4-mapped)
  so the same peer seen through a dual-stack socket still
  verifies — the raw-compare defect is not copied.
- No XDG config: the gate is session state, nothing persists.

## Pending (labelled, not faked)

Qt6/moc diagnostics pane and the real base `.so` peer feed
(U-66) are pending — no Qt/base `.so` on this VM. arm64 full
suite CI pending. This is contract + consumer policy + harness.
