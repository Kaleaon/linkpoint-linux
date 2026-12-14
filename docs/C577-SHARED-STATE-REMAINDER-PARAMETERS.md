# C577 — PR #540 remainder convergence (mirror cycle 577)

Target: Android PR #540, merge
`7cbeceea0e4ebfd2c8f5d232fd8514ae21da2d99`, 56 files
+3696/-488, re-read exact via PAT `gh.py pulls/540/files`
GH_LIMIT=1000000. c567 (`962672e8`+`052e4445`) already
landed transactions tabs/search/totals/receipt, the
LocalGrid account store, the OAR codec and the
CACHE/NOTICES/PROFILE route keys. This cycle fills only
the genuine remainder, no duplicates. Qt-free contract in
`include/linkpoint_linux/SharedStateRemainder.h`
(D-C577-1..8), harness `shared_state_remainder_harness`,
C ABI `lp_c577_remainder_*`. Qt6 wiring + base linux `.so`
U-66 pending — contract-only, labelled.

## Remainder pinned

- Offline grid has FIVE tabs: status (default) / account /
  oar / assets / cache — c567 code knew only four. Unknown
  resolves to status. Entry refresh: account → account
  list, assets → scene snapshot, cache → cache overview.
- Runtime delegation, single writer: hosting → live server
  for accounts/scene/OAR; not hosting → store file
  `local-grid/residents.properties` under XDG data, empty
  scene, empty-region export, codec-only import.
- OAR notices exact: `Imported <n> prims (<m> archive
  entries) from <region>.`, `Exported <n> prims (<bytes>).`,
  `OAR import/export failed: <msg|unknown error>`; worker
  thread, working flag disables buttons, notice cleared on
  start. QFileDialog `*.oar`, gzip.
- Account form fields + create button objectNames, optional
  masked password cleared after submit, list refresh after
  create/reset.
- Notices: im (default) = OFFER + WEB_LINK; system =
  SIMULATOR_ALERT + SCRIPT_DIALOG + SCRIPT_PERMISSION plus
  group notices (system only); unknown sub-view → system
  filter; mark-all-read only when ≥1 UNREAD; empty state
  iff filtered empty and (im or no group notices), per-tab
  empty message key.
- Profile: 2nd_life (default) / picks; no fetch without
  selfId; picks keyed/deduped by pickId; open-editor
  always available; 36 logical px desktop minimum.
- Cache: standalone route reuses the one storage/cache
  item source; refresh on entry; per-bucket + clear-all
  confirmation; zero-byte bucket clear disabled.
- Transactions sub-views all/payments/receipts codes
  01/02/03, short labels ALL/PAYMENTS/RECEIPTS; 32
  objectNames pinned (Android testTags 1:1).

## Defects not copied

- c567 set stands: `passwordHash` to UI, malformed-line
  deletion, regex OAR, stale/NaN telemetry.
- Profile/picks failure was indistinguishable from
  empty/missing (`getOrDefault(emptyList())` / `getOrNull()`):
  Loading/Loaded/Empty/Failed stay distinct, retry on
  Failed.
- Not-hosting OAR import showed an "Imported …" success
  notice although prims were applied nowhere: Linux labels
  parsed-not-applied (or queues for next hosting), and
  labels not-hosting export as empty-region.
- Blank region / negative counts in OAR notices: em dash /
  clamped at zero.

Catch-up: Qt6 offline/notices/profile/cache wiring +
AT-SPI proof + base linux `.so` U-66; camera-bookmark +
Linux #549 (c557, flag-blocked) still owed separately.
