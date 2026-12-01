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

- Fade hysteresis (`LIGHT_FADE_TIME` fade in/out + the
  already-nearby preference): needs frame state the trunk does
  not model yet. Recorded as the next E-3 chunk.
- No Filament light-entity / spot-projection / multi-light
  batching / spot-shadow-map symbol: decode + selection only.
- No `PARAMS_REFLECTION_PROBE` (0x90) symbol: reflection probes
  are a separate future gap, not E-3.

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

## Pending (honest, not faked)

- Qt 6 build (no Qt 6 on this VM).
- Base `.so` link (the base exports no C ABI yet; base-seed
  untouched this cycle — U-60 in flight there, flag-blocked).
- Live E-3 leg (see Verification above).
- Fade hysteresis + Filament light entities + spot projection
  + fullscreen multi-light batching + spot shadow maps:
  renderer remainder, specified above, not built.
