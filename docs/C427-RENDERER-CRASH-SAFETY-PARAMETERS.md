# C427 — Renderer crash-safety (Linux parameters)

Mirror cycle 427, sub-chunk B only of Android
`e2584fd5bd8072965afb53e2838e0ac2734b96fa` (parent
`7b35f59ee3dd881ab19b18f7879ecd5896a5373d`). Sub-chunk A
(background session) landed cycle 426; sub-chunk C (#55
SafeListItem rows) is a separate target, not here. B hunks
read exact via the PAT route: `Materials.kt` +45/-23,
`WorldRenderer.kt` +48, `SharedRenderResourcePool.kt`
+14/-1, `AutoBugReporter.kt` +5, the `ViewerHost.kt`
region-distinct hunk, `FilamentRendererSafetyTest.kt`
+55/-2, `SharedRenderResourcePoolTest.kt` +10.

## Pins (verbatim from B)

- **#71 refused material destroy re-queues.** Per retired
  item: native handle 0 purges tracking without a destroy
  and without counting as reclaimed; a handle still in the
  active set stays retired; otherwise the native destroy
  runs and only on success is the item removed, its
  tracking purged (retired lit/lit-masked/unlit/unlit-blend
  sets plus texture-binding entries for that exact
  instance, empty entries dropped) and the reclaimed count
  incremented. A refused destroy — Filament's
  `destroyMaterialInstance` throwing because the instance
  is still bound to a renderable the active-set scan
  missed — keeps the item retired with tracking intact
  for a later pass. It never crashes the frame. The
  refusal warning (`LinkpointMaterials`, "Retired
  MaterialInstance still in use; keeping it retired for a
  later pass") logs once per Materials instance. Inside
  the destroy, a handle that has become 0 skips the native
  call and still reports success.
- **#51 camera-inside-alpha glass hide.** An object hides
  only when it is not an avatar/attachment
  (`ownerAvatarLocalId != null || isSelfAvatar ||
  isBodyAttachment || isSelfAttachment`), has at least one
  face, every face shader path is `prim_blend` or
  `hidden`, at least one face is `prim_blend`, and the eye
  transformed into oriented bounds —
  `Quat(-x,-y,-z,w).rotate(eye - center)` — lies within
  `halfExtents + 0.05` on every axis. Opaque rooms and
  mixed opaque+blend objects never hide. The scene entity
  is removed/re-added only on a hide-state change, so
  exiting the glass restores it exactly once.
- **VRAM budget heap cap (#37/#44/#50).**
  `effectiveVramBudgetMb(requested, maxHeapBytes)` =
  `clamp(requested, 64, 1024)` capped at
  `max((maxHeapBytes / MiB * 2 / 5), 64)` — 40% of the
  heap, truncating integer arithmetic, 64 MB floor.
  Android vectors: 256 MB on a 256 MB heap → 102; 256 on
  1024 → 256; 64 on 128 → 64; 4096 on 8192 → 1024. The
  effective value feeds the standing split: texture cap
  `clamp(mb/2, 32, 256)` MiB, geometry cap
  `clamp(mb/3, 32, 192)` MiB.
- **#50 breadcrumb dedupe.** `recordBreadcrumb` sanitizes,
  caps the message at 240, then suppresses a consecutive
  duplicate (same category and same sanitized/capped
  message as the ring's last entry) before the 60-entry
  ring eviction. Non-consecutive repeats still record; a
  suppressed duplicate neither evicts nor appends. The
  region breadcrumb keys `distinctUntilChanged` on
  `(handle, name)` only — position is not in the key, so
  the ~1 s position sync no longer re-fires "Entered
  region …". A changed pair with a non-blank name updates
  the last-known region and records category `region`;
  null region or null/blank name records nothing.

## Linux translation (never an Android copy)

- Filament on Vulkan in the desktop Qt process. `src/`
  has only LoginDialog/SessionController/main — no
  renderer, material, resource-pool, or breadcrumb
  surface yet — so this lands as C ABI contract + harness
  vectors, honestly labelled (D-C427-1). Qt/Filament
  wiring is catch-up, not faked.
- The 40% cap basis on Linux is the process-memory budget
  the caller supplies, because the shared pools are
  process-RAM resident exactly as Android's are
  heap-resident. It is never the Vulkan device-local heap
  size: sizing a RAM pool from GPU VRAM would inflate the
  budget past system memory (D-C427-4). The standing
  `lp_render_pool_update_vram_budget` has no heap input,
  so wiring must feed it the effective MB from this
  contract, not the raw settings value.
- Material retirement, glass hide, and breadcrumb state
  are desktop-process state: no Android lifecycle, no
  touch parameters, no per-frame C ABI crossing implied —
  the resolvers are pure decisions the renderer applies
  locally when it exists.

## Decisions

- D-C427-1: contract + vectors only; no renderer/session/
  socket verb declared, wiring is catch-up.
- D-C427-2: a refused native destroy is a re-queue, never
  a crash; tracking purge runs only for items actually
  leaving retirement; stale (handle 0) purge is not
  counted as reclaimed.
- D-C427-3: glass hide is oriented-bounds + all-blend
  only; opaque rooms, mixed objects, hidden-only objects,
  and avatars/attachments stay visible.
- D-C427-4: VRAM cap basis is process memory, never
  Vulkan device-local heap (see above).
- D-C427-5: breadcrumb dedupe is consecutive-only, after
  sanitize + 240 cap; region key is (handle, name), no
  position.
- D-C427-6: forward/back untouched; no protocol behaviour
  invented; sub-chunk C (#55) excluded.

## Verification

`tools/renderer_crash_safety_harness.cpp` (pure resolvers
computed for real by the stub) covers the retire
decision matrix incl. the Android #71 refused-then-
detached vector, destroy-attempt and once-only log,
avatar exemption, the Android #51 glass vectors plus
margin boundaries and rotated oriented bounds, visibility
transitions, the Android VRAM vectors plus truncation/
floor edges and the texture/geometry split, breadcrumb
suppression and ring behaviour, and region
(handle, name) distinctness. Full-suite counts are
recorded in `docs/VERIFICATION.md`. Pending: Qt 6 build
(no Qt 6 on this VM), base `.so` link, Filament/Qt
renderer wiring, live leg (glass-sheet hide/restore,
refused-destroy re-queue, VRAM cap, breadcrumb ring)
against a real region.
