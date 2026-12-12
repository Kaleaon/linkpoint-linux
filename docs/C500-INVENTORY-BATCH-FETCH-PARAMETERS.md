# C500 — PR #291 batched inventory fetch + BFS (Linux)

Android origin: PR #291 merge
`5bdff57c4b596a1ab8b4061857d4af189de38c6c`, head
`db416028da73213e174371ab005422993323597b`, base
`d92d55df7a0a33e9bc695bebff4e8322c852df00`, 13 files
+796/-217, read exact via PAT API. Genuine feature; no
fall-through to #292. Credits cycle-495 InventoryFetchFallback
(AIS cap, breaker, owner/sort pass-through), cycle-499
RecentGive (unloaded count), cycle-473 InventoryTabs,
cycle-493 outfit typed results, cycle-456 RLVa — none
duplicated. Camera-bookmark Linux leg remains owed
separately; not bundled here.

Contract: `include/linkpoint_linux/InventoryBatchFetch.h`
(`linkpoint::invbatch`), harness
`tools/inventory_batch_fetch_harness.cpp`, C ABI
`lp_c500_batch_*`. Qt/.so/live wiring is contract-only: no
Qt6 inventory surface exists in `src/` yet, so the dock
behaviour below is the pinned translation, not a compiled
claim. No live-socket test ran in this leg.

## D-C500-1 Batch core
`INVENTORY_FETCH_BATCH_SIZE = 12`. Dedupe preserving
first-seen order; empty input returns before the connected
check; sequential chunks of ≤12, one
`FetchInventoryDescendents2` POST per chunk. Entry:
`folder_id`, `owner_id`=agent, `fetch_folders=true`,
`fetch_items=true`, `sort_order=1`; LLSD XML both ways,
60 s timeout. Singleton fetch is a wrapper over the batch
path. Linux: POST off the GUI thread, model updated per
chunk, status-bar progress + Cancel, owner/sort pass-through
per c495.

## D-C500-2 Partial response / fallback
Missing = chunk − returned. Multi-folder chunk: retry each
missing folder individually in chunk order; still missing
throws "Inventory service did not return the requested
folder." Singleton missing throws with no retry. A throw
aborts later chunks; earlier chunks stay applied.
`requireAll=true` delegates to strict; `false` is
best-effort (missing tolerated, transport errors still
throw). Linux: typed outcomes, partial-apply surfaced.

## D-C500-3 Merge / record
Malformed records skipped + telemetry-counted, valid
folders land. Refreshed parents = returned; removed
children drop from folders/items/loaded; loaded =
(loaded − removed) + returned; system typeDefault/version
preserved. Known-ids = returned + child categories + items
(never requested-but-unreturned). COF sync after merge.

## D-C500-4 Ensure-loaded + BFS hydration
Ensure: dedupe, filter loaded, none unloaded → true even
disconnected; disconnected → false; caps wait ≤3000 ms;
cap absent → false; exception → false, cancellation
rethrown. Hydration with descendants: frontier waves, BFS
over known visible shared subfolders (expanded/discovered,
cycle-safe), batch-ensure wave, next frontier from newly
discovered children, RLVa command order preserved. Known
50-folder depth-3 tree = one wave = 5 POSTs.

## D-C500-5 Outfit batching
Wear: both unloaded → one POST [outfit, COF]; failure with
outfit landed → proceed; else retry outfit alone → typed
Failed. COF-only → coordinator ensure, result ignored
(Android). Outfits screen: [Current Outfit, My Outfits],
skip null/loaded on load, both on refresh, empty → no
fetch, one error string. Linux: F5 refresh, folder named
in the error.

## D-C500-6 Fixture contract
Local grid / mock iterate every `folders[]` entry and
return all matches; a per-response cap simulates
single-folder servers for the fallback test.

## D-C500-7 Defects not copied
(a) Bare 12 constant, no payload bound. (b) N sequential
fallback POSTs, partial-apply unmarked. (c) Unrequested
folders merged/marked loaded/recorded. (d) No usable
requested folder discards valid child updates. (e) BFS
ensure result ignored, silent partial hydration. (f) Wear
batch bypasses COF coordinator; COF-only result discarded.
(g) Outfit-screen error loses folder attribution. (h)
Hardcoded sort/fetch flags, 60 s/chunk, no total budget.
(i) Ensure-loaded snapshot race can double-POST.
