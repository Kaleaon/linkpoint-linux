# C529 — Derender / Asset Blacklist (mirror cycle 529)

Spec: Android PR #388 merge `2969e5701db536ae1266f8b21fc721f763bdce03`
head `3efaaac545d77cf505b77d84c04e523cc874499d` base
`5486102b2ab66db7e2cfcf6103d881f7788db06b` (19 files +1518/-36,
exact via PAT gh.py pulls/388+files): core `AssetBlacklistStore`/
codec, `WorldPicker` skip, per-account/grid `Prefs`, `ViewerHost`
lifecycle, Filament + GLES culler/particle filtering,
`AssetBlacklistScreen` manager. Credits U-51 area-search
derender/blacklist C ABI (object vs asset keys — distinct);
no prior Linux unified typed temp+perm store. Camera-bookmark
closed cycle 525, not revived.

## Decisions (D-C529-1..7, in AssetBlacklist.h)

1. Types Object/Avatar/Texture/Sound (wire object/avatar/
   texture/sound); entry UUID + name (trim, cap 160) + type +
   region (trim, cap 120) + timestampMs >= 0. Zero UUID and
   self avatar never valid targets.
2. Store: temporary session-only, permanent persisted; temp
   rejected if already permanent, permanent promotes, remove
   clears both, loadPermanent replaces + optional temp clear /
   temp-duplicate drop. Snapshot sorted timestamp-descending;
   id sets all/temp/perm, object+avatar, texture, sound.
   Version bumps only on real change, invalidating the
   prepared-frame cache for the next frame.
3. Parent chain: own UUID or any ancestor within 8 hops in
   the object+avatar set derenders (child prims/attachments
   follow roots); self never; missing parent/cycle safe.
   Picker and both culler passes skip this predicate; restore
   immediate.
4. Codec: permanent JSON array {id,name,type,regionName,
   timestampMs}, cap 5000 filter-then-cap, dedupe first-wins,
   malformed/zero/duplicate skipped, missing type = object.
5. Persistence/lifecycle: permanent only, per account+grid
   `asset_blacklist_v1_<sanitized>_<hash8>` QSettings/XDG key;
   load on CONNECTED (clearing temp), clear temp on logout,
   DISCONNECTED, region-handle change.
6. Manager/actions: Qt6 dockable panel, search name/UUID/
   region/type, scope + type filters, Clear temporary,
   per-entry Restore (Delete/context menu), AT-SPI; context
   Derender (Temp)/(Perm) for non-self avatars/objects
   resolving attachment/linkset root. Mouse+keyboard,
   multi-window; no touch gestures.
7. Hardening: 4 MiB decode bound, UTF-8-safe caps, 5000 cap
   per scope, cycle guard, hash-suffixed keys.

## Defects not copied

Unknown type silently becoming OBJECT; whole-decode-empty on
one malformed entry; encode cap-before-dedupe; initial entries
not self-filtered / unbounded store; version bump on identical
re-add/load; sanitizeKey collisions; surrogate-splitting
truncation; aliased mutable snapshot sets.

## Verification

asset_blacklist_harness 86/86 [ok] ASan+UBSan, build_manifest
1864 (+7), version_metadata 122, zero warnings; total 48531
[ok]/250 exact delta (48438+86+7). Qt6 panel/QSettings +
Filament cull/pick wiring + base linux .so + live grid (U-66)
pending, contract-only labelled. Store/codec are base
candidates (U-67, note only).
