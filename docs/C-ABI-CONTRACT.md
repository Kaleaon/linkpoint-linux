# C ABI contract — status

## What exists
- `include/linkpoint_base.h`: the full login/session surface the Linux
  shell calls, declared in the exact terms of linkpoint-base
  `commonMain` `LoginClient` / `LoginRequest` / `LoginResult`
  (base v0.1.0). The shell code in `src/` calls exactly these
  signatures and no others.
- `tools/login_harness.cpp`: builds the real `LpLoginRequest` and
  calls `lp_login` / `lp_logout`; links and runs against the stub.
- `tools/linkpoint_base_stub.cpp`: labelled stub, always fails with
  `base_not_linked`. Link-check only; never ships, never logs in.

## What does NOT exist yet (blockers, owned elsewhere)
1. **Base-side `@CName` exports.** linkpoint-base declares the
   `linuxX64()` target and its shared sources were compile-verified
   for linuxX64 on Nov 28, 2026, but no exported C ABI surface exists
   yet — no generated header, no `liblinkpoint-base.so`. The export is
   base-side work (WORK-QUEUE, owned by the base sessions). This repo
   must not add it: the base-seed is under a U-58 lock this cycle and
   the repo rule forbids landing base code anywhere but linkpoint-base.
   Until it lands, the real `.so` link is **pending**, and the Qt app
   target in `CMakeLists.txt` stays unconfigured by design.
2. **Qt 6 on this VM.** No Qt 6 installed (no `qmake6`, no Qt6 CMake
   packages, Nov 30, 2026). No download: disk is at the 55 GB floor.
   On a dev machine: `apt install qt6-base-dev` (or the distro
   equivalent), then the Qt target configures. Qt build proof is
   **pending**, honestly labelled — no Qt compile has been run.
3. **Live login proof.** The local OpenSim answers at
   `http://127.0.0.1:9000/` (HTTP 404 on `/`, Nov 30, 2026 — a grid
   server, not a web page; the 404 proves something is listening).
   A real login against it waits on (1): the harness against the real
   `.so` with `LINKPOINT_GRID=local`. No live-socket MockGrid tests —
   excluded in this sandbox by rule.

## What WAS verified this cycle (Nov 30, 2026)
- `login_harness` compiles with the system g++ and runs against the
  stub, reporting `base_not_linked` as designed (see run log in
  `docs/VERIFICATION.md`).
- The base login parameter logic the shell relies on (`parseName`,
  `hashPassword`, `normalizeStart`, `buildParams`) was compiled for
  linuxX64 with the local kotlinc-native 2.4.21 and run green — see
  `docs/VERIFICATION.md`. That proves the wire values the shell will
  send are the base's own values, built for this target.
- Disk stayed at/above the 55 GB floor throughout; nothing was
  downloaded, cloned or installed.
