# C533 — Sit-latch clock, pause parity, handover coalescing (mirror cycle 533, Linux)

Target: Android PR #373 "Fix ViewerSession sit-latch clock,
pause parity, and handover coalescing", merge
ace173b6fdf450030344181aaa224c9b9b29e4ca, head
093e670a49468a7bbee5cf0b3c0767dc5b0edfed, base
5486102b2ab66db7e2cfcf6103d881f7788db06b (5 files +322/-62,
exact via PAT gh.py pulls/373 + files, GH_LIMIT=1000000
uppercase; ViewerSession.kt at merge for constants).
Credits c481 monotonic ping/pause, c424 network handover.
Base untouched (U-67); the sit/pause/handover state machines
are shared-core candidates for base commonMain when U-67
opens — noted only, no claim. Remainder: none of PR #373;
the full slice is mirrored as contract. Next queue #370.

## Contract (`include/linkpoint_linux/SitPauseHandover.h`, D-C533-1..7)

- **Monotonic sit deadlines:** stand/ground latches (600 ms),
  pending-sit grace (3000 ms), sit request (5000 ms) and
  autopilot sit (15000 ms) deadlines all read one monotonic
  domain, matching `agentUpdateDelayMs`. Optional deadlines
  with saturating addition replace origin's 0-sentinel
  (which covered only the latches and wraps near
  Long.MAX_VALUE). Wall clock is never an input.
- **Sit state machine:** request/autopilot/confirm/stand/
  ground transitions with origin constants; STAND_UP
  (0x10000) flag precedence over SIT_ON_GROUND (0x20000)
  while latches live; update cadence 100 active / 1000 idle
  / 2000 paused. `followOwnAvatar` reconciliation: confirmed
  pending clears latches per posture, grace expiry clears
  BOTH latches and adopts sim posture (the PR's ground-latch
  cleanup), no-pending clears the stale ground latch by the
  live-latch-implies-pending invariant, expired sit requests
  cancel walk-to-sit autopilot.
- **Pause parity:** background rebind preserves agentPaused
  on the same circuit (no reset); foreground rebind owes
  AgentResume between UseCircuitCode and AgentUpdate;
  foreground return outside CONNECTED keeps agentPaused so
  the resume is owed on reconnect; `syncOnConnected` on
  every RECONNECTING->CONNECTED (handover probe/retry,
  unresponsive recovery, incoming collector) resumes
  (foreground) or re-arms the 10 s timer (background).
  Reset is for NEW circuits only. Serial shared, pre-
  incremented, reset on teardown. Resume/pause owed flags
  clear only on caller-confirmed send.
- **Handover coalescing:** CONNECTED/RECONNECTING only;
  overlapping requests coalesce into a follow-up cycle on
  the newest interface, breaking the active 3000 ms probe
  wait early; answered-on-current-socket -> CONNECTED +
  pause sync; unanswered -> RECONNECTING + one retry;
  still unanswered -> escalate (teardown preserve voice,
  `HANDOVER_RECONNECT_ESCALATED`, "The simulator stopped
  responding"); disconnected/logging-out stops quietly.
  Follow-ups bounded at 4 consecutive cycles.
- **Rebind send order:** UseCircuitCode, AgentResume (if
  owed), AgentUpdate (effective flags), StartPingCheck,
  child AgentUpdate flags 0.

## Defects in origin not copied

1. Unbounded `while (handoverPending)` loop — a flapping
   interface starves escalation forever; capped at 4.
2. `syncAgentPauseOnConnected` clears `_agentPaused` before
   sending and `circuit?.send` silently drops the resume
   when the circuit is gone — parity lost with no record;
   here owed flags persist until confirmed sent.
3. Foreground rebind clears `_agentPaused` only if still
   foreground, but a background flip mid-send leaves paused
   true with no timer armed; here confirm re-arms.
4. Deadline arithmetic wraps near Long.MAX_VALUE and the
   0-sentinel guard covers only latches; saturating optional
   deadlines here.
5. Pause timer polls every 10–100 ms and probe polls 50 ms;
   shell uses one precise QTimer per deadline (c481).
6. `setForeground(true)` while RECONNECTING cancels the
   pause timer even if the reconnect then fails and the app
   stays backgrounded-but-foreground-flagged; the owed
   resume + sync-on-connected covers the reconnect path,
   and teardown resets — recorded, behaviour preserved
   where it is the PR's intent.

## Linux parameters

CLOCK_BOOTTIME monotonic source (includes suspend;
QElapsedTimer alone insufficient). Foreground = app Active
AND ≥1 visible non-minimised non-tray window; logind
PrepareForSleep/screen-lock = background. Handover trigger
= QNetworkInformation/NetworkManager interface change,
coalesced, never one probe per flap. Keyboard-first:
sit/stand keybinds unchanged, focus loss never stands the
avatar. AT-SPI announces paused/resumed/reconnecting. No
new XDG keys; pause/handover state is session-only and
never persisted or trusted on next login.

## Pending (honest, contract-only)

Qt6 session/circuit wiring, base linuxX64/linuxArm64 .so
C ABI export (U-67), and live-grid sit/pause/handover
verification (U-66) are pending. No parity claimed beyond
the contract + harness.
