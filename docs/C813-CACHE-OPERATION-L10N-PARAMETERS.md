# C813 — Cache operation status l10n (Linux parameters)

Origin: Android `18e78ee0` "i18n(settings): localize
cache operation status messages"
(`ca8cd28e..18e78ee0` 4c/32f; Apple
`50c28374..4dadd4d7` buy-land validation, already
mirrored c808). Cache move/clear/purge and
grid-removal running, success, skipped and failure
messages in ViewerHost were hardcoded English while
the cache settings UI is localized; the fix adds 20
`settings_cache_operation_*` keys x11 locales and
reuses the localized `enum_cache_bucket_*` labels
instead of the English enum label. Linux gap
grep-verified: none of the keys existed.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. Cache settings is a Qt
widget; the KEY contract is shared, no Compose
parameter is copied, and a missing locale shows the
KEY. External/internal storage wording is the shared
contract (removable vs XDG data dir on Linux), never
a hardcoded path.

## Decisions

- D-C813-1 catalogue: 26 keys, sorted, KEY-only; 20
  new `settings_cache_operation_*` x11 + 6 reused
  `enum_cache_bucket_*`; clear_failed/clear_running/
  clear_skipped/clear_success/remove_failed/
  remove_running take `%1$s` exactly once, purged
  takes `%1$d` then `%2$s` each exactly once, the
  other thirteen new keys and all bucket labels take
  no conversion; templates missing, duplicating, or
  adding a conversion are invalid.
- D-C813-2 move + bucket: effective external
  (requested && available, as Android) selects
  external vs internal running/moved/already keys
  distinctly, move failure is one
  destination-agnostic key; the six buckets map to
  distinct `enum_cache_bucket_*` keys, never the
  English enum label, and a missing bucket locale
  shows that bucket KEY as the `%1$s` argument.
- D-C813-3 clear/remove: bucket clear and grid clear
  share clear_running/clear_failed/clear_success
  with the bucket/grid label verbatim (blank grid
  label invalid, padding kept); the
  active-grid-changed skip is its own clear_skipped
  key (bucket only); clear-all
  running/failed/success are distinct label-free
  keys; grid removal running/failed share the grid
  label.
- D-C813-4 purge + consumer: purge running/failed
  distinct; filesRemoved >0 -> purged with count
  then formatted bytes verbatim (blank bytes
  invalid), ==0 -> maintenance_complete alone,
  negative invalid; missing locale shows the KEY
  itself, never English; stable Qt objectNames
  never localized; polite AT-SPI announcement is the
  text alone; counters per surface plus
  unknown-key; teardown clears and refuses.

Defects not copied: hardcoded English, English
masking, English enum bucket label, external/internal
swap, running/success/skipped/failed swap, clear-all
reusing labelled clear, purge count/bytes swap or
zero-count purged text, arg drop/dup/reorder,
localized objectNames or storage paths.

Pending: Qt6/moc cache-settings mount and base .so
feed are U-66 contract-only; arm64 full suite CI
pending; #776 untouched. Verification light only
this cycle (disk 49 GB, below the 55 GB floor):
strict ASan+UBSan policy replica + stub syntax;
full ctest and build_manifest/count catch-up
deferred above floor (c798-c813).
