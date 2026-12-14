# C580 — Terrain snap for grounded avatars (Linux parameters)

Mirror cycle 580. Origin: Android PR #588, merge `507f9c0c`
"Snap grounded avatars to terrain surface in LocalWorldSession"
(2 files, +176/-24). Contract: `include/linkpoint_linux/TerrainSnap.h`
(D-C580-1..8), harness `tools/terrain_snap_harness.cpp`.
Qt6 wiring + base linux `.so` (U-66) pending — contract-only, labelled.

## Origin semantics

- `wasGrounded = state.grounded && !input.fly`, captured before
  tangent-plane movement; groundedness is never recomputed from
  post-move altitude (the old `altitude <= 0.001` test cleared
  grounded on downhill steps, ~0.31 s airborne flicker at
  60–120 FPS, dropped jump taps).
- Grounded, no jump/fly: position projected radially onto the
  terrain surface (`dir * (radius + heightAt(dir))` at the
  post-tangent direction), radial velocity 0, no gravity.
- Jump only from `wasGrounded`: underground (uphill) position
  clamped to the surface first, then `JUMP_SPEED` 4.5; gravity
  (9.81) applies the same tick.
- Fly: never grounded, radial velocity `jump ? 14.0*0.6 : 0`,
  no gravity; underground clamp still runs so flying along
  terrain never clips, but landing never sets grounded.
  Disabling fly mid-air falls under gravity — no snap.
- Airborne landing: clamp to surface, grounded only when
  `radialVel <= 0 && !fly`; rising into a slope clamps
  position but stays airborne.
- Constants: walk 6.0, fly 14.0, jump 4.5, gravity 9.81,
  radius default 64.0, dt clamped [0, 0.1], dt 0 no-op,
  camPitch [-1.4, 1.4]. f64 world positions.

## Linux expression

- Qt6 desktop: WASD/arrows move, Space jump (tap honoured on
  slopes), F fly toggle, mouse-look yaw/pitch; keybinds in
  XDG config (`~/.config/linkpoint/`).
- HUD grounded/altitude readout from `state.grounded` with no
  downhill flicker; AT-SPI polite announce on
  grounded↔airborne transitions only, never per tick.
- Fixed-step accumulator feeds clamped dt; window resize/DPI
  never changes movement semantics.
- Filament on Vulkan: f64 world position converted
  camera-relative f32 at upload.
- Offline Worlds (Track B) only — no SL protocol surface,
  nothing invented.

## Defects not copied

Altitude-recomputed groundedness; NaN dt/input passthrough
(Linux contract rejects non-finite, tick no-ops); fly landing
setting grounded; rising-slope stick.
