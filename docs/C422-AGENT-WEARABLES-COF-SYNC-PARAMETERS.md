# C422 — AgentWearablesUpdate / COF-sync delta (Linux parameters)

Mirror cycle 422 (Dec 10, 2026). Source: Android
`16c129fbc5417c03ff814d7e8562abf64309d16b` (PR #69 merge,
"Wire AgentWearablesUpdate and Current Outfit Folder sync"),
read exact via the PAT route.

## PR #59 overlap

PR #59 carries the same title and merged earlier
(`46ea14d6`, 2026-12-10T20:30:37Z): the base feature —
`AgentWearablesUpdate` (Low 382) wire, `wornWearables`,
COF (`FT_CURRENT_OUTFIT = 46`) link sync, mandatory
body-part and RLVa `@addoutfit`/`@remoutfit` guards.
That substance reached Linux through cycles 420/421
(wearable resolution + reconciliation). PR #69 is a
**delta** on it, not a superseding re-land (D-C422-1):
mutex serialisation, link-creation routing through the
repository, single-hop link synthesis, detach routing,
parse truncation guards, serial resets.

## What landed (C ABI contract, pure resolvers)

- `lp_wearable_is_mandatory_body_part` — SHAPE/SKIN/HAIR/
  EYES (0..3) only; `WornWearable.isMandatoryBodyPart`
  now reads this predicate instead of `isBodyPart`
  (same set today, distinct predicate). `type` is an
  alias of `wearableType`.
- `lp_wearable_rlva_name` — lowercase enum name
  (`shape` … `universal`) for `@addoutfit:<slot>` /
  `@remoutfit:<slot>`.
- `lp_wearable_serial_after_reset` — `wearableSerial`
  starts at 1 and PR #69 resets it to 1 on both
  connect-reset and logout/teardown, alongside clearing
  the worn map and synced flag.
- `lp_agent_wearables_decode_count` — parse guard: a
  missing count byte reads as 0; each entry is 33 bytes
  (item UUID + asset UUID + type u8) after a 36-byte
  header (agent + session UUIDs + serial u32); a short
  tail breaks the loop, keeping decoded entries.
- `lp_wearable_resolve_linked_item` — single-hop
  `resolveLinkedItem`, distinct from multi-hop
  `resolveItem`: loaded target returned as-is; unloaded
  target synthesised with `id = target`, inferred
  asset type (invType 18 → 13 when the flags code is a
  body part **including SHAPE code 0**, else 5;
  invType 6 → 6; else the link's type), assetId from
  the worn map else null, link's own name/description.
- `lp_link_create_resolve` — `createInventoryLink` now
  goes through `InventoryRepository.createLink` /
  `withFallback`: no AIS client → UDP; AIS success →
  AIS id (extract falls back to targetId);
  capability-unavailable or HTTP 405/501 → UDP; any
  other AIS error propagates and the caller's
  `runCatching` turns it into a random UUID. Defaults
  assetType 24 / invType 18; name/description are **not**
  truncated (the old `take(254)` is gone). AIS form:
  `POST category/<folderId>` with
  `{"links":[{"linked_id","type","inv_type","name","desc"}]}`.
  UDP form returns targetId whether or not a packet
  sender exists.
- `lp_cof_sync_plan_resolve` — `cofSyncMutex`: empty
  `removeCofLinkItems` returns without locking;
  `syncCofLinks` holds the lock for its whole body and
  calls the locked variant inside (mutex is not
  reentrant); take-off scans stale COF links inside
  the lock; detach scans outside and lets the remover
  lock.
- `lp_detach_inventory_item_resolve` — a worn match
  (direct, or via a COF entry's assetId) routes to
  `takeOffWearable(slot)` **before** the RLVa detach
  check; `removeWearable` is a plain alias. Otherwise
  RLVa refusal, else detach the COF AT_LINK target and
  remove stale COF links.
- `lp_wearable_save_outfit_worn_pass` — worn pass of
  `saveCurrentOutfitAs` (dedupe against linked targets,
  skip NULL_UUID, invType 18, blank-name fallbacks).
  The extra worn loop PR #69 adds after it is a **dead
  duplicate**: every worn id is already in
  `linkedTargetIds`, and it does not increment
  `sentCount` — a second pass emits zero (D-C422-4).

## Linux parameters / wiring

Contract-only, honestly labelled (D-C422-2): `src/` has
no outfit/appearance surface (LoginDialog /
SessionController / main only), so no Qt wiring exists
to attach to. When the Qt outfit panel lands it
consumes these resolvers: mandatory slots show no
Take Off affordance, RLVa slot names feed the
restriction UI, COF mutations serialise on one mutex
equivalent, link creation prefers AISv3 with UDP
fallback. Keyboard-first, resizable window, XDG config
as per the other parameters docs. Base candidate: the
whole contract belongs in linkpoint-base commonMain
eventually; base untouched this cycle (U-67).

## Not mirrored

- ThemedToolChrome disabled-chip foreground
  (`onSurface` alpha 0.38, was `fg` alpha 0.42) —
  Android UI shell, design-gated (D-C422-5).
- Live leg (wear/remove/detach/save against a region,
  AISv3 link creation, mutex contention) — waits on
  base .so + Qt outfit surface.
- Forward/back untouched (D-C422-6).
