# C564 — EEP Settings fetcher, inventory actions, My Environments (Linux)

Mirror cycle 564. Android PR #538 merge
8e18e321e893e6dbc768fb58817c50c4db952c19, head
ffe4983a24cc29c2b667dfa29b0f7c2f276f31a6, base
38d0bdcff8ea3e8409a2938a19d93619e3cd9f92 (26 files +1987/-23).
Contract: `include/linkpoint_linux/EepSettings.h` D-C564-1..8,
harness `tools/eep_settings_harness.cpp`. Qt6/base linux .so
U-66 pending — contract-only labelled, no live claim.

## Contract

- Fetcher: ViewerAsset `?settings_id=<uuid>`, Accept
  application/llsd+xml, 30s timeout, 4 concurrent, RAM+disk
  cache (prefix settings, 2MiB bound, XDG
  ~/.cache/linkpoint/settings), peek/request/fetch/failure/
  trim/clear, monotonic completion revision.
- Parser: LLSD XML sky/water/daycycle(+day_cycle), inference
  keys, ExtEnvironment envelope unwrap, defaults dayLength
  14400 / dayOffset 57600, name fallbacks Linkpoint
  Sky/Water/Day Cycle, strict rejects.
- Apply locally: RLVa before/after fetch/at install; sky
  preserves water, water preserves sky, day cycle animated
  LOCAL with fixedAssetId.
- Apply to grid: ExtEnvironment PUT, parcel `?parcelid=`,
  opposite slot preserved, day length/offset forwarded,
  confirmation + caps validated before fetch.
- Inventory: ASSET_SETTINGS 56 filter/chip, collect
  (AT_LINK unwrapped, trash excluded, query, sorted),
  kind from cache else flags&0xFF 0/1/2 (else Unknown).
- Picker: My Environments QDialog/QListView (Ctrl+F,
  arrows/Enter/Esc, AT-SPI), All/Sky/Water/Day Cycle filters,
  search, active badge, RLVa banner/disable, loading/error/
  empty, Use Shared; entries Phototools/QuickPrefs/EEP editor.
- Actions: Apply Only to Myself / Apply to Parcel (confirm) /
  Open in EEP Editor (consume-once pending) / Use Shared
  (whole-op RLVa gated).
- Lifecycle/i18n: clear on teardown, trim on pressure, 25
  strings x 9 locales into Qt .ts catalogue.

## Origin defects not copied

Zero-UUID only checked in host; unvalidated
maxConcurrent/maxCachedBytes/capability URL; fixed size
estimates undercount; {type,name}-only payload passed
no-parameter check; locale-sensitive lowercase; dayOffset
unnormalised; inference required frames+tracks while parser
accepted either; RLVa race after second check; grid fetch
before cap/parcel validation, confirm UI-only, parcel row
RLVa-ungated; subtype else->Sky; locale sort, duplicate
picker rows; trailing breadcrumb dot; useShared cleared
fixed env before RLVa check; hardcoded English notice.
