# .anim rotation interpolation (slerp)

Mirror cycle 133 (Dec 4, 2026). `.anim` rotation keys and
player blends interpolate with slerp (constant angular
velocity, the official viewer's `LLKeyframeMotion` rule),
not nlerp.

## 1. Trunk provenance (verified this cycle)

- Trunk: Linkpoint-Android remote main
  `8b9d7f38f0b1cb77c759a174587661fd094a0853`
  (parent `9ef900e741266af48d8f5779636d4e23a6a797cf`,
  committed 13:54:23Z = 07:54:23 CST Dec 4, 2026),
  "fix(core): slerp .anim rotation interpolation instead of
  nlerp".
- Files (3, +195/−3): `core/src/main/kotlin/app/linkpoint/
  core/scene/AnimDecoder.kt` +40/−1 (slerpQuat + the
  sampleRotation call-site switch),
  `core/src/main/kotlin/app/linkpoint/core/scene/
  AnimationPlayer.kt` +2/−2 (two blend-accumulation call
  sites), `core/src/test/kotlin/app/linkpoint/core/
  AnimationSlerpTest.kt` +153 new (7 tests).
- Commit + `AnimDecoder.kt` fetched via the GitHub API PAT
  route this cycle and saved in goal
  `hidden_files/scratch-c133-linux/` (`slerp-commit.json` +
  `AnimDecoder-8b9d7f38.kt`, blob-sha verified `336fa52d`).
  Do NOT re-derive the values below from the stale local
  Android tree.

## 2. The model

The bug: `KeyframeAnim.sampleRotation` and
`AnimationPlayer`'s blend accumulation used normalized
lerp, which is not constant-angular-velocity like the
official viewer's slerp (`LLKeyframeMotion`). Nlerp runs
fast near the keys and slow mid-span; the difference is
small per key but accumulates across a multi-key track.

`slerpQuat(a, b, t)` (AnimDecoder.kt, transcribed verbatim
— the stub computes the same arithmetic in float):

```
dot = a·b
if dot < 0: negate b (q and −q are the same rotation), dot = −dot
if dot > 1 − 1e-6: return nlerpQuat(a, b, t)   // near-identical
theta = acos(dot clamped to [−1, 1])
w0 = sin((1−t)·theta) / sin(theta)
w1 = sin(t·theta) / sin(theta)
return a·w0 + b·w1
```

`nlerpQuat(a, b, t)` (the fallback, kept, not a general
interpolator): negate b when dot < 0; lerp each component
(`omt = 1−t`); `len = sqrt(x²+y²+z²+w²)`; when `len > 1e-6`
return the normalized lerp, else `IDENTITY (0, 0, 0, 1)`.

Call sites (all three, trunk): `sampleRotation` (was
`nlerpQuat`) + `AnimationPlayer`'s blend accumulation
(identity→rot at the first contribution, acc→rot at every
later one, `ratio = take / (totalApplied + take)`).

The discriminator: at t = 0.25 of a 90° turn about Z,
slerp gives 22.5° (z = sin 11.25° = 0.19509, w = 0.98079)
while nlerp gives ~21.6° (z = 0.18735). At t = 0.5 it is
45° (z = 0.38268, w = 0.92388). Endpoints return inputs
exactly; antipodal input takes the shortest arc; unit
length is preserved (1.0 ± 1e-4).

## 3. The contract

In `include/linkpoint_base.h`, section .anim ROTATION
INTERPOLATION (SLERP) (after the REFRACTION-PASS
TONE-MAPPING / POST-PROCESSING section):

- Quaternions travel as `float [4]` in `[x, y, z, w]`
  order — the Director-section convention (`lp_director_
  nlerp`); there is no `LpQuat` struct and no
  double-precision variant (the trunk is float
  throughout — a double slerp would not reproduce the
  trunk's goldens bit-for-bit).
- `lp_anim_slerp_quat(a, b, t, out)` — pure, returns 0
  on success, 1 on a NULL pointer. Shortest arc +
  near-identical nlerp fallback (dot > 1 − 1e-6, pinned
  — do NOT invent a different threshold).
- `lp_anim_nlerp_quat(a, b, t, out)` — pure, returns 0
  on success, 1 on a NULL pointer. The near-identical
  fallback for slerp, not a general interpolator.
  NOTE the degenerate-case difference from
  `lp_director_nlerp`, which returns `a` on a degenerate
  length: the two functions have different contracts and
  both are pinned.
- COUNTED NAMES: +0 — the two pure helpers are NOT
  counted names, exactly as the cycle-105/109/111/112/
  117/118/119 pure helpers. No session verb: the shell
  calls the pure helpers directly; no live session state
  is read. The freeze is unchanged by this chunk.

The header is a documented target contract the base-side
export must satisfy — the base has NO exported C ABI yet,
so the symbols are contract, not a live link; never claim
otherwise.

Deliberately NOT declared: no sampleRotation /
keyframe-track symbol (the track type + key lookup live
in the animation player surface, not this helper chunk);
no blend-accumulation symbol (the player's weight loop is
shell-side composition over these two helpers); no
ease-in/ease-out symbol (the player owns the weight
curve); no Quat struct; no double-precision variant; no
Qt symbol (Qt 6 owns only the surrounding UI).

## 4. Test vectors

Trunk: `AnimationSlerpTest` (7 tests). Linux harness
`tools/anim_slerp_harness.cpp` translates all seven,
plus the nlerp fallback's own pins (S7) and the argument
guards (S8):

- **S1 (7)** — quarter-turn constant velocity: slerp at
  t = 0.25 gives z 0.19509 / w 0.98079, x/y 0, unit
  length; nlerp at the same t gives z 0.18735; the two
  differ by > 0.005 — the discriminator, without which
  the harness could not prove the fix.
- **S2 (3)** — midpoint half-angle: t = 0.5 gives
  z 0.38268 / w 0.92388, unit length.
- **S3 (2)** — endpoints return inputs exactly
  (t = 0 → identity, t = 1 → rot90).
- **S4 (3)** — antipodal shortest arc: −rot90 at t = 0.5
  gives the same 45° about +Z, z stays positive.
- **S5 (3)** — near-identical fallback: a 0.01° turn at
  t = 0.5 stays finite, unit length, half-turn tiny
  (0 < z < 0.001).
- **S6 (3)** — the two public-API vectors, reduced to
  the helper: sampleRotation over a 2 s span at t = 0.5 s
  is alpha = 0.25 → 22.5°; the player ease-in blend at
  0.25 s into a 1 s ease-in is weight 0.25 → 22.5°; alpha
  clamped to [0, 1] returns the end key.
- **S7 (5)** — nlerp pins: endpoints; antipodal
  negation; degenerate length → IDENTITY (not `a` —
  the pinned difference from `lp_director_nlerp`);
  identical inputs → the input.
- **S8 (6)** — argument guards: NULL a / b / out → 1
  for both functions.

Tolerances are the trunk's: 1e-3 on the goldens, 1e-6 on
exact endpoints, 1e-4 on unit length.

## 5. What is NOT covered here (recorded, not faked)

- The keyframe-track lookup (`sampleRotation`'s span
  guard `span <= 1e-6 → b.rotation`, the alpha clamp,
  the joint-track walk) and the player's weight loop
  (ease-in/out curve, contribution ordering) are player
  composition over these helpers — the harness pins the
  interpolation step, not the player. A live leg that
  plays a `.anim` through the player is the proof the
  composition is right (L-ANIM-3).
- The trunk's `verify-plan.sh` scoped run (183 core incl.
  7 new + 36 material + 26 app-water = 245, ALL RUNS OK)
  is cited from the commit message, not re-run here —
  the Linux leg ran the translated harness, not the
  trunk's JUnit suite.

## 6. Base note + known divergences

- **Base already has slerp (read-only finding, no base
  touch).** base-seed `KeyframeMotion.kt:163` `nlerp(t, a,
  b)` dispatches to `slerp` when dot < 0, and `slerp(t, a,
  b)` at :175 has the nlerp fallback at dot > 0.9995f.
  The trunk fix brings the trunk's `core/` module in line
  with what base already does.
- **Threshold divergence (recorded, not resolved).**
  Trunk fallback at dot > 1 − 1e-6; base fallback at dot >
  0.9995f. The two thresholds disagree by ~5e-4 of dot —
  both are "near-identical" guards, but a quaternion pair
  with dot in (0.9995, 1 − 1e-6] takes different paths on
  the two sides. The base loop owns any alignment; this
  contract pins the trunk's number.
- **DirectorSampler nlerps rotation** between keyframes
  (`DirectorPlayback :201`) — a different surface (the
  Director path is camera keyframes, not `.anim` joints),
  also base-loop territory, not this chunk.

## 7. Qt 6 consumption (no Qt 6 on this VM — contract only)

Filament/Qt consumption, once the `.so` lands:

- The Linux animation player calls `lp_anim_slerp_quat`
  at the same three sites the trunk does: the rotation
  sample between two keys of a joint track, and the two
  blend-accumulation steps (identity→rot, acc→rot).
  `lp_anim_nlerp_quat` is called only from inside
  `lp_anim_slerp_quat`'s fallback — the shell never calls
  it as a general interpolator.
- The sample alpha is `(t − a.time) / span` clamped to
  [0, 1]; a span ≤ 1e-6 returns the later key's rotation
  (trunk `sampleRotation` guard) — track logic, not a
  helper symbol.
- The contract is consumed from the header, not from a
  live link: the base exports no C ABI yet, so the Qt 6
  build proof and the live legs both wait on the export
  (see §8).

Linux parameters: resizable window, keyboard-first,
XDG config under `~/.config/linkpoint/` — unchanged by
this chunk (no new preference, no new UI: the fix is a
pure-math helper, not a setting).

## 8. Live legs

Wait on the base `.so` export + Qt 6 + a live session:

- **L-ANIM-1:** the live player samples a two-key
  `.anim` rotation track — t = 0.25 of a 90° turn reads
  22.5° (z 0.19509), not the nlerp ~21.6°.
- **L-ANIM-2:** a multi-key track plays at constant
  angular velocity (no fast-near-keys / slow-mid-span
  wobble) — measured on a device/CI run, not assumed.
- **L-ANIM-3:** the player blend (ease-in weight 0.25)
  composes through the same helper — the composed pose
  matches the trunk's `playerEaseInBlendUsesSlerp`
  golden.
- **L-ANIM-4:** antipodal key pairs take the shortest
  arc on a live track (no long-way-around spin).

## 9. Traps (do not "fix" them)

- Slerp, not nlerp, is the `.anim` interpolator.
- The fallback threshold is 1 − 1e-6 (trunk), not
  0.9995f (base) — record the divergence, do not
  "align" the contract to base's number.
- The shortest arc negates b when the dot is negative.
- The nlerp fallback returns IDENTITY on a degenerate
  length — NOT `a` (that is `lp_director_nlerp`).
- Quaternions are float [4], [x, y, z, w] — no struct,
  no double variant.
- The harness's S1 discriminator (slerp vs nlerp at
  t = 0.25) is load-bearing: without it the harness
  could pass while the stub still nlerped.

## 10. Base follow-ups

- The base-side C ABI export must carry
  `lp_anim_slerp_quat` + `lp_anim_nlerp_quat` (pure
  helpers) before any live leg runs.
- The trunk-vs-base fallback-threshold divergence
  (1 − 1e-6 vs 0.9995f) is the base loop's call.
- Nothing in this chunk touches base-seed (U-67 in
  flight there; Session 2 flag blocks base-seed ops)
  and no WORK-QUEUE claim was made — the fix is already
  in the Android trunk; this is the Linux shell-side
  contract for it.
