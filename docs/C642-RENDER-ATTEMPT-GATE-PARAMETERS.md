# C642 — Render-attempt gate (Linux parameters)

Origin: Apple `46409616..829cad70` (1 commit, exact via PAT
compare): Swift type-checker-timeout split of the Docked
area-search toolbar and the AssetBlacklist body, behaviour,
keys and ids preserved. Trivial — nothing to mirror. This leg
advances the queued Qt consumer follow-up for the c640/c641
render-attempt recovery/durability policies.

Translation (Linux desktop: C++ Qt6, QSettings, Filament
Vulkan experimental opt-in over linkpoint-base linuxX64/
linuxArm64 .so C ABI, mouse + keyboard multi-window).
Gaps found in the c640/c641 consumer, all fixed:

- D-C642-1 single flight: `RenderAttemptGatePolicy.h` is the
  one owner of attempt state. Begin is accepted only from
  Idle/Ready/FallbackReduced/Cancelled with an active
  session; a duplicate begin (second window, surface
  recreate) is refused with no marker write, and a stray
  resolve outside an armed attempt clears nothing.
- D-C642-2 two-phase begin: experimental begin writes +
  syncs the marker (D-C641-3) and native creation proceeds
  only on `confirmBegin` with a durable sync. Sync failure
  blocks the attempt, removes the in-memory marker so a
  later unrelated QSettings sync cannot persist it, and
  falls back to the proven engine with a banner. Proven
  begin never writes a marker.
- D-C642-3 fallback keeps marker: c640 `planInitResult`
  cleared the marker on proven failure even when proven was
  the fallback from a failed experimental attempt. Now
  experimental handled failure moves to ArmedFallback with
  the marker still armed; fallback success clears + syncs
  (FallbackReduced, banner); fallback failure is
  Unavailable with the marker kept armed so the next launch
  reverts the opt-in (the iOS c641 both-fail rule).
  Proven-only failure is Unavailable with no marker.
  Cancellation keeps an experimental marker.
- D-C642-4 mid-flight switches defer: opt-in off or session
  end during an attempt never clears the marker (main
  previously cleared it immediately, unmarking native
  creation in flight). The opt-in value still persists +
  syncs; at resolve a pending opt-in-off clears the marker
  in the terminal action. Begin from Unavailable is refused
  until reset, so a both-failed launch cannot retry-loop.

Qt consumer: `ViewportHostWidget` owns the gate, exposes
`renderAttemptInFlight` (Q_PROPERTY + NOTIFY), and provides
`beginRenderAttempt()` / `resolveRenderAttempt(outcome)`
for the future Filament Vulkan surface creation; main's
opt-in toggle defers the marker clear while an attempt is
in flight. Nothing calls begin/resolve yet — no Filament
Vulkan surface or base .so exists (U-66), and arming a
marker with no native attempt would falsely revert the
opt-in next launch. Qt6/moc + base linux .so U-66 pending,
arm64 CI pending, #776 untouched.
