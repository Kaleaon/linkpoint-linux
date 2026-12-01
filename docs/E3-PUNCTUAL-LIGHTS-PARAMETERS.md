# E-3 punctual lights — Linux parameters

Mirror cycle 5 (Nov 30, 2026). Target: E-3 punctual (local) lights
(design §6), landed in Kaleaon/Linkpoint-Android main `e6774594`
(sessions 228/229/230): decode + nearby selection. No Filament
light entities yet on Android either — decode + selection only.

Source of truth (read-only): `core/.../scene/LightParams.kt` in the
Android trunk; the capture note
`~/workspace/goals/linkpoint-viewer-new-version-continual-development/hidden_files/punctual-lights-e3-s228.md`;
design §6 (NEW-VERSION-DESIGN.md), pinned official viewer `cf58687`.

## What the base gives the shell

`include/linkpoint_base.h` (E-3 section) declares the target
contract the base-side export must satisfy:

- `LpLightParams` — colour 4×U8 (linear, alpha = intensity — NO
  separate intensity field), radius / cutoff / falloff F32,
  clamped on receipt (radius 0/20, falloff 0/2, cutoff 0/180).
  Two default layers, do not conflate: constructor defaults
  (white, intensity 1, radius 10, falloff 0.75, cutoff 0) vs
  `LIGHT_DEFAULT_*` (radius 5, falloff 1, cutoff 0 — the
  Build-floater initial values).
- `LpLightImageParams` — projection-texture UUID + fov / focus /
  ambiance F32 (constructor default fov π/2). A light is a spot
  iff it has a projection texture.
- `lp_light_decode_params` / `lp_light_image_decode_params` —
  parse the 16-byte PARAMS_LIGHT (0x20) / 28-byte
  PARAMS_LIGHT_IMAGE (0x40) ExtraParams payloads. Wire order is
  colour, then radius, CUTOFF, falloff — not radius, falloff,
  cutoff. A malformed block (<16 / <28 bytes) is dropped, never
  fatal to the object update.
- `lp_light_is_light` / `lp_light_is_spotlight` — per-object
  queries against the scene store (`SimObject.isLight` /
  `isSpotlight`).
- `lp_nearby_lights_select` — the pure resolver
  (`calcNearbyLights`, `pipeline.cpp:10327`): intensity below
  0.001 excludes; selected lights score distance 0 (highest
  priority); otherwise `max(|pos − cam| − radius, 0)` with a
  moving light (ACTIVE drawable) getting a further
  `radius*0.25` shaved off that SURFACE distance. `maxDist` =
  `RenderFarClip` when deferred, else
  `min(RenderFarClip, LIGHT_MAX_RADIUS*4)`.
  `RenderLocalLightCount` below 1 → no lights. The 6-cap
  (`MAX_LOCAL_LIGHTS`) applies ONLY in non-deferred mode —
  deferred inserts EVERY in-range light and additionally
  batches the rest of `mLightSet` through the fullscreen
  multi-light passes (16 per draw).

## Traps NOT copied

- The 6-cap is non-deferred-only; deferred selection is
  uncapped (the first capture's "only the 6 closest are kept"
  was wrong).
- `radius ≤ 0` does NOT exclude a light (no radius check
  exists; a radius-0 light is just far).
- `mCutoff` is packed/stored but has NO renderer caller — the
  forward path hard-codes SpotCutoff 90; the rendered cone
  comes from the projection texture / FOV, not `mCutoff`.

## Deliberately NOT declared (next chunks, not this one)

- No Filament light-entity / spot-projection / multi-light
  batching / spot-shadow-map symbol: decode + selection only.
- No `PARAMS_REFLECTION_PROBE` (0x90) symbol: reflection probes
  are a separate future gap, not E-3.

## Fade hysteresis (mirror cycle 12 — LAND CODE)

`LIGHT_FADE_TIME = 0.2f` (`lllightconstants.h:32`) — pinned
Nov 30, 2026 from official viewer main (`pipeline.cpp` blob
`686638a0` `calcNearbyLights` `:5565` + `setupHWLights` fade
`:5876-5892`, `pipeline.h` blob `c0513063` `Light` struct
`:836-859`). First shell implementation anywhere in Linkpoint:
iOS `NearbyLightFader` (`Linkpoint/LightFade.swift`, Apple cycle
6; vectors V1–V6 in `docs/E3-PUNCTUAL-LIGHTS-IOS.md`,
verified by transliteration). This section is the Linux C ABI
translation of that same model — same constants, same phases,
same vectors.

The model, verbatim from that source (do NOT "simplify" it):

- `fade` is a TIME in seconds, not 0...1: >= 0 fading IN
  (visibility 0 → 1 as fade goes 0 → 0.2), < 0 fading OUT
  (visibility 1 → 0 as fade goes −0 → −0.2). New lights enter
  at fade 0: invisible on their first frame, fully visible
  0.2 s later.
- UPDATE (per frame, before FIND/INSERT): drop a light whose
  fade is <= −0.2 (fully faded out); a light still in range
  (dist < maxDistance) with fade < 0 reverses — fade += 0.2, so
  a 0.75-visible light stays 0.75 visible but fades back in; a
  light out of range with fade >= 0.2 (was fully visible) flips
  to −0.0001, else if fade >= 0 it flips by fade −= 0.2.
- FIND: new in-range lights enter at fade 0; non-deferred keeps
  the 6 closest new lights.
- INSERT: deferred inserts every new light; non-deferred inserts
  while the set has < 6, else a newcomer closer than the
  farthest marks the farthest to fade out with the same reverse
  rule — and is NOT inserted that frame. It joins once the
  farthest has fully faded out and dropped, so a swap takes
  ~0.4 s end to end (0.2 out + 0.2 in). This deferred swap IS
  the hysteresis; do not "fix" it into an instant replacement.
- TICK (per frame, `setupHWLights`, after selection): fade <
  0.2 advances by the frame interval (`gFrameIntervalSeconds`)
  — fade += dt fading in, fade −= dt fading out — and
  visibility is fade / 0.2 (in) or 1 + fade / 0.2 (out),
  clamped 0...1; fade >= 0.2 is fully visible with no tick.
  The rendered colour is multiplied by visibility (colour
  alpha = intensity, so intensity fades too).
- The stored fade may overshoot 0.2 by one frame interval in
  floating point (12 × 1/60 ≈ 0.199999… < 0.2, so one extra
  tick lands at ≈ 0.2167) — no visible effect, since
  visibility is 1 once fade >= 0.2; the viewer (F32) has the
  same artifact.

`localLightCount` below 1 — DELIBERATE DEVIATION, recorded:
the viewer returns early from `calcNearbyLights` and leaves a
STALE set behind (its `setupHWLights` would still light
them). This contract CLEARS the fade set and returns no
lights instead — turning lights off must turn them off, not
freeze them. Same rule as the iOS shell; do NOT "fix" it back
to the viewer's stale set silently.

NOT modelled (same as the iOS shell — no such data reaches
the registry yet): avatar too complex / muted / too slow;
attachments when `sRenderAttachedLights` is false, and HUD
attachments; a drawable losing its LIGHT state is the shell
analogue `lp_light_fade_forget` (object killed, or its update
carried no PARAMS_LIGHT block).

## Fade test vectors (ported from iOS V1–V6)

Camera at origin, farClip 512 (deferred) unless noted, light
radius 10 / intensity 1, dt = 1/60. `tools/light_fade_harness.cpp`
ports them; the pure-visibility numbers (V1–V3) are checked
against the stub (pure math); the stateful vectors (V4–V6)
are real-.so checks, recorded in the harness header comment.

- V1 fade-in: one light at x=15 (distance 5). Frame 1: not
  shown (visibility 0). Frame 2: 0.0833. Frame 12: 0.9167.
  Frame 13: 1.0 — fully visible 12 frames after arrival.
- V2 fade-out: light fully visible, then moves to x=600.
  Frame 1 out of range: visibility 0.9995 (fade −0.0001).
  Frame 12: 0.0828. Frame 13: dropped (fade −0.2001 <= −0.2).
  Twelve fading frames, dropped on the thirteenth.
- V3 reversal preserves visibility: a light at fade 0.15
  (visibility 0.75) leaving range flips to fade −0.05 —
  visibility 1 + (−0.05/0.2) = 0.75, unchanged, now falling.
- V4 non-deferred replacement: 6 settled lights (distances
  10…60), a 7th arrives at distance 15. Frame 1: the 7th is
  NOT inserted; the farthest (distance 60) is marked to fade
  out (fade −0.0001). Frames 2–12: the old 6 still shown, the
  7th waiting. Frame 13: the farthest drops, the 7th joins at
  fade 0 (not shown — visibility 0). Frame 14: the 7th shown,
  closest first (visibility 0.0833). First visible frame is
  13 frames after arrival; full brightness 12 frames after that.
- V5 selected light at x=600 stays: distance 0, fades in and
  never fades out (fully visible after 13 frames).
- V6 intensity gate: a settled light dimmed to intensity
  0.0005 fades out exactly like an out-of-range light (first
  dim frame visibility 0.9995).

## Linux parameters (fade consumption — specified, not built)

- The renderer calls `lp_light_fade_nearby` once per rendered
  frame (the iOS `NearbyLightFader.update` analogue): candidates
  from the scene store, camera position, farClip, deferred
  flag, and the frame interval (the `gFrameIntervalSeconds`
  analogue — the Qt 6 render loop's measured dt; there is no
  default, because a guessed clock would silently mistime
  every fade).
- Per returned `LpFadedNearbyLight`, the Filament light intensity
  is the params colour/intensity ALREADY multiplied by
  visibility — the shell applies no second multiplier. Colour
  alpha = intensity, so intensity fades with the colour.
- The fade set is owned per session: created on login,
  `lp_light_fade_reset` on region change, destroyed on logout.
  `lp_light_fade_forget` runs when an object is killed or its
  update carried no PARAMS_LIGHT block.
- Status-bar diagnostics (when the renderer exists): shown
  light count + the dimmest visibility, so a stuck fade is
  visible without a debugger. No Preferences knob for fade
  time: 0.2 s is the viewer's pinned constant, not a setting.
- Keyboard-first Linux parameters still apply to any future
  light UI (Tab/Enter/Esc); config under
  `~/.config/linkpoint/` (XDG); password never stored.

## Linux parameters (Filament consumption — specified, not built)

The Filament/Vulkan 3D view does not exist yet on Linux; this
section is the consumption spec the renderer implements when
it lands, taken from the corrected §6 rules:

- Per nearby light, bind `gDeferredSpotLightProgram` if a spot
  else `gDeferredLightProgram`; uniforms: colour (linear,
  alpha = intensity), falloff = `getLightFalloff(0.5)` (the
  deferred ×0.5), size = radius × 1.5 (deferred; forward × 1.0).
- Attenuation (`calcLegacyDistanceAttenuation`,
  `deferredUtil.glsl:173`): `dist_atten = 1 − clamp((distance +
  falloff) / (1 + falloff), 0, 1)`, squared, ×2.0, where
  distance is the NORMALISED distance (`lightDist / size`).
- PBR intensity: `spot_atten × dist_atten × lightColour × 3.0`
  (`pbrCalcPointLightOrSpotLight`, `deferredUtil:1016`); the
  legacy point-light path uses ×3.25 (`pointLightF:197`).
  `spot_atten = spot²` where `spot = max(dot(−ld, lv),
  is_pointlight)`.
- `sceneLightStrength` does NOT scale punctual lights: it
  divides only the forward backlight (`sumLightsSpecularV:47`).
- Order per frame: `renderGeomDeferred` →
  `renderGeomPostDeferred` (calcNearbyLights, setupHWLights) →
  `renderDeferredLighting` (sun first, then local lights,
  projectors, fullscreen lights); punctual lights are additive
  passes on the G-buffer after the sun. Only spots interact
  with shadows (2 spot shadow maps, gated by
  `RenderShadowDetail > 1`); point lights are unshadowed.
- Forward path (`setupHWLights`, `pipeline.cpp:10692`): light
  0 sun/moon, 1 backlight, 2–7 = `mNearbyLights`; adjusted
  radius = radius × (1.5 deferred, 1.0 forward); deferred
  linear = `3×(1+falloff×2)/adjusted_radius`, quadratic =
  `falloff+1`; non-deferred quadratic = 0; spots get
  SpotDirection (0,0,−1) rotated by the prim quaternion,
  SpotCutoff 90, SpotExponent 2; points SpotExponent 0,
  SpotCutoff 180, specular (0,0,1,0) ("blue specular" hack).

## Linux shell behaviour

- No Preferences page yet for punctual lights: there is nothing
  user-facing to configure in this chunk (the viewer's
  `RenderLocalLightCount` default 256 is the candidate gate;
  the shell exposes no knob for it yet — a future Preferences →
  Graphics page may, once the renderer consumes the lights).
- Lights arrive through ObjectUpdate ExtraParams, decoded by
  the base into the scene store; the shell reads them only via
  `lp_light_is_light` / `lp_light_is_spotlight` /
  `lp_nearby_lights_select`. The shell never re-implements the
  decode or the selection.
- Selection is read once per frame (when the renderer exists);
  the shell must not cache the selection across frames — fade
  state will live in the base, not the shell.
- Keyboard-first Linux parameters still apply to any future
  light UI (Tab/Enter/Esc); config under
  `~/.config/linkpoint/` (XDG); password never stored.

## Verification

`tools/e3_light_harness.cpp` (non-Qt, g++): every call fails
honestly vs the stub (`base_not_linked`) while proving the
header / request / link shape. Re-run the login + animesh +
E-1 + macro harnesses after the stub change — still
`base_not_linked`, surfaces unbroken. The live E-3 leg (day
cycle irrelevant here; scripted ObjectUpdate traffic with
0x20/0x40 ExtraParams, clamp + gate + priority + moving-bonus
+ 6-cap rules, spot vs point) waits on the base `.so` link +
  the Filament 3D view. OpenSim sends no PARAMS_LIGHT in
  normal traffic — the live leg needs scripted traffic.

`tools/light_fade_harness.cpp` (mirror cycle 12, non-Qt, g++):
the fade surface. The pure-visibility numbers (V1–V3) are
checked against the stub, which computes the pure formula;
every stateful call fails honestly vs the stub
(`base_not_linked`, create returns NULL). The stateful
vectors (V4 swap timing, V5 selected-light, V6 intensity
gate) are real-.so checks, recorded in the harness header
comment. Re-run ALL prior harnesses after the stub change —
still `base_not_linked`, surfaces unbroken.

## Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM).
- Base `.so` link (the base exports no C ABI yet; base-seed
  untouched this cycle — U-62 in flight there, flag-blocked).
- Live E-3 leg (see Verification above).
- Live fade leg (V1–V6 frame-by-frame against the real `.so` +
  scripted traffic): waits on the base `.so` link + the
  Filament 3D view. The fade registry is EMPTY until the base
  E-3 port lands (the base's ObjectDecoder still SKIPS the
  0x20/0x40 payloads — presence only).
- Filament light entities + spot projection + fullscreen
  multi-light batching + spot shadow maps: renderer remainder,
  specified above, not built.
