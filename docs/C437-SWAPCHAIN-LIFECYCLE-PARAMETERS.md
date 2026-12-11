# C437 — Bounded SwapChain teardown + beginFrame gating (Linux parameters)

Mirror cycle 437, Dec 10, 2026. Target: Android PR #81, merge
`9737634631e44c7aa0b0292ea4123ee982c18e0c` (parents `ea44e024` +
`f60f3415`, 3 files +638/−179), fixing issue 36: an ANR in
`WorldRenderer.surfaceDestroyed`. Shell-only on Android
(`SwapChainLifecycleCoordinator.kt` +161 new, `WorldRenderer.kt`
+209/−179, `SwapChainLifecycleTest.kt` +268); zero core/base.
Base untouched (U-67).

**Contract-only on Linux, labelled honestly:** `src/` has no Qt
renderer surface yet (LoginDialog / SessionController / main only),
so there is no QWindow, no Filament Engine and no Vulkan swapchain
to wire. This cycle lands the exact lifecycle contract as a C ABI
model (`lp_swapchain_*` in `include/linkpoint_base.h`, computed for
real by the stub) plus this parameters doc. Qt wiring is catch-up
for when the renderer shell exists (D-C437-1: no Qt, Filament,
Vulkan, thread or timer verb is declared).

## The Android contract, exact

`Engine.destroySwapChain(sc)` internally calls an unbounded
`flushAndWait()`. If the Filament backend thread is stalled,
`surfaceDestroyed` on the main thread blocks past Android's 5 s
input ANR threshold. The coordinator probes
`engine.flushAndWait(timeoutNanos)` first:

- Budgets: surface-destroy flush **1,200,000,000 ns**, probe flush
  **2,000,000 ns**, deferred-retry delay **50 ms** (all injectable
  constructor parameters; defaults above).
- `windowSwapChain` / `headlessSwapChain` are cleared **before**
  any retire attempt, so no later frame can target a retiring
  chain. `onSurfaceDestroyed` with none active returns `true`
  with no flush.
- Retire: if `pendingDestroy` is empty **and** the bounded flush
  succeeds, destroy synchronously (`true`). Otherwise queue FIFO
  in `pendingDestroy`, schedule the single-flight retry, return
  `false`. Filament's `createSwapChain(Surface)` retains an
  `ANativeWindow` reference until `destroySwapChain` runs, so the
  deferred destroy is native-safe.
- `drainPending(timeout = probe)`: clears `drainScheduled` first;
  empty → 0 (no flush, no cancel call); probe flush fails →
  reschedule, 0; succeeds → destroy **all** pending FIFO, cancel
  the scheduled retry, return the count.
- `onSurfaceCreated(create)`: retire headless (probe budget),
  retire any previous window chain (destroy budget — duplicate
  `surfaceCreated` without a destroy is handled), opportunistically
  `drainPending(probe)` if anything is pending, then create and
  store the new window chain.
- `ensureHeadlessSwapChain(create)`: `null` without invoking the
  creator while a window chain is active; returns the existing
  headless chain without re-creating; otherwise creates lazily
  (1×1, flags 0 on Android) and a failed creation (`null`) leaves
  it unset for a later retry.
- `retireHeadlessSwapChain()`: none → `true`, no flush; otherwise
  clear then retire at the probe budget.
- `destroyAll()`: cancel retry, clear the scheduled flag, destroy
  headless, then window, then pending FIFO. No flush of its own —
  the caller (`WorldRenderer.destroy()`) flushes first.
- Threading: every call on the Filament engine thread (Android
  main thread); no synchronisation anywhere.

WorldRenderer wiring:

- The deferred drain is a main-`Handler` runnable that no-ops when
  `destroyed`; scheduling removes pending callbacks then
  `postDelayed(50 ms)`; cancelling removes callbacks.
- `attach(sv)`: removes the callback from a *different* previous
  surface before assigning; display update + vsync-dirty as before.
- `surfaceCreated`: ignored entirely when destroyed **or the
  surface is invalid**; otherwise resets the warmup clock, creates
  via the coordinator, resets applied frame rate, vsync-dirty.
- `surfaceDestroyed`: early-return when destroyed; resets applied
  frame rate, delegates to the coordinator, resets the warmup
  clock. It no longer eagerly creates a headless chain during
  teardown — headless creation is lazy in `doFrame`.
- `doFrame`: returns before posting the next callback when
  `!started || destroyed`; posts the callback, drains pending
  destructions first (probe budget) if any, then:
  - No window chain + background warmup on + battery saver off:
    `ensureHeadlessSwapChain { runCatching { createSwapChain(1,1,0) } }`;
    when the warmup interval is due, `beginFrame(headless)` gates
    everything — dt (first 0.05 s, else clamp 0–0.25 s), warmup /
    last-frame timestamps and `update()` inside try, `endFrame()`
    in finally. A refused `beginFrame` consumes nothing and the
    warmup retries next frame.
  - No window chain + warmup off/saver on + headless exists:
    `retireHeadlessSwapChain()`.
  - Window chain: `beginFrame(sc, frameTimeNanos)` now gates
    `update()` + all render passes (cubemap / stereo / mono+HUD),
    with `endFrame()` in finally; `lastRenderedFrameNanos`, dt
    (first 0.016 s, else clamp 0–0.1 s) and `lastFrame` are only
    set inside a successful begin; `frames++` and the frame
    governor record only on success. On refusal nothing is
    enqueued onto the backed-up command stream; if vsync is
    ADAPTIVE, battery saver is off and no cubemap override is set,
    `vsyncController.recordFrameHealth(true)` reports the GPU
    backpressure (vsync-dirty if it returns true). The fps window
    bookkeeping still runs either way; `workStartNs` is taken
    before `beginFrame`.
- `destroy()`: idempotent; sets `destroyed`, detaches the
  `SurfaceHolder.Callback` from `attachedSurface` and nulls it,
  and `swapChainCoordinator.destroyAll()` replaces the two direct
  `engine.destroySwapChain` calls, still before view/scene/
  renderer/camera destruction.

## Divergences / quirks pinned (D-C437-2…8)

- **D-C437-2** — retire only flushes when `pendingDestroy` is
  empty. With anything already pending, a retiring chain queues
  behind with **no flush attempt at all**, even if the backend
  has since drained; reclamation waits for the retry/`doFrame`
  drain. This bounds `surfaceCreated` too: a queued headless
  retire makes the previous-window retire queue flush-free.
- **D-C437-3** — `drainPending` on an empty queue clears
  `drainScheduled` but does **not** call `cancelDeferredDrain`;
  a queued retry runnable may still fire once and no-op.
- **D-C437-4** — no try/catch in the coordinator: a create throw
  after the retirements leaves `windowSwapChain` null (the shell
  does not catch it either); a destroy throw would abort a drain
  mid-FIFO with the remainder still queued and the cancel call
  skipped.
- **D-C437-5** — `destroyAll` performs no flush itself and calls
  cancel even when nothing is pending/active; second calls are
  harmless no-ops apart from the extra cancel.
- **D-C437-6** — `beginFrame=false` skips update/render/governor/
  `frames++`, but the fps window and the adaptive-vsync health
  report still run; headless timestamps are not consumed on a
  refused begin.
- **D-C437-7** — no eager headless creation in `surfaceDestroyed`
  (lazy in `doFrame` only); invalid-surface `surfaceCreated` is
  ignored rather than creating a chain on a dead surface.
- **D-C437-8** — callback hygiene: `attach` unregisters from a
  different previous surface; `destroy()` unregisters and nulls
  before teardown. (The headless-before-window order inside
  `destroyAll` is unobservable through the public operations —
  both active at once cannot occur — but is mirrored in code.)

## Linux translation (Qt 6 parameters, never a copy)

- Surface analogue: a `QWindow` (or `QWidget` with a native
  window) hosting the Filament Vulkan swapchain. Expose
  (`QExposeEvent` / visibility change), platform-surface
  about-to-be-destroyed (`QEvent::PlatformSurface`), hide, and
  resize-driven swapchain recreation map onto
  surfaceCreated/surfaceDestroyed; a resize that recreates the
  swapchain goes through the same retire-then-create path as a
  duplicate `surfaceCreated`.
- The GUI thread is the engine thread: coordinator calls, the
  bounded `flushAndWait` probe and `destroySwapChain` all happen
  there, never on a worker. The deferred retry is a single-shot
  `QTimer` (50 ms) on that thread; scheduling stops/restarts it,
  cancelling stops it, and the timeout slot no-ops once the
  renderer is destroyed.
- Native lifetime: the `QWindow` and its platform surface must
  stay alive until a deferred `destroySwapChain` has run — the
  Linux analogue of the retained `ANativeWindow`. Hiding or
  unexposing must not destroy the native window out from under a
  pending chain; final window destruction waits for `destroyAll`
  (after a full flush) in the renderer's teardown, before the
  Filament view/scene/renderer/engine are destroyed.
- The 1.2 s destroy budget is kept as-is: on Linux there is no
  5 s ANR, but the same bound keeps window close / workspace
  switch / compositor surface loss from freezing the GUI thread
  behind a stalled Vulkan backend; the 2 ms probe + 50 ms retry
  cadence is unchanged.
- Headless warmup: a 1×1 headless swapchain while the window is
  hidden/unexposed, only when background warmup is enabled and
  power saving is off, gated by `beginFrame` exactly as above.
- `beginFrame` gating is platform-identical Filament behaviour:
  update/render/governor/frame-count only inside a successful
  begin, `endFrame` in a finally-equivalent (RAII guard), and
  backpressure reported to the adaptive vsync controller under
  the same three conditions.

## Verification

`tools/swapchain_lifecycle_harness.cpp` replays the Android test
vectors (sync destroy, stalled defer + retry, rapid FIFO,
duplicate created, headless lifecycle, destroyAll, budget bounds)
plus the D-C437-2…8 quirks, custom budgets, create-throw,
20-deep FIFO, exhaustive shell-step flag combinations, dt rules,
constants and strings against the stub model. Counts and the
full-suite total are recorded in `docs/VERIFICATION.md`.

PENDING (honest, not faked): Qt 6 build (no Qt 6 on this VM);
base .so link (no C ABI export yet — contract only); Qt
QWindow/QTimer/Filament wiring of the coordinator; live
hide/expose/resize + stalled-backend leg on Linux hardware.
