# C644 — Render-attempt surface lifecycle (Linux parameters)

Mirror cycle 644, 2026-12-15. Queued parity Qt/.so/arm64 CI;
surface-lifecycle follow-up to the c643 consumer. Linux head
d3f2bc6c, suite 59828/328, ctest 328/328.

## Gaps fixed (real consumer, not duplicate policy)

1. `SurfaceReady`/`SurfaceReadyReduced` never set
   `surfaceAvailable` — a second caller step could be
   forgotten or desync against the gate.
2. An accepted begin from Ready left `surfaceAvailable`
   true while Armed — a phantom surface during native
   re-creation, detail line cleared over any notice.
3. Reset paths (new session / opt-in re-toggle) mutated
   gate state with no `renderAttemptStateChanged` NOTIFY,
   and a Ready→Idle reset left the surface claimed,
   breaking the c643 surface-gate invariant.
4. Marker-clear sync failure was `qWarning`-only — the
   kept marker would falsely revert the opt-in next
   launch with nothing visible.
5. `ResetTrigger::ExplicitRetry` had no Qt consumer.

## Decisions

- **D-C644-1 atomic surface.** `surfaceAvailable` is
  written only by the gate transitions: accepted begin
  clears it, resolve sets it exactly for
  SurfaceReady/SurfaceReadyReduced with a live session
  (a Ready verdict after session end resurrects
  nothing), reset/session-end/opt-in-toggle clear it.
  Invariant: surface ⇒ session + Ready/FallbackReduced.
- **D-C644-2 notify plan.** Every gate mutation emits
  NOTIFY for exactly the properties that changed
  (state/in-flight/surface/notice) via one
  `notifyPlan(before, after)` — no silent change, no
  redundant emission.
- **D-C644-3 typed marker-clear notice.**
  `Notice::MarkerClearNotDurable` (canonical source,
  retranslated in the detail line) outranks the resolve
  notice when a requested clear did not sync.
- **D-C644-4 explicit retry.** `retryRenderAttempt()`
  is allowed only from Unavailable/Cancelled with a
  live session and nothing in flight; it resets the
  gate, clears surface/notice, never touches the
  marker, and returns `Directive::RetryArmed` (9) vs
  `Refused`. Native start stays the surface site's
  begin.

## Linux parameters

C++ Qt6 `ViewportHostWidget` remains the single gate
owner; QSettings marker durability unchanged from
c641; mouse + keyboard desktop host. Translation of
the shared behaviour, never a copy of another shell.

## Pending (honest)

Qt6/moc compile and base linux .so are U-66 pending;
nothing calls begin/resolve/retry yet — there is no
Filament Vulkan surface, and arming a marker without
a native attempt would falsely revert the opt-in next
launch. Arm64 full-suite CI pending. #776 untouched.
