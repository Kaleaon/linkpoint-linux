# C539 — Overlay pane semantics + alert-toast live regions

Mirror cycle 539 (Linux), Android PR #358. Merge
`b3e4fddb01471d63d6019b8f534068202db47c81`, head
`f48c0f82ee85423e04bdc0a4e6ea157b513edbad`, base
`bfc2a50d3709cd1995047a3cbf16829ca5e51e1e` (5 files
+261/-19, read exact via PAT `gh.py` pulls/358+files,
GH_LIMIT=1000000, uppercase). Contract:
`OverlayAlertLiveRegions.h` (D-C539-1..8), harness
`overlay_alert_live_regions_harness`. Credits c497
(LiveRegionsPanelFocus: politeness, 1500 ms coalescer,
panel-focus restore), c470 (SystemDialog region-restart
detector), c512 (background/desktop notifications),
PR #12 a11y (c90). No prior Linux overlay-pane or
toast-politeness contract existed.

## Semantics landed

- **Overlay pane**: `buildOverlayPaneSemantics(title)` =
  `paneTitle = title` + `isTraversalGroup = true`,
  descendants not cleared (WCAG 2.2 SC 2.4.3, 4.1.2).
  Linux: `accessibleName` on the dock/dialog root,
  Tab cycle contained in the modal overlay, AT-SPI
  descendants keep their own nodes. Blank titles are
  rejected with a heading fallback instead of announcing
  an empty pane.
- **Surfaces**: Places (`world_map_places`, 0.90/max
  420dp), Snapshot Preview (`snapshot_preview_title`,
  max 520dp), Notification Center
  (`shell_notification_center_notifications`, 0.88/max
  420dp); the title is resolved once and shared by pane
  and heading. Linux: resizable dock/dialog, dp values
  are default-size hints only.
- **Toast politeness**: critical = `requiresCaution ||
  modal || isRegionRestartAlert` (c470 detector,
  SIMULATOR_ALERT only) → Assertive; routine → Polite
  (WCAG SC 4.1.3). Android vectors (routine/caution/
  restart/modal) are harness checks verbatim.
- **Announcement queue**: announce once per
  (id, politeness, text); polite coalesces in the c497
  1500 ms window (latest wins, count kept); assertive
  queues FIFO, preempts pending polite, never coalesces.
  Dismiss is a separate focusable node (Delete/Enter).
- **Text + desktop**: `"<title>: <body>"` with blank-side
  elision; both blank announces nothing. Freedesktop
  notification only when unfocused (low vs critical
  urgency, c512 channels); focused = AT-SPI only.
- **Routing**: modal records go to the modal dialog path
  and caution records to the caution modal (c470 queue);
  toast rendering with Assertive is only the fallback.

## Linux parameters

Qt6 dock/dialog overlays, keyboard-first traversal,
AT-SPI/QAccessible polite vs alert-role announcements,
no new XDG keys for politeness, Filament Vulkan viewport
never shrunk by an announcement. Qt6 wiring, base linux
.so and live leg pending U-66 — contract-only labelled.

## Defects not copied

Blank `paneTitle` accepted; modal/caution announced from
the non-modal toast host instead of routed; liveRegion +
clickable dismiss merged on one node; unbounded stacked
live regions flooding speech; no explicit announcement
text; source-string tests; bundled formatting churn.
