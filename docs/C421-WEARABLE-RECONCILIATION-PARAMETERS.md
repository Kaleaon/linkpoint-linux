# C421 — Wearable reconciliation parameters (Linux)

Mirror cycle 421 (Dec 10, 2026). Source: Android
`d5c1e82bdc7207393cae339f0ab0c719db3843a9` (PR #78 merge,
shipped v2.0.0.129; parents `f237e52531d2c77ed987afc7b640742d21a748db`
+ `18b1c6994d7692ac55ab19fdf422714b1e08bb23`), core
`ViewerSession.kt` +19/−7 (blob
`cefeb0570e5f2439a4d1f693edb030409cac112c`) and `Models.kt`
blank-line only, read exact via the PAT route (gh.py GET
commit, GH_LIMIT=1000000). This is the reconciliation delta
onto cycle 420 (Android d9639795), not a new surface.

## Convention

C420 symbols are amended in place where the signature can
express d5c1e82b (`lp_wearable_is_body_part_item` clause,
`lp_wearable_applied_resolve` assetId,
`LpTakeOffOrDetachAction` values 3/4 appended with 0–2
unchanged); new C421 symbols cover the session resolver, the
labelled take-off-or-detach result, and the COF snapshot
scan. One cycle-420 harness expectation is superseded and
updated in place ("isBody clothing skin-code" no → yes).

## Contract (include/linkpoint_base.h, stub-computed)

- `lp_wearable_session_resolve_type` —
  `ViewerSession.resolveWearableType`: resolved =
  `inv.resolveItem(item)` (multi-hop, cycle-safe; supersedes
  the old single-hop `resolveLinkedItem`, so a chain
  link→link→clothing now resolves instead of returning
  none). Resolved bodypart 13 → fromCode if body part else
  SHAPE; resolved clothing 5 → fromCode if not body part
  else SHIRT (flags 0 clothing reads SHIRT, never SHAPE).
  Resolved AT_LINK (unresolved) → state
  `resolveWearableType(item)` (invType 18, code 1–16), else
  first worn entry with `itemId == linkTargetId(item)`
  (targetId only — an item.id match does NOT count), else
  none. Any other resolved asset → none, worn ignored.
  Distinct from both the state `lp_wearable_resolve_type`
  and `lp_wearable_resolve_slot` (D-C421-3).
- `lp_wearable_is_body_part_item` gains the clause
  `state.resolveWearableType(item)?.isBodyPart == true`:
  clothing with a body-part code (0–3, incl. flags 0) now
  reads as a mandatory body part even though its effective
  type is 5. The COF branch of `lp_wearable_takeoff_resolve`
  applies the same clause to a loaded target.
- `lp_wearable_takeoff_or_detach_resolve` / `_v2` —
  mandatory-body-part pre-refusal FIRST (before wearable /
  detach classification): `LP_TOD_REFUSE_BODY_PART`, v2 slot
  = `resolveWearableSlot`, label = slot label else
  "Body part" (Android notice: "Cannot remove required body
  part (<label>) without a replacement"). Wearable fallback
  to item.id only when the target attempt returned false AND
  `item.id != targetId`; equal ids + false =
  `LP_TOD_TAKEOFF_FAILED` (no double take-off). Else detach
  targetId.
- `lp_wearable_applied_resolve` — an unresolved AT_LINK
  resolved item records assetId NULL_UUID (−1), never the
  link's target id; resolved/direct items keep their assetId
  (null still −1).
- `lp_wearable_cof_snapshot_scan` — the wearOutfitFolder
  replace scan reads `existingCof` from the `inv` snapshot
  captured at entry, not live `_inventory`. ABI form: COF
  entries are indices into the SAME items snapshot every
  per-entry resolution reads (D-C421-5), scanned in order,
  `target_incoming` = linkTargetId in the incoming
  wearable+attachment target set; stale count = entries with
  action != KEEP (the staleLinkIds list, entry order);
  DETACH_AND_STALE detaches its target before joining it.

## Qt 6 consumption (pending — catch-up)

No outfit/appearance surface exists in `src/` yet, so this
stays contract-only and labelled (D-C421-1): the future Qt
outfit panel calls the session resolver for slot display,
shows the pre-refusal label verbatim in its notice, and runs
the snapshot scan against the inventory model snapshot it
captured when the wear-outfit action started — never a
re-read of the live model mid-scan. No session/circuit verb
is declared; ids remain opaque handles, −1 = NULL_UUID
(D-C421-2). Forward/back untouched (D-C421-6).

## Verification

`tools/wearable_reconciliation_harness.cpp` — 106 checks
(session branches incl. chain/cycle/worn-target-only,
isBodyPart clause, applied NULL_UUID, TOD pre-refusal /
no-double / v1 mirror, COF scan order/cap/empty/bad-index).
Cycle-420 harness still 239/239 with its one superseded
expectation updated.
