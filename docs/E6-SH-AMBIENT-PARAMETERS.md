# Linux parameters for the E-6 SH-ambient shell side

E-6 cloud shadow on objects — CLOSED (session 259, spec-capture
browser-task:e48cc3e0, 22:44–22:54 CST; pinned cf58687; water cites
CORRECTED session 260, browser-task:b4e4cbd9). Trunk: Kaleaon/
Linkpoint-Android main 7e3addba (session 259, local 6db0651, tree
ab5654f6). Design §6 E-6 line CLOSED. This doc contracts the SPLIT
only; the amblit remainder is §5 below.

## 1. The split (the whole of E-6)

The viewer has NO spherical-harmonics irradiance builder at all —
irradiance is a cubemap (`LLReflectionMapManager::updateProbeFace`
renders the default probe, `llreflectionmapmanager.cpp:783`, then
`gIrradianceGenProgram`, `class2/interface/irradianceGenF.glsl:185-214`,
32-sample cosine-weighted hemisphere filter, writes the 16px
`mIrradianceMaps`, :991-992). There is no SH-ambient term to carry,
and none is carried. What E-6 actually says, as a contract:

| Value | Source | Consumer |
|---|---|---|
| Scene ambient — `EnvSample.ambientColor` | RAW sky ambient by day, `moonAmbient` by night | `Lighting.ambient` → IBL intensity (`DynamicSH.iblIntensity`) + reflections fingerprint |
| Sun ambient — `SkyState.sunAmbient` | C++ raise, per channel: `ambient + (1-ambient)*cloudShadow*0.5` (`llsettingssky.cpp:1733-1738`) | Water ambient ONLY (`uSurfaceAmbient`, incl. underwater variant) |
| Moon ambient — `SkyState.moonAmbient` | FIXED `LLColor3(0.66, 0.66, 1.2) * 0.0125` = `(0.00825, 0.00825, 0.015)` | Night scene ambient (no raise, no sky input) |
| SH irradiance colours | No ambient term (`irradianceGenF` has none of its own) | Nothing — no symbol |

The cloud-shadow raise NO LONGER reaches the IBL intensity —
matching the viewer's unraised probe scale (`refParams.x` comes
from the separate `reflection_probe_ambiance` setting,
`llsettingssky.cpp:1822-1830`, NOT from ambient or `mSunAmbient`).
The s225 framing ("sunAmbient carries the raise into water ambient
+ IBL intensity") was WRONG and is replaced by this split; do not
re-introduce it.

## 2. What the base already owns (do not re-implement)

- `Env.skyState` (`Environment.kt:498/:501`): `sunAmbient[i] =
  sky.ambient[i] + (1 - sky.ambient[i]) * sky.cloudShadow * 0.5`,
  `moonAmbient` the fixed value above. `SkyState.sunAmbient` keeps
  the raise with a narrowed KDoc: water-ambient input only.
- `EnvSample.ambientColor` (`RegionEnvironment.kt:42`): `if
  (state.sunUp) sky.ambient else state.moonAmbient` — raw by day,
  moon by night.
- `Amblit.kt` (session 260, pure core — `tmpAmbient` /
  `amblitRaw` / `ambientLightingFactor` / `amblitGreyPerFrame` +
  classic RGB / `probeMixWeights` / `mixAmblitProbe` /
  `probeScaleForAsset`): the remainder decision, recorded in §5.
  The material wiring (prim_lit.mat postLightingColor additive +
  uniforms) is the NEXT chunk, not this one.
- The C ABI contract (`include/linkpoint_base.h`, "SH ambient /
  cloud shadow on objects (E-6)"): `LpEnvAmbientState`
  (scene_ambient / sun_ambient / moon_ambient / cloud_shadow /
  sun_up), the pure helper `lp_env_sun_ambient_raise`, and the
  four counted session verbs `lp_env_ambient_state` /
  `lp_env_scene_ambient` / `lp_env_water_ambient` /
  `lp_env_sun_ambient` (+4, freeze 270 → 274 standalone /
  280 → 284 standing order, PROPOSED-ONLY).

## 3. The dead end (do NOT port it)

`getSunAmbient` / `getMoonAmbient` have NO caller outside
`LLSettingsSky` at cf58687 (code-search result; no C++ caller, no
shader uniform receives them). The C++ `mSunAmbient` raise is a
dead end for objects — no water or IBL code path receives it. Do
NOT port it as a scene-ambient raise, do NOT declare a
getSunAmbient / getMoonAmbient C++-port symbol, and do NOT apply
the raise to the scene ambient anywhere in the shell. The bound
`ambient_color` uniform is the RAW ambient (`getTotalAmbient()`,
`llsettingssky.cpp:1758`; `llsettingsvo.cpp:725-747`
applyToUniforms, `:793` applySpecial) — the raise is re-applied
in-shader for the analytic amblit term only.

Water, corrected (session 260 — the s259 `waterF.glsl:387/:526`
cites are WRONG: `waterF.glsl` is 347 lines at cf58687): NO
`ambient_color` uniform, NO `cloud_shadow` term. Its ambient is
amblit from `calcAtmosphericVarsLinear` (:213-217, with the wave
normal; :293 `irradiance = 0`; :299 `sampleReflectionProbesWater`,
:301 `sampleReflectionProbes`; the filled irradiance is never
consumed in `main` — the colour uses radiance). The raise reaches
water through the analytic term, not through `mSunAmbient`. The
trunk's flat analogue — water keeps the raised `sunAmbient` —
reproduces the raise WITHOUT the exact pow/0.57 shaping
(recorded deviation). Changing water to raw would make it LESS
viewer-faithful.

## 4. Vectors (the golden + the boundaries)

Trunk golden (`EnvTest.sceneAmbientIsRawAmbientUnderCloudShadow`):
sky ambient `(0.25, 0.25, 0.25)`, `cloudShadow 0.5` →
`sunAmbient (0.4375, 0.4375, 0.4375)` raised,
`ambientColor (0.25, 0.25, 0.25)` raw.
(`0.25 + 0.75 * 0.5 * 0.5 = 0.4375`, per channel.)

- V1 — golden: `lp_env_sun_ambient_raise(0.25, 0.5) == 0.4375`.
- V2 — no cloud: `raise(0.25, 0.0) == 0.25` (raise is identity
  at `cloudShadow 0`).
- V3 — full cloud, black sky: `raise(0.0, 1.0) == 0.5` (the
  raise caps at half the missing ambient, never at 1.0 from
  black).
- V4 — saturated sky: `raise(1.0, 0.7) == 1.0` (a saturated
  channel cannot be raised).
- V5 — midpoint: `raise(0.5, 1.0) == 0.75`.
- V6 — split integrity (live leg, once the `.so` lands): at
  `cloudShadow 0.5` with sky ambient `0.25`, `lp_env_scene_ambient`
  returns `0.25` while `lp_env_water_ambient` returns `0.4375` —
  the two values DIVERGE by exactly the raise, in the same frame,
  from the same sky. If they ever agree under cloud shadow, the
  split is broken.
- V7 — night: `sun_up == 0`, scene ambient is `moonAmbient`
  `(0.00825, 0.00825, 0.015)`, `sunAmbient` is NOT the night
  water input (night water follows the moon path — see the live
  leg L2).

## 5. E-6 remainder — DECIDED (session 260), wiring is the next chunk

The viewer does NOT feed objects amblit AND probe additively — it
MIXES them. `softenLightF.glsl:157` `calcAtmosphericVarsLinear`;
`:163` `amblit_linear = amblit`; `:174` `irradiance =
amblit_linear`; `:179` `sampleReflectionProbes`
(`reflectionProbeF.glsl:774-779`, `tapIrradianceMap` `:569/:571`:
`col = probe * s; col = mix(amblit, col, min(s, 1.0))`) — so
diffuse IBL = `(1-s)·amblit + s²·probe`, `s = refParams[i].x`
(irradiance scale; probe scale default `1.0` for legacy /
auto-adjust skies, the asset value for EEP skies that carry the
`reflection_probe_ambiance` key). amblit is PER-FRAGMENT:
`ambientLighting(norm, light_dir)`
(`atmosphericsFuncs.glsl:137-144`: `min(|dot|,1)*0.5`, squared,
`1-that` — a scalar in `[0.75, 1.0]`) multiplies amblit in
`calcAtmosphericVarsLinear` `:152`; non-classic `:154-159` decodes
amblit sRGB→linear, takes greyscale luminance
`(0.2126, 0.7152, 0.0722)`, `:164` multiplies by
`sky_ambient_scale` (`RenderSkyAmbientScale 1.5`).

DECISION (Filament expression, session 260): (a) the IndirectLight
intensity carries the `s²` probe weight — the trunk's existing
single-intensity structure (the specular follows the diffuse
scale, as today; the viewer's separate `refParams.y` radiance
scale is a recorded deviation, not implemented) — and (b) the
amblit term enters `prim_lit.mat` (+ masked sibling) as a
`postLightingColor` additive: `amblitFrag · (1-s) · baseColor/π`,
where `amblitFrag = uAmblitGrey × ambientLightingFactor(
material.normal, uAmblitLightDir)`, computed in-shader from
per-frame uniforms (`uAmblitGrey`, `uAmblitLightDir`,
`uAmblitWeight` — the PRECOMPUTED 1−s, NOT the raw scale;
session 262 corrected the design's `uAmblitProbeScale` naming —
there is no such uniform). Rationale: `postLightingColor` is additive
after the BRDF (s246 projector precedent), so it cannot
double-count the IBL diffuse; at `s = 1` the additive vanishes
and the material is pure probe — exactly the viewer at defaults.
NOT emissive: emissive is the face's own emission and feeds the
bloom-threshold path (s258 `uGlow`) — amblit is dim irradiance,
not emission, and must never trip bloom. NOT `ambientOcclusion`:
it already carries the ORM occlusion and would scale the specular
IBL too; the `s²` weight belongs on the global IndirectLight
intensity.

CONSEQUENCE: `DynamicSH.iblIntensity(ambient)` — the Lumiya
luminance×4 rule — is SUPERSEDED by the probe-scale rule
(intensity = `s²` at the IndirectLight; the noon SH coefficients
themselves are untouched, but the `iblIntensity` pins +
`IndirectLightManager` + `ReflectionsManager` fingerprint change,
and the noon brightness calibration must be re-checked on device,
not assumed). Sky gains `reflectionProbeAmbiance` (absent key →
`1.0` auto-adjust). Wiring detail: `postLightingColor` is
write-once in the current projector code (plain `=` inside the
`uUseProjector` block) — the amblit term must ACCUMULATE into the
same slot, not overwrite it. Classic mode: the trunk is
non-classic only; the resolver keeps the classic RGB path for the
record / mirror shells.

The Linux amblit-uniform contract (`uAmblitGrey` /
`uAmblitLightDir` / `uAmblitWeight` + the `postLightingColor`
additive) is declared in the "Amblit material wiring (E-6
remainder, session 262)" section of `include/linkpoint_base.h`
(mirror cycle 59) and probed by
`tools/amblit_wiring_harness.cpp`. The pure RESOLVER is declared
in the "Analytic amblit term (E-6 remainder)" section of
`include/linkpoint_base.h` (mirror cycle 57) and probed by
`tools/amblit_harness.cpp`; see docs/AMBLIT-PARAMETERS.md.

## 6. Filament consumption (when the 3D view lands)

- ONE directional-light / IBL feed from the RAW scene ambient:
  read `lp_env_ambient_state` once per frame alongside
  `lp_env_light_state`; feed `Lighting.ambient` (=
  `scene_ambient`) into the Filament IndirectLight intensity +
  the reflections fingerprint. The cloud-shadow raise must NEVER
  enter this feed.
- Water ambient from the RAISED sun ambient: the water material's
  `uSurfaceAmbient` (incl. the underwater variant) takes
  `sun_ambient` from the same snapshot — the flat analogue of
  the viewer's raised amblit for water.
- SH colours carry no ambient term: the shell must NOT add an
  ambient term to the SH irradiance colours, and must NOT invent
  an SH-ambient uniform.
- The remainder wiring (§5) LANDED with the material chunk
  (mirror cycle 59): IndirectLight intensity `s²` via
  `lp_dynamic_sh_ibl_intensity(ambient, probeScale)`,
  `prim_lit.mat` (+ masked sibling) `postLightingColor`
  additive from `uAmblitGrey` / `uAmblitLightDir` /
  `uAmblitWeight`, pushed by `lp_materials_reamblit` from the
  ~1/s environment sync right after relight. The lit path no
  longer gets ambient ONLY via the IBL — the analytic amblit
  half rides the additive, the probe half rides the intensity,
  resolved from one bind so they can never disagree.

## 7. What must NOT be copied

- Do NOT apply the raise to the scene ambient (the s225 error).
- Do NOT port `getSunAmbient` / `getMoonAmbient` as a
  scene-ambient raise (dead end — no caller outside
  `LLSettingsSky`).
- Do NOT add an SH-ambient term, uniform, or symbol (no SH
  irradiance builder exists in the viewer).
- Do NOT reproduce the exact pow/0.57 amblit shaping in the
  water ambient — the trunk's flat raised value is the recorded
  deviation, and the water path keeps it.
- Do NOT feed the amblit term as emissive (it would trip bloom)
  or through `ambientOcclusion` (it would scale the specular
  IBL too) — §5 pins the only allowed expression.
- Do NOT let a glowing face's `uGlow` additive and the amblit
  additive share a slot without accumulating — `postLightingColor`
  is write-once today; the wiring chunk must accumulate.

## 8. Settings / persistence

No new settings file and no new preference in this chunk: the
ambient values are read live from the base's environment sample
every frame, never persisted. The probe scale `s` comes from the
Sky asset (`reflection_probe_ambiance` key, absent → `1.0`
auto-adjust) — the shell reads it through the base, never from
its own config. Linux parameters as usual: resizable desktop
window, keyboard-first Tab/Enter/Esc, XDG config
`~/.config/linkpoint/` — nothing under it is written by this
chunk.

## 9. Verification owed (once the .so lands)

- L1 — the split live (V6): same frame, same sky, `cloudShadow
  0.5`, sky ambient `0.25` → scene ambient `0.25`, water ambient
  `0.4375`; IBL intensity tracks the raw value, water tracks the
  raised value.
- L2 — night: `sun_up == 0` → scene ambient is the fixed
  `moonAmbient`, water follows the moon path; the raise does not
  leak into either.
- L3 — cloud-shadow sweep: `cloudShadow 0 → 1` at fixed sky
  ambient → scene ambient UNCHANGED, water ambient follows the
  raise curve `ambient + (1-ambient)*cloudShadow*0.5`.
- L4 — the remainder wiring (follow-up chunk): at probe scale
  `s = 1` the lit material is pure probe (amblit additive zero);
  at `s = 0` it is pure amblit; the mix is `(1-s)·amblit +
  s²·probe` with no double-counting of the IBL diffuse and no
  bloom trip from the additive.
