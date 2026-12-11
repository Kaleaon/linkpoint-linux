# C428 — SafeListItem sweep + raw-ListItem ban (Linux parameters)

Mirror cycle 428 (Dec 10, 2026). Target: Android
`e2584fd5bd8072965afb53e2838e0ac2734b96fa` sub-chunk C only
(#55; A landed cycle 426, B cycle 427), read exact via the
PAT route (`gh.py` GET, `GH_LIMIT=1000000`, uppercase),
including the pre-existing `SafeListItem.kt` measure policy
and `SafeListItemLayoutTest.kt` vectors at that commit.

## What Android did (pinned)

- Migrated the remaining raw Material3 `ListItem` rows to
  `SafeListItem`: InfoScreens 22 rows (inventory destinations,
  folder/item rows, inventory action sheet), Outfits 2
  (wear/rez folder row, attachment-point picker), Root 1
  (Switch Alt Account), WorldAoDrawer 1 (AO item row) — 26.
- Outfits/WorldAo: `import androidx.compose.material3.ListItem`
  replaced by the SafeListItem import. Root: SafeListItem
  import added (material3 wildcard stays); its
  `ListItemDefaults.colors(containerColor = Transparent)` arg
  dropped because SafeListItem's container defaults Transparent.
  InfoScreens already imported SafeListItem.
- Test widened: `noMaterial3ListItemInAppUsesRowInsideTrailingContent`
  → `noRawMaterial3ListItemAnywhereInUi`. Any
  `(?<![A-Za-z0-9_])ListItem\s*\(` in ui Kotlin files, or the
  material3 ListItem import, is a violation (`file:line` /
  `file:import`). The old Row-in-trailingContent carve-out is gone.
- Why (#46/#55): Material3's measure policy can pass a negative
  subtracted width into text intrinsic measurement and throw
  `IllegalArgumentException` when leading + trailing + padding
  exceed the row width. SafeListItem clamps every slot budget
  to `>= 0` before measuring.

## Measure policy (exact, logical px on Linux)

Defaults 16 h-pad / 10 v-pad / 12 spacing / 56 min-height
(Android dp at density 1). Negative params coerce to 0.

1. `available = max(0, maxW - 2*hPad)` (unbounded: infinity).
2. Leading budget = available; measured clamps to budget;
   occupied = measured + spacing (absent slot: 0, no spacing).
3. Trailing budget = `max(0, available - leadingOccupied)`.
4. Content budget =
   `max(0, available - leadingOccupied - trailingOccupied)`.
   Order is leading, trailing, content — trailing keeps its
   width before content gets the remainder.
5. Child max height = `max(0, maxH - 2*vPad)`.
6. Bounded layout width = maxW; unbounded = intrinsic
   `2*hPad + leadingOcc + contentW + trailingOcc`, at least minW.
7. Layout height = `max(minHeight, tallest + 2*vPad)` coerced
   into `[minH, max(maxH, minH)]`.
8. Placement: leading x = hPad, content after leading,
   trailing right-aligned `max(0, layoutW - hPad - trailingW)`,
   y centred, never negative.
9. `bottomContent` sits below the row at full width; rows with
   multiple actions put a horizontally scrollable action row
   there so headline/supporting text keeps full row width.
   Headline = bodyLarge, supporting = bodyMedium on
   onSurfaceVariant, 2dp apart (Android text styles; Qt maps
   to its own font roles — D-C428-3).

Android vectors reproduced in the harness: 400-wide budget
(content 240, x 16/52/304), 360-wide #46 overflow at font
scales 1.0–2.5 (content budget clamps 0, layout 360), narrow
widths 0–411 at densities 1/2.625/3, unbounded 300×68,
tight height 360×40.

## Linux translation + decisions

- D-C428-1: no Qt list-row/delegate surface exists in `src/`
  yet (LoginDialog/SessionController/main only), so this lands
  as a pure C ABI contract + stub resolvers + harness,
  honestly labelled contract-only. No Qt/session/socket verb.
- D-C428-2: the future Qt 6 delegate (inventory/outfits/AO/
  account rows, mouse + keyboard, resizable window) must
  allocate slot budgets through `lp_safe_list_measure` (or an
  exact port) — never hand-subtract widths. Narrow windows and
  large fonts clamp content to 0, never negative.
- D-C428-3: Compose dp/text styles do not copy over; logical
  px + Qt font roles, same numeric defaults until a design
  pass says otherwise.
- D-C428-4: source-scan ban analogue — `lp_safe_list_scan_source`
  is the exact Android classifier; the harness runs it over
  `src/*.cpp` (clean today). When Qt rows land, scan `src/`
  for raw unclamped row construction the same way.
- D-C428-5: base untouched; contract is a base candidate
  (shared row-layout policy), not a base landing.
- D-C428-6: sub-chunks A/B already mirrored (426/427); this
  closes the e2584fd5 sweep on Linux at contract level.

## Catch-up (not mirrored)

Qt delegate wiring for inventory/outfits/AO/account rows;
live narrow-window/large-font leg; base .so link; Qt 6 build
proof. FORWARD/BACK untouched.
