# Refraction-pass tone-mapping / post-processing

Mirror cycle 132 (Dec 4, 2026). The refraction View runs
post-processing OFF, so the refraction sample carries no
ACES_LEGACY grade and no FXAA, and matches the main view's
linear pipeline.

## 1. Trunk provenance (verified this cycle)

- Trunk: Linkpoint-Android remote main
  `6d1e7a7f5865a87a77080593f7febd536d1b66ce`
  (parent `e58394041d5319640d519e59696e6ad06ffdc13e`,
  committed 11:59:21Z = 05:59:21 CST Dec 4, 2026),
  "fix(water): disable post-processing on the refraction
  pass".
- Files (3, +41/−9): `app/src/main/kotlin/app/linkpoint/
  viewer/world/RefractionPass.kt` +15/−0,
  `app/src/test/kotlin/app/linkpoint/viewer/world/
  WaterRefractionMaterialTest.kt` +19/−4 (new test
  `refractionPassDisablesPostProcessing`),
  `materials/water.mat` +7/−5 (comment only — no .mat
  change).
- Commit + diff fetched via the GitHub API PAT route
  this cycle and saved in goal
  `hidden_files/scratch-c132-linux/` (`commit.json` +
  `diff.txt`). Do NOT re-derive the values below from
  the stale local Android tree.

## 2. The model

The bug: the refraction View ran Filament defaults —
post-processing ON, and the default tone-mapping
operator is ACES_LEGACY (`ColorGrading.h`) — so the
half-res offscreen target carried a single misplaced
ACES_LEGACY grade (+ FXAA on the halved-resolution
target) while the directly-visible scene never gets
that grade. The fix is one line in `RefractionPass`:

```kotlin
view.isPostProcessingEnabled = false
```

The rules, as the trunk states them:

- **One View, one rule.** `RefractionPass` configures
  its View in the constructor, so the rule holds for
  all three instances of the class — the mono pass and
  both per-eye passes (cycle 119) alike: post OFF,
  always, regardless of glow. The pass renders into a
  half-res offscreen target that `water.mat` samples
  raw; a grade on that target would be baked into every
  refracted pixel and could never be undone downstream.
- **The main View (E-5 glow gate).** Post-processing
  runs exactly when glow is on (the trunk's `sRenderGlow`
  gate inside `generateGlow`), and its tone-mapping
  operator is LINEAR while post is on — LINEAR is the
  no-tone-mapping operator in this pipeline: the
  materials already output display-ready colour, so the
  post chain must not tone-map twice. When glow is off
  the main View runs post OFF too, so the
  directly-visible scene is never graded either way.
- **The HUD view.** Same convention as the main View
  (`HudRenderer.kt:88`): post OFF, LINEAR — materials
  already output display-ready colour.
- **LINEAR is the WRONG fix for the refraction View.**
  Setting the operator to LINEAR with post ON would
  leave FXAA, dithering and gamma-encoding running on
  the half-res target (the `RefractionPass.kt` comment
  — `View.h` sanctions disabling post-processing "when
  using custom render targets (see `RenderTarget`)").
  The fix disables the whole post chain, not one
  operator inside it.
- **FXAA follows post-processing.** FXAA is the
  Filament default anti-aliasing mode and executes
  inside the post-processing stage, so it runs exactly
  when post-processing runs: on the main View only
  while glow is on, never on any refraction target,
  never on the HUD view. The halved-resolution target
  is the worst place for FXAA — it would soften a
  texture that `water.mat` then magnifies back to full
  screen.
- **The effective operator on the sample is LINEAR.**
  Post OFF means no grade is applied at all, and LINEAR
  is this pipeline's name for "no tone mapping" (the
  main View's operator when glow is on). The View's
  configured default (ACES_LEGACY) is inert on the
  refraction View — it never executes — and is recorded
  in the resolver only so a reader can see what the
  default WOULD have graded.

## 3. The contract

In `include/linkpoint_base.h`, section REFRACTION-PASS
TONE-MAPPING / POST-PROCESSING (after the PER-EYE
REFRACTION PASS section):

- `LpToneMappingMode` — the Filament
  `ColorGrading::ToneMapping` enum, same order:
  LINEAR 0, ACES_LEGACY 1, ACES 2, FILMIC 3, AGX 4,
  GENERIC 5, DISPLAY_RANGE 6. LINEAR is the
  no-tone-mapping operator in this pipeline;
  ACES_LEGACY is the Filament default.
- `LpViewKind` — MAIN 0, REFRACTION_MONO 1,
  REFRACTION_LEFT 2, REFRACTION_RIGHT 3, HUD 4.
- `LpViewPostConfig` — `{ post_processing_enabled,
  tone_mapping, fxaa_enabled }`. `tone_mapping` is the
  operator the View is configured with; it is inert
  when post is off (it only executes inside the post
  chain). `fxaa_enabled` runs exactly when post runs.
- `lp_refraction_post_enabled()` — pure, returns 0
  always (the trunk's `view.isPostProcessingEnabled =
  false` as a contract constant).
- `lp_refraction_tone_mapping()` — pure, returns
  LINEAR (the effective operator on the sample).
- `lp_view_post_config(kind, glow_enabled, out)` —
  pure resolver. MAIN: post = glow ? 1 : 0, tone
  LINEAR, fxaa = post. REFRACTION_MONO / LEFT /
  RIGHT: post 0 always (even with glow on), tone
  ACES_LEGACY (the inert configured default), fxaa 0.
  HUD: post 0, tone LINEAR, fxaa 0.
  LP_INVALID_ARGUMENT on an out-of-range kind or a
  NULL out.
- `lp_water_refraction_pass_post_enabled(pass, out)` —
  +1 session verb: the live pass's post-processing
  state (0 once the export lands). LP_INVALID_ARGUMENT
  on a NULL pass or out; LP_NOT_LINKED until the export
  lands (the stub holds no pass — create returns NULL).

The header is a documented target contract the
base-side export must satisfy — the base has NO
exported C ABI yet, so the symbols are contract, not
a live link; never claim otherwise.

Deliberately NOT declared: no post-processing setter
(the trunk sets it once in the `RefractionPass`
constructor — the shell never toggles it per frame);
no per-eye post symbol (all three passes are the same
class with the same constructor rule); no dithering /
gamma-encoding symbol (post-chain internals — OFF with
the chain, never configured separately); no bloom /
glow symbol here (the E-5 glow gate owns the main
View's post switch); no Filament View / ColorGrading
handle symbol (Filament-owned objects stay
shell-side); no `water.mat` GLSL symbol (this chunk
changes no .mat); no Qt symbol (Qt 6 owns only the
surrounding UI).

## 4. Test vectors

Trunk: one new test,
`refractionPassDisablesPostProcessing`
(`WaterRefractionMaterialTest.kt`) — reads
`RefractionPass.kt` source and asserts it contains
`view.isPostProcessingEnabled = false`.

Linux harness `tools/tone_mapping_harness.cpp` (34
checks) translates it plus the surrounding rules:

- **T1 (5)** — the translated trunk test: the post
  accessor is 0; the resolver answers post OFF +
  FXAA OFF for mono, left and right (glow off); all
  three passes agree.
- **T2 (5)** — main-view glow gate + LINEAR parity:
  glow off → post 0 / LINEAR / FXAA 0; glow on →
  post 1 / LINEAR / FXAA 1; nonzero glow values (2,
  −1) count as on; the operator is LINEAR with glow
  off AND on.
- **T3 (4)** — LINEAR-is-the-wrong-fix trap: every
  refraction kind stays post OFF with glow ON; glow
  on gives main post ON and refraction post OFF from
  the same flag.
- **T4 (2)** — HUD convention: post OFF + LINEAR +
  FXAA OFF with glow off and with glow on.
- **T5 (3)** — the effective sample operator is
  LINEAR; the sample triple is post 0 + LINEAR +
  FXAA 0; the FXAA-free target is still half-res
  (1920x1080 → 960x540).
- **T6 (8)** — enum pins: the seven tone-mapping
  operators in Filament order; the five view kinds.
- **T7 (7)** — argument guards: out-of-range kinds
  (5, −1) and NULL out → LP_INVALID_ARGUMENT; the
  session verb's NULL guards; create returns NULL
  (base_not_linked).

## 5. The .mat comment change (recorded, not checked here)

The trunk's `materials/water.mat` comment and the
`WaterRefractionMaterialTest.kt` header comment now
read: the refraction texture is sampled raw — the
refraction View runs post-processing OFF
(`RefractionPass`), so the sample carries no
ACES_LEGACY grade or FXAA and matches the
directly-visible scene, which the main view never
tone-maps either. The `.mat` text itself is checked
by the trunk test, not by this harness. The
transparent-blend sentence in the same comment is
UNCHANGED — see §6.

## 6. Known unverified points (carried, not fixed)

- **(1) Possible double tone-mapping of the sample —
  CLOSED this cycle.** The cycle-118 point is closed
  by `6d1e7a7f`: the refraction View runs
  post-processing OFF on every pass, so the sample
  carries no grade on any pass and matches the main
  view's linear pipeline. The header UPDATE notes in
  the consumption + per-eye sections and the cycle-118
  doc §8 record the closure (BF-WR-2).
- **(2) The transparent-blend ghost at low opacity —
  still OPEN.** The transparent blend still composites
  the live framebuffer behind the surface under the
  sampled colour, so a faint un-offset ghost remains
  at low opacity. Settles when a device run measures
  it against the analytic path (BF-WR-3). This chunk
  does not touch it.

A device run is still the only proof the two views
agree pixel-for-pixel — this contract pins the View
configuration, not the pixels.

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

Filament consumption, once the `.so` lands and the
Qt 6 shell owns a Filament `View` per surface:

- The Linux shell's `RefractionPass` analogue sets
  `View::setPostProcessingEnabled(false)` in its
  constructor — one line, same as the trunk — so the
  mono pass and both per-eye passes inherit it. There
  is no per-frame toggle and no per-eye override.
- The main `View` applies the E-5 glow gate:
  post-processing enabled exactly when glow is on,
  tone mapping LINEAR while it runs. The HUD view is
  post OFF + LINEAR, same as the trunk.
- The shell reads the live state back through
  `lp_water_refraction_pass_post_enabled` (0) as part
  of its render-settings diagnostics, beside the
  existing pass `is_ready` read.
- The contract is consumed from the header, not from
  a live link: the base exports no C ABI yet, so the
  Qt 6 build proof and the live leg both wait on the
  export (see §8).

Linux parameters: resizable window, keyboard-first,
XDG config under `~/.config/linkpoint/` — unchanged
by this chunk (no new preference, no new UI: the fix
is a View-construction constant, not a setting).

## 8. Live legs

Wait on the base `.so` export + Qt 6 + a live session
(+ a device/CI run for the pixel proof):

- **L-TM-1:** the live pass reports post OFF through
  `lp_water_refraction_pass_post_enabled` (0) on the
  mono pass and on both eye passes.
- **L-TM-2:** main-view glow gate live — glow on →
  post ON + LINEAR; glow off → post OFF; the
  refracted scene and the direct scene agree
  (no visible grade step at the waterline) in both
  states.
- **L-TM-3:** per-eye parity — each eye's refraction
  sample carries no grade and no FXAA softening at
  the stereo waterline.
- **L-TM-4:** pixel proof (device/CI only) — the
  refracted scene matches the directly-visible scene
  with no double tone-mapping; the transparent-blend
  ghost (BF-WR-3) is measured, not assumed.

## 9. Traps (do not "fix" them)

- Post OFF, not LINEAR — LINEAR with post ON still
  runs FXAA/dithering/gamma-encoding on the target.
- The fix is one line because the pass configures its
  View in the constructor — all three passes (mono +
  both eyes) inherit it; there is no per-eye post
  symbol.
- The main View is post-processed IFF glow is on —
  the glow gate is the only thing that turns the main
  View's post chain on.
- LINEAR means "no tone mapping" here — it is NOT a
  grade, and it is NOT the refraction View's fix.
- The Filament default operator is ACES_LEGACY
  (`ColorGrading.h`) — a refraction View left at
  defaults carries that grade, which is exactly the
  bug this chunk fixes.
- FXAA follows post-processing — it cannot be
  disabled separately on the refraction target
  because it never runs there.
- The cubemap capture still samples the mono texture,
  so it inherits this fix with no further change.
- The configured operator on a refraction View
  (ACES_LEGACY, the Filament default) is INERT while
  post is off — do not "correct" the resolver to
  return LINEAR there; LINEAR is the EFFECTIVE
  operator on the sample (`lp_refraction_tone_mapping`),
  not the configured one.

## 10. Base follow-ups

- The base-side C ABI export must carry
  `lp_water_refraction_pass_post_enabled` (and the
  pure helpers, if the base chooses to export them)
  before any live leg runs.
- Nothing in this chunk touches base-seed (U-67 in
  flight there; Session 2 flag blocks base-seed ops)
  and no WORK-QUEUE claim was made — the fix is
  already in the Android trunk; this is the Linux
  shell-side contract for it.
