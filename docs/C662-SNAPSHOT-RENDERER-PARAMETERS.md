# C662 — Snapshot renderer / asset-upload image (Linux)

Mirror cycle 662. Origin: Apple `a017cc5b..df17c43f`
(s1376 macOS `SnapshotImageRenderer` for asset
upload; heads base `4fa5741c`, Android `b985a099`,
pc `6f4f6963`, mac `1a8a4bc7`, linux `37a91d6d`,
design `3435f548`).

## Gap

c492 `SnapshotPreview` has geometry and J2K upload
dimensions only. Linux had no pixel-vs-logical
dimension rule (a HiDPI capture sized from logical
size uploads at half resolution), no JP2 codestream
extraction (an existing `.jp2` would be re-encoded
or rejected), no SIZ validation that encoded bytes
carry the planned dimensions, and no distinction
between an absent Qt jpeg2000 plugin and an invalid
payload.

## Decisions

- **D-C662-1 Pixel dimensions.** Bitmap-rep pixel
  size beats logical size. Defects not copied:
  Apple takes the first bitmap rep (Linux: largest
  valid rep, so a preview rep cannot size the
  upload) and falls back to `max(rounded, 1)`
  (Linux: empty source is `nullopt`, never an
  invented 1×1 upload).
- **D-C662-2 Existing codestream first.** A `jp2c`
  box payload (strict ISO 15444-1 box walk, 64-bit
  XLBox and to-EOF forms handled, malformed walks
  extract nothing) or a raw codestream is used
  unchanged — no re-encode. Only then platform
  decode (`QImageReader`); neither path accepting
  the payload is `InvalidImagePayload`. An extracted
  codestream with unparseable SIZ is invalid, not
  handed to the decoder.
- **D-C662-3 Encode plan.** Upload dims are c492
  `j2kDimensions` (power-of-two, ≤1024) from pixel
  dims; quality 88 (Apple 0.88 in Qt's 0–100 scale).
  Crop/Fit rects are top-left — `QPainter` is
  natively top-left, the flipped CTM is AppKit-only.
  Fit letterboxes on black. Encoder absence is its
  own verdict (`EncoderUnavailable`), never reported
  as an invalid image and never faked with JPEG/PNG
  bytes. Post-encode, SIZ dims must equal the plan
  exactly before the c492 quote/confirm flow.
- **D-C662-4 Catalogue + no-fake boundary.** Error
  keys `snapshot.renderer.invalid_image` /
  `encoder_unavailable` / `invalid_j2k` carry source
  text; unknown keys are empty. The iOS snapshot
  sheet / Photos saver are not faked: Linux surface
  is c492's non-modal dialog + XDG Pictures, and
  this policy serves asset upload regardless.

## Linux parameters

`QImage`/`QImageReader` decode, `QPainter` top-left
framing, worker-thread encode. Contract-only: no Qt
call site faked (no snapshot dialog in `src/` yet).
Qt6/moc compile and the real base `.so` are U-66
pending, labelled; arm64 full suite CI pending;
#776 untouched.
