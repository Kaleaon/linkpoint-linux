# C812 — Bug-report report titles/labels l10n (Linux parameters)

Origin: Android `9de9221b` "i18n(shell): localize
BugReportUi report titles and labels"
(`eaa93a58..0ef7e618` 93c/118f, mostly Stitch
merges/CI/refactors/gizmo/CameraX; Apple
`6c71e3d5..50c28374` lands the c811 notices, already
mirrored). Manual/scene/saved report titles,
telemetry/system-info clipboard labels, Aditi/Agni
profile labels and the mesh-scanner subtitle/summary
were hardcoded English; the fix adds 12
`shell_bug_report_*` keys x11 locales. Linux gap
grep-verified: none of the 12 keys existed.

Linux translation: Qt6 desktop, mouse+keyboard,
multi-window, Filament on Vulkan over linkpoint-base
linuxX64/linuxArm64 C ABI. The diagnostics panel is a
Qt widget; the KEY contract is shared, no Compose
parameter is copied, and a missing locale shows the KEY.

## Decisions

- D-C812-1 catalogue: 12 keys, sorted, KEY-only, all
  new x11; manual/saved notes titles take `%1$s`
  exactly once, manual-scene/scene-snapshot take `%1$d`
  exactly once, mesh-scanner summary takes
  `%1$d`..`%5$d` each exactly once, the other seven
  take no conversion; templates missing, duplicating,
  or adding a conversion are invalid.
- D-C812-2 titles: a non-blank user title is verbatim
  (padding kept); blank + full-scene -> scene-count
  title (count >=0, negative invalid); blank + notes ->
  notes title with notes truncated to 48 codepoints
  (manual) / 40 (saved), blank truncated notes
  substituting the resolved general/saved fallback
  (its missing locale shows that KEY as the argument).
- D-C812-3 labels: the grid profile filter is
  lowercased with no trim (as Android) and maps
  aditi/agni to distinct keys, anything else has no
  profile label; telemetry and system-info clipboard
  labels are distinct own keys, label only, the
  clipboard body is never localized.
- D-C812-4 mesh subtitle + consumer: no summary ->
  idle subtitle; summary -> five counts (total,
  flagged, normals, UVs, scale) in that order, each
  >=0; missing locale shows the KEY itself, never
  English; stable Qt objectNames never localized;
  polite AT-SPI announcement is the text alone;
  counters per surface plus unknown-key; teardown
  clears and refuses.

Defects not copied: hardcoded English, English
masking, aditi/agni swap, telemetry/system-info label
swap, manual/saved truncation swap, arg
drop/dup/reorder, localized objectNames or clipboard
bodies.

Pending: Qt6/moc diagnostics mount and base .so feed
are U-66 contract-only; arm64 full suite CI pending;
#776 untouched. Verification light only this cycle
(disk 49 GB, below the 55 GB floor): strict
ASan+UBSan policy replica + stub syntax; full ctest
and build_manifest/count catch-up deferred above floor
(c798-c812).
