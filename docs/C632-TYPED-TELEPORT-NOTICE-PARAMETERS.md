# C632 — Typed teleport notice (Linux parameters)

Mirror cycle 632. No new landing since c631 in any
shell; fallback is the remaining pre-localized status
text after c630 (typed status owner) and c631 (typed
profile notice).

Audit: `SessionController::reportTeleportFailure`
localized at report time with a caller-supplied
locale tag, `main.cpp` discarded `reasonCode`,
`expectedUserError`, and `autoReport` (`Q_UNUSED`),
and `StatusNotice.arg` held the frozen localized
inner text. A language change retranslated only the
"Teleport failed: %1" wrapper; same-text failures
with different reasons suppressed each other in the
equality guard.

## Decisions

- **D-C632-1 — canonical data crosses the signal.**
  `teleportFailureNotice(canonicalMessage, reasonCode,
  expected, autoReport)`; the locale-tag parameter is
  gone. Known codes carry the c612 canonical English
  message (never the raw token); unknown prose is
  verbatim with an empty reason code.
- **D-C632-2 — one retranslating projection.**
  `applyStatus()` re-derives the inner text via
  `teleportfailure::localizedMessage` for the active
  language (`selectedTag` resolved against the system
  tag), then wraps it in the world-domain
  "Teleport failed: %1". Unknown prose stays verbatim
  in every language.
- **D-C632-3 — identity in equality.** Reason code,
  expected flag, and autoReport participate in
  `StatusNotice` equality; transient survival across
  redundant session NOTIFYs (c630) is unchanged.
- **D-C632-4 — policy unchanged.** c612 classification
  and auto-report policy are untouched; `autoReport`
  still rides typed state for the future reporter and
  is not filed here.

Qt parameters: desktop `QStatusBar`, plain text, focus
never stolen, no persistence.

## Pending (honest)

Qt6/moc build pending (no Qt 6 on this VM): `main.cpp` /
`SessionController` wiring is contract-verified only.
Base linux `.so` (U-66) pending: `lp_c632_teleportnotice_*`
is a labelled stub contract, not a linked base export.
No protocol behaviour invented; #776 untouched.
