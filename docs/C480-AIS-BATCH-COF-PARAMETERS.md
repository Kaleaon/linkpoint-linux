# C480 — AISv3 batch link creation + bounded-parallel COF sync (PR #259)

Mirror cycle 480 (Linux). Target: Android PR #259
`Batch AISv3 link creation and bounded-parallel COF sync`, merge
`d92d55df7a0a33e9bc695bebff4e8322c852df00`, head
`43d196df4a4a3b2f4d7781a32c40ab0417db4a55`, base
`f79265aa50d43e96a544b273f21cc10ed704e0c0`, 9 files +1130/-213,
read exact via PAT `gh.py` (GET pulls/259 + files, GH_LIMIT large).
Android HEAD at cycle start `f512f59a…`; semantics are the PR #259
diff/HEAD form.

## Android semantics mirrored

- `AisLinkRequest(targetId, assetType=24, invType=18, name,
  description="")`; default `createLinks` throws capability 501.
  `AisClient` chunks at `MAX_LINKS_PER_BATCH=50` (require >0),
  one LLSD-XML `POST /category/{folderId}?tid=<uuid>` per chunk
  with a multi-element `links` array
  (`linked_id/type/inv_type/name/desc`); empty list = no POST.
  Category versions merged max-per-category across chunks.
  Single `createLink` delegates to a 1-chunk and throws
  "AIS link creation response did not include a new link ID" on
  blank/target/folder id.
- `_embedded.links` parsing (JSON + LLSD XML, array and
  UUID-keyed map): `item_id`>`id`>map key, `target_id`>`linked_id`;
  pass-1 target match (case-insensitive, entries consumed once),
  pass-2 positional/next-unused; folder/target/blank candidate
  → null, never the request target; no entries → single-request
  generic-id fallback, multi → all null.
- Repository `createLinks`/`deleteItems` (+WithVersions):
  empty → empty; fallback to strictly-sequential UDP on no AIS,
  capability-unavailable, or HTTP 400/405/415/501 (other statuses
  and cancellation rethrown). AIS deletes bounded by
  `Semaphore(maxConcurrency=6, coerceAtLeast(1))`, order
  preserved; UDP delete notifies parent only on success,
  UDP create notifies after each link.
- COF `syncAddItems`: stale = replaced id / AT_LINK assetId in
  replaced, plus all AT_LINK_FOLDER when a base folder is set,
  distinct, removed in one call first. Pending deduped against
  COF ids + AT_LINK assetIds (growing set), invType 18 for
  effective type 5/13 else resolved, base folder appended as
  AT_LINK_FOLDER(25)/invType 8; ONE `createLinksWithVersions`.
  Returned ids: empty/NULL/target/COF → best-effort COF refresh;
  invalid UUID → "Inventory service returned invalid COF link
  UUID: '<id>'" failure; AisHttp 2xx → refresh only, other
  errors → mark stale + "Failed to save Current Outfit Folder
  link on server".
- `removeLinksByIdsLocked`: deletable = existing link with
  assetId ≠ id; rest local-only removal; one
  `deleteItemsWithVersions`; false/missing/exception → stale +
  "Failed to delete Current Outfit Folder link on server".
- `wearOutfitFolder`: outfit and COF folders fetched
  concurrently when both unloaded and distinct; single/none
  otherwise; failure → Failed(msg ?: "Could not load outfit
  folder"), cancellation rethrown. Claimed round trips
  `2+D+N+1` → `1+ceil(D/6)+1`.

Credits: c422 COF sync, c420/c421 wearables, c449 outfit vectors,
c461/c473 inventory, c476 link fetch, c479 SSA COF call.
PR #292 still queued.

## Linux parameters (translation, never Compose/coroutines)

- Qt-free contract `include/linkpoint_linux/AisBatchCof.h`
  (D-C480-1..6) + C480 C ABI in `include/linkpoint_base.h` +
  stub. Real chunk/match/route/COF-plan logic, not stubs of it.
- `QThreadPool` capped at 6 delete workers (`QSemaphore`),
  `QNetworkAccessManager` POST per 50-link chunk, outfit/COF
  fetches as two concurrent QNAM requests joined before any
  mutation; outfit `QDockWidget` + COF `QTreeView`
  (mouse+keyboard), one app-wide COF sync mutex across
  multi-window desktop, AT-SPI live-region status.
  Contract-only: no inventory Qt surface in `src/`, no Qt6 on
  this VM, base `.so` export pending (U-67).

## Defects not copied (D-C480-6)

1. Later-chunk 400/405/415/501 after earlier chunks succeeded
   falls back to UDP for all links → duplicates; Linux tracks
   per-chunk completion.
2. Partial AIS deletes then fallback re-deletes every id;
   Linux falls back only for unconfirmed ids.
3. Positional pass-2 can misassign ids when `target_id` absent;
   Linux requires target match for multi-link, else refresh.
4. Invalid matched candidate still consumes its parsed entry.
5. Base-folder pending link not deduped against existing.
6. Outfit awaited first: its failure cancels the COF fetch.
7. Round-trip formula omits `ceil(N/50)` chunks and fetches.
8. No upper bound on `maxConcurrency`.
9. Empty-list results carry default `usedAis=true`.
