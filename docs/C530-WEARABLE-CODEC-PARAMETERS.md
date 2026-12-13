# C530 — Canonical LLWearable codec + slider bounds (mirror cycle 530, Linux)

Target: Android PR #332 "Unify wearable codecs and avatar_lad.xml
slider bounds", merge 629029d6982ecadc342408e9bb54691a5625531b,
head 9b78c38cb43c2e5dee95890ccc814e33353e0707, base
5486102b2ab66db7e2cfcf6103d881f7788db06b (9 files +682/-654,
exact via PAT gh.py pulls/332 + files, GH_LIMIT large, uppercase).

Credits: c479 SSA shape save (its serializer — blank line, sorted
params, normalized floats — is the pre-#332 form superseded here),
c486 shape editor, c488 appearance wire. Camera-bookmark Linux leg
closed c525; not revived. Base untouched (U-67); codec/bounds
table are base candidates, noted only.

## Contract (`include/linkpoint_linux/WearableCodec.h`, D-C530-1..7)

- **Bounds:** one canonical `valueMin`/`valueMax` pair per slider
  (duplicate `minValue`/`maxValue` removed), hydrated from
  wireParams for shape and curated skin/hair/eyes/clothing
  sliders, 0..1 fallback when absent. 83 shape sliders, 64
  non-unit (height 33: -2.3..2.0; skin 110: 0..0.1; shoe 654:
  0..2.0). Normalized↔raw conversion uses bounds only.
  Type-aware lookup; untyped lookup gives shape/editable
  precedence on shared ids 656/675/676/678.
- **Parse:** versions 16..22 only; UTF-8 BOM and trailing NULs
  stripped; CRLF tolerated; name/description preserved unless a
  real section header; permissions masks/ids, sale_info, type
  code; parameters/textures insertion-ordered, duplicates
  overwrite in place, `NULL_UUID` textures retained.
- **Serialize:** always version 22, single-line name/description,
  no blank line before tab-`permissions`, tab `sale_info`, type,
  insertion-ordered parameters with true avatar_lad range floats
  and textures. Lossless parse→edit→serialize round-trip.
- **Mapping:** `readSliderNormalized`, `withSliderNormalized`,
  `withVisualParams` (249-byte array), `applyToVisualParams`,
  `createDefault` — all through the bounds conversion,
  preserving unedited parameters/permissions/sale/description/
  textures.
- **One codec:** legacy codec/asset/baking wrappers delegate to
  the canonical parse/serialize only. `NULL_UUID` filtering is a
  legacy-baking call-site choice, never in the parser.
- **Linux/Qt6 translation:** appearance dock + shape dialog
  QSliders, keyboard-first (arrows/PgUp/PgDn, focus order),
  AT-SPI value text (normalized + raw), Ctrl+S, multi-window
  single model, resizable desktop, bounds from base .so, no new
  XDG keys. No touch gestures, no Compose copy.

## Defects in origin, not copied

Section-header prefix match eating names like "permissionsXYZ"
(token boundary here); non-finite parameter serialized as 0.0
(omitted/rejected here); NaN normalized/invalid span (spec
default); unbounded payload/counts (capped); negative sale_price
(clamped 0); c479-era blank-line/sorted/normalized serializer.

## Verification / pending

`wearable_codec_harness` (g++ strict, ASan+UBSan) plus manifest/
version pins; counts in `docs/VERIFICATION.md`. Contract-only:
Qt6 shape dialog, base linux .so bounds table + codec export,
and live grid save/fetch wiring are U-66 pending — no native
Qt/Filament/live claim.
