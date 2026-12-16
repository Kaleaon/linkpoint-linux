# C643 — Qt render-attempt consumer wiring (Linux parameters)

Mirror cycle 643, 2026-12-15. Queued Qt consumer follow-up for the
c640 recovery / c641 durability / c642 gate policies. No new origin
landing; heads linux 5aba1552, Android 15918e72, Apple 6a2c9682,
mac 4d68d6ec, base f9daa792.

## Gaps fixed (real consumer, not duplicate policy)

1. `resolveRenderAttempt` returned `void`, swallowing
   `Action.proceedFallback` — the caller could never start the
   proven fallback attempt the gate had armed.
2. `beginRenderAttempt` returned `bool`, conflating refusal
   (duplicate / no session / Unavailable) with the marker-sync-
   failure fallback to proven.
3. `Gate::reset()` was never called: Unavailable refused every
   later begin forever, despite D-C642-4 naming new session /
   opt-in re-toggle as the reset path.
4. Banner was `qWarning`-only and the detail line still named the
   experimental engine after a fallback/unavailable verdict.
5. `setSurfaceAvailable(true)` bypassed the gate entirely.
6. The outcome `int` was cast unchecked.

## Decisions

- **D-C643-1 typed directive.** Begin/confirm/resolve return one
  `renderattemptconsumer::Directive`: Refused, StartExperimental,
  StartProven, StartProvenFallback,
  StartProvenAfterMarkerFailure, SurfaceReady,
  SurfaceReadyReduced, Unavailable, Cancelled. Refusal and
  fallback are never the same value.
- **D-C643-2 visible notice.** FallbackReduced, Unavailable,
  MarkerNotDurable and CancelledMarkerKept are typed `Notice`
  values with canonical source strings; `ViewportHostWidget`
  exposes `renderAttemptState` / `renderAttemptNotice`
  Q_PROPERTYs and the detail line renders the notice
  (retranslated via `lpTr`, never frozen) ahead of the
  engine-name line. qWarning remains the log, not the surface.
- **D-C643-3 reset triggers.** New session and opt-in re-toggle
  reset a terminal gate (never mid-flight, never touching the
  marker); session end alone does not reset, so a kept marker
  survives to next launch / explicit retry.
- **D-C643-4 surface gate.** `surfaceAvailable` may be true only
  with an active session AND a Ready/FallbackReduced gate;
  invalid outcome ints are refused before the gate is touched.

## Linux parameters

C++ Qt6 `ViewportHostWidget` is the single gate owner; QSettings
marker durability unchanged from c641; mouse + keyboard desktop
host, detail line word-wrapped. Translation of the shared
behaviour, never a copy of another shell.

## Pending (honest)

Qt6/moc compile and base linux .so are U-66 pending; nothing calls
begin/resolve yet — there is no Filament Vulkan surface, and
arming a marker without a native attempt would falsely revert the
opt-in next launch. Arm64 full-suite CI pending. #776 untouched.
