# C637 — CI full-suite parameters (Linux)

Queued parity chunk (mirror cycle 637): the full-suite CI
step owed from cycles 635–636. CI built and ran one
harness (`build_manifest_harness`); the other 327 harness
targets had no CI evidence on either arch.

## Audit findings

- The labelled stub TU is 54,399 lines and takes ~47 s to
  compile (measured on this VM). Every harness target
  listed it in its own sources, so a naive full build
  recompiles it 328× per CI leg — hours, not minutes.
- File-reading harnesses resolve repo paths relative to
  the repo root; ctest's default working directory (the
  build dir) would fail them for the wrong reason.

## Landed

- `include/linkpoint_linux/CiTestEnvironmentPolicy.h`
  D-C637-1..4 (appended to the c635/c636 policy):
  - D-C637-1 every `*_harness` target is ctest-registered
    (`enable_testing` + `add_test` over
    `BUILDSYSTEM_TARGETS`); registered must equal harness
    count — subset/extra/zero are named verdicts.
  - D-C637-2 tests run with
    `WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}`.
  - D-C637-3 stub compiles once as OBJECT library
    `linkpoint_base_stub_obj`; all 328 harnesses link it,
    none lists the stub `.cpp` (manifest harness asserts
    exactly one stub-cpp listing and 328 link lines).
  - D-C637-4 CI builds all targets and runs
    `ctest --test-dir build --output-on-failure` on both
    matrix legs; no `--exclude-regex`, no `|| true`, no
    `continue-on-error`.
- `CMakeLists.txt`: stub OBJECT library, per-harness link
  lines, ctest registration. Manifest plan invariant
  updated to the new shape (include refs = targets+1,
  link refs = harnesses+1).
- `.github/workflows/ci.yml`: full build + ctest step on
  both legs (fresh env, fail-fast off unchanged).
- C637 ABI + stub (`lp_c637_cifullsuite_*`), checks in
  `build_manifest_harness`.

## Honest scope / pending

- Qt 6 / moc app compile and the base linux `.so` (U-66)
  remain pending; the full suite is Qt-free harness
  evidence against the labelled stub.
- arm64 full suite is not claimed proven until CI itself
  runs the arm64 leg.
