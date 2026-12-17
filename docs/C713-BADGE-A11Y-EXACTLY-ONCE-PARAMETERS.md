# C713 — Badge accessibility exactly-once (Linux)

Mirror cycle 713. Newest Android `010a7838..36038b74` is two
commits / four files (exact via PAT compare): `9c698e40` fixes
`export_sync_branches` CI breakage (internal, no shell contract)
and `36038b74` fixes Spotless/Phototools test pins plus one
genuine contract — the teleport-history health badge switches
from `semantics { contentDescription = healthLabel }` to
`clearAndSetSemantics { contentDescription = healthLabel }`
(testTag `teleport_region_health_badge`) so TalkBack announces
the badge exactly once instead of the badge node plus its child
Text. Linux c711 landed the badge (guide/history rows, held-map
verdict) but left the history badge hidden from AT-SPI with no
exactly-once node plan; this cycle mirrors the announcement
contract and supersedes that hiding.

- D-C713-1 node plan: a shown badge with a non-blank health
  label is exactly one AT node (StaticText, accessibleName =
  health label, not focusable); icon child decorative, text
  child cleared. Unknown verdict or blank label: no node.
- D-C713-2 audit: legacy container+child semantics counts two
  announcements (the Android defect); cleared children count
  exactly one. Blank names announce nothing either way.
- D-C713-3 rows: guide and history both expose the shown badge
  exactly once; landmark/unknown announce nothing. The row
  button label is never rewritten with health text — appending
  it would double-announce.
- D-C713-4 consumer: stable node identity while shown; a label
  change updates the same node in place (one announcement), an
  unchanged label never re-announces; hide removes the node,
  re-show mints a fresh identity; counters/status/teardown.

Qt6 translation: badge container is the single QAccessible node
(objectName `teleport-region-health-badge`, Android testTag
`teleport_region_health_badge` kept as the cross-shell name),
children excluded from the AT tree, keyboard traversal skips the
chip. Qt6/moc mount + base .so map-block feed pending U-66 —
contract only. No protocol invented; c711 owns the verdict.
Stylus hover label hide remains queued next.
