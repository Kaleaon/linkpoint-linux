# R/D/P refraction resolution on prim water

Mirror cycle 112 (Dec 3, 2026): Killer Frost water prims, spec §3
keys R/D/P plus the refraction scales a/b (Phase 5 track, step
(c)+(d)) — the pure :core resolver as a C ABI contract for the
future screen-sample pass. Trunk: Linkpoint-Android remote main
d7fb4747 (parent 09a2beda; "feat(water): R/D/P refraction
resolution — :core contract for the screen-sample pass").

## 1. Trunk provenance (verified this cycle)

- Commit d7fb4747f2787d99e12f6a0d13d64e91679d8c0c, tree
  da2c1c12b1fdd2b6f3e1d56aa7ad6728efbf1b4e, parent
  09a2beda811f9676d60a2cea76c6423896288893, committed
  2026-12-03T20:41:11Z (14:41 CST) — fetched via the GitHub API
  (gh.py, PAT route), NOT from the stale local Android tree.
- Files in d7fb4747 (3): `core/.../scene/WaterPrimRefraction.kt`
  (new), `core/.../scene/WaterPrimRender.kt`,
  `core/.../test/.../WaterPrimRefractionTest.kt` (new, 10/10).
  All three blobs SHA-1-verified by recomputation (git blob
  frame): WaterPrimRefraction.kt a255a7eb… (4,769 B),
  WaterPrimRefractionTest.kt 88f27b1e… (4,056 B),
  WaterPrimRender.kt 90851560… (26,174 B).
- The RefractionMode enum + parse tokens pinned from
  `WaterPrim.kt` at the same tree (blob 8dac669a…, 13,497 B,
  also SHA-1-verified): enum { IOR, SIMPLE } (:150), parse
  "i" -> IOR / "s" -> SIMPLE (:98-99), a/b clamp [0,3]
  (:93-94), D clamp [0.1,50] (:101), P clamp [0,1] (:102).
- Saved in the goal hidden_files/scratch-c112/ (the three .kt
  files + commit.json with shas, paths, parent and tree).

## 2. The trunk test vectors (WaterPrimRefractionTest 10/10)

All ten transcribed into tools/r_d_p_refraction_harness.cpp
(T1–T10) plus parse-integration checks (P1–P2) and a NULL
check (E1); 82 [ok] checks total, 0 failures. UPDATE cycle
118: the trunk test is now 11/11 — iorEtaInvertsBelowWater
(eta 1.33 below the surface, 1/1.33 above it) is checked as
T11 in the same harness (88 [ok] checks total: 82 + 4 T11
checks + 2 plan() LP_OK checks).

| # | Trunk test | What it pins |
|---|-----------|--------------|
| T1 | defaultsAreSimpleWithEepScales | No keys: mode SIMPLE, offsetScale EEP a 0.0299 above / b 0.2 below, depth 1.0 m, dispersion 0, eta null, channelScales (1,1,1) |
| T2 | eyeSideSwitchesScale | a 0.5 / b 1.5: above eye takes 0.5, below eye takes 1.5 |
| T3 | descriptionScalesWinOverEep | Spec example a0.04 b0.2: above eye 0.04, below eye 0.2 |
| T4 | scaleClampedToSpecRange | a 9 -> 3, a -1 -> 0, b 9 -> 3 |
| T5 | iorModeCarriesEta | R i: mode IOR, eta 1/1.33 |
| T6 | simpleModeExplicitHasNoEta | R s: mode SIMPLE, eta null |
| T7 | depthPassthrough | D 5 -> 5, D 0.1 -> 0.1, D 50 -> 50 |
| T8 | depthClampedToSpecRange | D 100 -> 50, D 0.01 -> 0.1 |
| T9 | dispersionSpreadsChannels | P 0.5: dispersion 0.5, channelScales (1.5, 1, 0.5) |
| T10 | dispersionClampedToSpecRange | P 2 -> dispersion 1, scales (2,1,0); P -0.5 -> 0, scales (1,1,1) |
| T11 | iorEtaInvertsBelowWater (cycle 118) | IOR eta 1.33 below the surface, 1/1.33 above it |

## 3. The model

`LpWaterPrimRefractionPlan` (one prim, ready for the
screen-sample pass) + `lp_water_prim_refraction_resolve`
(pure — the stub computes it for real):

- **R (refraction mode, `i` / `s`, default SIMPLE).** IOR mode
  bends the ray by Snell's law with water's index of
  refraction (IOR = 1.33, eta = 1/1.33 air-to-water above the
  surface, 1.33 water-to-air below it — UPDATE cycle 118:
  the resolver is now eye-side-aware, the shader takes the
  plan's eta straight); SIMPLE mode offsets the sample by
  the wave normal scaled by the refraction scale, with no
  Snell computation (eta null).
  Absent R is SIMPLE: the simple offset is what a first
  render-target pass can draw.
- **a / b (refraction scale above / below water, 0–3).** The
  offset scale for the sample. Which one is active depends on
  which side of the surface the eye is on: `a` above, `b`
  below. The values arrive already resolved (description over
  EEP scaleAbove/scaleBelow — WaterPrimRender.resolveParams
  :497-498); the EEP defaults are 0.0299 above / 0.2 below.
- **D (refraction depth, 0.1–50 m, default 1.0).** The assumed
  depth of the water column the refracted ray travels, for
  the fog/attenuation the sample is put through. The spec
  gives no default and EEP has none; 1.0 m is the trunk's
  shallow-water default (DEFAULT_DEPTH_METERS) — a trunk
  choice, never presented as spec.
- **P (dispersion, 0–1, default 0).** The per-channel spread
  of the sample offset: channelScales is (1 + P, 1, 1 − P),
  so P = 0 samples all channels at the same offset (no
  split) and P = 1 spreads red and blue to twice / zero
  offset around green.
- Values are coerced to the spec ranges at resolve as well
  as in the parser, so the resolver is safe on raw floats.
  The C plan carries `has_eta` (C has no nullable float):
  1 with eta 1/1.33f above the surface / 1.33f below it in
  IOR mode (UPDATE cycle 118: eye-side-aware), 0 with eta
  0.0f in SIMPLE.
  `mode` in the plan is never NONE: absent R resolves to
  SIMPLE. The C enum keeps its existing NONE = 0 (absent) /
  IOR = 1 / SIMPLE = 2 order — the trunk enum is
  { IOR, SIMPLE } with no absent value; resolve maps NONE to
  SIMPLE, never to IOR.

## 4. What moves with R/D/P (and what does not)

- The parse layer already carried R/D/P/a/b (cycle 85):
  `LpWaterPrimSettings` holds refraction_mode (NONE = left
  out), has_refraction_depth / refraction_depth,
  has_dispersion / dispersion, has_refraction_above/below.
  `LpWaterPrimParams` carries the resolved
  refraction_above/below (description over EEP) plus the
  pass-through refraction_mode / has_refraction_depth /
  has_dispersion. This cycle adds the RESOLUTION: the plan.
- The resolver is per-prim per-sync input. When the
  screen-sample pass lands, the per-sync application lives
  inside the already-declared `lp_water_prim_draw_sync`
  (+0 session verbs this cycle): the pass sets the sample
  offset per kept prim per sync from the plan.
- What does NOT move: water.mat and underwater.mat have NO
  R/D/P/a/b consumer today. The trunk has no screen sample
  and no render-target path (no RenderTarget / readPixels
  anywhere in app/ or core/ — the only SwapChain is the
  surface one in WorldRenderer), so true refraction —
  sampling the scene behind the water, offset by the wave
  normal — cannot be drawn yet. This resolver is the
  CONTRACT the render-target pass will implement, not the
  pass. The spec itself allows ignoring renderer-specific
  keys a renderer cannot support; the keys are parsed and
  resolved here so the pass can grow into them without a
  second parse. No .mat change, no filamat recompile, on
  the trunk or here.
  UPDATE cycle 118: the screen sample + the render-target
  pass + the shader consumption HAVE now all landed
  (9ec76b87 scaffold, 11b5e5d2 water.mat consumption) —
  water.mat DOES now declare the uRefraction* uniforms and
  sample the RefractionPass texture with the resolved plan;
  the consumption contract lives in
  docs/WATER-REFRACTION-PARAMETERS.md. The paragraph above
  is the cycle-112 record and stands as written.

## 5. The feed

No feed change. The feed builder's signature is frozen by
the cycle-95 harness — R/D/P ride the sync from the entry
params when the pass lands, not the feed. The resolver
takes the already-resolved a/b scales (from
LpWaterPrimParams or the EEP defaults 0.0299 / 0.2) plus
the parsed R/D/P values; it never re-reads EEP and never
takes a live session handle.

## 6. Exclusions

- No render-target / screen-sample symbol (the pass does
  not exist yet — UPDATE cycle 118: it exists now; the
  consumption contract is docs/WATER-REFRACTION-
  PARAMETERS.md).
- No Snell ray-bend helper beyond eta (the pass bends the
  ray; the resolver only carries eta).
- No fog/attenuation helper for D (D is carried in the plan
  for the pass's fog — the pass, not this contract, decides
  the attenuation formula — UPDATE cycle 118: the formula
  is now pinned, 1 − exp(−fogDensity * 0.6 * D), as
  lp_water_refraction_fog_factor in the consumption
  section).
- No water.mat / underwater.mat GLSL symbol (the shaders
  have no R/D/P/a/b consumer today — UPDATE cycle 118:
  water.mat DOES now consume R/D/P/a/b; see
  docs/WATER-REFRACTION-PARAMETERS.md).
- No LpWaterPrimUniformFeed extension (see §5).
- No region-water-setter symbol for R/D/P (the region water
  never sets a refraction plan — the EEP scales are the
  fallback, not a plan).
- No per-frame tick symbol beyond the sync (the sync IS the
  cadence).

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

- The 3D view (Filament/Vulkan) will consume the plan when
  the render-target pass lands: per kept prim per sync, the
  pass samples the scene behind the water offset by the wave
  normal scaled by the plan's offsetScale, with the
  per-channel offsets from channelScales, the Snell bend
  from eta in IOR mode, and the fog/attenuation over
  depthMeters. Until then the Qt shell does nothing with
  R/D/P — the keys resolve, nothing draws them.
- Linux parameters: resizable desktop window (the pass's
  render target resizes with it — a target-sized pass must
  re-allocate on resize, not stretch); keyboard-first
  (no R/D/P UI control in this chunk — the keys are
  description-driven, not user-facing knobs); XDG config
  `~/.config/linkpoint/` holds no R/D/P setting (nothing to
  persist — the values live in prim descriptions + EEP);
  password never stored (unchanged by this chunk).
- A future Preferences → Graphics → Water page may expose
  the pass's quality (SIMPLE vs IOR) as a viewer-side
  override — that is a shell decision for the pass chunk,
  not this contract: the resolver always honours the
  description's R.

## 8. Traps (do not "fix" them)

- Absent R is SIMPLE, never IOR — the first pass draws the
  simple offset.
- eta is 1/1.33 above the surface / 1.33 below it ONLY in
  IOR mode (UPDATE cycle 118: eye-side-aware) and null
  (has_eta 0) in SIMPLE, even when explicitly requested.
- The active scale is picked by EYE side, not by which face
  is drawn — the same prim resolves a different
  offsetScale when the camera ducks under its own surface.
- D's default 1.0 m is a trunk choice, not a spec value —
  never present it as spec.
- P = 1 zeroes the blue channel scale (1 − P = 0), it does
  not invert it.
- a/b arrive already resolved — the resolver never re-reads
  EEP, and a caller passing raw description floats must
  resolve them first (description over EEP) or pass the EEP
  defaults 0.0299 / 0.2.
- The plan is per-prim per-sync input, not a material
  uniform — no .mat declares R/D/P/a/b, so nothing in the
  shader reads the plan until the render-target pass lands.
- `LP_WATER_PRIM_REFRACTION_IOR` is the enum member (mode
  IOR = 1), NOT the constant — the IOR constant is
  `LP_WATER_PRIM_REFRACTION_IOR_VALUE` (1.33f). A macro
  with the bare name collided with the enum and broke the
  stub build this cycle; do not reintroduce it.

## 9. Live legs

All wait on the base C ABI export (no .so link yet) + the
screen-sample pass + Qt 6 + the Filament 3D view + a live
session with scripted water prims. No shell has drawn a
live R/D/P leg on screen yet.

- L-RDP-1: defaults — a marked prim with no R/D/P keys
  resolves SIMPLE / EEP scales / depth 1.0 / P 0 through
  the live .so.
- L-RDP-2: eye-side switch — the same prim resolves a
  above the surface and b below it as the camera crosses
  the water level.
- L-RDP-3: IOR mode — R i resolves eta 1/1.33 and the pass
  bends the ray (visible against the SIMPLE offset on the
  same prim).
- L-RDP-4: depth — D 5 vs D 0.1 changes the sample's
  fog/attenuation (pass-defined formula).
- L-RDP-5: dispersion — P 0.5 splits red/blue around green
  on the sampled offset; P 1 zeroes blue.
- L-RDP-6: clamps — out-of-range a/b/D/P from a hostile
  description resolve inside the spec ranges.
- L-RDP-7: parse join — `Ri D5 P0.5 a0.04 b0.2` end to end
  from description text to plan, live.

## 10. Base follow-ups

- BF-RDP-1: the base C ABI export itself (the standing
  blocker for every harness — the header stays a documented
  target contract until the export lands).
- BF-RDP-2: the base port record — carry the plan through
  the draw sync when the render-target pass lands (the
  BF-WPD family): the pass sets the sample offset per kept
  prim per sync from the resolved plan.
- BF-RDP-3: the render-target pass itself (base + all five
  shells): RenderTarget / readPixels path, sample-offset
  application, D fog/attenuation formula, IOR Snell bend —
  a cross-platform chunk, not a Linux-only one.

## 11. Deliberately NOT declared

- No render-target / screen-sample symbol, no Snell
  ray-bend helper beyond eta, no fog/attenuation helper
  for D, no water.mat / underwater.mat GLSL symbol, no
  LpWaterPrimUniformFeed extension, no region-water-setter
  symbol for R/D/P, no per-frame tick symbol beyond the
  sync, no Qt symbol (Qt 6 owns only the surrounding UI).
  See the header's R/D/P section for the full list.
