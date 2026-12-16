# C675 — Places unified travel (Linux parameters)

Mirror cycle 675. Origin: Linkpoint-Android burst contract 2
(`3fa6e129`, PR #1047, in `d70978d5..1038eb43`, extracted in
`mirror-c674-android.md`): Places unified travel — tabs
Favorites/Landmarks/History/Destinations in that order with
the selected tab hosted/persisted; a quick-teleport bar
parsing an SLURL or `Region/x/y/z` (defaults 128/128/25 when
coords are missing or unparsable, empty region rejected);
teleport back/forward from the session teleportHistory gated
by `canExecuteLocationTeleport` (RLVA-aware); Destinations
expands to full width (reduced-motion aware) with a slim
in-drawer browser top bar. Extends c673 Places switch rows.
Find Original (#1086) remains the next queued chunk.

Linux gap was real: no Places travel policy existed — no tab
set/order owner, no lenient quick-teleport parser, and no
teleport-history back/forward owner with an RLVA gate.
`ChatLinks.h` is the strict chat SLURL parser (rejects
unparsable coords, defaults z=30); both behaviours are wrong
for this bar, so it is neither reused nor duplicated here.

## Decisions

- **D-C675-1 tab set.** Favorites, Landmarks, History,
  Destinations — Android's order, one descriptor each
  (object name, label key, persisted value). Selection is
  host-owned and persisted under `places.selected_tab` by
  stable value string; an unrecognised persisted value falls
  back to Favorites and reports `recognized=false`, never a
  phantom tab. Only Destinations expands full-width with the
  slim browser top bar; expansion animates unless reduced
  motion is on.
- **D-C675-2 lenient quick-teleport parser.** Accepts SLURL
  forms (`secondlife://`, `sl://`, `hop://host/`, maps/slurl
  web forms, `app/teleport|worldmap`, grid-qualified
  `host/secondlife/Region/...`) or a bare
  `Region[/x[/y[/z]]]`. Missing or unparsable coords default
  per-axis to 128/128/25 and are flagged
  (`AcceptedWithDefaults`); parsed coords round and clamp to
  0–255 / 0–4095. Empty input and empty region are rejected
  by name; extra path segments are malformed, never silently
  dropped; percent-escapes in the region decode leniently.
- **D-C675-3 teleport history + RLVA gate.** Back/forward
  read the session history; execution requires logged-in and
  RLVA teleport permission (`canExecuteLocationTeleport`),
  with named refusals (`RefusedNotLoggedIn`, `RefusedRlva`,
  `RefusedNoTarget`). Recording a new arrival truncates the
  forward branch, suppresses a consecutive duplicate, and
  evicts oldest past a 100-entry Linux bound.
- **D-C675-4 consumer aggregate.** `PlacesTravel` owns tab
  selection, quick-bar submission, and back/forward. A
  pending travel mutates history only on `confirmArrival()`;
  `failArrival()` drops it with history untouched, so a
  failed teleport cannot drift back/forward state.
  Counters feed the status line
  (`world.places.travel_status`); teardown silences travel
  and drops any pending move.

## Qt consumption (pending, U-66)

A Qt Places panel builds the tab bar from `descriptorFor()`
in `tabAt()` order, persists `persistedTabValue()`, routes
the quick-teleport field through `submitQuickTeleport()` and
back/forward buttons through `requestBack/Forward()` with
the session gate, and calls `confirmArrival()` /
`failArrival()` from the session teleport result. Qt6/moc
compile, the Qt Places panel, and the base .so session
teleport feed are U-66 pending, labelled — no call site is
faked. Arm64 full-suite CI pending. #776 untouched.
