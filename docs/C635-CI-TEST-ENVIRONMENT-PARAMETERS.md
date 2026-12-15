# C635 — CI test environment parameters (Linux)

Mirror cycle 635, Dec 15, 2026. Origin: Android
`7cfb4851..8003e9d5`, two commits (2 files, +19/-21, read
exact via the PAT compare with `GH_LIMIT=10000000`, uppercase
method).

## Origin contract

- `1420010c` — AGP 9.5's managed-device setup task queries
  the unset `testedAbi` provider and dies with
  `MissingValueException` before the emulator starts (Publish
  #588–#590). Fix: pin `testedAbi = "x86_64"` explicitly.
- `8003e9d5` — Publish #586 (cache miss, fresh sdkmanager
  install) passed instrumentation; #588–#591 (cache hit on
  the ATD system image) all died in
  `:app:pixel6Api34AtdSetup`. Fix: install the image fresh
  via sdkmanager every run, never restore it from
  actions/cache; verify `package.xml` and
  `source.properties`; a symlinked image dir is removed.

## Linux audit (before this cycle)

No CI existed at all (no `.github/`), the tested
architecture was nowhere explicit (the base
linuxX64/linuxArm64 split was unnamed at configure time, so
a wrong-arch Qt or base `.so` would surface only as a
link/load failure), and nothing forbade cache-restoring a
Qt/toolchain/base-`.so` tree and testing it as if fresh —
the restored-image failure class Android just paid four
Publish runs for.

## Landed (Linux parameters: C++ + Qt 6, Filament on Vulkan,
## over the base linuxX64/linuxArm64 .so C ABI)

- `include/linkpoint_linux/CiTestEnvironmentPolicy.h` — pure
  policy, contract D-C635-1..4 in its header comment:
  - D-C635-1 tested arch explicit (`x86_64` = base
    linuxX64, `arm64` = base linuxArm64); unset/unknown/
    mismatched is a named failure before any test, never
    an unset-provider crash; host spellings (`amd64`,
    `aarch64`) are refused, not guessed.
  - D-C635-2 Qt/toolchain/base-`.so` environment installed
    fresh every CI run, never cache-restored; a cache hit
    on the environment is a policy violation.
  - D-C635-3 fresh install verified in order (dir exists,
    not a symlink, metadata present — Qt6 CMake package
    config is the `package.xml`/`source.properties`
    analogue) before tests run.
  - D-C635-4 stale-removal/install failure never swallowed
    and never installed over. Origin defect not copied:
    Android's `sudo rm -rf … || true` fallback can leave a
    partial image and install over it silently.
- `.github/workflows/ci.yml` — first Linux CI: ubuntu-24.04,
  `LINKPOINT_TESTED_ARCH=x86_64`, fresh
  `apt-get install cmake g++ qt6-base-dev` (no cache step
  anywhere), environment verified (dir, non-symlink,
  `Qt6Config.cmake` + `Qt6ConfigVersion.cmake`), configure
  with `-DLINKPOINT_CI_TEST=ON`, build + run
  `build_manifest_harness`. Honest scope: Qt-free harness
  leg against the labelled stub only.
- `CMakeLists.txt` — `LINKPOINT_CI_TEST` option +
  `LINKPOINT_TESTED_ARCH` cache var; in CI, unset/unknown/
  host-mismatched arch is a configure `FATAL_ERROR` naming
  the problem; local non-CI configure unchanged. Header
  listed in the app sources.
- C635 ABI + stub (`lp_c635_cienv_*`), checks in
  `build_manifest_harness` (including pinning the workflow
  itself: explicit arch, fresh install, no cache step, no
  swallowed failure).

## Pending / catch-up (labelled, not claimed)

Qt 6 / moc compile of the app target and the base linux
`.so` (U-66) remain pending — CI installs Qt fresh but the
app target still cannot link without the base `.so`, so CI
claims the harness leg only. The arm64/linuxArm64 CI leg
does not exist yet (policy supports it; no arm runner leg
landed). Full 328-harness suite is not yet a CI step (each
harness compiles the stub; the local suite reuses one stub
object). #776 untouched.
