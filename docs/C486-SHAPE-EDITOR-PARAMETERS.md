# C486 — Shape editor + categorized visual params (Linux)

Mirror cycle 486, Dec 12, 2026. Briefed target Android PR #223
(merge `47ac9a4cd8fc40869419410c1b33a12edc70d389`, head `0b3f86ed`,
base `8741f096`, 6 files +286/-57): localized-string restore across
inventory/groups/grid-splash, ObjectBuy/UpdateGate extraction,
`UiLocalizationCoverageTest` ratchet (≤488 wrapper literals, 97.89%
coverage). On Linux that surface is already mirrored — c457
LocalizationCatalog + c458 call sites carry the catalogue, fallback,
pseudo-locale and call-site contract — so per brief this leg fell
through to PR #192 and records the fall-through here. Residual #223
note: the Android ratchet numbers themselves are Android-tree facts,
not Linux semantics; no Linux string surface changed.

Fell through to Android PR #192 (merge
`48c5234575c85df9d58439e7ae7fe68b035681f6`, head `d1c79096`, base
`16132805`, 14 files +2301/-13): LLWearable v22 shape persistence,
categorized visual params, Body Shape editor. Read exact via PAT
`gh.py` (`pulls/223`, `pulls/192`, `pulls/192/files`, GH_LIMIT large).

Credits, not duplicated: c479 SsaShapeSave (PR #304 — v22 codec,
route decision, two-step UpdateAgentInventory), c456 RlvaEngine,
c422 COF sync, c457/c458 localization, c476 wearable link fetch.
This chunk is the #192 residual: categorized slider contract, editor
decision logic, RLVa shape gating, UDP-fallback plan,
`ShapeSaveResult`. Base untouched (U-67; C ABI export base-side owed).

## Contract (D-C486-1..6, `include/linkpoint_linux/ShapeEditor.h`)

1. **Categorized sliders.** `ShapeSliderSpec` gains `wearableParamId`
   (default = `id`), `valueMin`/`valueMax` from parsed wire params by
   id (missing → 0/1). `SLIDER_CATEGORIES` aliases `SHAPE_CATEGORIES`;
   `EDITABLE_SLIDERS` ≥80 specs (code comment 83), unique id and
   paramIndex, paramIndex in `[0, STANDARD_PARAM_COUNT)`,
   valueMax > valueMin. `IDX_EGG_HEAD = 102` (id 646).
   `slidersForCategory` exact-match filter.
2. **Float conversion.** Normalized→lad float clamps [0,1], negative
   ranges preserved; lad→normalized returns `defaultNormalized` on
   span ≤ 0 or non-finite, else clamps. Tolerances 0.01 byte / 0.005
   float round-trip. Unknown v22 params survive edits (c479 codec).
3. **Editor logic.** Dirty = editable-slider bytes only, OOB reads
   −1. `canSaveInPlace = dirty && canModify && !saving`;
   `shouldHighlightSaveAs = !canModify || !dirty`;
   `defaultSaveAsName` trim/blank→"Custom Shape"/56+" Copy";
   `sanitizeSaveAsName` trim/63/blank→null; tab-switch prompt only
   leaving shape tab while dirty; pending leave action completes on
   save success, pending tab switch cancels on failure.
4. **Gating + result.** `ShapeSaveResult` Success/BlockedByRlva/
   NotModifiable/Error. RLVa triple gate first
   (`canModifyOutfit && canAddOutfit("shape") &&
   canRemoveOutfit("shape")`), then worn-item, then modify bit, with
   Android's exact reason strings. Save-As: name 63/default, desc
   127, Body Parts folder required, create AT_BODYPART → upload →
   equip → COF replace → appearance sync.
5. **Upload routes.** `Caps.WANTED += "UpdateAgentInventory"`;
   two-step cap preferred, legacy UDP fallback
   AssetUploadRequest Low 333 / AssetUploadComplete Low 334 /
   UpdateInventoryItem Low 266. Cache key `wearable_<assetId>`;
   ViewerAsset `bodypart_id` query.
6. **Linux translation.** Appearance QDockWidget + QTabWidget,
   category list with counts, QSlider+QDoubleSpinBox pairs, search,
   Ctrl+S / Ctrl+Shift+S, unsaved badge + window-modified dot,
   QMessageBox guard, AT-SPI names from c457 keys, XDG last
   category/search. Resizable, keyboard-first, multi-window shared
   state. Qt6 absent on this VM — contract only, wiring catch-up.

## Defects-not-to-copy

(a) PR body claims 70 sliders / 11 categories (incl. Arms,
Extremities); tests pin 9 categories and ≥80 sliders — body is wrong.
(b) `shouldHighlightSaveAs` logic vs screen's `!canModifyShape` only.
(c) Unknown category label falls back to Body — Linux returns no key.
(d) Triple RLVa gate also on Save-As. (e) Synthetic worn item when
inventory lookup misses. (f) Missing `new_asset` → old/random UUID
fabricated on success — Linux errors. (g) FIFO upload waiter matching
+ tx-id asset fallback — Linux keys by transaction, errors on NULL.
(h) Fetch failure → fresh default asset silently discards unedited
params/permissions — Linux requires explicit confirm (cf. c479).

## Verification

`tools/shape_editor_harness.cpp`, g++ -std=c++17 -Wall -Wextra,
ASan+UBSan; build_manifest +7 pins (211/423/210), version pin 210.
Totals in `docs/VERIFICATION.md` cycle 486 entry. Pending honestly:
Qt6 build (absent), appearance dock wiring (no surface in `src/`),
base .so link, live shape-save leg; PR #292 still queued.
