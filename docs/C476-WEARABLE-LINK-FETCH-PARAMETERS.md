# C476 — Wearable shape-code-zero + FetchInventory2 link targets (PR #144)

Android merge `51d0368108122e6f014a9bba17e584c373c2b446` (parents
`b1aaaf5ac91fbba69e351936caca54246f67ce43` +
`fc379b039bb388c50803b38cd60ca4b9d8a6813d`), 3 files +696/-72, read exact
via PAT (`gh.py` GET, `GH_LIMIT=1000000`). Bounded chunk of
`b1aaaf5a..e8b0e834`: PR #292 BoM/ARC/VisualParams cache
(`e8b0e8345c960059c8ef5822f6d5e376d58d603c`) is queued for a later cycle.

Qt-free contract: `include/linkpoint_linux/WearableLinkFetch.h`
(D-C476-1..6), C476 C ABI + labelled stub,
`tools/wearable_link_fetch_harness.cpp`. Credits c420/c421 wearable
resolution (superseded where D-C476-1 conflicts), c422
AgentWearablesUpdate/COF, c449 outfit vectors, c461/c473 inventory.

Key semantics: link invType 18 code 0 = SHAPE (effective 13); flags-0
clothing = SHIRT, never SHAPE; session type == slot (worn first, then
state); FetchInventory2/InventoryAPIv3 capability; needs-fetch guards
(invType 6/17, NIL, loaded, worn-with-asset); ensure ≤3 rounds with
visited set; fetch chunks of 50 with `agent_id` + `owner_id`, cancellation
rethrown; merge skips NIL, moves ids, lowercase-name sort, parent not
marked loaded; wear/outfit never store or transmit NULL_UUID on guarded
paths, never send server-only AgentWearablesUpdate; exact notices
("Could not load linked item …", "Skipped N broken outfit link(s)",
"Skipped N unresolved wearable link(s)"); estimated folder count;
transmit refresh when any worn asset is NIL.

Linux translation: outfit/inventory QDockWidgets, QTreeView + context
menu, status banner (not modal per link), QThreadPool fetch off the GUI
thread, keyboard/AT-SPI. Defects not copied: zero-flag shirt link
classifies SHAPE until fetched (fetch-before-classify mandatory; broken
zero-flag link must not equip), optimistic true/estimated returns shown
as pending, no-cap multi-layer NULL_UUID path skipped instead of stored.

PENDING (honest): Qt6 build absent, no outfit Qt surface in `src/`,
base .so link (U-67), live FetchInventory2 leg. Contract-only.
