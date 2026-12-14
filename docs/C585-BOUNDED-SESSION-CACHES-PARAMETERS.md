# C585 — Bounded animation/session/texture-hint caches (Linux parameters)

Mirror cycle 585. Source: Android PR #676, merge
`73d869cb58b9141924f19171264d3d5282c439d6`, head
`e955bb26349d1fd685d295aa2eaed26d114542b8`, base
`1a30b9f52f2da1d4b293ee5bcb057e11f54f1b57` (7 files, +598/-11).
Range `3bce7eca..73d869cb` ahead 59; #676 is the newest
substantive landing, fallback #583/#584/#619 not needed.
Contract: `include/linkpoint_linux/BoundedSessionCaches.h`
(D-C585-1..8), harness `tools/bounded_session_caches_harness.cpp`.
Qt6 wiring + base linux .so (U-66) pending — contract-only,
labelled.

## Semantics mirrored

- **Session caps (D1):** objectProperties/objectOwners/
  groupOwnedObjects 4096, requestedObjectProps 8192,
  landmarkAssetCache 512, knownNames/requestedNames 8192,
  groupNames/requestedGroupNames 2048 entries.
- **Synchronized LRU (D2):** one mutex guards map and
  snapshot; get/put refresh recency, contains does not;
  past cap the eldest entry evicts; toMap/toSet are isolated
  LRU→MRU snapshots. Linux also bounds pending/in-flight
  sibling sets (Android leaves them unbounded) and clamps
  cap to ≥1 (Android cap≤0 evicts every put).
- **Animation cache (D3):** 8 MiB default byte cap;
  `estimateAnimBytes` = 128 + 2·emote + Σ joints(64 +
  2·name + 48·rotations + 48·positions) + Σ constraints(128
  + 2·source + 2·target), saturating on Linux. Peek
  refreshes; byte-LRU eviction; `trimMemory` drops completed
  animations, preserves cached failures.
- **Region change (D4):** `enterSimulator` clears object
  metadata backing/flows, cancels the metadata flush, and
  clears requestedObjectProps, preserving grid-wide known
  names; full reset clears names too. Linux also clears
  region-scoped pending name requests on hop.
- **Hint prune (D5):** queuedHints removed once every
  requested colour-space variant is resident full-resolution,
  on both drain and shared-pool upload paths. Linux prunes
  per-id — Android's frame-global `deferredThisFrame` gate
  can strand a completed texture's hints behind another's
  deferral, not copied.
- **Hint eviction (D6):** hints removed only when no
  non-media resident variant (SRGB/LINEAR) remains.
- **Retention (D7):** hints survive budget deferral and
  preview-mip promotion waits, keeping `allowRgb565=false`
  honoured on the promotion upload.
- **Linux parameters (D8):** Qt6 Settings → Cache count/cap
  rows (`cache_bounds_*` objectNames), keyboard reachable,
  AT-SPI announces trim/reset outcomes only, never
  per-eviction. XDG config keys `anim_cache_max_bytes`,
  `session_cache_caps_enabled`, `cache_bounds_announce`;
  payloads under XDG cache (c584 disk quota still governs).
