# C663 — Snapshot renderer consumer (Linux)

Mirror cycle 663. Queued parity subset after c662
`SnapshotRendererPolicy` (linux `27b16541` record):
c662 landed contract-only, with no Qt call site and
no job lifecycle.

## Gap

Nothing in `src/` could prepare an image for asset
upload: no file picker, no `QImageReader` decode,
no `QImageWriter` encode, no single-flight guard
against a double-trigger, no stale-completion or
cancel semantics, no input-size guard before decode,
and no retained ready payload for the quote flow.

## Decisions

- **D-C663-1 Single-flight + generation token.**
  One preparation at a time; a second begin while
  active is `Busy` and never overwrites the running
  job. Each accepted begin mints a fresh monotonic
  token (never 0); completions/cancels with any
  other token are `Stale` and mutate nothing, so a
  late worker result cannot clobber current state.
- **D-C663-2 Route by content, guard first.** Empty
  input is invalid, oversize (>64 MiB) has its own
  `too_large` key and is refused before decode (the
  picker checks file size without slurping). An
  existing JP2/J2K codestream goes straight to
  validation — encoder absence cannot block that
  route. A platform image goes through the c662
  encode plan; invalid source and encoder absence
  are immediate terminal failures with the c662
  keys, never a hanging job.
- **D-C663-3 Completion gate.** Only the active
  token in the matching stage completes. Encoded
  bytes must pass c662 `encodedPayloadAccepted`
  (SIZ dims == plan, power-of-two, ≤1024); an
  existing codestream must validate at its own SIZ
  dims. Rejection is terminal `invalid_j2k` with no
  payload retained. Qt's `jp2` writer emits a JP2
  container, so the wiring extracts its codestream
  (c662) before the gate — container bytes are never
  retained as the upload payload.
- **D-C663-4 Presentation + catalogue.** Inventory
  menu action `inventory_prepare_image_upload`
  (`Ctrl+Shift+U`, desktop mouse+keyboard), enabled
  exactly when no job is active, retitled on
  language change. Status projects through the c630
  single status owner from the consumer's typed key;
  unknown keys render nothing. Preparing locally
  needs no session; the base upload/quote verb stays
  U-66-gated and is not offered or faked — `Ready`
  means a validated payload retained locally.

## Linux parameters

`QFileDialog` from XDG Pictures, content sniffing
over file-name trust, `QImageReader` decode,
pixel dimensions from the decoded `QImage` (HiDPI
logical size never sizes the upload), `QPainter`
top-left framing per the c662 plan, `QImageWriter`
`jp2` at quality 88. Synchronous in this slice
(encode target ≤1024px); worker-thread encode
remains the c492 parameter for when the snapshot
dialog lands. Qt6/moc compile and the real base
`.so` are U-66 pending, labelled; arm64 full suite
CI pending; #776 untouched.
