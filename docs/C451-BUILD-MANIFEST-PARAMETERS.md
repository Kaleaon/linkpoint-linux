# C451 — C449 redaction alignment + build-manifest harness

Mirror cycle 451 (Dec 11, 2026). Two bounded parts.
Linux translation stays C++ + Qt 6 / Filament Vulkan
parameters, contract-only: no Qt build or Qt surface
is claimed (Qt 6 is absent on this VM; the app target
stays guarded on `Qt6_FOUND AND LINKPOINT_BASE_DIR`).

## 1. Canonical password redaction (C449 alignment)

Exact strings extracted via the PAT route at Android
`5959400e1f409846bf418f3b11eb1c38b9743f84`:

- Shipped code, `core/.../mcp/McpPolicyController.kt`
  `summarizeArguments`: any key containing `password`
  or `token` (case-insensitive) is summarised as
  `***`; other values are `repr.take(48)`; the joined
  summary is `take(160)`. This is what shipped audit
  logs contain.
- E-test, `core/src/test/.../McpServerAndPolicyTest.kt`:
  asserts the audit summary does NOT contain the
  secret and DOES contain `password=***`.

Code and test agree: the canonical form is `***`.
Cycle 449 Linux had followed a misread form in
`lp_c449_audit_redact`, its string table, harness,
header comment, and parameters doc. All five now
emit/expect `password=***`, consistent with shipped
logs and with cycle 445's `lp_mcp_summarize_entry`.
`lp_c451_redaction_canonical` pins the form and the
new harness cross-checks all three surfaces.

## 2. Build-manifest harness (C450 audit, landed)

Cycle 450's audit was clean but its landing was
blocked by an execution-risk flag; it lands here as
`tools/build_manifest_harness.cpp` checks, computed
against the real manifest read from the repo root:

- Sole `CMakeLists.txt` in the tree (root).
- Cycle-450 audit numbers: 178 `add_executable`
  targets, all unique, 357 target refs
  (178 add + 178 `target_include_directories` +
  1 `target_link_libraries`). With this harness's
  own target added: 179 targets, 359 refs,
  178 harness targets + 1 Qt app target (`linkpoint`).
- Every target is unique, has exactly one include
  ref, and every listed `.cpp`/`.h` source exists.
- Every harness target lists its own
  `tools/<name>.cpp` plus the labelled stub
  `tools/linkpoint_base_stub.cpp`; every
  `tools/*_harness.cpp` file has a target.
- `CMAKE_AUTOMOC ON`; the two Q_OBJECT headers
  (`include/linkpoint_linux/LoginDialog.h`,
  `include/linkpoint_linux/SessionController.h`) are
  now listed in the app target's sources so AUTOMOC
  sees them, and each app `.cpp` includes its header.
- Pinned parameters: CMake ≥ 3.21, project
  `linkpoint-linux VERSION 0.1.0 LANGUAGES CXX`,
  C++17 required, Qt6 Widgets+Concurrent, app links
  `Qt6::Widgets`, `Qt6::Concurrent`, and the base
  `liblinkpoint_base.so` — all behind the honest
  Qt/base guard, labelled pending.

## Decisions

- D-C451-1: canonical redaction is `***` everywhere;
  no second form is kept for compatibility, because
  shipped logs never contained the other form.
- D-C451-2: Q_OBJECT headers are listed as app
  sources (standard AUTOMOC practice); this is a
  manifest correctness fix, not a Qt build claim.
- D-C451-3: manifest counts are pinned including
  this harness's own target, so the next added
  harness must update the pins deliberately.

## Pending / catch-up

Qt 6 build (absent on VM); base .so link (no C ABI
export yet); live Qt app configure/link/run on a
machine with Qt 6 + the base export. Base untouched
(U-67).
