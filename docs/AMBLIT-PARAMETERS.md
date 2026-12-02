# Linux parameters for the analytic amblit term (E-6 remainder)

The viewer's analytic `amblit` term for lit materials — DECIDED
(session 260, design §6; spec-capture browser-task:b4e4cbd9,
pinned cf58687). Trunk: Kaleaon/Linkpoint-Android main f2016b31
(local 4e0e4e8, tree 8af76829; `core/env/Amblit.kt` pure resolver
+ `AmblitTest` 16/16; `DynamicSH.iblIntensity(ambient,
probeScale)` + `DynamicSHTest` 15/15; `Materials.reamblit` +
`AmblitMaterialTest` 5/5). Linux contract: mirror cycle 57
(resolver) + mirror cycle 59 (wiring) —
`include/linkpoint_base.h`, "Analytic amblit term (E-6
remainder)" + "Amblit material wiring (E-6 remainder, session
262)"; this doc is the Qt 6 consumption + Filament expression. The E-6 split itself (raw scene ambient vs raised
water ambient) stays in docs/E6-SH-AMBIENT-PARAMETERS.md.

## 1. The mix (the whole of the remainder)

The viewer does NOT feed objects amblit AND probe irradiance
additively — it MIXES them. `softenLightF.glsl:174` seeds
`irradiance = amblit_linear`, then `sampleReflectionProbes`
(`reflectionProbeF.glsl:774-779`, `tapIrradianceMap` `:569/:571`:
`col = probe * s; col = mix(amblit, col, min(s, 1.0))`)
replaces it — so diffuse IBL = `(1-s)·amblit + s²·probe`,
`s = refParams[i].x`, the probe's irradiance scale. `s = 0` →
pure amblit, `s = 1` → pure probe. The legacy branch
(`softenLightF.glsl:214/:219/:221/:224`) uses the same mix via
`sampleReflectionProbesLegacy` (`:842-864`).

| Value | Source | Consumer |
|---|---|---|
| `tmpAmbient` | `amb_color + (1-amb_color)·cloud_shadow·0.5`, per channel (`atmosphericsFuncs.glsl:113`) | `amblitRaw` input |
| `amblit` (raw) | `pow(tmpAmbient, 0.9)·0.57`, per channel (`:125`) | Grey / classic paths |
| `uAmblitGrey` | Non-classic: sRGB→linear decode of raw, greyscale luminance `(0.2126, 0.7152, 0.0722)`, `× sky_ambient_scale` 1.5 (`:154-159` + `:164`) | `prim_lit.mat` uniform, per frame |
| `uAmblitLightDir` | The environment sample's light direction (`lp_env_light_direction`, E-1) | `prim_lit.mat` uniform, per frame |
| `uAmblitWeight` | `1 - clamp(s, 0, 1)` from `probeMixWeights` — the PRECOMPUTED mix weight | `prim_lit.mat` uniform, per frame |
| Resolved probe scale `s` | Sky's resolved `reflectionProbeAmbiance` (absent key → `1.0` auto-adjust), read per frame via `lp_env_sky_probe_scale` | INPUT to `lp_amblit_resolve_bind` / `lp_dynamic_sh_ibl_intensity` — NOT a uniform; there is no `uAmblitProbeScale` (session 262 corrected the design's naming) |
| IndirectLight intensity | `probeWeight ×` SH-derived intensity, `probeWeight = clamp(s, 0, 1)·s` | Filament `IndirectLight`, per frame |

Probe scale default (raw read of `llsettingssky.cpp`):
`reflection_probe_ambiance` (`:253`);
`DEFAULT_AUTO_ADJUST_PROBE_AMBIANCE = 1.f` (`:259-261`);
`getReflectionProbeAmbiance(auto_adjust)` (`:3394-3409`)
returns `1.0` when auto-adjusting, else the asset value — so
`s = 1.0` for legacy/auto-adjust skies (the default, including
the built-in default sky) and the asset value for EEP skies that
carry the key. An absent key means auto-adjust
(`loadValuesFromLLSD` `:2197-2213` sets
`mReflectionProbeAmbiance = 0`). At `s = 1` the viewer diffuse
IBL is pure probe and amblit contributes nothing.

## 2. What the base already owns (do not re-implement)

- `Amblit.kt` (session 260, pure core): `tmpAmbient` /
  `amblitRaw` / `ambientLightingFactor` / `amblitGreyPerFrame`
  (non-classic) / `amblitClassicPerFrame` (record / mirror
  shells) / `probeMixWeights` / `mixAmblitProbe` /
  `probeScaleForAsset` (absent key → `1.0`) / `resolveBind`
  (one resolver for grey + both weights). The C ABI contract
  mirrors these one for one (`lp_amblit_*`); every one is
  PURE, computed for real by the stub, and NOT a counted name
  — the freeze stays 302 standalone / 312 standing order.
- `DynamicSH.srgbToLinear` (`DynamicSH.kt:104`): the sRGB EOTF
  `c <= 0.04045 ? c/12.92 : ((c+0.055)/1.055)^2.4`, mirrored as
  `lp_amblit_srgb_to_linear` because the decode is part of the
  grey formula's contract.
- `Sky` gained `reflectionProbeAmbiance` (absent key → `1.0`
  auto-adjust) on the trunk; the shell reads the current
  sample's resolved scale through `lp_env_sky_probe_scale`
  (wiring section, mirror cycle 59) and never parses the Sky
  asset itself. `DEFAULT_SKY` carries `1.0`, `blendSky` lerps
  it, `normalizeSky` reads both `reflection_probe_ambiance`
  and `reflectionProbeAmbiance` keys (absent/garbage → `1.0`
  at parse, present value passes through including `0.0`).
- `DynamicSH.iblIntensity(ambient, probeScale = 1.0)` — the
  Lumiya luminance×4 base times the probe weight — LANDED in
  the wiring section (mirror cycle 59) as
  `lp_dynamic_sh_ibl_intensity` + the probe-scale-aware
  fingerprint `lp_dynamic_sh_fingerprint`. The noon SH
  coefficients themselves are untouched, but the `iblIntensity`
  pins + `IndirectLightManager` + `ReflectionsManager`
  fingerprint changed, and the noon brightness calibration must
  be re-checked on device after the wiring, never assumed.

## 3. The Filament expression (contract, LANDED in cycle 59)

Session-260 decision, wired on the trunk in session 262 and
landed in the Linux contract in mirror cycle 59
(`include/linkpoint_base.h`, "Amblit material wiring (E-6
remainder, session 262)"; `tools/amblit_wiring_harness.cpp`):

(a) The IndirectLight intensity carries the `s²` probe weight:
`intensity = probeWeight ×` the SH-derived intensity. The
trunk's existing single-intensity structure is kept (the
specular follows the diffuse scale, as today; the viewer's
separate `refParams.y` radiance scale is a recorded deviation,
NOT implemented).

(b) The amblit term enters `prim_lit.mat` (+ masked sibling)
as a `postLightingColor` ADDITIVE:

```
postLightingColor += amblitFrag · (1-s) · baseColor/π
amblitFrag = uAmblitGrey × ambientLightingFactor(material.normal, uAmblitLightDir)
```

computed in-shader from per-frame uniforms. The additive
ACCUMULATES into `postLightingColor` — it must NEVER
overwrite it: `postLightingColor` is write-once in the
current projector code (plain `=` inside the `uUseProjector`
block), and the amblit term must use `+=` into the same slot.
At `s = 1` the additive vanishes and the material is pure
probe — exactly the viewer at defaults.

(c) NOT emissive: emissive is the face's own emission and feeds
the bloom-threshold path (session-258 `uGlow`) — amblit is dim
irradiance, not emission, and must never trip bloom. NOT
`ambientOcclusion`: it already carries the ORM occlusion and
would scale the specular IBL too; the `s²` weight belongs on
the global IndirectLight intensity. No emissive symbol and no
`ambientOcclusion` symbol is declared anywhere in the amblit
section — grep the header if you doubt it.

`ambientLightingFactor` is PER-FRAGMENT: `min(|dot|, 1) * 0.5`,
squared, `1 - that` — a scalar in `[0.75, 1.0]`: `1.0` when the
normal is perpendicular to the light direction, `0.75` when
parallel or anti-parallel. The normal factor is NOT applied in
the per-frame grey — the material shader multiplies it per
fragment.

## 4. Qt 6 consumption (when the 3D view lands)

- Read `lp_env_ambient_state` + `lp_env_light_state` +
  `lp_env_sky_probe_scale` once per frame; resolve one
  `LpAmblitBind` from the sample
  (`lp_amblit_resolve_bind`: raw ambient, cloud shadow, probe
  scale) and bind the three per-frame uniforms
  (`uAmblitGrey`, `uAmblitLightDir`, `uAmblitWeight`) to
  `prim_lit.mat` and its masked sibling via
  `lp_materials_reamblit`, called from the shell's
  `syncEnvironment` equivalent right after the relight step, on
  the ~1/s environment cadence. New lit instances start with
  the material defaults (weight 0 — no additive) until the
  next sync. The bind is unconditional on the dynamic-sky IBL
  flag: amblit is the analytic ambient the viewer always
  applies; at the default scale the weight is 0 and the
  additive vanishes. One resolver, so the shader additive and
  the IBL intensity can never disagree about the mix.
- Set the Filament `IndirectLight` intensity from
  `lp_dynamic_sh_ibl_intensity(ambient, probeScale)` each sync
  via `lp_env_indirect_light_update` (fingerprint-gated: a
  probe-scale move rebuilds the IndirectLight), and the
  reflections cubemap + skybox via
  `lp_env_reflections_update` on the same sync (same
  probe-scale-aware fingerprint). The shell must NOT apply the
  cloud-shadow raise to this feed — the raise reaches the
  scene only through the analytic amblit term, never through
  the probe scale.
- The −0.0 trap: `probeMixWeights` at `s < 0` yields
  `probeWeight` −0.0, and `iblIntensity` at `s < 0` yields
  −0.0. Both compare equal to `0.0` under `==`, but a
  data-class / struct `==` distinguishes them — compare the
  bind field-wise with an epsilon, never with `==` on the
  struct (the wiring harness pins this).
- No new Settings page, no new preference, no new settings
  file in this chunk: the ambient values are read live from
  the base's environment sample every frame, never persisted.
  The probe scale comes from the Sky asset through the base,
  never from shell config. Linux parameters as usual:
  resizable desktop window, keyboard-first Tab/Enter/Esc, XDG
  config `~/.config/linkpoint/` — nothing under it is written
  by this chunk.
- The masked sibling gets the SAME additive as `prim_lit.mat`
  (the trunk's decision covers both materials); its fog-hook
  ordering vs `postLightingColor` is UNPINNED (the s246 open
  flag — the amblit term rides the same slot as the projector
  term, so no new question).

## 5. Vectors (the trunk pins, reproduced by the harnesses)

All vectors are `AmblitTest` (16 tests) + `DynamicSHTest`
(15 tests) + `AmblitMaterialTest` (5 tests), hand-computed and
independently re-derived before pinning; the resolver harness
(`tools/amblit_harness.cpp`, 42 checks) reproduces the 13
resolver vectors at `1e-12` in double precision, and the
wiring harness (`tools/amblit_wiring_harness.cpp`, 47 checks)
reproduces the 3 `resolveBind` vectors, the `iblIntensity`
pins, the fingerprint vectors, the fragment-term goldens, and
the −0.0 trap.

- A1 — `tmpAmbient` golden: `(0.25, 0.25, 0.25)` @
  `cloudShadow 0.5` → `(0.4375, 0.4375, 0.4375)` (the same
  `0.4375` the s259 `EnvTest` pins for `sunAmbient` — the C++
  raise and the shader `tmpAmbient` share the formula).
- A2 — `tmpAmbient` identity: `(0.1, 0.5, 0.9)` @ `0.0` →
  unchanged.
- A3 — `tmpAmbient` full cloud: `0.25` @ `1.0` → `0.625`.
- A4 — `tmpAmbient` per-channel: `(0.1, 0.5, 0.9)` @ `0.5` →
  `(0.325, 0.625, 0.925)`.
- A5 — `amblitRaw` pins: `pow(0.4375, 0.9)*0.57` →
  `0.2708663822776884`; `pow(0.25, 0.9)*0.57` →
  `0.16368951558707745`.
- A6 — `ambientLightingFactor`: perpendicular → `1.0`;
  parallel / anti-parallel → `0.75`; `|dot| 0.5` → `0.9375`.
  (The s260 in-session fix: the first pin used lightDir
  `(0, 0.5, 0.866)`, whose dot with `(0,0,1)` is `0.866`, not
  `0.5` — the code's `0.8125` was correct for that dot; the
  fixed pin uses `(0, 0.866, 0.5)`.)
- A7 — grey per frame: `0.25` grey ambient → `0.034345707433052874`
  (no cloud), `0.08944999032424292` (half cloud),
  `0.1724679879013701` (full cloud).
- A8 — classic keeps RGB: `0.25` @ `0.5` → `0.4062995734165326`
  per channel (raw × 1.5, no decode, no greyscale).
- A9 — mix weights: `s = 1` → `(0, 1)`; `s = 0` → `(1, 0)`;
  `s = 0.5` → `(0.5, 0.25)` — the `s²` probe weight;
  `s = 1.5` → `(0, 1.5)` (amblit already 0, the probe keeps
  its raw scale); `s = -0.5` → `(1, 0)` (clamps to pure
  amblit).
- A10 — mix: `(0.1, 0.2, 0.3)` + `(0.4, 0.5, 0.6)` @ `s = 0.5`
  → `(0.15, 0.225, 0.30)`; `s = 1` pure probe, `s = 0` pure
  amblit.
- A11 — probe scale for asset: absent key → `1.0`; present
  `0.75` → `0.75`.
- A12 — resolve bind, default sky (ambient `0.25`,
  `cloud_shadow 0.2699`, `s = 1.0`): grey
  `0.06071076308473411`, weights `(0, 1)` — the additive
  vanishes and the probe carries the diffuse.
- A13 — resolve bind weights follow the mix: `s = 0` → `(1, 0)`;
  `s = 0.5` → `(0.5, 0.25)`; `s = 2` → `(0, 2)`; `s < 0` →
  `(1, 0)`; grey is the composition (`amblitGreyPerFrame` for
  the same ambient + cloud shadow), not a second formula.
- A14 — `srgbToLinear` branches: `0.0` → `0.0`, `1.0` → `1.0`,
  `0.04045` → `0.0031308049535603713` (linear branch),
  `0.5` → `0.21404114048223255` (power branch).
- A15 — `iblIntensity` (float pins, `DynamicSHTest`): default
  ambient `(0.35, 0.38, 0.45)` @ `s = 1` → `1.5147`; black /
  dim ambient @ `s = 1` → the `0.05` base floor; white @
  `s = 1` → `4.0` cap; night `(0.02, 0.02, 0.05)` @ `s = 1`
  → `0.0887`; @ `s = 0.5` → a quarter of the base (`0.3787`,
  night `0.0222`); @ `s = 0` → `0.0` (the old `0.05` floor is
  gone from the result); @ `s = 2` → `3.0294`; @ `s = 3` →
  `4.0` cap; @ `s = -0.5` → `0.0` (as −0.0 — see the trap).
- A16 — fingerprint (`DynamicSHTest`): stable for identical
  inputs; a sub-quantum SH change (`0.0005 < 0.002`) does not
  move it, a visible one (`0.01`) does; intensity `+0.002`
  at `1.0` does not move it, `+0.05` does; the fingerprint is
  probe-scale-aware — `s = 1` vs `s = 0.5` vs `s = 0` give
  different fingerprints, so a probe-scale move rebuilds the
  IndirectLight and the cubemap skybox on the same sync.
- A17 — fragment term (re-derived with Python before pinning):
  `grey 0.034345707433052874` (A7, no cloud) × factor ×
  `weight 0.5` × `baseColor/π`, `baseColor (0.5, 0.25, 1.0)`:
  parallel normal (factor `0.75`) →
  `(0.0020498584169844065, 0.0010249292084922033,
  0.004099716833968813)`; perpendicular normal (factor `1.0`)
  → `(0.0027331445559792087, 0.0013665722779896044,
  0.005466289111958417)`; at weight `0` the term is exactly
  `0` and the projector survives bit-for-bit; the term
  ACCUMULATES (`projector + term`, never `term` alone).

## 6. Traps (do NOT copy)

- `waterF.glsl:387/:526` cites are WRONG (`waterF.glsl` is 347
  lines at cf58687). The correct cites are `:213-217` / `:293` /
  `:299` / `:301` — see the E-6 section in the header.
- The TS reference generator still raises `sunAmbient`
  (`tools/env_ref.ts.txt:385`); that raise is the water-ambient
  input only, never the amblit input.
- The classic RGB path is kept for the record / mirror shells
  only — the trunk is non-classic, and the Linux shell binds
  the grey scalar.
- Do NOT feed the amblit term as emissive (it would trip bloom)
  or through `ambientOcclusion` (it would scale the specular
  IBL too) — §3 pins the only allowed expression.
- Do NOT let the `uGlow` additive and the amblit additive share
  the `postLightingColor` slot without accumulating — the slot
  is write-once today; the wiring uses `+=` (pinned by the
  wiring harness's projector-preservation checks).
- The −0.0 trap: `probeWeight` / `iblIntensity` at `s < 0` is
  −0.0 — compare the bind field-wise with an epsilon, never
  with `==` on the struct (see §4).
- The noon brightness calibration must be re-checked on device
  after the wiring (the `iblIntensity` rule changes); never
  assume the noon look survives it.

## 7. Verification owed (once the .so lands)

- L1 — the bind live: at the default probe scale (`s = 1`,
  auto-adjust sky) the amblit weight is `0` and the lit
  material is pure probe; at `s = 0.5` the weights are
  `0.5 / 0.25`; the grey still resolves (the additive
  vanishes, the grey does not disappear from the bind).
- L2 — the mix live: across a day-cycle step with a
  cloud-shadow-bearing sky, diffuse IBL follows
  `(1-s)·amblit + s²·probe` with no double-counting of the IBL
  diffuse and no bloom trip from the additive.
- L3 — noon calibration re-check on device after the wiring
  (the `iblIntensity` rule changes); not assumed here.
- L4 — the material wiring itself: `uAmblit` in `prim_lit.mat`
  + masked sibling, `EnvironmentRenderer` bind, `iblIntensity`
  consequence — LANDED in mirror cycle 59
  (`include/linkpoint_base.h` wiring section +
  `tools/amblit_wiring_harness.cpp`, 47 checks): the three
  uniforms (`uAmblitGrey` / `uAmblitLightDir` /
  `uAmblitWeight` — no `uAmblitProbeScale`), `reamblit`,
  `iblIntensity(ambient, probeScale)`, the probe-scale-aware
  fingerprint, and the fragment-term arithmetic with the
  projector-accumulation rule.

## 8. What must NOT be copied

- No Filament implementation symbol — no Engine/Scene/
  IndirectLight handle, no material-instance handle, no
  cubemap/skybox builder. The shell's Filament consumption is
  specified in §4, not declared in the header.
- No emissive symbol, no `ambientOcclusion` symbol.
- No Sky-asset parsing in the shell — the resolved scale comes
  through `lp_env_sky_probe_scale` (per frame) /
  `lp_amblit_probe_scale_for_asset` (asset presence).
- No `cloud_shadow` / `sky_ambient_scale` setter — both are
  environment inputs, read-only from the shell.
- No `syncEnvironment` symbol — the ~1/s cadence + the
  relight-then-reamblit order are a shell render-loop contract
  (§4), not a base call.
- No `uAmblitProbeScale` uniform — the mix weight is
  precomputed on the CPU (`resolveBind`); the shader stays dumb.
