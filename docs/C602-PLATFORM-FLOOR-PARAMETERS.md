# C602 — Platform floor (mirror cycle 602)

Target: Android `bb0fb41b..361d97d5` (17 commits,
18 files +74/-155 via PAT gh.py compare): PR #683
merge `e05eae6a` raises minSdk 26 → 29 and removes
pre-Android-10 shims, tip `361d97d5` spotless.
Fallback #776 CI ratchet not needed — the support
floor is substantive. Buried WorldRenderer
projector-shadow motion-dirty already on Linux
(InstancedBatchBounds) credited, not duplicated.
Qt6/.so proof pending U-66; contract-only, labelled.

Origin: Android 10+ required, README updated in the
same change; bubbles, foreground-service type,
thermal status/listener, low-latency Wi-Fi lock,
MediaStore Downloads export, signing certificates,
native ringtone looping, tile subtitle and snapshot
relative-path/pending all taken unconditionally.
Above-floor gates (API 30/31) stay.

Linux contract (`PlatformFloor.h`, D-C602-1..6):
one declared floor table (Qt 6.0, C++17, CMake 3.21
build floor, linuxX64/linuxArm64, mirroring
CMakeLists); startup gate evaluated once, below-floor
or unknown versions refuse fail-closed naming the
missing requirement; floor-guaranteed facilities used
directly with dead fallbacks deleted; above-floor
optionals (Wayland/X11, portals, Vulkan device)
stay capability-probed; a floor raise needs table +
README + packaging in one change, a shim-removal
audit, a user-visible notice and a below-floor test
vector, and floors never lower silently; Qt6 refusal
dialog is keyboard-focusable/AT-SPI before login,
XDG config untouched, one gate per process.

Defects not copied: README-only announcement with no
migration notice for dropped users, dead
NeedsDocumentPicker / constant-true looping fallback
retained, no below-floor test vector.
