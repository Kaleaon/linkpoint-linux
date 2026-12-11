# C452 — version / release-metadata integrity audit

Mirror cycle 452 (Dec 11, 2026). Audit of the Linux
shell's own version surfaces only (this repo):
README claims, CMake `project(VERSION)`, the
`.desktop` entry, AppStream/metainfo (absent), and
version constants in shell sources. Linux parameters
throughout: C++ + Qt 6 / Filament Vulkan shell over
the linkpoint-base linuxX64/linuxArm64 `.so` C ABI.
Contract-only labelling stays honest: Qt 6 is absent
on this VM, no Qt build or live leg is claimed; the
wiring below is pinned by a file-reading harness.

## Canonical source (the rule)

The **canonical shell version** is the CMake project
version — `project(linkpoint-linux VERSION 0.1.0
LANGUAGES CXX)` in the root `CMakeLists.txt` is the
one place it is written. CMake stamps it into the
app target as `LINKPOINT_VERSION="${PROJECT_VERSION}"`
(`target_compile_definitions`), and consumers read
`include/linkpoint_linux/Version.h`. Bumping the
release means editing that one line (plus the C452
pins); nothing else carries a copy.

## Findings

Fixed this cycle:

1. **Duplicate hardcoded literal.** `src/main.cpp`
   set the Qt application version from a literal
   `"0.1.0"` — a second copy of the CMake version,
   free to drift. Now
   `setApplicationVersion(LINKPOINT_VERSION)`, and
   `setDesktopFileName("linkpoint")` ties the running
   app to `packaging/linkpoint.desktop`.
2. **Login never sent the shell version.**
   `SessionController` left
   `LpLoginRequest.viewer_version` NULL, so every
   Linux login would silently use the base's `2.0.0`
   fallback — exactly what the `LpLoginRequest`
   contract says a shell must not ship (the effective
   version is sent as login `version` and folded into
   `viewer_digest`). Now
   `req.viewer_version = LINKPOINT_VERSION;`.
   `tos_accepted` / `critical_read` stay 0: no ToS or
   critical-message UI is wired in this shell yet,
   and the contract forbids hardcoding either.
3. **No install layout.** There were no `install()`
   rules at all. Added, inside the Qt+base guard
   (the target only exists there):
   `install(TARGETS linkpoint RUNTIME DESTINATION bin)`
   and the desktop entry to `share/applications`.
   No CPack/packaging claim is made.

Not inconsistencies — pinned so nobody "fixes" them:

- `packaging/linkpoint.desktop` `Version=1.0` is the
  **Desktop Entry specification version**, not the
  application version. It must not be bumped with
  releases. A comment in the file now says so.
- `LINKPOINT_BASE_ABI_VERSION "0.1.0"` is the base
  C ABI contract version — numerically equal to the
  shell version by coincidence, separately owned.
  The stub's `lp_base_version()` returns
  `"0.1.0-stub"`, labelled as a stub.
- `LP_VIEWER_IDENTITY_FALLBACK_VERSION "2.0.0"` is
  the base login fallback, not a Linux release.
- README's release claim is honest: badge is dynamic
  and the pinned line says **none published yet**,
  consistent with pre-release `0.1.0`. No version
  number is claimed in README prose.

Absent, honestly: no AppStream metainfo (no
published release, so no release history to declare
and no component id invented), no CHANGELOG, no
CPack configuration. Those land with the first real
release, driven by the same canonical CMake version.

## Contract + harness

C ABI contract in `include/linkpoint_base.h`
(`lp_c452_version_constant/string/plan/compare`,
computed for real by the labelled stub; compare is
dotted-numeric with missing components = 0, invalid
input rejected). `tools/version_metadata_harness.cpp`
reads the real CMakeLists/main/SessionController/
Version.h/desktop/README from the repo root and pins
every finding above, including zero hardcoded copies
of the canonical literal in shell sources and the
absence of invented metainfo/CHANGELOG. Adding its
target moves the build manifest to 180 targets /
361 refs / 179 harness targets; the cycle-451
manifest harness pins were updated accordingly (its
C451 contract constants stay as the cycle-451
historical record).

## Pending (honest, not faked)

Qt 6 build (absent on VM) to compile the stamped
macro path for real; base `.so` link (no C ABI
export yet — contract only); first published release
(AppStream metainfo + CHANGELOG + packaging then);
live login leg against local OpenSim once linked.
Base untouched (U-67).
