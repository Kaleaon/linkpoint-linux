# C690 — LocalizedMessage banner controls (Linux parameters)

Mirror cycle 690. Genuine delta: iOS 214f6f2f (c689,
G-688-1) LocalizedMessage banner action controls +
explicit acknowledge-to-login. Linux had no
LocalizedMessage presentation; this lands the controls
slice self-contained. Keys/label keys are exactly the
iOS table's; no protocol behaviour invented.

- D-C690-1 key map: `session.caps.unreachable` /
  `session.circuit.no_answer` retry;
  `session.disconnected.by_simulator` /
  `session.disconnected.no_response`
  acknowledge-to-login; `inventory.offer_received`
  view; `chat.session.closed_reason` /
  `chat.invite.failed`, unknown and raw (keyless)
  notices have no primary action.
- D-C690-2 controls: retry `common.retry`, dismiss
  shown, primary does not dismiss (stays until
  reconnect); view has no catalogue label key yet
  (nil, no invented copy), dismiss shown, primary
  dismisses; acknowledge-to-login `common.dismiss`,
  exactly one explicit control, no duplicate dismiss;
  otherwise dismiss-only.
- D-C690-3 host gating: retry renders only with a
  host retry handler; view does not render until a
  label key exists; acknowledgement fires the host
  return-to-login hook before dismissal; Esc refuses
  on a session-ended alert.
- D-C690-4 consumer: notice registry, duplicate id
  refused, activation/dismiss plans with step order,
  counters, status key, teardown refuses work.

Qt parameters: non-modal
`localized_message_banner_dock`, Alt+N focus, Enter
primary, Esc dismiss where allowed, AT-SPI label
`notices.banner`, status
`shell.notices.localized_banner_status`. Qt6/moc +
base .so notice feed U-66 pending, labelled.
Catch-up: Qt banner mount + host retry/ack wiring,
catalogue label key + route for the view action,
inline transcript host.
