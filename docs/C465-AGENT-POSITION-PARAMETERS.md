# C465 — agentPosition decouple (PR #119), Linux parameters

Android origin: PR #119 merge `a6144439a998ce5ec6223b9359bed087920e0834`,
feature `c3e6f7b53b067e919d1a2a8a49add502b7393321` (17 files, +256/-172);
mirrored in HEAD form crediting bb4ca31e/052ce1a2+, never the stale branch.
Base candidate; base untouched (U-67).

## What changed on Android

Avatar position was decoupled from `RegionInfo` (now static metadata
only) into `ViewerSession.agentPosition`, a `StateFlow<Vec3?>`: null
reset on connect/teardown; updates from enterSimulator,
AgentMovementComplete, TeleportLocal and followOwnAvatar; 100 ms
cadence + 0.01 m threshold; readers switched (minimap/autopilot, map,
radar-scoped people, MCP/sound/search/info/chat/renderer); walking
updates position without a region-metadata emission.

## Linux translation (Qt 6 / C++, not a copy)

- D-C465-1: `include/linkpoint_linux/AgentPosition.h` (Qt-free) —
  `AgentPositionChannel.current` is `std::optional<Vec3>` (the
  StateFlow analogue: equal values conflate, no emission);
  `RegionMetadata` is static-only and has no position field.
  When the Qt session surface exists, the channel becomes a
  `QObject` with a `positionChanged` signal / `Q_PROPERTY`; region
  metadata keeps its own separate signal. The two must never merge
  back into one struct emission.
- D-C465-2: null reset on connect and on teardown; resetting an
  already-null channel emits nothing.
- D-C465-3: follow/walk updates are throttled by BOTH the 100 ms
  cadence and the 0.01 m threshold; enterSimulator,
  AgentMovementComplete and TeleportLocal establish position
  immediately (they are not walk ticks).
- D-C465-4: the ten readers (minimap, autopilot, map, radar-scoped
  people, MCP, sound, search, info, chat, renderer) read position
  from the channel, never from region metadata. A walk tick emits
  position only — metadata emission count is unchanged (harness-
  pinned).
- D-C465-5: C ABI `lp_c465_agentpos_*` in `include/linkpoint_base.h`
  with stub delegation; constants expose cadence (100 ms) and
  threshold (10 mm) so the base `.so` can adopt the same numbers.
- D-C465-6: wiring honesty — `src/` has no session/minimap/map/
  renderer surface yet (main/LoginDialog/SessionController only)
  and there is no Qt 6 on this VM, so this is contract + exact
  decision logic, not live Qt wiring. No protocol behaviour invented.

Verification: `tools/agent_position_harness.cpp` (decision table,
channel walk/reset behaviour, reader scoping, C ABI).
