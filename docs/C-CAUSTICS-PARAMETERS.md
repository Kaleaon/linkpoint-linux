# C Caustics shimmer on the refracted colour

Mirror cycle 109, Dec 3, 2026. Android remote main
`73c9bdb648564af3bf0ea0b6becd46f7c68d2e20` — "feat(app):
Killer Frost water prims — C caustics shimmer on the
refracted colour" (parent `41e8d244`, tree `1771fe17`,
committed 2026-12-03T18:12:01Z; 5 files, +142/−3).
This cycle mirrors the C landing: the C ABI consumer
contract for the description's caustics strength as the
`uCaustics` uniform, and the CPU-side reference model of
what `water.mat` does with it.

The parent `41e8d244` is the TPV fix — cycle 110's
target, deliberately NOT folded into this cycle.

## 1. Trunk provenance (verified this cycle)

Commit + all five blobs fetched via the GitHub API and
SHA-1 recomputed from the decoded content (git blob
SHA-1, all MATCH; saved in
`hidden_files/scratch-c109/` with the trunk files at
`73c9bdb6`):

| File | Path on the trunk | Blob | Size |
|---|---|---|---|
| `water.mat` | `materials/water.mat` | `d7b21dda…` | 22,874 B (+22/−1) |
| `WaterPrimRender.kt` | `core/src/main/kotlin/app/linkpoint/core/scene/WaterPrimRender.kt` | `af308e54…` | 25,900 B (+3/−1) |
| `WaterPrimRenderer.kt` | `app/src/main/kotlin/app/linkpoint/viewer/world/WaterPrimRenderer.kt` | `0facc9bd…` | 27,970 B (+10/−1) |
| `WaterCausticsMaterialTest.kt` | `app/src/test/kotlin/app/linkpoint/viewer/world/WaterCausticsMaterialTest.kt` | `351a11e0…` | 5,307 B (+107, NEW) |
| `water.filamat` | `app/src/main/assets/materials/water.filamat` | `1583d8d8…` | 31,745 B (binary, recompiled with matc 1.81) |

The trunk verification at `73c9bdb6`: 115 water core
tests green + `WaterCausticsMaterialTest` 5/5 (new) + 26
app-water tests.

CI NOTE: the brief records no CI failure for this
commit (contrast cycle 96's #42/#65 failure on the T
landing). The trunk commit message notes 19 simulator
classes failed with loopback/handshake timeouts only
(VM restart + load spike that run; loopback itself
measures 0.009 s) and `WireConformanceTest` re-ran
green from the repo dir — no code errors, and no
Linux-side consequence either way.

## 2. The trunk test vectors (WaterCausticsMaterialTest 5/5)

The suite pins the `water.mat` contract at source
level. Transcribed here; the harness reproduces the
checkable ones, and the ones that cannot be checked
from a C ABI are marked as such.

- **causticsUniformDeclared** — `uCaustics` is declared
  as a float parameter with default 0.0
  (`{ type : float,  name : uCaustics, default : 0.0 }`).
  Harness: the C ABI declares the matching constants
  (`LP_WATER_PRIM_CAUSTICS_*`) and the resolve helper
  (C1/R1).
- **causticTermFromSurfaceNormal** — the caustic term
  comes from the surface normal's tilt
  (`float caustic = pow(clamp((1.0 - normal.z) * 4.0, 0.0, 1.0), 2.0);`):
  flat water (`normal.z = 1`) gives 0, tilted facets
  give up to 1. Harness: T1 pins the term against an
  independent double reference at seven normals.
- **refractedModulatedByCaustics** — the refracted
  colour is scaled by `1 + C/10 * caustic`
  (`refracted *= 1.0 + materialParams.uCaustics * 0.1 * caustic;`),
  after the refracted colour is computed and after the
  caustic term. Harness: M1 pins the modulation at
  five (C, normal) fixtures plus the C = 0 identity.
- **causticsReadInExactlyOnePlace** — `uCaustics` is
  read exactly once in `water.mat` (the refracted
  modulation). TRUNK-SIDE ONLY: no C ABI symbol can
  count reads in a `.mat` this tree does not carry.
  The harness pins the single application site instead
  (the modulate helper) and the doc records the count.
- **primRendererSetsCausticsFromResolvedParams** — the
  prim renderer sets `uCaustics` from the resolved
  params (`mi.setParameter("uCaustics", p.caustics ?: 0f)`).
  TRUNK-SIDE ONLY: it reads a Kotlin source file. The
  harness pins the same line through a harness-local
  feed model (F1).

## 3. The model

Spec §3 `C` (0–10, default 0): the description key
parses as a float coerced to [0, 10] (`WaterPrim.kt`
:107:
`'C' -> parseFloat(value)?.let { s = s.copy(caustics = it.coerceIn(0f, 10f)) }`);
it flows through `WaterPrimSettings.caustics` into
`ResolvedWaterParams.caustics`
(`WaterPrimRender.kt` :113, :504 — a nullable
`Float?`, absent = null) and the renderer sets it
every sync (`WaterPrimRenderer.kt` :453):
`mi.setParameter("uCaustics", p.caustics ?: 0f)`.
Absent is 0 — today's colour exactly. The C ABI
already carries the key in `LpWaterPrimSettings` /
`LpWaterPrimParams` (`has_caustics` / `caustics`,
cycles 85/86; the stub's parser already clamps it to
[0, 10]); this section adds the uniform-value
contract + the caustic formula, not a second copy of
the key.

The `.mat` (`water.mat` at `73c9bdb6`): the parameter
is declared float with an explicit default 0.0 (:114).
The trunk choice (the `.mat` comment, :313–326): the
spec gives the key and range but NO formula, and the
floor-projection form (light focused onto the floor
below the surface) needs a light-projection pass the
trunk does not have — so this is a SURFACE form: the
refracted colour is brightened where the wave field
tilts the surface normal. One code site, after both
wave paths, from the final (post-wake) normal
(:327–328, verbatim):
`float caustic = pow(clamp((1.0 - normal.z) * 4.0, 0.0, 1.0), 2.0);`
`refracted *= 1.0 + materialParams.uCaustics * 0.1 * caustic;`
The clamp happens BEFORE the square: the tilt factor
`(1 - normal.z) * 4` is clamped to [0, 1] and then
squared, so the caustic term is in [0, 1] — flat water
(`normal.z = 1`) gives 0, a facet tilted to
`normal.z <= 0.75` gives 1. The strength scales with
C/10, so C = 0 is today's colour exactly and C = 10
doubles the refracted colour at full tilt. Only the
refracted colour is modulated — the sky reflection and
the glint are not. The wake tilt moves it too (the
normal is post-wake). Rejected by the trunk (recorded
in the test docstring): a caustic pattern from the
interference of the two small-wave layers — it would
need its own pinned pattern and would only exist in
the normal-mapped path, leaving the analytic fallback
without one.

The CPU-side reference model (computed for real by
the stub, checked by the harness):

- `lp_water_prim_caustics_clamp(caustics)`: C coerced
  to [0, 10] (the :107 rule).
- `lp_water_prim_caustics_resolve(has, value)`:
  absent → value 0.0f, scale 0.0f; present → the
  clamped value and scale value * 0.1f (the C/10
  strength; the `:453` line, verbatim in intent).
- `lp_water_prim_caustics_term(normal_z)`:
  `caustic = pow(clamp((1 - normal_z) * 4, 0, 1), 2)`
  (the :327 line).
- `lp_water_prim_caustics_modulate(refracted, normal_z, caustics, out)`:
  `out = refracted * (1 + clamp(C) * 0.1 * term)` (the
  :328 line). Only the refracted colour is an input.

C = 0 IDENTITY: at C = 0 the multiplier is
`1.0 + 0.0 * caustic = 1.0` whatever the normal, so
the refracted colour is today's colour exactly. The
harness pins this by comparing the C-aware modulate
helper at C = 0 against the raw refracted input at
four normals (E1), and by checking the flat-normal
term is 0 at every C (T1).

## 4. What moves with C (and what does not)

Only the refracted colour moves, through the normal
it derives from — the sky reflection and the glint
read the same normal but are NOT modulated (their
lines sit outside the two caustic lines). The normal
itself does NOT move with C: C is applied after the
normal is final, so the wave field, the fresnel and
the glint are identical at every C — the same
standing as T's glint uniforms, one step further:
here even the reflected radiance is untouched.

What DOES move the caustic, upstream: T and Y still
do their own work before the caustic site (T boosts
the small-wave slope, Y gates the phase), and the
caustic term reads the normal they produce. The
harness pins the ordering with a T-moved normal
fixture (O1): the same three wave layers, run through
the stub's T combine, give a larger caustic at T = 1
(term 1, full tilt) than at T = 0 (term ≈ 0.571) —
C reads whatever normal the upstream keys produce,
it never recomputes a wave field of its own.

## 5. The feed

There is NO new session verb for C — the per-sync
application lives inside the already-declared
`lp_water_prim_draw_sync`, which sets `uCaustics`
per kept prim per sync from the entry's params
(`p.caustics ?: 0f`), alongside the
`LpWaterPrimUniformFeed`. The feed struct itself is
NOT extended for C: its builder signature is frozen
by the cycle-95 harness, and the C value already
rides the sync on every entry through
`LpWaterPrimParams.has_caustics` / `caustics`.
`LpWaterPrimCaustics` +
`lp_water_prim_caustics_resolve` is the per-sync
value the sync must set: absent → 0f, present → the
parsed (already [0, 10]-coerced) value. The
Qt/Filament side calls the sync; it never sets a
water uniform itself.

The region water is pinned to 0 by the default: it
has no description, so it never sets `uCaustics` and
stays at the `.mat` default 0. Unlike Y's explicit 1,
there is no region-water setter and no region-water
helper — the default IS the contract (and 0 is also
Filament's zero-initialisation, so the value stands
either way).

## 6. Exclusions

- The region water never takes a description value
  and stays at the `.mat` default 0 (it has no
  description to carry a C from).
- `underwater.mat` has no wave terms and does NOT
  consume C (the underwater variant swaps the
  material instance — C rides only the `water.mat`
  instance).
- The finite-box side walls (`prim_blend`, NOT
  `water.mat`) do NOT consume C either.

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

- The Qt/Filament side never sets `uCaustics`
  itself: it calls `lp_water_prim_draw_sync`, which
  sets the uniform per kept prim per sync from the
  entry params. The region water's 0 needs no set at
  all — the material instance is created without the
  uniform.
- Linux parameters: resizable desktop window,
  keyboard-first Tab/Enter/Esc, XDG config
  (`~/.config/linkpoint/`). The C key needs no UI of
  its own — it is a description key, read from the
  prim, not a preference. If a future water-prim
  inspector shows the resolved params, it shows the
  resolved `uCaustics` value (0–10) as read-only
  state, never as an editable field: the description
  is the source of truth.
- A prim at C = 0 is today's water: the inspector
  must not render it as un-caustic'd/errored, and
  the status-bar water diagnostics (if any) report
  the caustics strength as `caustics: 0`, not as a
  failure. A high-C prim shimmering hard on tilted
  facets is specified behaviour, not a rendering bug
  — the shimmer follows the wave field, so it moves
  with the waves and freezes with them at Y = 0.
- Filament consumption spec for the future 3D view:
  the Linux `water.mat` equivalent declares
  `uCaustics` as a float parameter with default 0.0;
  the fragment stage computes the caustic term once,
  after both wave paths, from the final (post-wake)
  normal, and multiplies ONLY the refracted colour by
  `1.0 + uCaustics * 0.1 * caustic`. The material is
  compiled with matc 1.81 (the trunk's pin); the
  `water.filamat` binary is a build artifact, not a
  source — the Linux tree carries the `.mat` contract
  on the C ABI side, not the binary. The region-water
  instance is created without setting the uniform;
  the underwater variant and the finite-box walls use
  different materials and never see it.

## 8. Traps (do not "fix" them)

- The clamp happens BEFORE the square — the tilt
  factor is clamped to [0, 1] and then squared. Do
  not "simplify" to squaring first: `(1 - nz) * 4`
  exceeds 1 for `nz < 0.75`, and squaring first
  would let the caustic exceed 1 (at `nz = 0` the
  un-clamped square is 16).
- The term is computed from the FINAL post-wake
  normal, once, after both wave paths — do not
  compute it per path, and do not use a pre-wake
  normal: the wake tilt must move the shimmer.
- Only the refracted colour is modulated — do not
  "fix" the sky reflection or the glint to shimmer
  too; they are separate terms and the trunk test
  counts exactly one `uCaustics` read.
- C = 0 is today's colour exactly, not
  approximately — the multiplier is `1.0 + 0`, so
  the C-aware path must reproduce the input
  refracted colour bit-for-bit at C = 0.
- C is parsed coerced to [0, 10] and the renderer
  takes absent as 0 — the C ABI clamp mirrors the
  parser, it is not a second opinion: a description
  value of 12 reaches the sync as 10.
- The region water NEVER sets `uCaustics` — it stays
  at the `.mat` default 0, which is also Filament's
  zero-initialisation. Do not "fix" it to set 0
  explicitly; unlike Y's explicit 1, the C contract
  is the default.
- `underwater.mat` does not consume C — do not wire
  the shimmer into the underwater variant.
- The floor-projection form was REJECTED — do not
  reintroduce a light-projection pass to focus
  caustics onto the floor; the surface form is the
  trunk choice.
- matc does NOT resolve `//!include` — the include
  must be expanded against `materials/include/` first
  (the same expansion `scripts/build-materials.mjs`
  performs); compiling `water.mat` directly fails on
  the undeclared `toneMapSky`. Recorded here because
  the next person to recompile the material will hit
  it; it is not a Linux-side defect.

## 9. Live legs

- L-CS-1: a scripted water prim with `C10` in its
  description, vs the local OpenSim: the prim's
  `uCaustics` resolves 10, and its refracted colour
  doubles on fully tilted facets while flat water is
  unchanged.
- L-CS-2: the same prim with `C0` (and with no C
  key): `uCaustics` resolves 0, the refracted colour
  is today's colour exactly at every normal.
- L-CS-3: a `C5` prim: mid-strength shimmer — the
  refracted colour scales by `1 + 0.5 * caustic`
  (1.125× at `nz = 0.875`).
- L-CS-4: a `C10` prim with a displacer wake: the
  wake tilt moves the shimmer (the normal is
  post-wake) — the caustic brightens where the wake
  ripples.
- L-CS-5: a `C10` prim at Y = 0: the wave field
  freezes and the shimmer freezes with it (the
  caustic reads the frozen normal).
- L-CS-6: the region water: `uCaustics` is never set
  and stays 0 — the region surface shows no
  caustic shimmer.
- L-CS-7: a `C12` description: the key is clamped,
  the prim resolves 10 (not rejected, not 12).
All wait on the base `.so` link (+ Qt 6 + the
Filament 3D view + a live session with scripted
water prims).

## 10. Base follow-ups

- BF-CS-1: the base C ABI export landing (the
  standing follow-up for every cycle) — until it
  lands, `lp_water_prim_draw_sync` stays
  `LP_NOT_LINKED` and L-CS-1–L-CS-7 wait.
- No C-specific base work is owed: the key already
  parses in the base (`WaterPrim.kt` :107) and flows
  through `ResolvedWaterParams` (`WaterPrimRender.kt`
  :113, :504); only the export is missing.

## 11. Deliberately NOT declared

- No new session verb (the per-sync application
  lives inside `lp_water_prim_draw_sync`).
- No Filament material-instance / engine / Texture
  symbol (the renderer owns those).
- No `water.mat` GLSL symbol (the shader text is
  pinned on the CPU side through the pure helpers,
  not carried on the ABI).
- No `LpWaterPrimUniformFeed` extension (the feed
  builder's signature is frozen by the cycle-95
  harness — C rides the sync from the entry params).
- No underwater / region-water-setter / wall symbol
  for C (they do not consume it).
- No per-frame tick symbol beyond the sync (the sync
  IS the cadence).
- No Qt symbol (Qt 6 owns only the surrounding UI).
- No `water.filamat` binary in this tree (a build
  artifact — the Linux tree carries the `.mat`
  contract on the C ABI side, not the binary).
