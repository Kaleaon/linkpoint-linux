# C628 — Filament handle lifecycles + FOV resize (Linux parameters)

Origin: Android PR #549, merge
`0a17ce48ccac7998d80c49af864cbc4cf469cc62`, head
`829014612aeb40e7c8ae4283316baaf8e745f884`, base
`a6065da315cb75387a526aff4abe1f833c416ad8`, 7 files
+374/−62 (exact via PAT `gh.py pulls/549+files`,
`GH_LIMIT=1000000`, uppercase GET). Camera-bookmark
was already closed on Linux in cycle 525, so #549
was the next un-done queued parity item.

Contract: `include/linkpoint_linux/FilamentHandleLifecycle.h`
(D-C628-1..6), harness
`tools/filament_handle_lifecycle_harness.cpp`, C628
ABI + stub. Qt-free contract only.

## Linux translation (desktop mouse/keyboard)

- Single skybox owner: the reflections manager owns
  the world skybox across initial-flat → cubemap →
  uninstalled-flat; the Qt6/Filament-Vulkan renderer
  keeps no second field. Flat `setColor` goes through
  `activeSkybox` only while no cubemap is installed.
- `attachToScene` gating: environment updates (1 Hz),
  dynamic-sky toggles and uninstall pass
  `!studioBackdrop.overridesWorldSky`, so a Studio
  backdrop in a resizable desktop window is never
  overwritten by background environment sync.
  Ownership still transfers; old skybox destroyed
  after adoption; retired texture flushed by
  `destroyRetired` after water/IBL consumers switch
  (credits c575 retired-skybox).
- Studio leave restores `scene.skybox = activeSkybox`
  before destroying the studio skybox; teardown
  nulls `scene.skybox` before destroying it. The
  scene never points at a destroyed handle.
- Refraction: `view.renderTarget = null` first in
  destroyTarget, then render target, colour, depth —
  covers Qt surface resize and destroy, idempotent.
- Water geometry: allocate/upload replacement, rebind
  via `setGeometryAt`, adopt, then destroy old
  buffers. Failure destroys only the new buffers;
  the old stay bound. Missing renderable instance
  defers with a retry flag instead of diverging
  positions from buffers (origin defects not copied,
  listed in the header).
- Resize: `surfaceChanged` applies the current
  `fovDegrees` (never hardcoded 60), aspect from the
  new Qt viewport size, `lastAppliedFov` synced
  immediately. Custom FOV survives window resizes
  and monitor moves; non-finite/out-of-range FOV is
  sanitized to [10,150] (default 60) and
  non-positive sizes are ignored.

## Pending (honest, not faked)

Qt6/Filament-Vulkan wiring of these orderings in
`src/`, live skybox/refraction/water swap proof, and
the base linux `.so` seam are U-66 pending. This
cycle lands the contract + harness only.
