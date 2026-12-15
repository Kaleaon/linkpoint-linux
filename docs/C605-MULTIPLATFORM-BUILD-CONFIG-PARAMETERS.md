# C605 — Multiplatform build config (Apple PR #211)

Origin: Linkpoint-Apple PR #211 merge d341522e (head 3c089f14,
base 14d840cc, 34f +2192/-1755). Unified macOS 14 Metal +
visionOS 2 RealityKit builds, REQUIRE_ALL_SLICES, CI gate with
no skip-to-green, WebRTC/search paths only to existing slices,
16 a11y controls + movement pad/drawers ungated, per-SDK
Info.plist, ImmersiveSpace toggle. Merged; xcodebuild was
CI-pending at merge, not release-proven. Policy hunks already
mirrored prior cycles; viewport host c604 credited. Linux
#776 ratchet remains flag-blocked, not attempted.

Linux translation (C++ Qt6 desktop, keyboard/mouse, XDG,
resizable multi-window, Filament Vulkan): linuxX64+linuxArm64
base/Filament slices all required in the pinned revision,
missing slice fails closed by name (no staged build-time
patch, no skip-to-green), both arch jobs in the CI gate
(skipped != success), dependency paths only to existing
slices, WebRTC absence = voice labelled unavailable, a11y/
movement/drawer controls compiled on X11 and Wayland alike
(headless keeps logic tests, drops GUI mounts), one Qt
clipboard bridge, per-arch .desktop/AppStream metadata with
declared floors, immersive toggle only with live OpenXR
runtime + prim binding + head pose. Contract:
include/linkpoint_linux/MultiplatformBuildConfig.h
(D-C605-1..6), harness
tools/multiplatform_build_config_harness.cpp.
Qt6/Filament/base .so proof pending U-66 — contract-only.
