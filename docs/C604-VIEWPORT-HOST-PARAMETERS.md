# C604 — Viewport host consolidation (Apple PR #208)

Origin: Linkpoint-Apple PR #208 merge 887d1fcf (head 8e1e6247,
base d341522e, 20f +1249/-3700). All iOS shells on one
WorldViewportHostView keyed by renderBackend; obsolete Filament
stacks deleted; live heightfield terrain (64 cells/side) + water
height, per-prim submeshes (256 ref-counted cache), skinned
avatars, streamed textures (4 uploads/frame, 192 resident,
unbind-before-evict), SceneStore kill/clear, LOD histogram,
Filament 1.81 SSAO/SSR/AA applyGraphicsSettings live.
#776 ratchet remains flag-blocked (c603), not attempted here.

Linux translation (C++ Qt6 desktop, keyboard, XDG, resizable
multi-window, Filament Vulkan): one ViewportHost widget in every
session surface, backend-keyed recreation preserving camera/
selection/session, fingerprinted terrain rebuild (hash+size),
water plane without rebuild, pinned prim cache never evicted,
texture budget + unbind-first, stale-generation scene updates
ignored, read-only LOD telemetry, graphics settings applied live
with last-good retention. Contract: include/linkpoint_linux/
ViewportHost.h (D-C604-1..8), harness tools/viewport_host_harness.cpp.
Qt6/Filament/base .so proof pending U-66 — contract-only labelled.
