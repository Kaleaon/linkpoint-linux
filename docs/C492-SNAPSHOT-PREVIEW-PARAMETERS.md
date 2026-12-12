# C492 — Snapshot preview + J2K Photo Album (Linux)

Mirror cycle 492: Android PR #301
`feat(phototools): add snapshot preview sheet with J2K
Photo Album upload`, merge
`f1e2af0f2b6736062b53c935f2b5ca667f671090`, head
`486311da`, base `164de5e8`, 11 files +1791/-99,
18 commits. Read exact via PAT `gh.py`
(`GH_LIMIT=1000000`): `SnapshotCapture.kt`,
`SnapshotPreviewSheet.kt`, `WorldScreen.kt` wiring,
`ViewerSession.requestSnapshotUploadQuote`,
`strings.xml` (+25/-2), `SnapshotPreviewFlowTest`,
`AssetUploadFlowTest` snapshot test.

Contract: `include/linkpoint_linux/SnapshotPreview.h`
(Qt-free, D-C492-1..6), C ABI `lp_c492_snap_*` + stub,
`tools/snapshot_preview_harness.cpp`. **Qt6 wiring
PENDING, contract-only labelled** — no snapshot dialog
surface exists in `src/` yet; no Qt build claimed.

## D-C492-1 Catalogue

Resolutions: Screen (native 0x0), 1080p 1920x1080,
1:1 Square 1080x1080, Hi-Res 2K 2048x2048. Local
formats JPEG (`image/jpeg`, `.jpg`) / PNG
(`image/png`, `.png`), quality 95. Framing Crop/Fit.
Name max 63, description max 127. Photo Album
`typeDefault = 15`; asset type `texture` code 0,
inventory type `snapshot` code 15,
`nextOwnerMask = 581632`, default description
"Snapshot from Linkpoint", destination label
"Photo Album".

## D-C492-2 Geometry

`targetDimensions`: native/non-positive preset keeps
source (axes coerced >= 1). `centerCrop`: largest
centred rect matching target aspect, epsilon 1e-3
full-frame shortcut, non-positive dims are an error
(Android `require`). `fitPlacement`: centred
letterbox/pillarbox; bars are black and baked in.
Frame plan: identity when target invalid/already
exact (caller must not free result == source); crop
then scale, or scale then letterbox, freeing only
allocated intermediates. Android vectors pinned:
1920x1080->square crop left 420; 1080x2400->1080p
crop 1080x608 top 896; fit 1080x2400 in 1920x1080 =
486x1080 left 717.

## D-C492-3 J2K upload

`maxDimension` clamped [4, 1024]
(`SL_MAX_TEXTURE_DIMENSION`). Proportional pre-scale
(round, clamp [1, max]) before power-of-two snap so
wide/tall presets keep aspect; nearest POT per axis.
Vectors: 1080p -> 1024x512, Square/Hi-Res ->
1024x1024, native 1080x2400 -> 512x1024. Encode:
ARGB -> RGB (alpha dropped), 3 components,
`snapshot.j2c`, POT resize, off UI thread. Errors:
recycled bitmap, non-positive dims, pixel array too
small, encoder produced nothing. Codestream starts
SOC `FF 4F` + SIZ `FF 51`; never JPEG `FF D8`, never
PNG `89 50 4E 47`.

## D-C492-4 Local save + naming

Full preset resolution (not J2K-clamped), caller's
bitmap never freed, recycled/empty refused. Android
`Pictures/Linkpoint` via MediaStore translates to
XDG Pictures/`Linkpoint` on Linux. Default name
`Linkpoint Snapshot yyyyMMdd_HHmmss` (local time).
File-prefix sanitize exact: disallowed runs -> `_`,
whitespace runs -> `_`, trim `_`/`.` ends, take 63,
blank -> `Linkpoint_<timestamp>`. Quote cleaning:
trim, truncate 63/127, blank name falls back to the
timestamped default.

## D-C492-5 Two-step quote/confirm

States Idle / EncodingAndQuoting / Quoted /
Uploading / Uploaded / Failed. Step 1 encodes +
requests the server fee quote only — zero step-2
calls, nothing charged. Quote targets Photo Album
folder resolved by `typeDefault = 15`. Step 2 is an
explicit second action sending the J2C bytes once;
confirm from any state but Quoted is a no-op.
Failure/cancellation never confirm; blank error ->
"Unknown error". Edit/retake/framing/resolution
invalidate Quoted/EncodingAndQuoting/Failed -> Idle
(Uploading/Uploaded kept). Dismiss blocked only
while Uploading. Fee labels: pending / L$n / Free
(price <= 0) / Paid.

## D-C492-6 Gating + Linux translation

Upload needs CONNECTED + non-blank
`NewFileAgentInventory` capability; notices
distinguish disconnected ("Sign in to a region to
upload snapshots.") from region-unavailable ("Grid
asset upload unavailable in this region."). Hide HUD
before capture: `selectHud(null)` during
capture/retake, restored immediately after. Overlay
registered in any-overlay-open, Back closes, cleanup
on zen mode / DISCONNECTED / LOGGING_OUT. The old
immediate L$10 upload trigger is replaced — opening
the preview charges L$0 until explicit confirm.

Desktop translation (never copy the touch sheet):
non-modal QDialog/QDockWidget beside the viewport
(multi-window: one per session window), QComboBox
resolution/format/framing, QLineEdit with maxLength
63/127, QCheckBox hide-HUD, QPushButton Save /
Upload -> Confirm Upload (L$n), Tab order,
Enter = primary, Esc = close unless Uploading,
Ctrl+S save, AT-SPI names from the 25 new strings,
worker-thread encode (QtConcurrent), XDG Pictures.

## Defects not copied

(a) Android `take()` truncates UTF-16 units, can
split a surrogate pair — Linux truncates codepoints.
(b) Sheet truncates untrimmed; quote path trims
first. (c) Invalidate during EncodingAndQuoting does
not cancel the coroutine — a stale quote can land;
Linux uses a generation token. (d) Negative price
reads Free. (e) FIT black bars baked into the
upload. (f) POT snap distorts aspect (576 -> 512).
(g) No quote expiry. (h) Default name local time,
no zone marker.

## Pending

Qt6 dialog/dock wiring + Filament framebuffer grab,
base linux `.so` quote/confirm calls, live
Photo Album upload leg. Contract-only until then.
