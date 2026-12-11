# C451 — C449 redaction alignment + build-manifest harness

Mirror cycle 451 (Dec 11, 2026). Two bounded parts.
Linux translation stays C++ + Qt 6 / Filament Vulkan
parameters, contract-only: no Qt build or Qt surface
is claimed (Qt 6 is absent on this VM; the app target
stays guarded on `Qt6_FOUND AND LINKPOINT_BASE_DIR`).

## 1. Canonical password redaction (C449 alignment)

Supersession, exact via the PAT route: at Android
`5959400e1f409846bf418f3b11eb1c38b9743f84` both
shipped `McpPolicyController.summarizeArguments`
(any key containing `password`/`token`,
case-insensitive; other values `repr.take(48)`,
summary `take(160)`) and the E-test
`McpServerAndPolicyTest` used a star-mask — the
angle-bracket form cycle-449 Linux followed was a
display-redaction artifact, not a real divergence.

Android `ffc5db73fb9de2f0436be61c6483b0cb0ddedc07`
("fix(mcp): canonical [REDACTED] audit redaction",
mirror cycle 451) then harmonized BOTH MCP sides to
the house form `[REDACTED]` used by the
BugReportModels sanitizer and ErrorRecoveryManager
(`key=[REDACTED]`): code emits `[REDACTED]`, test
asserts the summary contains `password=[REDACTED]`
and never the secret.

Linux aligns to that canonical form, superseding
the star-mask this cycle first landed:
`lp_c449_audit_redact`, its string table, harness,
header comment, parameters doc, cycle 445's
`lp_mcp_summarize_entry` mirror, and
`lp_c451_redaction_canonical` all emit/expect
`password=[REDACTED]`. The harness cross-checks all
surfaces. The C450 build-manifest part is unchanged.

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

- D-C451-1: canonical redaction is `[REDACTED]`
  everywhere (Android ffc5db73 harmonization to the
  house form); no star-mask or angle-bracket form is
  kept for compatibility.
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
