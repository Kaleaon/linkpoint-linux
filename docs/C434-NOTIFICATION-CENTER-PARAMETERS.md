# C434 — Persistent notification center, LoadURL, script debit caution (Linux parameters)

Mirror cycle 434 (Dec 10, 2026). Target: Android PR #76 merge
`f8a07de4749c724f1da9a63821a3c71abd7771d4` "Implement persistent
notification center drawer, LoadURL, and script debit caution modal"
(parents d7d60550 + f5a69f3d, 15 files +2645/-58), read exact via the
PAT route (gh.py GET, GH_LIMIT large, uppercase).

Linux translation: `src/` has no Qt notification surface
(LoginDialog/SessionController/main only), so this is a pure C ABI
contract in `include/linkpoint_base.h` + stub resolvers + harness,
contract-only labelled (D-C434-1). The future Qt shell expresses it in
desktop parameters: a dockable drawer panel (mouse/keyboard, Esc
closes, focus trap in modals), never touch gestures; link opening via
QDesktopServices::openUrl only after the confirm modal. No
Qt/session/HTTP/socket/browser verb is declared.

## Contract summary (full text in the header block)

- Wire: AlertMessage Low 134 (Unencoded), AgentAlertMessage Low 135,
  LoadURL Low 194 (Zerocoded), field orders as Android; EventQueueGet
  AlertData/Data payloads feed the same record path. IM dialogs
  MESSAGE_BOX 1 (modal), GOTO_URL 28, FROM_TASK_AS_ALERT 31.
- Typing start/stop maintain typingPeers, never a friendship offer
  (PR76 misroute fix); "<name> is typing…" in the IM pane.
- Model: 3 categories, 5 kinds, 5 statuses, active = UNREAD|READ,
  newest-first, dedupe by id, 200 cap everywhere. Per-agent JSON
  persistence `notifications_<agentId>` + DND, account-isolated,
  blank/corrupt = empty. Restore/logout expire active session-bound
  records with the exact summaries; logout then clears in-memory.
- Sources: simulator/object alerts, LoadURL/GOTO_URL (mute
  suppression incl. non-group owner rule), script permission/dialog
  (session-bound, reference ids), offers (session-bound only
  lure/teleport-request). Resolve-by-reference summaries exact
  (Granted/Denied/Accepted/Declined/Selected:/Replied/Dismissed).
- Script permissions: 19 labels bit order 0x2..0x80000 (Change Links
  0x80, Override Animations 0x8000, Return Objects 0x10000 remapped
  vs old table), fallback label, caution mask 0x80002, debit 0x2.
  Answer grant=questions/deny=0 + nearby-chat audit line.
- LoadUrlValidator: http/https + non-blank host only, exact rejection
  reasons/order; GOTO_URL bucket-then-regex extraction.
- UI: bell + badge (hidden/ count / 99+), DND icon + banner
  suppression (caution modal always), drawer tabs
  All/Actionable/Links/Alerts, Clear Read, caution modal (dismiss =
  Deny, Deny emphasised, max 440, targets ≥48), LoadURL modal
  (host + full URL, blocked-link state, no auto-open).

## Decisions

- D-C434-1 contract-only, Qt wiring catch-up.
- D-C434-2 Android dp metrics → Qt px at 1x.
- D-C434-3 java.net.URI host semantics; QUrl must reject same vectors.
- D-C434-4 confirm modal mandatory even for https (no auto-open).
- D-C434-5 typing dialog codes are pre-existing base constants.
- D-C434-6 markWebLinkOpened resolves even dismissed cards (as-is).

Base untouched (U-67 in progress); notification model/codec/validator
are base candidates. Catch-up: Qt drawer/modals/bell wiring, live
alert/LoadURL/debit leg against a region.
