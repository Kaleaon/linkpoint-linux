# C563 — Map-reply routing + diagnostic locale (Android PR #579)

Mirror cycle 563 (Linux leg), Dec 14, 2026. Android PR #579
"Fix 4 broken main unit tests and stabilize flaky core
inventory test", merge `38d0bdcff8ea3e8409a2938a19d93619e3cd9f92`,
head `f85278798dfa29ee6f42918aec0ee27c9db5875c`, base
`e00c5c5b5cd744d1fb92a841f964a781e8c071d5`, 6 files +78/-33,
read exact via PAT `gh.py` pulls/579 + files
(`GH_LIMIT=1000000`, uppercase). Substantive despite the
title — no #572 fallback needed.

Landed: `include/linkpoint_linux/MapReplyRouting.h`
(D-C563-1..8), C563 ABI (`lp_c563_map_*`) + stub,
`tools/map_reply_routing_harness.cpp`, CMake target,
manifest/version/README pins.

- D-C563-1: `searchActive` (search in flight at packet
  entry), not search-completed-this-packet, suppresses the
  teleport waiter. Linux: one session mutex, pure routing
  function, queued signals to Qt dialogs.
- D-C563-2: canonical sentinel x==0 && y==0 && blank name;
  empty reply counts only at/after
  `mapBlockRequestActiveUntilMs` on a monotonic clock.
- D-C563-3: waiter completes iff target null, ignore-case
  name match, or `!searchActive && sentinel`. Worked vector:
  Ahern search + TargetSim teleport, empty reply first does
  not fail teleport; TargetSim block proceeds; Ahern +
  sentinel completes search as ["Ahern"].
- D-C563-4: search accumulation/snapshot/clear-before-done
  unchanged; Linux immutable snapshot for Qt models.
- D-C563-5: 8 mesh diagnostic formats (%.3f scale/det,
  %.1f%% revNormals/invUVs, %.2f UV) in Locale.ROOT; no
  Locale.US anywhere in UI, no line-range allowlist.
  Linux: `QLocale::c()`/"C" for diagnostics/logs/wire,
  `tr()`+`QLocale()` user-facing, XDG locale never leaks
  into bug reports.
- D-C563-6: compiled trees main/test/testFixtures any
  module + `core/src/liveTest` only; Linux harness/CMake
  manifest analogue, no per-file allowlist.
- D-C563-7: collector precedes action (Unconfined/
  UNDISPATCHED), monotonic versions ending at 9; Linux
  DirectConnection/QSignalSpy condition waits, no sleeps.
- D-C563-8: defects not copied (completed-packet
  fall-through, line allowlist, Locale.US, generic liveTest
  regex, collector race; PR-body-only items not mirrored).

Credits: c433 MapSearchTeleport, c562/c561 pattern.
Pending/catch-up: Qt6 map/search/teleport dialogs + AT-SPI
wiring + base linux .so + live grid U-66 (contract-only
labelled); camera-bookmark and Linux #549 (c557) still owed.
