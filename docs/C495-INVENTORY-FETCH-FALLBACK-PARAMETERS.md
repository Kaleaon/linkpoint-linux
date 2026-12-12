# C495 — Inventory fetch fallback (mirror cycle 495)

Target: Android PR #159 AIS->UDP inventory fallback + circuit
breaker + `FetchInventoryDescendents`, mirrored as ONE bounded
contract in `include/linkpoint_linux/InventoryFetchFallback.h`
(Qt-free), harness `tools/inventory_fetch_fallback_harness.cpp`.

## Contract (D-C495-1..6)

1. Request identity carries owner + sort flags + recursive as
   pass-through fields, part of the dedupe/cache key; empty
   owner/folder id is invalid and reaches neither transport.
2. Fallback decision: AIS success (even empty) never falls
   back; missing `FetchInventoryDescendents2` cap falls back
   immediately without counting as a breaker failure; AIS
   HTTP error / timeout / malformed falls back to UDP
   `FetchInventoryDescendents` and counts toward the breaker.
3. Circuit breaker: 3 consecutive counted failures open it
   for a 60 s cooldown (requests route straight to UDP);
   after cooldown, half-open admits exactly one AIS probe —
   success closes + resets, failure re-opens for a fresh
   cooldown. Time is injected monotonic ms.
4. In-flight dedupe + cache, both TTL-bounded (30 s each):
   identical in-flight request joins instead of re-sending;
   stale in-flight entries may be re-issued; completed
   results are cache-served only within TTL.
5. Idempotent replay guard: a result applies exactly once
   per (key, generation); replays and stale generations are
   ignored, never double-applied.
6. Batching without silent truncation: folder blocks go in
   messages of at most 255; more folders produce
   ceil(n/255) messages with a remainder batch, every
   folder sent exactly once, in order.

## Defects not copied (suspected in PR #159)

No TTL on breaker/in-flight/cache state; non-idempotent
replay; no in-flight dedupe; owner/sort hardcoded;
`take(255)` silent truncation. Each is pinned by harness
checks above.

## Linux parameters

Fetch runs off the GUI thread; results marshal back to the
Qt inventory model; breaker-open state is a status-bar hint,
never a modal; owner/sort come from the dock's current
account and sort menu. Sort flags are an opaque pass-through
integer in this contract — no protocol behaviour invented.

## Pending (honest labels)

Qt 6 inventory-dock wiring PENDING (no Qt 6 on this VM);
base linuxX64/linuxArm64 `.so` link PENDING; live AIS/UDP
leg against a grid PENDING. Contract-only until then.
Catch-up noted, not this cycle: camera-bookmark Linux leg
still owed.
