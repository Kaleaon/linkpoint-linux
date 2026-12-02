# Streaming cache infrastructure — Linux (Qt 6)

Mirror cycle 75, Dec 2, 2026. The shell-side piece of the
streaming-cache landing on Kaleaon/Linkpoint-Android remote
main 5de41303 (2026-12-02T20:00:31Z; parent 4917ec97, tree
d08e7ac7bb9aa3ccaa54d99bafe6a410260e466c; chain 9fc18230 →
da320b7f → 5d46e3ea → 4917ec97 → 5de41303 verified by the
coordinator).

Status: SPECIFIED + CONTRACT LANDED. The pure cache helpers
run in the stub for real (`tools/cycle75_harness.cpp`, 145
checks); the session verbs fail honestly as `LP_NOT_LINKED`
until the base exports the ABI (no `.so`), and the Qt 6
settings page is specified here, not built (no Qt 6 on this
VM). Nothing here is a live link; nothing here claims a
stream, a sound, a texture or a mesh reaches the disk cache
on a live session.

Source of truth (read from the remote tree d08e7ac7 via
gh.py blob reads — every blob SHA-verified by recomputation
as a git blob hash; the brief's file paths for the modified
files were stale — StreamPlayer lives in
`viewer/audio/`, Prefs in `viewer/data/`, ViewerSession in
`core/`, AssetFetcher in `core/scene/`, TextureData in
`core/image/`):
- `core/cache/CachingHttp.kt` (NEW, blob
  1e0033cb7486c2e4ef0fcef51283ba382c9d4092) — the caching
  `Http` wrapper, GET-only, live endpoints bypass.
- `core/cache/DiskByteCache.kt` (NEW, blob
  0ae170833c200305af9f8d3477d3a0a13a421f20) —
  `CacheBucket`, `BucketStats`, `CacheOverview`,
  `DiskByteCache`, `AssetCacheManager`.
- `viewer/data/StreamingCacheController.kt` (NEW, blob
  7460de598d56fa43e34bc6c4b06826334ee32483) — Media3
  SimpleCache + OkHttp/Coil downloads caches.
- `viewer/ui/CacheSettingsSection.kt` (NEW, blob
  0c2370d55a29970a13cc76b34faa2b68a9b58918) — the
  "Storage, Caches (Up to 100 GB) & Credentials" settings
  section.
- `core/test/CacheAndCredentialsTest.kt` (NEW, blob
  61f1d1d80771c638f6703ef519e29868e792f642) — the cache
  vectors reproduced in the harness (C2, C5, C8) and the
  credentials vectors NOT mirrored here (PR #1).
- Cache integration hunks: `viewer/audio/StreamPlayer.kt`
  (blob 99872fe43a112264f1ddf1b1d9ada6ac4e6296d4),
  `core/audio/SoundFetcher.kt` (blob
  e5aa0b0de22ec480007f6142fc742024ba5a5030),
  `core/scene/AssetFetcher.kt` (blob
  befcb29ea4fae10fdf62c45f8fd0e34f59ae24f1),
  `core/image/TextureData.kt` (blob
  a8387c1b0dbc682dc1c5c25118d87036a5bf5309),
  `core/ViewerSession.kt` (blob
  94beecbdad7217d8008284b65e368795cffcfd32, gesture +
  notecard hunks only), `viewer/data/Prefs.kt` (blob
  dbdf331c88b7837c6159e7d22f0215cf8d36caf8, cache prefs
  only).

Contract: `include/linkpoint_base.h` (§ STREAMING CACHE
INFRASTRUCTURE, +28 counted names, PROPOSED-ONLY) —
`LpCacheBucket` / `LpCacheAssetKind`, `LpBucketStats` /
`LpCacheOverview`, 17 pure helpers + 11 session verbs.

## 1. The trunk model

Five named buckets share one total cap. Each bucket is a
`DiskByteCache`: files named by the SHA-256 hex of the key
+ `.dat`, written atomically (`.tmp` → rename), scanned on
open (stale `.tmp` deleted, non-`.dat` ignored), LRU
eviction from the eldest end (access-order map; a
directory scan orders by last-modified so restarts keep
approximate recency). `put` refuses empty data, a disabled
cache, an entry larger than the bucket cap, or a zero cap.
`get` touches last-access and the file mtime, counts a hit
or a miss. `clear` deletes the directory contents AND
resets hits/misses to zero.

`AssetCacheManager` owns the four disk buckets (sounds,
textures, meshes+assets, downloads) plus the streaming
bucket, which is externally managed (Media3 SimpleCache on
Android). The total cap defaults to 2 GiB, clamps to
256 MiB .. 100 GiB, and is split by weight over the
ENABLED buckets only — disabling a bucket gives its share
to the rest. The weights are Kotlin `Float`s; the split
arithmetic is double, so the C contract uses the same
float→double widening (the harness pins the float-weight
values, which differ from double-weight values by a few
bytes — sounds is 214748368 at 2 GiB, not 214748365).

`CachingHttp` wraps `Http` for GET only. A cacheable GET
is served from the downloads bucket on `http_get:<url>`
and stored on a 200 with a non-empty body ≤ 32 MiB.
POST always delegates. The bypass list is §5.

`StreamingCacheController` owns the streaming + downloads
caches: a Media3 `SimpleCache` (LRU evictor, 1 MiB
floor) for finite streams + HLS segments, and an OkHttp
HTTP cache + a Coil disk cache for playlists, downloads
and map tiles, each one third of the downloads budget
with a 1 MiB floor. Infinite SHOUTcast/Icecast streams
bypass unbounded writes. The direct OkHttp client (live
media transport, no double body caching) has connect
12 s / read 20 s, retry-on-failure, redirects followed,
and sends `Icy-MetaData: 1` on stream requests. Cache
writes fragment at 2 MiB.

The fetchers take an optional `DiskByteCache` and key
persisted bytes per asset: `sound_<uuid>`,
`tex_<uuid>`, `mesh_<uuid>`, `mat_<uuid>`,
`sculpt_<uuid>`, `gesture_<uuid>`, `notecard_<uuid>`.
When no capability is known yet, a persisted entry is
served with zero HTTP calls; otherwise the fetch stores
the body after download. `SoundFetcher` additionally
keeps a 24 MiB in-memory LRU on top of the disk bucket.

## 2. Linux parameters

- Root: `~/.cache/linkpoint/` (XDG cache dir;
  `$XDG_CACHE_HOME/linkpoint` when set) — this fills in
  the `~/.cache/linkpoint` reservation in
  docs/LINUX-PARAMETERS.md, which previously said
  "reserved for later milestones (textures, inventory
  cache)". Data that must survive a cache clear lives
  under `~/.local/share/linkpoint`, never under the
  cache root.
- Per-account isolation: the cache root is per GRID
  ACCOUNT, not per grid — the bucket directories sit
  under `<root>/<account-key>/` where `<account-key>` is
  the same normalised `firstname.lastname` key the
  credentials store uses (lowercased, dot-joined).
  Two accounts never share entries; switching account
  switches root, exactly as the trunk's per-account
  `AccountKey` scoping intends. The account-key string
  itself is the only credential-adjacent value the cache
  ever sees — it is a directory name, never a secret.
- Credentials are NEVER cached: no cache key is ever
  built from a password, session key, account key or
  MFA value, and no cache function accepts one. The
  `passwordStorageKey` per-grid scoping in
  `CacheAndCredentialsTest` is PR #1 custom-grid
  territory and is NOT mirrored here (see §7).
- Settings UI: a keyboard-first Qt settings page (no
  touch sliders — the trunk's Compose slider becomes a
  spinbox + slider pair with the same 2.2 power curve,
  64 MiB steps below 4 GiB, 512 MiB above, presets
  512 MB / 2 GB / 10 GB / 25 GB / 50 GB / 100 GB, and
  the same "Clear All Caches" confirm dialog). Tab order
  follows the bucket list; every action has a keyboard
  shortcut; the window is resizable and the page scrolls.
- The five buckets, weights, caps and bypass rules are
  identical to the trunk — only the storage backends
  differ (§7).

## 3. Location: internal vs external (Linux divergence)

The trunk's `cacheLocationExternal` switch moves caches
between the app-private internal cache dir and the
app-private external cache dir — an Android distinction
with no Linux equivalent. On Linux it maps to a
user-chosen alternate root (`lp_cache_configure_location`):
the default root is `~/.cache/linkpoint/`; the user may
point it at another mounted disk (e.g. a larger data
drive). `clear_old` deletes the old root's contents,
matching the trunk's `clearOldLocation` default. The
settings page labels the switch "Store caches on an
alternate disk" and shows the current root path; it does
NOT offer an Android-style "external storage" toggle.
The overview's `external_location` flag is 1 exactly
when the root is not the default XDG root.

## 4. Buckets and limits (2 GiB default)

| Bucket | Dir | Weight | Limit at 2 GiB |
|---|---|---|---|
| Sounds | `sounds` | 0.10 | 214,748,368 |
| Streaming | `streaming` | 0.25 | 536,870,912 |
| Textures | `textures` | 0.35 | 751,619,264 |
| Meshes, Anims & Assets | `meshes_assets` | 0.20 | 429,496,736 |
| Additional Downloads | `downloads` | 0.10 | 214,748,368 |

The five limits sum to the total exactly at 2 GiB and at
100 GiB (float weights — see §1). Disabling streaming
gives textures 1,002,159,019 at the 2 GiB total. The
trunk test allows ±1024 bytes on the sum at 100 GiB;
the C harness pins the exact sum (it holds exactly).
Minimum total 256 MiB, maximum 100 GiB
(107,374,182,400 bytes — the textures bucket alone
exceeds INT32_MAX at the top, so all byte counts are
`int64_t`).

## 5. CachingHttp bypass rules (GET only)

Cacheable unless ANY of these holds (matching is
case-insensitive — the trunk lowercases the URL):
- `Cache-Control` contains `no-store`
- the URL is not `http(s)://`
- the URL contains `eventqueue`, `extenvironment`, or
  `get_grid_info`
- the URL contains BOTH `parcel_id=` AND `environment`
- the URL contains `voice` AND one of `provision` /
  `signal` / `moderation`

Note the ANDs: `parcel_id=` alone is cacheable, and
`voice` alone is cacheable. Login is a POST in practice
and never reaches this check; EventQueueGet long-polls,
parcel weather (`ExtEnvironment`), search and voice
signalling must never be served stale. Only 200
responses with a non-empty body ≤ 32 MiB are stored.

## 6. Fetcher integration

The shell passes one `DiskByteCache` per bucket into the
fetchers (via the base session object, once linked):
sounds → `SoundFetcher` (`sound_<uuid>`, 24 MiB
in-memory LRU on top); textures → `TextureData`
(`tex_<uuid>`); meshes/assets → `AssetFetcher`
(`mesh_` / `mat_` / `sculpt_<uuid>`); gestures and
notecards → `ViewerSession` (`gesture_` /
`notecard_<uuid>`). Stream playback goes through the
streaming bucket via `lp_cache_streaming_cache_active`
(enabled AND limit > 0) and the downloads bucket via
`lp_cache_download_split` (HTTP third + image third).
Map tiles (`map.secondlife.com`) and web images flow
through the downloads bucket as `http_get:` keys — the
same keys `CachingHttp` uses, so a tile fetched for the
map is a cache hit for the image loader.

## 7. Divergences (recorded, not papered over)

- `formatBytes` `%.0f KB` rounding: C `printf` rounds
  half-to-even, Java's `Formatter` rounds half-up. An
  exact x.5 KB value formats one KB lower in C (2560 B:
  C "2 KB", trunk "3 KB"). The harness pins only
  non-half values; the `.1f MB` / `.2f GB` formats are
  unaffected (halves at those scales need exact .05 MB
  / .005 GB values, which no real byte count hits at
  the pinned vectors — and the C and Java roundings
  agree on the pinned values).
- Media3 SimpleCache → plain `DiskByteCache` bucket:
  there is no Media3 on Linux. The streaming bucket
  keeps the same directory name, limit, LRU rule and
  1 MiB floor, but it is a byte cache, not a media
  pipeline — HLS segment bookkeeping (the Media3
  database provider, the 2 MiB cache-write fragment
  size) is a player-side concern, not a cache concern.
  The fragment size is still pinned as a constant
  (`LP_CACHE_STREAM_FRAGMENT_BYTES`) for the player.
- OkHttp + Coil split → one HTTP cache + one image
  cache under the same downloads/3 rule. The split
  arithmetic (integer division, truncating) is pinned
  verbatim.
- `NotecardParser.kt` (blob
  0f007bd17ab12a1304d5346e3d1fc12336a7cd79) is a
  notecard parser + SLurl extractor — cache-adjacent
  only because notecards are cached assets. It is
  INVENTORY ONLY this cycle, not mirrored; its SLurl
  extraction reuses the cycle-74 `SlurlParser` and its
  `Linden text version 2` framing is a later cycle's
  target if the notecard viewer lands.
- The mute-list cache (`MuteCacheStore`,
  `cachedMuteCrc`, `UseCachedMuteList`, and the
  `ViewerSession` mute hunks) is PR #2 mute-list-sync
  territory — NOT mirrored here, even though it shares
  the word "cache".
- `passwordStorageKey` scoping and the MFA rules in
  `CacheAndCredentialsTest` are PR #1 custom-grid
  territory — NOT mirrored here.
- `lp_cache_hashed_file_name` (SHA-256) is a real-.so
  computation: no SHA-256 in the stub, same standing
  as the cycle-73 diagnostics fingerprint. The stub
  pins the file-name FORMAT (`lp_cache_file_name_valid`:
  64 lowercase hex + `.dat`).
- The trunk's `AssetCacheManager` computes bucket
  limits with `Float` weights widened to `Double`; the
  C contract does the same — do not "simplify" to
  double weights, the byte values differ.
- The trunk's slider snaps with Kotlin `roundToInt`
  (half toward +infinity); the C stub uses
  `floor(x + 0.5)` for non-negative values, which is
  identical on this domain.

## 8. Vectors

Harness `tools/cycle75_harness.cpp` (145 checks):
- C1 (13): bucket dir names, weights, sum = 1.0,
  unknown-bucket rejection.
- C2 (15): bucket limits at 2 GiB (float-weight
  values), exact sum, disabled-streaming reallocation
  (textures 1,002,159,019), all-disabled → 0, zero
  total → 0, 100 GiB scale (textures 37,580,963,200 >
  INT32_MAX), exact sum at 100 GiB, argument rejection.
- C3 (14): `formatBytes` — 0 B … 100.00 GB, negative
  coerces to 0 B, buffer rejection.
- C4 (11): `formatMbBudget` — 256 MB … 100 GB.
- C5 (18): `isCacheableGet` — map tile cacheable, the
  five bypass classes, the two AND-traps, `no-store`
  (either case), non-http, NULL/empty.
- C6 (12): `http_get:` key + all seven asset-key
  prefixes, unknown-kind / NULL rejection.
- C7 (8): hashed file-name format — lowercase only,
  exact length, `.dat` only.
- C8 (9): LRU trim plan — evicts eldest first, stops
  as soon as the total fits (120→80 evicts ONE entry;
  120→79 evicts two — the first harness version
  expected two at 80 and was wrong; the stub was
  right, the expectation was fixed).
- C9 (14): budget slider — 256→0.0, 102400→1.0,
  2048→0.1592, 512→0.0657, mb(0.5)=22528 (512 snap),
  clamping, round-trips 512/2048/10240.
- C10 (19): total clamp, streaming gate, downloads
  split (2 MiB → 699050 thirds, truncating), download
  sub-cache 1 MiB floor.
- C11 (12): all session verbs + the hash function
  return `LP_NOT_LINKED` (overview / streaming-bytes
  outputs left untouched).

## 9. Base follow-up

`DiskByteCache`, `CachingHttp` and `AssetCacheManager`
are platform-agnostic Kotlin in the trunk's `core/cache/`
— shared-core territory, the same shape as the SLurl
parser (cycle-74 §8). Whether they belong in
linkpoint-base `commonMain` is a BASE-SIDE decision, not
made here; base-seed was read-only reference this cycle
(it has no `cache/` package — checked Dec 2: the
`commonMain/core/` tree has no cache dir and no
`DiskByteCache`/`CachingHttp` symbol). If base claims
them, the Linux contract stays the same shape — the C
ABI is the consumer surface either way — and the stub's
pure helpers become the conformance vectors for the
base implementation. No WORK-QUEUE claim was made this
cycle (U-67 is in flight in base-seed; the Session 2
flag still blocks base-seed ops pending Joe's
plain-words go).

## 10. Live legs (all wait on the .so + a live session)

- L1 (disk cache): launch, log in, teleport to a
  texture-heavy region twice — the second login shows
  texture downloads served from `~/.cache/linkpoint/`
  with no repeat HTTP for the same UUIDs.
- L2 (streaming): parcel media plays a finite stream,
  quit, replay — the second play reads the streaming
  bucket; an infinite SHOUTcast stream writes nothing
  unbounded.
- L3 (settings): the cache page shows real usage vs
  the budget, a preset change reallocates bucket
  limits, "Clear All Caches" empties the root.
- L4 (bypass): EventQueueGet / ExtEnvironment traffic
  is never served stale across a region crossing.
- L5 (isolation): two accounts keep separate cache
  roots; no credential material appears under the
  cache root (grep the tree for password/session-key
  material — must be empty).

## 11. Qt consumption (specified, not built)

`SettingsDialog` gains a "Storage & Caches" page:
budget spinbox + slider (2.2 curve, §2), six preset
buttons, a per-bucket table (name, used/limit, enabled
checkbox, Clear button), the alternate-disk root picker
+ "Clear All Caches" (confirm dialog first), and a
refresh button. All controls are keyboard-reachable
with visible focus; the page reads `lp_cache_overview`
on show and after every action. No Qt code is edited
in this cycle — no Qt 6 on this VM, and the widgets
must not be written unverified.
