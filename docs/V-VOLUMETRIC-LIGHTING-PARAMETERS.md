# V Volumetric lighting — sun-direction brightening of the underwater fog

Mirror cycle 111, Dec 3, 2026. Android remote main
`09a2beda811f9676d60a2cea76c6423896288893` — "feat(water):
V volumetric lighting — sun-direction brightening of
the underwater fog" (parent `7d63ca88`, tree
`b5f4218f`, committed 2026-12-03T19:51:15Z; 6 files,
+169/−5). This cycle mirrors the V landing: the V key's
renderer consumption as the `uVolumetric` + `uLightDir`
uniforms on the prim's underwater material instance,
and the CPU-side reference model of what
`underwater.mat` does with them.

The parent `7d63ca88` is the TPV follow-up — cycle
110's target, already mirrored; it is not this cycle's
work.

## 1. Trunk provenance (verified this cycle)

Commit + all five text blobs fetched via the GitHub API
and SHA-1 recomputed from the decoded content (git blob
SHA-1, all MATCH; saved in
`hidden_files/scratch-c111/` with the trunk files at
`09a2beda`):

| File | Path on the trunk | Blob | Size |
|---|---|---|---|
| `underwater.mat` | `materials/underwater.mat` | `b04a2dce…` | 6,247 B (+30/−2) |
| `WaterPrimRender.kt` | `core/src/main/kotlin/app/linkpoint/core/scene/WaterPrimRender.kt` | `1a7fa384…` | 26,045 B (+3/−1) |
| `WaterPrimRenderer.kt` | `app/src/main/kotlin/app/linkpoint/viewer/world/WaterPrimRenderer.kt` | `6bf64893…` | 29,013 B (+14/−1) |
| `WaterUnderwaterMaterialTest.kt` | `app/src/test/kotlin/app/linkpoint/viewer/world/WaterUnderwaterMaterialTest.kt` | `d3a15785…` | 4,745 B (+6/−1) |
| `WaterVolumetricMaterialTest.kt` | `app/src/test/kotlin/app/linkpoint/viewer/world/WaterVolumetricMaterialTest.kt` | `076d04f8…` | 5,995 B (+116, NEW) |
| `underwater.filamat` | `app/src/main/assets/materials/underwater.filamat` | `74fd4929…` | binary, recompiled with matc 1.81 (blob sha from the compare only — NOT downloaded; a build artifact) |

The local Android tree is at `e3c52d8` (remote `7d63ca88`
snapshot) — STALE for this commit; nothing in this doc
was read from it. The trunk verification at `09a2beda`:
155 core + 5 displacer + 4 turbulence + 5
dynamic-waves + 5 caustics + 5 volumetric + 26
app-water = 205 tests + WORLD COMPILE OK, labelled
unverified until a device/CI run proves it on screen.

## 2. The trunk test vectors (WaterVolumetricMaterialTest 5/5)

The suite pins the `underwater.mat` contract at source
level. Transcribed here; the harness reproduces the
checkable ones, and the ones that cannot be checked
from a C ABI are marked as such.

- **volumetricUniformDeclared** — `uVolumetric` is
  declared as a float parameter with default 0.0
  (`{ type : float,  name : uVolumetric, default : 0.0 }`)
  and `uLightDir` as float3
  (`{ type : float3, name : uLightDir }`).
  Harness: the C ABI declares the matching constants
  (`LP_WATER_PRIM_VOLUMETRIC_*`) and the resolve helper
  (V1/R1).
- **volumetricTermFromSunDirection** — the term comes
  from the eye-to-fragment ray and the sun direction
  (`volumetric = pow(max(dot(view, normalize(
  materialParams.uLightDir)), 0.0), 2.0);`): 1 looking
  straight at the sun, 0 at 90° and beyond, squared for
  a soft falloff. Harness: T1 pins the term against an
  independent double reference at ten view/light
  fixtures.
- **fogModulatedByVolumetric** — the fog term is scaled
  by `1 + V * volumetric`
  (`color = color * fogD + fogLinear * fogL * (1.0 +
  materialParams.uVolumetric * volumetric);`), after the
  fog terms are computed — so V = 0 reproduces today's
  fog exactly (the factor is 1.0) and V = 1 doubles the
  fog contribution when looking straight at the sun.
  The ordering is pinned by string positions (fog terms
  < gate < term < modulation). Harness: M1 pins the
  modulation at five (V, alignment) fixtures plus the
  V = 0 identity, and E1 pins the ordering through the
  double reference.
- **volumetricReadInExactlyTwoPlaces** — `uVolumetric`
  is read exactly twice in `underwater.mat` (the gate +
  the fog modulation). TRUNK-SIDE ONLY: no C ABI symbol
  can count reads in a `.mat` this tree does not carry.
  The harness pins the single application site instead
  (the modulate helper) and the doc records the count.
- **primRendererSetsVolumetricFromResolvedParams** — the
  prim renderer sets `uVolumetric` from the resolved
  params (`uwMi.setParameter("uVolumetric", if
  (p.volumetricLighting == true) 1f else 0f)`) and
  `uLightDir` on the underwater instance
  (`uwMi.setParameter("uLightDir", ...)`).
  TRUNK-SIDE ONLY: it reads a Kotlin source file. The
  harness pins the same lines through a harness-local
  feed model (F1).

`WaterUnderwaterMaterialTest` at `09a2beda` (+6/−1)
updates the fog-line assertion to the volumetric-aware
form — the fog terms themselves are unchanged (a
run-12 class stale assertion, not a behaviour change).

## 3. The model

Spec §3 `V` (0/1, default absent = off): the description
key parses as a bool 0/1 only (`WaterPrim.kt`
`parseBool01` — the stub's parser already mirrors it,
cycles 85/86); it flows through
`WaterPrimSettings.volumetricLighting` into
`ResolvedWaterParams.volumetricLighting`
(`WaterPrimRender.kt` :116, :507 — a nullable
`Boolean?`, absent = null) and the renderer sets it on
the prim's underwater instance every sync
(`WaterPrimRenderer.kt` :511-512):
`uwMi.setParameter("uLightDir", st.lightDirection[0]
.toFloat(), st.lightDirection[1].toFloat(),
st.lightDirection[2].toFloat())`
`uwMi.setParameter("uVolumetric", if
(p.volumetricLighting == true) 1f else 0f)`.
Absent is 0 — today's fog exactly. The C ABI already
carries the key in `LpWaterPrimSettings` /
`LpWaterPrimParams` (`has_volumetric_lighting` /
`volumetric_lighting`, cycles 85/86; the stub's parser
already handles it); this section adds the
uniform-value contract + the volumetric formula, not a
second copy of the key.

The `.mat` (`underwater.mat` at `09a2beda`): the
parameters are declared float3 + float with an explicit
default 0.0 (:47-48). The trunk choice (the `.mat`
comment, :89-105): the spec gives the key but NO
formula, and a true light-shaft pass (a screen-space
ray march through the volume) is out of scope for this
chunk — so this is a SURFACE form: the fog term is
brightened where the eye-to-fragment ray aligns with
the sun direction. The fog terms (:86-88, unchanged):
`float fogL = pow(min(t1 / t2 * t3, 1.0), 1.0 / 1.7);`
`float fogD = pow(0.98, l * kd);`
`vec3 fogLinear = pow(materialParams.uFogColor, vec3(2.2));`
then the gate + term (:105-108, verbatim):
`float volumetric = 0.0;`
`if (materialParams.uVolumetric > 0.5) {`
`    volumetric = pow(max(dot(view, normalize(
materialParams.uLightDir)), 0.0), 2.0);`
`}`
and the modulation (:109, verbatim):
`color = color * fogD + fogLinear * fogL * (1.0 +
materialParams.uVolumetric * volumetric);`
`view` is the unit eye-to-fragment ray (`.mat` :65/:77:
`viewDir = toCamera / max(distanceToCamera, 0.0001)`,
`view = -viewDir`), so the term is
`max(dot(viewUnit, lightDirUnit), 0)^2`: 1 looking
straight at the sun, 0 at 90° and beyond, squared for
a soft falloff. At V = 1 looking straight at the sun
the fog contribution doubles; looking away it is
untouched; at V = 0 the factor is 1.0 and the fog is
today's fog exactly. Only the fog term is modulated —
the refracted surface tint (`color * fogD`) is not.
The gate matters: the region water never sets
`uVolumetric` (its `.mat` default is 0) and its
`uLightDir` stays unset, so the normalize only ever
runs when the prim renderer has set a real sun
direction beside `uVolumetric = 1`. Rejected by the
trunk (recorded in the test docstring): brightening
the whole colour (the surface tint is not the volume,
and the fog is what the eye is looking through); and
a caustics-style tilt term (the underwater material
has no wave field to tilt).

The CPU-side reference model (computed for real by
the stub, checked by the harness):

- `lp_water_prim_volumetric_resolve(has, value)`:
  absent → value 0.0f; present → 1.0f when the parsed
  value is non-zero, 0.0f when it is zero (the parser
  only ever produces 0/1 — the non-zero arm is
  defensive, not a second opinion).
- `lp_water_prim_volumetric_term(view, light_dir)`:
  `volumetric = pow(max(dot(view, normalize(light_dir)),
  0), 2)` (the :107 line). Both inputs are normalized
  defensively (the shader's `view` is unit by
  construction; `light_dir` is normalized at the use
  site); a NULL pointer or a zero-length light
  direction yields 0 (the stub guard — the renderer
  only ever passes a real E-1 direction).
- `lp_water_prim_volumetric_modulate(fog, view,
  light_dir, has, value, out)`:
  `out = fog * (1 + V * term)` (the :109 line), with
  the :106 gate honoured: at V = 0 the term is NOT
  computed (the view / light_dir pointers are not
  even read, so they may be NULL) and the fog is
  returned unchanged. Only the fog term is an input.

V = 0 IDENTITY: at V = 0 the multiplier is
`1.0 + 0.0 * volumetric = 1.0` whatever the alignment,
so the fog is today's fog exactly. The harness pins
this by comparing the V-aware modulate helper at V = 0
against the raw fog input at four alignments
(including straight at the sun), and by checking the
term is 0 at 90° and beyond at every V.

## 4. What moves with V (and what does not)

Only the fog term moves — the refracted surface tint
(`color * fogD`) is computed before the modulation
line and is never an input to it, and the opacity
(from the fog density along the view path, `.mat` :111
on) sits outside the two volumetric lines. The sun
direction moves the term: the same prim at the same
eye position brightens toward the sun and not away
from it — the harness pins this with a sun-overhead
fixture (O1: eye looking up doubles the fog, eye
looking down leaves it untouched). The E-1 light
snapshot is the term's other input: `uLightDir` IS
`st.lightDirection` (the E-1 `lp_env_light_direction`
value — sun / moon / (0,0,-1) neither-up), so the
brightening follows the day cycle's up body, including
the moon at night; the fog colour itself (`uFogColor`,
the face-0 colour) never moves with V.

What does NOT move the fog, upstream: the `u` fog
modifier still does its own work before the volumetric
site (the modified density feeds `fogL`/`fogD`), and
the V term reads the fog they produce — a V = 1 prim
with a heavy `u` modifier brightens a denser fog.
The harness does not re-pin the `u` path here (the
E-4 / underwater cycles own it); it pins that V never
recomputes a fog of its own.

## 5. The feed

There is NO new session verb for V — the per-sync
application lives inside the already-declared
`lp_water_prim_draw_sync`, which sets `uVolumetric` +
`uLightDir` per kept prim per sync on the prim's
underwater instance, from the entry's params
(`p.volumetricLighting == true ? 1 : 0`) and the
frame's light direction (`st.lightDirection`),
alongside the `LpWaterPrimUniformFeed`. The feed struct
itself is NOT extended for V: its builder signature is
frozen by the cycle-95 harness, and the V value already
rides the sync on every entry through
`LpWaterPrimParams.has_volumetric_lighting` /
`volumetric_lighting`.
`LpWaterPrimVolumetric` +
`lp_water_prim_volumetric_resolve` is the per-sync
value the sync must set: absent → 0f, present 1 → 1f,
present 0 → 0f. The sun direction rides beside it
every sync (the frame's light direction — the E-1
snapshot the sync already carries for `uLightColor`).
The Qt/Filament side calls the sync; it never sets an
underwater uniform itself.

The region water is pinned to 0 by the default: it
has no description, so it never sets `uVolumetric` or
`uLightDir` and stays at the `.mat` defaults (0 /
unset). Unlike Y's explicit 1, there is no
region-water setter and no region-water helper — the
default IS the contract (and 0 is also Filament's
zero-initialisation for the float, so the value stands
either way; the unset `uLightDir` is never read
because the gate is 0).

## 6. Exclusions

- The region water never takes a description value
  and stays at the `.mat` defaults (0 / unset) — its
  fog is today's fog exactly, never sun-brightened.
- `water.mat` (the surface) has no fog term and does
  NOT consume V.
- The finite-box side walls (`prim_blend`, NOT
  `underwater.mat`) do NOT consume V either.

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

- The Qt/Filament side never sets `uVolumetric` or
  `uLightDir` itself: it calls `lp_water_prim_draw_sync`,
  which sets both uniforms per kept prim per sync on
  the prim's underwater instance, from the entry params
  and the frame's light direction. The region water's
  defaults need no set at all — the material instance
  is created without the uniforms.
- Linux parameters: resizable desktop window,
  keyboard-first Tab/Enter/Esc, XDG config
  (`~/.config/linkpoint/`). The V key needs no UI of
  its own — it is a description key, read from the
  prim, not a preference. If a future water-prim
  inspector shows the resolved params, it shows the
  resolved `uVolumetric` value (0/1) as read-only
  state, never as an editable field: the description
  is the source of truth. The inspector must also show
  the sun direction the term was computed against
  (the E-1 snapshot's up body), so a resident can see
  WHY the fog is bright in one direction and not the
  other.
- A prim at V = 0 is today's underwater fog: the
  inspector must not render it as un-volumetric'd /
  errored, and the status-bar water diagnostics (if
  any) report the volumetric flag as `volumetric: 0`,
  not as a failure. A V = 1 prim brightening toward
  the sun is specified behaviour, not a rendering bug
  — the brightening follows the eye direction, so it
  moves as the camera turns and vanishes looking away
  from the sun.
- Filament consumption spec for the future 3D view:
  the Linux `underwater.mat` equivalent declares
  `uLightDir` as a float3 parameter (no default) and
  `uVolumetric` as a float parameter with default 0.0;
  the fragment stage computes the volumetric term
  once, inside the `uVolumetric > 0.5` gate, from the
  unit eye-to-fragment ray and the normalized sun
  direction, and multiplies ONLY the fog term
  (`fogLinear * fogL`) by `1.0 + uVolumetric *
  volumetric`. The material is compiled with matc 1.81
  (the trunk's pin); the `underwater.filamat` binary is
  a build artifact, not a source — the Linux tree
  carries the `.mat` contract on the C ABI side, not
  the binary. The region-water instance is created
  without setting either uniform; the surface material
  and the finite-box walls use different materials and
  never see them.

## 8. Traps (do not "fix" them)

- The term is gated on `uVolumetric > 0.5` — the
  normalize only runs when the prim renderer has set
  a real sun direction. Do not "simplify" the gate
  away: the region water's `uLightDir` is unset, and
  normalizing it would be undefined.
- The gate threshold is 0.5, not 0 — the value is a
  0/1 flag, and 0.5 is the midpoint. A value of 0.4
  would not brighten; the renderer only ever sets 0
  or 1, so the distinction never fires in practice —
  but the contract pins the trunk's threshold, not a
  rounder one.
- The term is squared AFTER the clamp: the dot is
  clamped to [0, 1] (`max(..., 0.0)`) and then squared.
  Do not square first: a negative dot squared is
  positive, and looking away from the sun would
  brighten the fog.
- `view` is the EYE-TO-FRAGMENT ray (`view = -viewDir`,
  `.mat` :77), not the fragment-to-eye ray. The dot is
  against the SUN direction as the renderer passes it
  (`st.lightDirection`) — do not negate either side:
  negating one flips the brightening to the anti-sun
  direction.
- Only the fog term is modulated — do not "fix" the
  refracted surface tint (`color * fogD`) to brighten
  too; it is a separate term and the trunk test counts
  exactly two `uVolumetric` reads.
- V = 0 is today's fog exactly, not approximately —
  the multiplier is `1.0 + 0`, so the V-aware path
  must reproduce the input fog bit-for-bit at V = 0,
  and the term must not be computed at all.
- The sun direction rides BESIDE `uVolumetric` every
  sync — never set one without the other. A stale
  light direction behind a fresh V = 1 would brighten
  toward yesterday's sun.
- The region water NEVER sets `uVolumetric` or
  `uLightDir` — it stays at the `.mat` defaults (0 /
  unset). Do not "fix" it to set 0 explicitly; unlike
  Y's explicit 1, the V contract is the default.
- `underwater.mat` does not consume C, and `water.mat`
  does not consume V — do not wire the shimmer into
  the underwater variant or the volumetric term into
  the surface. (C rides the `water.mat` instance, V
  rides the `underwater.mat` instance; the swap is
  what separates them.)
- `uLightDir` has NO `.mat` default — it is only ever
  read behind the gate. Do not "fix" it by adding a
  default: a default would hide a missing set on the
  prim path, and the region water must never read it.
- The light-shaft form was REJECTED — do not
  reintroduce a screen-space ray march to make
  volumetric shafts; the surface form is the trunk
  choice.
- matc does NOT resolve `//!include` — the include
  must be expanded against `materials/include/` first
  (the same expansion `scripts/build-materials.mjs`
  performs); compiling `underwater.mat` directly fails
  on the undeclared `toneMapSky`. Recorded here
  because the next person to recompile the material
  will hit it; it is not a Linux-side defect.

## 9. Live legs

- L-V-1: a scripted water prim with `V1` in its
  description, vs the local OpenSim: the prim's
  `uVolumetric` resolves 1 and its `uLightDir` tracks
  the live sun direction; the underwater fog doubles
  looking straight at the sun and is unchanged looking
  away.
- L-V-2: the same prim with `V0` (and with no V key):
  `uVolumetric` resolves 0, the underwater fog is
  today's fog exactly at every eye direction.
- L-V-3: a `V1` prim at night (moon up): the fog
  brightens toward the moon, not the sun — the term
  follows the E-1 up body.
- L-V-4: a `V1` prim with a displacer wake: the wake
  does not move the volumetric term (the underwater
  material has no wave field) — the fog brightening
  is steady while the surface shimmers.
- L-V-5: a `V1` prim with `U0` (underwater effect off):
  the eye never swaps to the underwater instance, so
  no volumetric brightening is ever visible — the
  surface stays `water.mat`.
- L-V-6: the region water: `uVolumetric` is never set
  and stays 0 — the region underwater fog never
  brightens toward the sun.
- L-V-7: a `V2` description: the key is ignored, the
  prim resolves absent (0) — not rejected, not 1.
All wait on the base `.so` link (+ Qt 6 + the
Filament 3D view + a live session with scripted water
prims).

## 10. Base follow-ups

- BF-V-1: the base C ABI export landing (the standing
  follow-up for every cycle) — until it lands,
  `lp_water_prim_draw_sync` stays `LP_NOT_LINKED` and
  L-V-1–L-V-7 wait.
- BF-V-2: the base port record — the base sessions own
  carrying the plan-time `underwater` flag + the
  `uVolumetric`/`uLightDir` per-sync set through the
  draw sync (the BF-WPD family, recorded in the
  earlier water-prims docs).
- No V-specific base work is owed beyond the export:
  the key already parses in the base (`WaterPrim.kt`
  `parseBool01`) and flows through
  `ResolvedWaterParams` (`WaterPrimRender.kt` :116,
  :507); only the export is missing.

## 11. Deliberately NOT declared

- No new session verb (the per-sync application
  lives inside `lp_water_prim_draw_sync`).
- No Filament material-instance / engine / Texture
  symbol (the renderer owns those).
- No `underwater.mat` GLSL symbol (the shader text is
  pinned on the CPU side through the pure helpers,
  not carried on the ABI).
- No `LpWaterPrimUniformFeed` extension (the feed
  builder's signature is frozen by the cycle-95
  harness — V rides the sync from the entry params).
- No region-water-setter symbol for V (the region
  water never sets `uVolumetric` or `uLightDir`).
- No `water.mat` / wall symbol for V (they have no
  fog term and do not consume it).
- No per-frame tick symbol beyond the sync (the sync
  IS the cadence).
- No Qt symbol (Qt 6 owns only the surrounding UI).
- No `underwater.filamat` binary in this tree (a build
  artifact — the Linux tree carries the `.mat`
  contract on the C ABI side, not the binary).
