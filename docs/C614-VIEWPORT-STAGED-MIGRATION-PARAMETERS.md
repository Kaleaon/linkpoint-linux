# C614 — Viewport staged migration (Apple PR #216)

Origin: Linkpoint-Apple PR #216 merge 845786a4 (head 4750e13c,
base a0cf949e, 14f +355/-93 exact via PAT gh.py pulls/216+files).
The PR body re-describes the #208 consolidation already landed
on Linux in c604 (48b9f4c4+f8a1e553); the genuine delta over
#208 is: staged Filament migration (proven engine default at
full tier, experimental engine behind persisted opt-in
`linkpoint.experimentalFilamentEngine` default off, requested
tier preserved, experimental init failure → proven reduced +
banner), combined `configureViewEffects` (SSAO tiers exact,
AA 0 none/1 FXAA/2 TAA/3 MSAA4x mutually exclusive, SSR),
scene-store LOD histogram (avatar+HUD excluded, draw-distance,
MeshLod detail), latest-camera tracking/reset, central scene
clear (version −1, ids emptied), single/batch/empty ingest +
kill set-difference, unavailable-viewport fallback host, and
CI checked-in Filament SDK fail-closed (no redundant download).
The worn-HUD hunk is pure dedup (`isHud == !isAvatar &&
hudPoint` at merge) — credited, no semantics re-landed.
#776 ratchet remains flag-blocked (c603), not attempted.

Linux translation (C++ Qt6 desktop, mouse+keyboard, resizable
multi-window, XDG/QSettings, Filament Vulkan over base
linuxX64/linuxArm64 .so C ABI): contract
`include/linkpoint_linux/ViewportStagedMigration.h`
(D-C614-1..8), harness
`tools/viewport_staged_migration_harness.cpp`, plus a real Qt
entry: `world_viewport_host` central widget (honest
unavailable state, graphics-settings button, AT-SPI name) and
a checkable Settings → Experimental Filament engine action
persisted under the origin key. Also repairs c604
`ViewportHost.h`: AA mode 3 (MSAA4x) was rejected by
`graphicsValid` — now valid, 4 still invalid.

Defects not copied: SSAO >3 clamped to high / AA >3 silently
all-off (rejected whole, last-good retained); NaN distance or
lodFactor bucketed as high LOD (invalid excluded/counted);
dual camera defaults 22 vs 25 (one default); source-substring
consolidation audit (behaviour checks); torn histogram
snapshot (single snapshot).

Qt6/Filament/Vulkan + base linux .so proof pending U-66 —
contract-only labelled; the Qt entry is uncompiled here.
Catch-up: real Filament Vulkan surface in the host, graphics
settings dialog behind the button, live scene ingest feed.
