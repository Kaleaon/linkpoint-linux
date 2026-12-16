# C664 — Snapshot ready-payload lifecycle (Linux)

Mirror cycle 664. Queued parity subset after c663
`SnapshotRendererConsumerPolicy` (linux `56fd7b78`
record): the Ready payload was retained in memory
only — no descriptor, no save-out, no discard, no
stated persistence stance.

## Gap

A user who prepared an image could not inspect what
was retained (dims, size, origin), could not save the
validated codestream for audit/reuse, and could not
discard it except by preparing another image. IO
failure semantics and restart behaviour were
undefined.

## Decisions

- **D-C664-1 Descriptor, Ready only.** Derived from
  the c663 terminal Ready job: upload dims, source
  dims, byte count, origin (existing-codestream
  bypass vs platform encode), FNV-1a 64 fingerprint
  of the exact retained bytes (dedupe/audit identity,
  not a security claim). No Ready job → no descriptor,
  never a fabricated 0×0. Suggested name
  `linkpoint-upload-<w>x<h>-<fingerprint8>.j2c` is
  deterministic and carries no source path/name.
- **D-C664-2 Save gate + retention.** Save re-runs
  the c662 SIZ gate at save time. Target must end
  `.j2c` (case-insensitive) — raw codestream bytes
  under `.jp2`/`.png` would mislabel the container.
  Empty target = picker cancel, no status change.
  IO failure retains the Ready payload for retry;
  success also retains it — saving a copy never
  consumes the upload payload.
- **D-C664-3 Discard + presentation.** Discard
  clears a Ready payload once; while a job is active
  it is refused (c663 cancel is that verb); nothing
  ready is a typed no-op. Save (`Ctrl+Alt+S` —
  `Ctrl+Shift+S` is shape save-as) and discard
  (menu-only, destructive verbs get no shortcut)
  actions are enabled exactly when a descriptor
  exists, retitled on language change. Lifecycle
  notice outranks the c663 ready key until the next
  prepare attempt clears it.
- **D-C664-4 No persistence.** Payload and descriptor
  are never written to QSettings/XDG config; restart
  returns to Idle honestly instead of resurrecting a
  stale upload candidate. The only durable artefact
  is a codestream file the user explicitly saved.

## Linux parameters

Inventory-menu actions `inventory_save_prepared_image`
/ `inventory_discard_prepared_image`, `QFileDialog`
save from XDG Pictures with the suggested name,
`QFile` truncate-write with exact byte-count check,
status through the c630 single owner. The base
upload/quote verb stays U-66-gated and is not offered
or faked. Qt6/moc compile and the real base `.so` are
U-66 pending, labelled; arm64 full suite CI pending;
#776 untouched.
