# C699 — Outfit lookbook store parameters (Linux)

Mirror cycle 699. Android `7c463ad8..72a653c3` was internal only
(RLVa `@tpto` global-meters test fix `eb4578e0`, release-compile
`paneTitleText` arg `72a653c3`), so this cycle advances the queued
lookbook parity from the Android burst remainder.

Source: Android `OutfitLookbookStore.kt` @ `72a653c3`
(blob `4ad88eae`) + `OutfitLookbookStoreTest.kt` (blob `92ac914e`).
Linux had outfit item actions (c678) but no lookbook store policy
(grep-verified, no duplicate).

## Decisions

- **D-C699-1 cached-metadata codec** — cap 128, sanitize
  (trim, blank-name drop, negative count clamps to 0),
  distinct-by-folderId first-wins, `id|escaped-name|count`
  lines (`\` → `\\`, `|` → `\p`, CR/LF stripped), tolerant
  decode (blank/bad rows skipped and counted malformed,
  dedupe, cap). Zero UUID refused and >3-field rows counted
  malformed — Android accepts/drops those silently; not copied.
- **D-C699-2 pinned set + sorts** — toggle/set/remove pinned
  (remove-unpinned is a no-op, invalid id no-op), stable
  pinned-first partition preserving relative order, offline
  sort pinned → thumbnail → named → lowercase name → folderId.
- **D-C699-3 offline merge + thumbnail/scope/delete/clear** —
  union of metadata/thumbnail/pinned ids with name/count/
  pinned/thumbnail per entry; thumbnail filename
  `<folderId>.webp`, listing parse case-insensitive `.webp`
  with valid non-zero UUID stem; downscale fit 256×320
  proportional/rounded/clamped (Android vectors 1920×1080 →
  256×144, 1080×1920 → 180×320), quality 80 clamped 1–100,
  empty-encoded and non-positive sources refused, atomic
  unique-temp (QSaveFile) never a predictable `.webp.tmp`;
  scope allowlist `[A-Za-z0-9._-]` with empty/`.`/`..`
  refused (no traversal); delete plan drops metadata only
  when present; clear-grid membership is exact scope or
  `<grid>_` prefix.
- **D-C699-4 consumer** — feed merged entries, counters
  (feeds/outfits/pinned/thumbnails), status key
  `shell.outfit.lookbook_status`, teardown.

## Linux / Qt6 parameters

Dock `outfit_lookbook_dock` (QListView icon mode, resizable
multi-window), pin via checkable QToolButton / context menu
(Ctrl+P), thumbnails under
`$XDG_DATA_HOME/linkpoint/outfit-lookbook/<scope>/`
(`QStandardPaths::AppDataLocation`), pins/metadata in QSettings
`outfit_pinned_v1_<scope>` / `outfit_metadata_v1_<scope>`,
capture via `QImage::scaled(256,320,KeepAspectRatio,
SmoothTransformation)` saved WebP q80 through QSaveFile.
Arrow keys move in the grid, Enter wears, Esc closes a context
menu and returns focus; pinned state in accessibleName (AT-SPI),
never colour alone. Mouse+keyboard desktop parameters — no
touch/bottom-sheet assumptions carried from Android.

## Pending / catch-up

Qt6/moc dock mount + base `.so` inventory feed are U-66
contract-only, not claimed. arm64 full-suite CI pending.
#776 untouched. Android burst remainder still queued
(GPU cache / triplanar / localize presence / themed dropdown).
