# C481 — Monotonic circuit pings + AgentPause (Linux)

Mirror cycle 481. Target: Android PR #233, merge
`164de5e84c78736d0624bc073993885ecad51ae3`, head
`203e0da701bb3c1ee709469abb50d9e06d312171`, 6 files
+850/-148, read exact via PAT `gh.py` GET
pulls/233/files (GH_LIMIT large, uppercase) plus
ViewerSession.kt at head for companion constants
(AGENT_UPDATE_IDLE 1000, ACTIVE 100, silence 60000,
watchdog 5000).

## Android semantics (exact, pinned in header)

- Monotonic clock everywhere deadlines live (circuit
  ping/resend/pending, media cooldown, teleport,
  children settle, rebind probe, event-queue age,
  map-block window, latches, watchdog); wall clock
  only for login timestamp. ViewerHost injects
  `SystemClock::elapsedRealtime` (includes sleep).
- Circuit: ping interval 5000, silence default
  2×interval = 10000, probe timeout 5000, max 3
  unanswered, ack flush 200, resend 1000×5,
  soTimeout 500. Probes (StartPingCheck, id
  pre-increment &0xFF, oldestUnacked) at silence
  +10s/+15s/+20s; timeout emitted once at +25s.
  Any valid datagram from the sim resets anchor/
  unanswered/timedOut; CompletePingCheck RTT gated
  on awaiting+id match; sim StartPingCheck answered
  with CompletePingCheck echo.
- Watchdog (5000 tick, 60000 silence): recover when
  CONNECTED and (current circuit ping-timed-out via
  conflated identity signal OR silence >60000).
- AgentPause Low 78 / AgentResume Low 79, reliable,
  body agent+session UUIDs + SerialNum u32 (36 B),
  shared serial pre-increments (1, 2, …), teardown
  resets serial. Background ≥10000 ms while CONNECTED
  sends AgentPause once, idle AgentUpdate 1000→2000;
  foreground return cancels pending timer, or if
  paused sends AgentResume + AgentUpdate at once.
  Active cadence 100 (control/autopilot/latch) wins
  even when paused. Reset points: login, teleport
  start/completion, rebind, teardown (reschedule
  variants pinned in header).

## Linux translation (never Android lifecycle)

- Clock: `CLOCK_BOOTTIME` (includes suspend — the
  elapsedRealtime analogue). `QElapsedTimer`/
  CLOCK_MONOTONIC excludes suspend and is not
  sufficient alone. Suspend counts toward ping/
  pause deadlines; on resume re-evaluate at once.
- Foreground is multi-window: `applicationState()
  == Active` AND ≥1 window visible, not minimised,
  not hidden-to-tray (c426), exposed. All windows
  minimised/occluded/tray, app inactive, screen
  locked, or logind PrepareForSleep = background.
  Wayland occlusion is compositor-dependent —
  visibility/expose events only, never assumed.
- One app-wide session; single precise QTimer armed
  to next deadline (200 ms maintenance tick for
  ping/ack/resend, pause deadline), no polling.
  AT-SPI announces paused/resumed. Filament/Vulkan
  presentation pauses in tray; session/keepalive
  continue.
- Defects not copied (D-C481-6): silent paused-clear
  on reset without AgentResume (Linux tracks
  simPaused and resumes), disconnected foreground
  return losing pause state, wrong-id
  CompletePingCheck resetting counters, 10–100 ms
  pause polling, double foreground forwarding,
  maxMissedPings overriding maxUnansweredPings,
  active cadence overriding paused.

## Verification

`tools/monotonic_ping_pause_harness.cpp`: 136/136
[ok]. Contract-only honestly: no session/circuit Qt
surface in src/, no Qt6 on this VM, base .so pending
(U-67). Pending: Qt applicationState/window/logind
wiring, live ping/AgentPause leg (OpenSim 9000).
PR #292 still queued.
