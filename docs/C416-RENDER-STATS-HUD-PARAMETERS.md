# C416 — Compact render-stats HUD toggle parameters (Linux)

Mirror cycle 416 (Dec 10, 2026). Target: Android
`b3e3f113104f62e5b53bcc1937bfb9afa1f5defe` (parent
`087c87c7828c103804ec9d6898d4cdfacf542079`),
`feat(viewer): add compact render stats HUD toggle to
World Tools` — 6 files: `ViewerHost.kt` +8, `Prefs.kt`
+5, `DeveloperSettingsScreen.kt` +2/−2, `WorldScreen.kt`
+32/−4, `DeclutterUiContractTest.kt` +2,
`DeveloperSettingsTest.kt` +6/−1. Commit diff read at
that ref via `gh.py` this cycle.

## What changed on Android

- `Prefs.showRenderStats`: persisted boolean, key
  `show_render_stats`, default **false**. The compact
  Filament/GLES telemetry strip (FPS, avatars, meshes,
  VRAM) was previously the unconditional else-arm under
  the Performance Monitor overlay; it now shows only
  `else if (showRenderStats)`, tagged
  `world_render_stats_overlay`.
- `ViewerHost.showRenderStats` state flow seeded from
  Prefs; `setShowRenderStats(enabled)` writes Prefs,
  then the flow, then a `settings` breadcrumb
  (`Render stats HUD shown` / `hidden`) — in that order.
- World Tools gains a Stats chip (`world_stats_toggle_chip`,
  Speed icon, secondary accent, min height 48 dp):
  label `Stats` / `Stats · ON`, active when
  `statsVisible = showRenderStats || perfMonitorEnabled`.
  Clicking while visible calls
  `setShowRenderStats(false)` and, if the Performance
  Monitor was on, `setPerformanceMonitorEnabled(false)`
  — one click hides every stats HUD. Clicking while
  hidden calls `setShowRenderStats(true)` only; it never
  enables the Performance Monitor. World Tools subtitle
  becomes `Photo, Stats, Gestures, Search, Camera & Tap
  Mode`, and `showRenderStats || perfMonitorEnabled`
  joins the active-tools indicator expression.
- Developer Settings Performance Monitor copy: subtitle
  off-branch `Uses World Tools Stats toggle (hidden by
  default)`; summary off-branch `Disabled — compact
  stats remain hidden unless turned on via World Tools
  → Stats.` On-branch copy unchanged.

## Linux contract

`include/linkpoint_base.h` C416 section: preference
keys/defaults, overlay/chip ids, strip geometry
(alpha 0.78, padding 8×5, chip min height 48),
`LpRenderStatsHudMode` precedence (perf monitor >
compact > none, D-C416-2), `lp_render_stats_visible`,
chip label/content-description resolvers, the resolved
one-click toggle action with per-setter write flags
(D-C416-3), breadcrumb message, Developer Settings
copy resolvers, and the strip cull suffix
(` (N culled)` when culled > 0). Pure resolvers only —
no persistence or session verb (D-C416-1); the shell
owns the persisted bit and the breadcrumb sink.

Strings are pinned verbatim from the trunk, including
"OpenGL ES" in the chip content descriptions, even
though the Linux renderer is Filament on Vulkan
(D-C416-4). Changing that wording is a design/i18n
call, not made here.

## Qt 6 consumption (Linux parameters)

- The Stats chip is a checkable Qt control in the World
  Tools panel: mouse-clickable and keyboard-focusable,
  `objectName = "world_stats_toggle_chip"`, checked
  state = `lp_render_stats_visible(...)`, label and
  accessible name from the resolvers. No keyboard
  shortcut is pinned — the trunk has none; adding one
  is shell chrome for the design pass (D-C416-5).
- The compact strip is a Qt overlay widget over the
  Filament viewport, `objectName =
  "world_render_stats_overlay"`, shown only when
  `lp_render_stats_hud_mode(...)` returns COMPACT;
  the Performance Monitor overlay keeps precedence.
  Desktop translation: the strip must not intercept
  mouse input meant for the viewport (click-through
  except where the shell deliberately makes it
  selectable), and it follows the resizable window
  rather than a phone safe area.
- Persistence: XDG config (`~/.config/linkpoint/`),
  key `show_render_stats`, default false; the host
  state seeds from it at startup exactly as
  `lp_render_stats_state_from_prefs` resolves. Setter
  order (persist → state → breadcrumb) is preserved.
- Developer Settings panel copy comes from
  `lp_dev_settings_perf_subtitle/summary`.

## Deliberately not mirrored

- The strip's live stat fields beyond the cull suffix
  (FPS/avatar/mesh/VRAM formatting lives in the
  pre-existing WorldScreen strip body, unchanged by
  b3e3f113 except the gate and testTag).
- Any Filament/GLES renderer symbol; the stats source
  is the shell's existing telemetry.
- A keyboard shortcut or menu entry (none on trunk).

## Verification

`tools/render_stats_hud_harness.cpp` transcribes the
diff and both trunk test files; see
`docs/VERIFICATION.md` cycle-416 record. No Qt 6 build,
no Filament compile, no live leg on this VM.
