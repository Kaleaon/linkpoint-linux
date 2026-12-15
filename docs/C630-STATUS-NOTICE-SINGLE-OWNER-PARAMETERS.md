# C630 — Typed status notice, single owner (Linux parameters)

Mirror cycle 630. Queued parity equivalent of the macOS
@Observable/Text single-owner discipline; no new macOS landing.
Audit of the Linux shell found the status bar was the last
multi-writer untyped text projection: five writers (session
refresh, experimental toggle, graphics request, teleport
failure, profile notice) each formatted a localized string
straight into `QStatusBar::showMessage`, with no owner. Two
consequences: a language change retranslated menus and dialogs
(c621) but left the status bar in the old language, and every
redundant session NOTIFY (agentId/epoch, c618) clobbered a
transient teleport/profile notice. The window-title derivation
was also duplicated between the language handler and
`applyTitle`.

## Decisions

- **D-C630-1 — one typed owner.** Writers set a
  `StatusNotice{kind, arg, flag}` on the single owner in
  `main.cpp`; `arg` is data (a name/message), never a format
  string. Equality-guarded: re-setting the same notice is a
  no-op.
- **D-C630-2 — one derived projection.** `applyStatus()` is
  the only `showMessage` call site; it renders the notice
  through `lpTr` in its catalogue domain at projection time,
  reusing the existing source strings verbatim (no new
  catalogue keys). The language handler calls
  `applyTitle(); applyStatus();` — the duplicated title
  derivation is gone.
- **D-C630-3 — transient notices survive redundant NOTIFYs.**
  Session refresh replaces the notice only on an epoch change
  or when the current notice is itself the session notice
  (`statusNoticeAfterSessionRefresh`); a teleport/profile
  notice lives until the next epoch or writer.
- **D-C630-4 — verbatim is named, not hidden.** The profile
  notice arg arrives already localized from its owner and is
  rendered verbatim (`statusNoticeRetranslatable == false`);
  re-deriving it needs typed profile state and stays queued.
  Qt parameters: desktop `QStatusBar`, plain text, focus
  never stolen; no persistence (presentation scope, c621).

## Pending (honest)

Qt6/moc build pending (no Qt 6 on this VM): `main.cpp` wiring
is contract-verified only. Base linux `.so` (U-66) pending:
`lp_c630_statusnotice_*` is a labelled stub contract, not a
linked base export. No protocol behaviour invented; #776
untouched.
