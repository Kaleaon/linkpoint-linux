# C540 — Texture slot registry / BoM baking parameters (Linux)

Mirror cycle 540. Android PR #329 "Unify avatar texture slot
registry with on-demand BoM legacy baking" (merge
7041e78bb11814fef710af677f57d21b000fda26, head
f06b32f0e8546b78b0c8b48b24f9dd8b0d724160, base
9173f6b607fa0c8a9dee3f5484a37abcd70b1d20, 6 files +639/-95).
Contract: `include/linkpoint_linux/TextureSlotRegistry.h`
(D-C540-1..8), harness `texture_slot_registry_harness`
(93 checks), C ABI `lp_c540_texslot_*`.

## What landed

- Canonical registry: `EBakedTextureIndex` 0..10,
  `ETextureIndex` 0..44 (`NUM_INDICES=45`), 34 wearable
  slots across 15 textured wearable types with
  (teIndex, type, bakedIndex, isAlphaMask, label); lookups
  by index / type / baked layer / (baked, type). Wearable
  34 + baked 11 cover 0..44, zero collisions.
- Editor catalog derived from the registry (no second hand
  list), correcting the shifted pre-#329 indices: SOCKS 12,
  JACKET 13/14, GLOVES 15, UNDERSHIRT 16, UNDERPANTS 17,
  ALPHA 21..25, TATTOO 26..28, UNIVERSAL 29..39. SHOES is
  7 and SKIRT is 18; the c490 Linux pin `kTeSkirt=7` in
  `AppearanceWire.h` is fixed (`kTeShoes=7`, `kTeSkirt=18`).
- 11-channel `BakedTextureLayer` table in bakeIndex order,
  textureEntrySlot 8,9,10,11,19,20,40,41,42,43,44,
  UNIVERSAL contributing on every channel, `isBomOnly` for
  6..10, exact contributing (composite) order and baseRgba,
  derived `textureSlots` (34 unique).
- Legacy bake hash prefix `linkpoint-legacy-bake-v2`; v1
  cache entries are stale and never served; hash coverage
  is bake indices 0..10.
- On-demand BoM: channels 6..10 composite/upload only when
  a worn UNIVERSAL wearable supplies a valid texture for
  that channel; otherwise IMG_INVISIBLE with no J2K encode
  and no upload. Skirt presence = skirt worn or valid
  universal skirt texture. Missing-because-empty defaults
  invisible; missing-because-failed stays absent for retry
  (origin masks failure — not copied).
- Scoped resolution: inputs resolve only slots belonging to
  both the layer and the wearable type; alpha-mask flag
  comes from the slot entry; unset textures skipped; valid
  = not unset and not invisible; parsed cache key is
  assetId, else itemId.
- Sentinels: official IMG_INVISIBLE
  `3a367d1c-bef1-6d43-7595-e88c1e3aadb3` is assigned;
  Android's `38b86f85-…` (IMG_ALPHA_GRAD_2D) is recognised
  as invisible on read. IMG_TRANSPARENT and
  IMG_DEFAULT_AVATAR pinned.

Credits: c488 bakedIndexToSlot, c501 hidden classic slots,
c531/c538 BoM card/revision/take-off, c536 bake
coordinator/mutex/CAS. Camera-bookmark untouched (closed
c525; the brief's owed note is stale).

## Linux parameters

Qt6 wearable editor as a resizable dock/dialog; slot list
keyboard-traversable, AT-SPI labels from registry entries;
no touch-only affordance. Registry/layers are compile-time
data — no new XDG keys, nothing persisted. Bake
encode/upload runs on the c536 worker, never the GUI
thread. Filament Vulkan face binder consumes
textureEntrySlot + the invisible decision from this table.
Base linuxX64/linuxArm64 `.so` exposes the C540 ABI;
registry/layer table are base-consolidation candidates
(U-67 note only, base untouched).

## Pending (honest, not faked)

Qt6 editor wiring, base `.so` link, live grid bake/upload
leg — U-66. Contract-only labelled until then.
