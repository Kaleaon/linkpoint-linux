# C596 — Per-grid WebView storage isolation (Android PR #848, Linux parameters)

Target: Android PR #848 merge `812c75c900e89d0b25a8ffb7f81db22c1a8ff112`
head `3c77729f04ca72c672f76598be7f92d3eed03a00` base
`b82d78373d44c55f5f1d15afe5dab0d290fc60dc` (11f +875/-48): AndroidX
WebKit multi-profile isolation of WebView cookies, DOM storage and
HTTP cache per grid, attach-before-load on shared-media / grid-splash
/ Places / More surfaces, deferred profile deletion, and a
purge-on-switch fallback where `MULTI_PROFILE` is unavailable.

Linux translation (never an AndroidX/Compose copy): Qt 6 WebEngine
`QWebEngineProfile` per grid, XDG data/cache paths, GUI-thread
ownership, mouse + keyboard + AT-SPI. Contract:
`include/linkpoint_linux/GridWebViewStorage.h` (D-C596-1..8),
harness `tools/grid_webview_storage_harness.cpp`. EndpointPolicy
splash rules (c469), the U64 WebEngine-missing fallback and the c584
`grids/<gridKey>/` cache layout are credited, not duplicated. Qt6
build + base linux `.so` (U-66) pending — contract-only, no live
WebEngine proof claimed.

## Rules

- Identity: profile/storageName `grid_<sanitizedKey>` — presets
  (`agni`/`aditi`/`osgrid`/`kitely`/`local`) and `default` stay
  clean, legacy `mock` maps to `local`, blank maps to `default`,
  strict segments `[a-z0-9][a-z0-9_-]{0,63}` are kept, anything
  unsafe becomes slug + first 16 hex of SHA-256(`key:<key>`) so
  distinct unsafe keys never collapse or traverse. Persistent
  storage (cookies + DOM) lives under
  `<AppData>/linkpoint/grids/<key>/webengine`; HTTP cache under
  `<Cache>/linkpoint/grids/<key>/webengine`, inside the c584
  per-grid quota tree. `isGridProfileName` is strict: `grid_`,
  `grid_../x`, `grid_MOCK`, `grid_mock` are all false.
- Attach before load, fail closed: shared-media, grid-splash and
  the Places/More destination surfaces pass an explicit grid key
  (no default-key parameter); the profile is configured and the
  `QWebEnginePage` constructed with it before any `load()`. A
  bind/configure failure blocks the load with a localised error —
  never a silent load in the shared default profile. Rebinding a
  live page to another grid means destroy + recreate (a Qt page's
  profile is fixed at construction).
- Registry: live view ids per profile plus a pending-delete set.
  Attach cancels a pending delete; duplicate attach is idempotent;
  the same view on a second profile is rejected; detach names its
  exact profile and unknown views are counted errors, never guessed
  into a fallback bucket. The last detach of a pending-delete
  profile emits the delete exactly once.
- Grid switch preserves persistent profiles untouched and bumps a
  generation that must complete before any new attach/load;
  stale-generation attaches are rejected.
- Clear vs delete: clear-one purges only that profile's cookies,
  DOM storage and HTTP cache and keeps the profile directory;
  delete-grid purges then deletes, deferred while views are live.
  Deleting a non-active custom grid never touches the active grid
  or the legacy default profile. Partial failures surface per step.
- Clear-all covers the union of enumerated strict `grid_*`
  profiles, active and pending-delete profiles (deduped, sorted),
  deferring active ones, and clears the legacy default profile
  once, separately. Unrelated profiles are untouched.
- Fallback: without the Qt WebEngine module (or on profile-creation
  failure) use an off-the-record profile — no storageName, no
  persistent cookies, memory HTTP cache — scoped to that grid's
  session and purged on its switch/clear/delete, or the U64
  system-browser route. Never the shared persistent default
  profile. Render-process-gone detaches/destroys page+view, keeps
  the profile, and reload recreates the page on the same profile.
- Qt6 surface: profile/page operations on the GUI thread only
  (worker requests queued with the switch generation); the manager
  owns profiles, profiles outlive pages, shutdown is
  pages → profiles. `AllowPersistentCookies`, `DiskHttpCache`,
  JavaScript/DOM-storage explicit per surface; objectNames
  `grid_webview_<surface>`, localised `web_storage_*` keys,
  per-grid usage + clear/delete in Settings with keyboard/AT-SPI
  and a destructive-action confirm. No hard-coded English.

## Defects not copied

`setProfile` failure swallowed by `runCatching` and then `loadUrl`
proceeding in the shared default profile; `clearGridStorage`
deleting the profile whenever no view is active (clear ≠ delete);
fallback mode clearing default storage on any custom-grid deletion,
including a non-active grid (destroying the current grid's cookies);
detach guessing the `__default__` bucket when the profile key is
absent; `isGridProfileName` as prefix+length only (`grid_../x`
passes); the `gridCacheKey = GridCacheKey.DEFAULT` parameter default
silently sharing a bucket when a call site forgets; the fallback
purge posted to the main thread with no ordering against
attach/load; and profile clear/delete failures swallowed instead of
reported.
