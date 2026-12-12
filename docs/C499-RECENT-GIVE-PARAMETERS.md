# C499 — PR #280 Recent tab, asset-type chips, Give (Linux)

Android origin: PR #280 merge
`ef4e9a3cfa4bc82d6b5c5996b18202ee335ec916`, head
`96f4ae432129df7d07fb6aa23ad1b18af6359ede`, base
`d92d55df7a0a33e9bc695bebff4e8322c852df00`, 14 files
+1459/-271, read exact via PAT API. Credits cycle-473
InventoryTabs (tabs, grouped chips, share guards, permission
bits), cycle-495 fetch fallback, cycle-493 typed results,
cycle-490 confirm/undo — none duplicated. Camera-bookmark
Linux leg remains owed separately; not conflated here.

Contract: `include/linkpoint_linux/RecentGive.h`
(`linkpoint::recentgive`), harness
`tools/recent_give_harness.cpp`, C ABI `lp_c499_recent_*`.
Qt wiring is contract-only: no Qt6 inventory surface exists
in `src/` yet, so QButtonGroup/QToolButton/QDialog behaviour
below is the pinned translation, not a compiled claim.

## D-C499-1 View mode + time windows
Inline All/Recent toggle; windows Since login / 24h / 7d /
30d (86400 / 604800 / 2592000 s). Cutoff: login epoch for
since-login (0 when unknown), else `max(0, now-duration)`,
clamped to `0..INT_MAX`. Login timestamp set on connect,
cleared on teardown. Linux: exclusive QButtonGroup + window
combo, Ctrl+R, AT-SPI checked states; RLVa `@showinv` lock
disables with a reason tooltip instead of hiding.

## D-C499-2 Asset-type chips
Nine single-type multi-select chips (OR): Clothing 5,
Object 6, Landmark 3, Notecard 7, Texture 0, Animation 20,
Gesture 21, Script 10, Sound 1. Empty selection = no filter.
Matching uses the effective (link-target) asset type.
Linux: checkable QToolButtons in the c498 wrapping toolbar,
Esc clears.

## D-C499-3 Queries, sort, unloaded folders
Recent: dedupe by id, Trash and links excluded,
`creationDate >= cutoff` when cutoff > 0, type set, trimmed
case-insensitive name/description query. Sort NAME_ASC
(lowercased name) or NEWEST_FIRST (creation desc, name asc,
Linux id tiebreak). All+types hides folders in browse and
search. `unloadedFolderCount` = skeleton folders not loaded;
indicator plus manual Refresh (F5) only — zero background
crawl from this surface.

## D-C499-4 Relative age + breadcrumb
Unknown for `creationDate <= 0`; buckets <60s Just now,
<1h minutes, <1d hours, <30d days, else 30-day months.
Linux returns (unit, value) for i18n. Recent rows show the
folder breadcrumb path plus age.

## D-C499-5 Give to resident
`canGive = !inTrash && !isLink && owner PERM_TRANSFER
0x2000`; `isNoCopy = !(owner PERM_COPY 0x8000)`; folders
never give. Gate order: connected, recipient valid, not
self, not link (24/25), transfer, not Trash, circuit.
Offer: ImprovedInstantMessage dialog 4 (INVENTORY_OFFERED),
text = item name, session = item id, bucket (assetType,
itemId). No-copy: destructive confirm before send, local
removal after send, Linux pending-offer restore on decline.
Picker order nearby > friends > debounced directory search >
UUID fallback, deduped, self excluded. Linux: Give... menu
action + picker QDialog, typed result, no throws.

## D-C499-6 Defects not copied
Since-login unknown silently all-time; viewMode Recent
including links while tab Recent excludes them; single-type
chips regressing c473 groups (bodypart 13, mesh 49,
bytecode 11 missed); no-copy removal before accept/decline;
`require()` throws and no core confirm; duplicated PERM
constants; hardcoded-English age with no years and future
dates as "Just now"; unloaded count including system/trash
skeleton folders.
