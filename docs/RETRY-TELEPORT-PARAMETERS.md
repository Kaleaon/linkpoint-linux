# Retry-Teleport Race Hardening — Linux Parameters

Mirror cycle 15 (Dec 1, 2026). Source of truth: Android sessions
236/237, landed Linkpoint-Android remote main `37e6d3af`
(capture note:
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/retry-teleport-race-s236.md`).
Contract: `include/linkpoint_base.h` (§ Teleport-attempt epoch
guard). Harness: `tools/teleport_harness.cpp`.

## 1. What landed in the trunk

A teleport-attempt **epoch guard** — session-state determinism
only. It does not change what the grid sees, and the async
teleport path itself is unchanged.

- `ViewerSession.teleportAttemptIds` (`AtomicLong`) +
  `nextTeleportAttemptId()`; every `TeleportSessionState` is
  stamped with the `attemptId` its attempt started under
  (`Models.kt`: `attemptId: Long = 0`, 0 = unstamped legacy).
- `failTeleportSession(reason, attemptId = null)`: when an
  attempt id is given, the failure applies ONLY while it is
  still the current attempt — a stale attempt's async failure
  can neither clobber a newer retry's session nor resurrect
  a session teardown already cleared. Callers without an id
  (message handlers, timeouts) keep the legacy unguarded
  behaviour, including fabricating a FAILED state when no
  session exists.
- `retryTeleport()`: fails SYNCHRONOUSLY when disconnected
  instead of launching an async attempt that throws at
  `requireConnected()` before doing any work and fails the
  freshly-started INITIATING session before the caller can
  observe it (the s203 flake, once under ~94% CPU
  contention). No coroutine is launched on that path, so the
  post-call state is deterministic. The home branch is
  covered by the same path — `teleportHome()`'s own
  `requireConnected()` no longer escapes into the UI caller.
  On the connected path the retry captures the new attempt's
  id and passes it to the catch's `failTeleportSession` —
  `teleport()` itself already fails under its own attempt id,
  so the catch only fires when it throws before starting
  (e.g. a logout raced the retry).
- `teleport(regionName, …)`: captures the attempt id from
  `startTeleportSession` and passes it to both lookup-failure
  `failTeleportSession` calls, so a lookup failure cannot
  clobber a newer retry's session if one started while the
  lookup was in flight.
- Tests: `TeleportSessionLifecycleTest` 5/5 (was 3). The two
  new tests pin the fix (see §5).

## 2. C-ABI surface (contract)

Declared in `include/linkpoint_base.h`. Session-global
convention (no session handle, like `lp_camera_floater_pose_json`).

- `LpTeleportPhase`: `INITIATING 0, CONTACTING 1, PREPARING 2,
  ARRIVING 3, COMPLETED 4, FAILED 5, CANCELLED 6` — the
  `Models.kt TeleportPhase` order.
- `LpTeleportSessionState`: `active`, `destination[256]`,
  `region_name[256]`, `phase`, `step_percent`, `status_text[256]`,
  `error[256]`, `attempt_id` (`int64_t`), `started_at`,
  `completed_at` (0 = not completed). Strings NUL-terminated.
- `lp_teleport_next_attempt_id(void)` → `int64_t`: mints the
  next epoch id (`incrementAndGet`). This ADVANCES the
  counter — it is a diagnostic, not a peek. The shell must
  not call it to observe the current id; ids need only be
  monotonic and unique, never gapless, so a minted-but-unused
  id is harmless, but a caller that mints one and then starts
  an attempt will see a HIGHER stamp. Returns the minted id
  (>= 1), or -1 when the base is not linked.
- `lp_teleport_session(LpTeleportSessionState* out)` → `int`:
  0 + fill when a session exists, non-zero when there is no
  session or the base is not linked. The session is cleared
  ~500 ms after completion and immediately by cancel — a
  non-zero return after a teardown is the honest answer.
- `lp_teleport_attempt_id(void)` → `int64_t`: the current
  session's attempt id, or -1 when there is no session / the
  base is not linked. 0 = unstamped (legacy). A caller that
  reads -1 must NOT guess an id.
- `lp_teleport_fail_session(const char* reason, int64_t
  attempt_id)` → `int`: `attempt_id >= 0` is guarded (applies
  only while the current session's id still matches);
  `LP_TELEPORT_ATTEMPT_UNGUARDED` (-1) is the legacy
  unguarded path. Returns 0 when the call reached the base
  (a guarded no-op still returns 0 — the guard was
  evaluated; read the session to observe whether it
  applied), non-zero when the base is not linked. NULL
  `reason` is an empty reason, not a crash.
- `lp_teleport_retry(void)` → `int`: 0 when the call
  completed deterministically (retry launched, or the
  synchronous disconnected-fail applied), non-zero when the
  base is not linked. A retry with no current session is a
  no-op returning 0. NO exception is thrown into the caller
  on any path; read the session afterwards to observe
  INITIATING (launched) or FAILED + "Not connected to
  Second Life" (disconnected).
- `lp_teleport(const char* region_name, float x, float y,
  float z)` → `int`: 0 when the lookup + request started,
  non-zero when the base is not linked or the name is
  NULL/empty. `x`/`y`/`z` default to 128/128/30 in the base
  when the caller passes 0 for all three. Lookup failures
  are reported via the session (guarded by this call's
  attempt id), never via this return code. Grid-visible
  traffic is unchanged (MapNameRequest, 15 s timeout, then
  TeleportLocationRequest with the region handle).

Deliberately NOT declared: `lp_teleport_home` (the retry
home branch is internal to `lp_teleport_retry`);
`lp_teleport_cancel` (teardown rule pinned by the harness
reference model; the overlay Cancel button is follow-up);
no TeleportStart / TeleportProgress / TeleportFailed
message-handler symbol (base-internal; the shell's
observable end is `lp_teleport_session`); no UI / renderer
symbol (the guard is session-state determinism, not a
view); no back-off / retry-count symbol (the failed-map
retry has no back-off — trunk honest limit, carried).

## 3. Linux parameters (Qt 6 consumption)

- **Overlay**: the teleport progress overlay is a resizable
  child window of the main window (same pattern as the
  camera floater / LOD debug overlay). It displays the
  session read via `lp_teleport_session`: destination,
  phase, step percent, status text, error. It NEVER
  recomputes session state in the shell — display only.
- **Keyboard-first**: the overlay's Retry action is
  reachable by Tab and activated by Enter; Esc cancels the
  overlay's focus (it does NOT cancel the teleport — the
  cancel call is follow-up, §2). The teleport dialog's
  region-name field accepts Enter to start
  (`lp_teleport`).
- **Retry button**: enabled whenever a session exists in
  phase FAILED (or INITIATING, while a retry is legitimate).
  Pressing it calls `lp_teleport_retry()` and then re-reads
  the session: INITIATING means the retry launched, FAILED
  + "Not connected to Second Life" means the shell is
  disconnected and the button must show that state — the
  button must NOT spin waiting for async work, because the
  disconnected path launches none.
- **Attempt id in diagnostics**: the status bar / log may
  show the current attempt id (`lp_teleport_attempt_id`)
  alongside the phase, so a stale-failure no-op is visible
  in diagnostics as "guarded failure ignored (attempt N
  != current M)". Never show a raw attempt id as a user-facing
  number — it is a diagnostic, not a teleport code.
- **XDG config**: no new config key this chunk. The last
  teleport destination is NOT persisted by this contract
  (the trunk keeps it in-session only); do not invent a
  `~/.config/linkpoint/` teleport-history file here.
- **No renderer work**: the guard touches no Filament
  entity, no 3D view state, no region switch. The region
  switch on arrival is the existing teleport path, unchanged.

## 4. Traps pinned

- The epoch counter is base-internal and monotonic — never
  reset it, never reuse an id, never mint one shell-side
  (except through the diagnostic call, which advances it).
- A guarded failure on a stale id is a silent no-op BY
  DESIGN, not an error to surface or retry.
- The disconnected retry path launches NO coroutine: a
  caller must not wait, poll, or time out for async work
  that will never come. The state after the call returns
  IS the state.
- `teleport()` failing under its own attempt id means the
  retry catch is pre-start-only — do not "fix" it into a
  second failure path.
- The unguarded path keeps its legacy fabricate-on-null
  behaviour for message handlers and timeouts — do not
  "fix" that either; the R-T2 vector pins both halves.
- The home branch goes through `lp_teleport_retry`, never
  through a direct home call — the direct call would throw
  `requireConnected()` out into the UI caller.
- The guard does not change what the grid sees: a retry
  still sends a fresh TeleportLocationRequest (or a fresh
  TeleportHome). Do not claim a retry is "free" or
  deduplicated server-side.

## 5. Test vectors (from TeleportSessionLifecycleTest)

Reproduced in `tools/teleport_harness.cpp` against an
in-harness reference model (the stub has no session state);
the live legs run the same vectors against the real `.so`.

- **R-T1** `staleAttemptFailureDoesNotClobberNewerSession`:
  start "First Target" (id 1), start "Second Target"
  (id 2 > 1), fail("stale lookup failed", id 1) → still
  "Second Target", INITIATING, no error; fail("current
  lookup failed", id 2) → "Second Target", FAILED, error
  "current lookup failed".
- **R-T2** `guardedFailureDoesNotResurrectClearedSession`:
  start "Gone Target", cancel → no session; fail("late
  lookup failure", id) → still no session; unguarded
  fail("message handler failure") → FAILED state fabricated
  (legacy, pinned).
- **R-T3** `retryTeleportOnDisconnectedSessionFailsSynchronously`:
  start "Retry Target", unguarded fail("Connection lost") →
  FAILED; retry while disconnected → still "Retry Target",
  FAILED, error "Not connected to Second Life"; a second
  observation shows the same state (no async work launched).
- **R-T4** (legacy path): unguarded fail on a live session
  lands (message handlers / timeouts unchanged).
- **R-T5** (monotonicity): attempt ids strictly increase
  across starts (1 < 2 < 3 in the model).

## 6. Verification (this cycle)

- `teleport_harness` compiles clean (`g++ -std=c++17
  -Wall -Wextra`, zero warnings) and runs: all 32 stub
  checks pass (every call fails honestly vs the stub;
  R-T1/R-T2/R-T3/R-T4/R-T5 vectors pass against the
  reference model). Local OpenSim answers on
  `http://127.0.0.1:9000/` (HTTP 404 on `/` = grid
  listening). `/tmp` harness binaries removed.
- All thirteen prior harnesses re-run after the stub
  change, still `base_not_linked` as expected (see
  `docs/VERIFICATION.md` cycle-15 record).

## 7. Not verified (pending, labelled in code and docs)

- **Qt 6 build** (teleport overlay + Retry button): no Qt 6
  on this VM.
- **Base `.so` link**: the base exports no C ABI yet (no
  @CName exports, no `.so`) — the header is a documented
  target contract the base-side export must satisfy.
- **Live teleport leg** (R-T1/R-T2/R-T3 against a live
  session + the grid-visible traffic check): waits on the
  `.so` link + a live session vs the local OpenSim. No live
  teleport is claimed.
- **Disk**: 54 GB free at cycle close — BELOW the 55 GB
  floor. Nothing was downloaded this cycle; source-only
  work, `/tmp` harness binaries removed.
