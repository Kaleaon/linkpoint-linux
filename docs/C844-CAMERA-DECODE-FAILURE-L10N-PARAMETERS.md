# C844 — Camera capture decode-failure l10n (Linux parameters)

Origin: Android `cd66523e3bd0f933a42d287827df21178713ed9b`
"feat(i18n): localized camera capture decode-failure message".
`decodeAndCropCapturedJpeg` threw a hardcoded English
"Failed to decode captured frame"; both capture paths surface
`err.message` directly in the dialog, so non-English users saw
English. The helper now takes a `decodeFailureMessage`
parameter (English default kept as the test seam) and both
in-dialog call sites pass the new `upload_camera_decode_failed`
key, all 11 locales, sorted, English byte-identical to the
previous message.

Linux gap was grep-verified: no `upload_camera_*` key, no
captured-frame message, and no camera-capture decode surface in
include/src/docs/tools. This is distinct from the c832
file-decode error `commerce_upload_error_decode_image_file`
(`%1$s` filename template): a camera frame has no filename and
the two messages never substitute for each other.

Policy: `include/linkpoint_linux/CameraDecodeFailureL10nPolicy.h`,
`linkpoint::cameradecodefailure`, decisions D-C844-1..4.
ABI + stub: `lp_c844_cameradecodefailure_*` in
`include/linkpoint_base.h` / `tools/linkpoint_base_stub.cpp`.

## D-C844-1 — Catalogue

1 key x11 KEY-only: `upload_camera_decode_failed` (sorted among
the existing `upload_camera_*` keys, between
`upload_camera_capturing` and `upload_camera_dialog_title`).
No conversion in the message; a resolved label carrying `%` is
malformed and refused whole, never half-formatted. No English
production default.

## D-C844-2 — Failure semantics

The message renders ONLY when the bounded decoder returns no
image for the captured frame (Android: `decodeByteArray` null
→ `error(decodeFailureMessage)`). Decode success, crop/scale
failure, and capture/encode failure are different outcomes and
never render this message. Both Android call sites
(session-binder path and in-dialog path) pass the same key; the
path is recorded for counters and never changes the text.

## D-C844-3 — Label injection + seam

The caller supplies the resolved label; a blank label or
unknown locale shows the KEY itself (never an empty error,
never an English fallback). A non-blank label renders verbatim,
untrimmed. `englishSeam` reproduces the historical English for
tests/logs only, byte-identical to the pre-c844 hardcoded throw.

## D-C844-4 — Consumer

Capture-dialog error text in the Qt6 desktop QDialog
(mouse+keyboard, resizable multi-window), stable unlocalized
objectName `upload_camera_decode_error`, assertive AT-SPI
announcement (the dialog surfaces the message directly, as
Android does); counters renders/refusals/key-shown plus
per-path render counts; teardown refuses. Capture device
plumbing is the Qt Multimedia mount's concern, not copied from
Compose/CameraX.

## Pending

Qt6/moc camera-capture dialog mount + base .so feed (U-66)
remain contract-only; arm64 CI pending; #776 untouched; parked
D774+ design chain untouched. Full ctest / build_manifest
deferred (c798-c844 manifest catch-up queued) — light
verification only. Queued: Apple 6c31f349 script-caution/
group-notice i18n + b7d64511 parcel-HUD bar-gating, Android
e2997c0d declutter slices 4+9+12, EEP/typed-reasons,
Experiences, object-detail, NoCapability, GGX, MCP modal.
