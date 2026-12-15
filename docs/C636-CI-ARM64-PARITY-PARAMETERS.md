# C636 — CI arm64 parity parameters (Linux)

Queued parity chunk (mirror cycle 636): the arm64 CI leg
owed from cycle 635. c635 landed explicit tested arch +
fresh never-cached environment, but only the x86_64 leg
existed — arm64 / base linuxArm64 was named in policy and
CMake yet never exercised, and the workflow hardcoded the
x86_64 Qt multiarch triplet.

## Landed

- `include/linkpoint_linux/CiTestEnvironmentPolicy.h`
  D-C636-1..4 (matrix-leg contract appended to the c635
  policy, same header):
  - D-C636-1 both legs explicit matrix entries
    (`x86_64`/linuxX64 and `arm64`/linuxArm64); neither
    inferred; single-leg is not full parity
    (`ciMatrixParity636` needs both, distinct arches).
  - D-C636-2 fresh, never cache-restored environment per
    leg; `fail-fast: false` so one arch failing does not
    cancel the other leg's evidence.
  - D-C636-3 per-arch Qt CMake triplet
    (`x86_64-linux-gnu` / `aarch64-linux-gnu`) and host
    uname spelling (`x86_64` / `aarch64`) verified before
    tests; wrong-arch values are named mismatches.
  - D-C636-4 runner must match tested arch exactly
    (`ubuntu-24.04` / `ubuntu-24.04-arm`); unknown or
    swapped runners refused.
- `.github/workflows/ci.yml` is now a two-leg matrix with
  per-leg runner / Qt dir / host uname, host-arch check
  before install, fresh apt Qt per leg, no cache step.
- C636 ABI + stub (`lp_c636_ciarm64_*`), checks in
  `build_manifest_harness`.

## Honest scope / pending

- Qt 6 / moc app compile and the base linux `.so` (U-66)
  remain pending on both legs; CI builds the Qt-free
  harness leg only.
- arm64 is not claimed proven until CI itself runs the
  new leg; this cycle lands the contract + workflow.
- Full-suite CI step still owed (harness leg only).
