# C531 — Unified shape editor state + wearable load safety (mirror cycle 531, Linux)

Target: Android PR #379 "Unify shape editor state, wearable load
safety, and reactive PBR BoM layers", merge
531c9dc7b5ddd32c2fed8878e4bec0d04b475a08, head
6a5890a454a0ee14318a9d5bf3ad17e1ed5798a0, base
5486102b2ab66db7e2cfcf6103d881f7788db06b (15 files +1069/-298,
exact via PAT gh.py pulls/379 + files, GH_LIMIT=10000000 uppercase;
VisualParams.kt at merge for matchesSex/IDX_MALE). Bounded slice:
unified editor state + load safety + sex/query slider derivation +
hover preview. Credits c486 shape editor, c525 camera bookmark,
c530 wearable codec. Base untouched (U-67).

## Contract (`include/linkpoint_linux/ShapeEditorState.h`, D-C531-1..7)

- **Sex:** `isMale` from IDX_MALE (31, id=80) weight >= 0.5;
  `matchesSex` male/female exclusive, anything else both;
  `filterSlidersForSex/ForParams`, caption keys
  showing_male/female_sliders.
- **Visible sliders** keyed (slot, category, query, isMale):
  non-blank query searches label/category case-insensitively
  across the slot; Shape+blank filters category; other slots all;
  grouped form. Slot always in key (stale-Shape-list fix).
- **Hover:** IDX_HOVER 248 / id 11001, byte 127/128 neutral,
  else -2 + byte/255*4 clamped [-2,2]; preview recomputes Z only
  for hover edit or null spec (revert/reset), preserving X/Y and
  whole vector on unrelated edits.
- **Load safety:** explicit Loading/Loaded/LoadFailed per slot;
  failed fetch never fabricates `createDefault`; banner
  `appearance_load_error_banner` + Retry
  `appearance_load_retry_button`; in-place Save only when Loaded
  + dirty + canModify + cap + not saving/syncing; Save-As-Copy
  stays enabled on failure.
- **Unified state:** one model for studio/sliders/appearance
  tabs; clean editors hydrate on appearanceRevision, any dirty
  slot blocks clobber; per-slot saved/draft/dirty; sync dirty
  clears only on Succeeded for in-flight sync, Uploading/Baking
  progress, Failed preserves edits + `shape_studio_sync_retry`.
- **Linux/Qt6 translation:** dockable appearance panel + shape
  dialog share one model across windows, QSlider keyboard-first,
  Ctrl+F search, AT-SPI caption, inline banner/Retry, no new XDG
  keys, Filament Vulkan preview. No touch/Compose copy.

## Defects in origin, not copied

Loaded overwrote draft+baseline while dirty; LoadFailed erased
saved wearable; Save baselined other slots' unsaved edits;
Discard rebuilt whole params from baseline; Succeeded left
dirtySlots set; Idle left syncPending stuck; unbounded failure
reason; preview pushed empty textureEntry + version-1 defaults
with no previous appearance (no-apply + preserve here); short
params silently female (hydrated gate required by contract).

## Remainder (unmirrored, recorded)

PR #379 reactive BoM slice: SceneStore.structuralRevision,
CapabilityAssetCache/MaterialFetcher.completionRevision, glTF PBR
BASE_COLOR + MaterialOverride hiddenClassicSlots, per-item
stacked take-off by itemId; plus SharedTextureCacheCoordinator
stray slice. Next queue per coordinator.

## Verification / pending

`shape_editor_state_harness` (g++ strict, ASan+UBSan) plus
manifest/version pins; counts in `docs/VERIFICATION.md`.
Contract-only: Qt6 panel/dialog, base linux .so editor export,
live grid load/sync wiring are U-66 pending.
