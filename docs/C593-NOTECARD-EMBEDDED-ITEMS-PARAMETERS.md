# C593 — LLEmbeddedItems preservation on notecard save (Linux parameters)

Mirror cycle 593. Target: Android PR #806 merge
`e3f55cdc8a3900d224486705bb7795157e0495bd`, head
`fc6f945b34f85f819de47acf49045280bcf4580a`, base
`ed1400ca26b52e9a094c6a17e93f6f0e80a92049` (7 files, +612/-66).
`NotecardParser.kt` read at the merge ref.

Linux gap: no notecard parser or `LLEmbeddedItems` handling existed
anywhere in this repo — a Qt notecard editor would have stripped
embedded inventory items on every text save, the exact #806 root
cause (parser skipped the block, encoder hardcoded `count 0`, save
uploaded the stripped payload). Contract:
`include/linkpoint_linux/NotecardEmbeddedItems.h` (D-C593-1..8),
harness `tools/notecard_embedded_items_harness.cpp`.

## Contract summary

- Parse (`AT_NOTECARD = 7`): optional BOM, `Linden text version N`,
  the depth-1 `LLEmbeddedItems` block captured verbatim as raw
  bytes, top-level `count` read at depth 2 only (inner `count` /
  `Text length` lines in item fields are data), body is exactly
  `Text length` UTF-8 bytes. Plain UTF-8 assets (no Linden header)
  return the whole text with no block. CRLF headers accepted, body
  CRLF normalised to LF, trailing NULs stripped.
- Structure is structural lines only (trimmed `{` / `}`); braces
  inside tab-separated item names/descriptions are values.
  Exactly one block, exactly one count, count strict unsigned and
  equal to the `inv_item` entry count — a mismatch is flagged
  (`CountMismatch`) but the closed block is still preserved
  verbatim rather than normalised or dropped.
- Encode writes the supplied block verbatim before `Text length`
  after validating it is one closed block with one parseable
  count; absent block writes the canonical count-0 block;
  present-but-empty or invalid block fails the encode instead of
  degrading to count 0.
- Malformed assets fail closed: unclosed block, duplicate
  block/count, negative/garbage/overflow count, negative/garbage/
  oversize `Text length`, missing `Text length`, invalid UTF-8 —
  never clamped, never leaked whole as body text.
- Save resolution: supplied validated block wins; otherwise load
  the existing raw asset (disk cache, then `ViewerAsset`
  `?notecard_id=`) and reuse its block; load failure or
  preserve-with-no-asset-id aborts before any
  `UpdateNotecardAgentInventory` call. Creating a new card
  preserves and fetches nothing. Cache key is grid-scoped
  (`notecard_<grid>_<asset>`) under the XDG cache directory.
- Editor state resets on open/reload so a previous card's block
  can never attach to the next; edit-from-reader forwards the
  reader's block and count.

## Linux parameters

Qt 6 `QDialog` + `QPlainTextEdit` (objectName
`notecard_editor_body`), Ctrl+S saves, Esc runs the dirty guard.
The preservation notice is a `QLabel` with objectName
`notecard_editor_embedded_items_notice`, shown iff count > 0, text
from the localised string key of the same name with plural forms —
never hard-coded English. AT-SPI announces the count and that the
items are preserved on save; focus returns to the inventory list
on close. The block itself is never persisted to XDG config; it
lives in the asset and the grid-scoped asset cache.

## Defects not copied

Braces in item names counted as structure; unclosed embedded block
silently dropped; count garbage/negative/overflow coerced to 0;
duplicate count last-wins; count-vs-entries unchecked; arbitrary
non-empty bytes injected verbatim on encode; present-but-empty
block stripping to count 0; preserve with null/NULL asset id
silently stripping; `Text length` clamped; malformed Linden asset
leaked whole as body text; hard-coded English notice;
grid-unscoped cache key; source-substring tests.

## Pending (honest)

Qt 6 editor wiring and the base linux `.so` link are U-66 pending —
contract-only, labelled. No live `ViewerAsset` /
`UpdateNotecardAgentInventory` proof claimed; that waits on the
`.so` plus a scripted notecard edit against local OpenSim.
Camera-bookmark and Linux #549 remain owed separately.
