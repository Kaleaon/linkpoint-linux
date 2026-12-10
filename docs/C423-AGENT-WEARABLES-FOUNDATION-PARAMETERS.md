# C423 — PR #59 AgentWearablesUpdate/COF foundation (Linux)

Mirror cycle 423 (Dec 10, 2026). Source: Android
`46ea14d6dba81f3f0d77d3616222c9c693d20d64` (PR #59 merge,
parents `e66ea600` + `ed023207`, +1346/-100, 10 files),
read exact via the PAT route.

## Audit vs cycles 420–422

Already mirrored in substance: wearable type/slot
resolution (C420), reconciliation delta incl. multi-hop
resolve and take-off pre-refusal (C421), PR #69 delta —
mandatory predicate, RLVa names, serial resets, decode
truncation guard, link-create routing, COF mutex, detach
routing, save-outfit worn pass (C422).

Gap this cycle fills (foundation pieces none of those
pinned): Low 381/382/383 wire + outbound encode, inbound
worn-map replacement, request/transmit/appearance
ordering, `wearItem` and slot `takeOffWearable` gates,
RLVa layer predicates, worn-display derivation.

Superseded, NOT re-landed (D-C423-1): PR #59's
`createInventoryLink` (`take(254)`, random UUID on AIS
return, AIS-error fall-through to UDP) — replaced by
PR #69/C422 routing; single-hop `resolveLinkedItem`
returning the link itself when unloaded — replaced by
C421 multi-hop + C422 synthesis. ThemedToolChrome
disabled fg 0.42 — replaced by 0.38, design-gated
(D-C423-5).

## What landed (C ABI contract, pure resolvers)

- Constants: `AgentSetAppearance` Low 84,
  `AgentWearablesRequest` 381, `AgentWearablesUpdate`
  382, `AgentIsNowWearing` 383, `FT_CURRENT_OUTFIT` 46,
  `FT_MY_OUTFITS` 48.
- `lp_agent_wearables_encode_plan` — `take(255)`,
  zerocoded, 37-byte header + 33/entry;
  `lp_agent_wearables_entry_type_byte` (`code & 0xFF`);
  `lp_agent_wearables_parse_type` — unknown code
  consumed but skipped.
- `lp_worn_update_resolve` — inbound gate (self or
  NULL_UUID agent), serial `max(cur, serialNum+1)`,
  wholesale map replacement, NULL item skipped,
  duplicate slot last-wins, name order entry →
  inventory → existing same slot+item → slot label.
- `lp_wearables_request_resolve` — auto-request only
  when connected + unsynced, synced set before send
  (null circuit still marks synced); explicit request
  is illegal-state when disconnected.
- `lp_transmit_worn_resolve` — no circuit = no-op,
  serial untouched; else sorted by slot code, serial
  getAndIncrement, Update (382) then IsNowWearing
  (383) with the same sorted list.
- `lp_sync_appearance_resolve` — no-op unless connected
  + circuit; existing visual params when non-empty
  else defaults; serial getAndIncrement.
- `lp_rlva_outfit_resolve` — `canAddOutfit(layer)` /
  `canRemoveOutfit(layer)` layer predicates;
  `canModifyOutfit` is global-only (layer restrictions
  do not block it).
- `lp_wear_item_resolve` — slot-none object/mesh →
  attach at point 0, else refuse; RLVa add/replace
  gate; wear step order map → transmit → COF →
  appearance → notice, replaced-id rule.
- `lp_takeoff_slot_resolve` — body-part refusal before
  RLVa, RLVa refusal before existing check, COF step
  only with COF + stale links.
- `lp_worn_display_resolve` — Currently Worn total
  (sorted wearables + filtered COF attachments:
  asset ≠ 25/5/13, id/assetId not worn) and BoM card
  derivation (worn map when non-empty, else COF 5/13
  fallback), BoM count.

## Linux parameters / wiring

Contract-only, honestly labelled (D-C423-2): `src/` has
no outfit/appearance surface (LoginDialog /
SessionController / main only), so no Qt wiring exists
to attach to — Qt wiring is catch-up, not faked. When
the Qt outfit panel lands (keyboard-first, resizable
window, XDG config): mandatory slots show no enabled
Take Off, Currently Worn uses the display derivation,
wear/take-off call the step plans in order, RLVa layer
names feed restriction UI. Base candidate: the whole
contract belongs in linkpoint-base commonMain
eventually; base untouched this cycle (U-67).

## Not mirrored

- Qt outfit/appearance panel + inventory-sheet wiring
  (catch-up above); live leg (request/update/transmit
  against a region, appearance push) — waits on base
  .so + Qt surface.
- Forward/back untouched (D-C423-6).
