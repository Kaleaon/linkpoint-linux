# Linux parameters for the E-1 sun/moon light shell side

Target contract for the E-1 light shell remainder, written against
Kaleaon/Linkpoint-Android main `5ae59cff` (sessions 225/226/227) and
design §6 (all-effects audit, spec-capture pinned official viewer
`cf58687`). The base side is DONE in the Android trunk and
read-only; this document is what the Linux shell must do once the
base `.so` lands. Nothing here is implemented yet — the C ABI
declarations live in `include/linkpoint_base.h` (§ Sun/moon light)
and the harness `tools/e1_light_harness.cpp` proves only the
header/request shape against the labelled stub. No scene is lit by
this cycle.

## What the base already owns (do not re-implement)

- The up-body rule (`SkyState.lightDiffuse` / `lightDirection`,
  `Environment.kt`, `Env.sample`): sun diffuse when the sun is up,
  moon diffuse when the moon is up, **black (0,0,0) when neither is
  up**; `lightDirection` is **(0,0,-1) when neither is up** (viewer
  `getLightDirection` else-branch, `llsettingssky.cpp:1352-1367`;
  `getLightDiffuse` `:1369-1384`; `setupHWLights` Light0 black,
  `pipeline.cpp:5812-5819`). The pre-E-1 trunk fed the 0.001× moon
  diffuse in the neither-up window — nearly black but not black.
  That is the bug E-1 fixed; the shell must never reintroduce it
  (no 0.001 fallback, no below-horizon moon direction).
- The feed: `EnvironmentRenderer` sets `lighting.lightColor` +
  water `uLightColor` from `st.lightDiffuse` and
  `lighting.lightDir` + water `uLightDir` from `st.lightDirection`.
  The shell's job is the same feed, expressed in Filament terms
  (below) — the rule itself lives in the base and is never
  recomputed in the shell.
- Moon diffuse is attenuated sunlight × `moonBrightness`
  (`moonBrightness` 0.001 when the moon is down); moon ambient is
  the constant `(0.66, 0.66, 1.2) × 0.0125`. The moon is a scalar
  brightness — there is no moon phase.

## The 3.0f intensity is not a gap

The fixed 3.0f sun intensity matches the official viewer's
non-classic ×3.0 (`deferredUtil.glsl:615`, `sunlit * 3.0 * scol`).
The shell must NOT expose it as a user setting, must NOT scale it
down at night, and must NOT "fix" it. It arrives in
`LpEnvLightState.sun_intensity` as a constant so the shell can
assert it, not so the shell can tune it.

## sceneLightStrength — backlight only

`RenderSunDynamicRange` gives 3.5 with the sun overhead and 1.5 at
night (`llsettingsvo.cpp:674-676`; member default 3.0f,
`llsettingsvo.h:119`). As actually consumed at `cf58687`, it
divides **only the forward backlight** (`sumLightsSpecularV:47`) —
it scales neither the sun nor deferred punctual lights, and the
C++ comment's "divisor for local lights" intent is not realized in
the deferred PBR code. Linux rule: apply
`lp_env_scene_light_strength` **only** to the avatar backlight
(the Filament fill light opposite the key light, magnitude 0.1 by
day / 0.08 by night, colour = complement of the sun/moon diffuse,
`setupAvatarLights` `:5449`, magnitudes
`BACKLIGHT_DAY/NIGHT_MAGNITUDE_OBJECT` 0.1/0.08, `gAvatarBacklight`
default false — so the backlight is OFF unless the user enables
it). Never divide the key directional light by it; never divide
punctual lights by it.

## Filament consumption (when the 3D view lands)

- Per frame, call `lp_env_light_state` once and feed the snapshot
  to the Filament view: one `DirectionalLight` entity whose
  direction is `light_direction` and whose colour × intensity is
  `light_diffuse × 3.0f` (`sun_intensity`). There is NO second
  directional light — sun and moon share the one light, exactly as
  the viewer has one light direction (`getLightDirection`).
- The water material takes `uLightColor = light_diffuse` and
  `uLightDir = light_direction` from the same snapshot (separate
  symbol `lp_env_water_light_color` for the colour binding, so a
  future base divergence has somewhere to land — the values are
  identical today).
- The sample is a snapshot: re-read it every frame, never cache it
  across environment changes (region change, day-cycle step,
  parcel environment change). A stale sample lights the wrong sky.
- In the neither-up window the directional light is black — the
  scene is lit by ambient/IBL only. Do NOT substitute the
  below-horizon moon direction, do NOT brighten the ambient to
  compensate, and do NOT fall back to the fixed-function
  `(0,1,0,0)` direction from `setupHWLights` — the trunk follows
  the shader-level rule (`(0,0,-1)` + black) for its
  `lightDirection`/`lightDiffuse`, and the colour is black in both
  paths so the direction difference is visually moot.

## What must NOT be copied (E-2 closed, E-6 pending)

- **E-2 is CLOSED — do not add haze to objects.** The deferred
  viewer applies NO haze to objects at all (`pbrBaseLight` never
  touches `additive`/`atten`; `softenLightF` never calls
  `atmosFragLightingLinear`). The shell must not add a haze term to
  lit objects and must not copy the forward-path `atmosLighting`
  haze into the deferred path. The forward-path question (the
  trunk's hand-rolled unlit model vs `atmosLighting`) is an open
  design question, not a shell feature — no symbol is declared for
  it, deliberately.
- **E-6 is half-wired — do not invent an SH-ambient symbol.**
  `sunAmbient` carries the cloudShadow raise into water ambient +
  IBL intensity, but NOT into the SH irradiance colours
  (`DynamicSH.evalSample` takes no ambient input). Closing E-6
  needs a design decision on whether the SH should carry an
  ambient term. Until that decision lands, the shell reads ambient
  only through the light state as declared; it does not add its
  own SH ambient term.
- **No fixed-function light path.** `setupHWLights`'s
  `(0,1,0,0)` neither-up direction and its GL light 0/1 setup
  belong to the viewer's fixed-function path. The Linux shell has
  no fixed-function path (Filament only) and must not emulate one.

## Settings / persistence

- E-1 has no user-facing settings: no Preferences page, no
  persisted values. The light state is derived from the
  environment every frame; the only persisted environment-adjacent
  values are the ones other features already own (fixed-sky
  selection, parcel environment). The backlight toggle
  (`gAvatarBacklight`, default false) belongs to the avatar
  backlight feature when it lands, not to E-1.
- Nothing in E-1 touches the login screen, the start-location
  control, or the animesh contract.

## Verification owed (once the .so lands)

1. Harness against the real `.so`: state/diffuse/direction/water
   colour/scene-light-strength round-trip; `sun_intensity` asserts
   3.0f; neither-up window asserts black + `(0,0,-1)` (drive the
   local OpenSim day cycle through the neither-up window and watch
   the sample flip sun → moon → black).
2. Live leg vs local OpenSim (`http://127.0.0.1:9000/`): login,
   step the day cycle, confirm the Filament directional light
   follows the up body (sun colour by day, moon colour by night,
   black in the neither-up window) and the water `uLightColor`
   tracks it.
3. Backlight leg (once the backlight lands): confirm
   `scene_light_strength` divides only the backlight — the key
   light's measured intensity is unchanged at 3.5 vs 1.5.
4. Qt 6 build of the 3D view on a machine with Qt 6 (no Qt 6 on
   this VM; disk at the 55 GB floor — no downloads).
