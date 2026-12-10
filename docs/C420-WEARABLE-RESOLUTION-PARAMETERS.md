# C420 — Wearable type/slot resolution parameters (Linux)

Mirror cycle 420 (Dec 10, 2026). Source: Android
`d963979582da3db4f4eee7eecc40802a5ce8138e` (parent
`5959400e1f409846bf418f3b11eb1c38b9743f84`)
"refactor(viewer): improve wearable resolution and texture
uploads", core `ViewerSession.kt` +174/−46, read exact via
the PAT route (gh.py GET commit, GH_LIMIT=1000000), plus its
`Models.kt` dependencies at the same commit (blob
`6729a1e35de5e86669b8b07e70597577fcb6868d`). The commit's
texture-upload hunks (FilamentTextureUploads/GpuTextures)
and its teleport-history hunks are NOT this cycle.

## Contract (include/linkpoint_base.h, stub-computed)

- Constants: clothing 5, object 6, bodypart 13, AT_LINK 24,
  AT_LINK_FOLDER 25, mesh 49, wearable invType 18,
  wearFolder attachment point 0x80 (was 0).
- `WearableType` codes 0–16 (Shape, Skin, Hair, Eyes, Shirt,
  Pants, Shoes, Socks, Jacket, Gloves, Undershirt,
  Underpants, Skirt, Alpha Mask, Tattoo, Physics, Universal
  BoM); body parts 0–3; BoM layers Alpha/Tattoo/Universal.
  `fromCode` exact 0–16 else none; item wearable type only
  for asset 5/13 from `flags & 0xFF`.
- Link unwrapping: `resolveItem` follows AT_LINK while the
  target is loaded, cycle-safe, stops at the link on null/
  unloaded target; `linkTargetId` still yields an unloaded
  target's id, own id on null asset.
- `effectiveAssetType`: resolved type, else unresolved-link
  invType map (0,15→0; 1→1; 2→2; 3→3; 6,17→6; 7→7; 10→10;
  19→20; 20→21; 22→49; 25→56; 26→57; unmapped→24), with
  invType 18 → bodypart 13 only for a body-part code ≠ 0
  (Shape code 0 reads as clothing 5 — preserved quirk).
- `resolveWearableType`: resolved item type, else unresolved
  AT_LINK invType 18 with code 1–16 (0 excluded).
- `resolveWearableSlot` (new in d9639795), order: first worn
  entry matching item id or link target → resolveWearableType
  → resolved-asset fallback (13: body-part code else SHAPE;
  5: non-body code else SHIRT; AT_LINK+inv18: fromCode any
  code incl. 0; else none).
- `isWearableItem` (effective 5/13 or worn match) and
  `isBodyPartItem` (effective 13 or worn body-part match).
- COF link planning: link invType 18 for effective 5/13 else
  resolved invType; already-linked by id or AT_LINK assetId.
- wearFolder classify: slot → wearable; else effective 6/49
  → attachment at 0x80; else ignored. COF stale order:
  AT_LINK_FOLDER stale → body part keep → incoming-target
  keep → slot/effective-5 stale → effective 6/49 detach+stale
  → keep. Applied record: target id, resolved asset (null =
  NULL_UUID), blank name → slot label, prev-item removed-set
  add/un-remove.
- takeOff: direct worn → unwrapped worn → COF body-part
  refusal (slot label or "Body part") → RLVa remove refusal
  → COF slot take-off → not found. takeOffOrDetach: wearable
  tries target id then item id, else detach target.
  attach gate: effective 5/13 wears (before RLVa), RLVa
  canAdd refusal, else rez target.
- Save-outfit links: skip AT_LINK_FOLDER, dedupe target ids
  (first wins), blank resolved name → entry name; then worn
  pass skipping NULL_UUID/already-linked at invType 18, name
  worn → resolved item name (even blank) → slot label.

## Decisions

- D-C420-1: pure resolvers only — no session/circuit/
  inventory verb declared. `src/` has no outfit/appearance
  Qt surface (LoginDialog/SessionController/main only), so
  no live wiring this cycle; contract labelled pending.
  Linux translation when it lands: mouse+keyboard outfit
  panel in a resizable window, XDG conventions — not a copy
  of the Android screen.
- D-C420-2: item/worn ids are opaque int32 handles compared
  for equality (−1 = null assetId/NULL_UUID); the base .so
  owns real UUIDs.
- D-C420-3: names/descriptions are borrowed C strings, NULL
  reads as ""; blank = ASCII-whitespace-only (Kotlin
  isBlank is Unicode — base owns the exact predicate).
- D-C420-4: COF entries resolve against the full loaded
  inventory (Android findItem sees COF entries too); the
  resolver takes items + cof arrays to model that.
- D-C420-5: no keyboard shortcut/menu entry — none in the
  Android contract.
- D-C420-6: texture-upload and teleport-history hunks of
  d9639795 are separate mirror targets, not folded in.

## Verification

`tools/wearable_resolution_harness.cpp`: 239 checks (code/
label/body/BoM table, link chains/cycles/null/unloaded,
effective-type map incl. inv18 quirks, slot order/fallbacks,
COF stale order, take-off/detach/attach, save dedupe).
Full-suite numbers in docs/VERIFICATION.md.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on VM);
base .so link; Qt outfit/appearance panel wiring; live leg
(wear/take-off/save against a real region).
